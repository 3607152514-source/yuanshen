#include <windows.h>
#pragma once
#ifdef PRISM_ATLAS
#include "bakeps.h"
#include "bakevs.h"
#else
#include "ps.h"
#include "vs.h"
#endif
#include <algorithm>
#include <cmath>
#include <d3d11.h>
#include <dcomp.h>
#include <dwmapi.h>
#include <dxgi1_2.h>
#include <shellapi.h>
#include <string>
#include <vector>

#include <windowsx.h>
#include <wrl/client.h>
using namespace Microsoft::WRL;
using std::max;
using std::min;
int W(RECT r) { return r.right - r.left; }
int H(RECT r) { return r.bottom - r.top; }
void check(HRESULT hr) {
  if (FAILED(hr))
    throw hr;
}
double now() {
  LARGE_INTEGER f, t;
  QueryPerformanceFrequency(&f);
  QueryPerformanceCounter(&t);
  return t.QuadPart * 1000. / f.QuadPart;
}
struct Bitmap {
  HDC dc{};
  HBITMAP bmp{};
  HGDIOBJ old{};
  void *data = nullptr;
  int w, h;
  Bitmap(int width, int height) : w(width), h(height) {
    BITMAPINFO info = {};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    dc = CreateCompatibleDC(nullptr);
    bmp = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &data, nullptr, 0);
    if (!dc || !bmp) {
      if (dc)
        DeleteDC(dc);
      if (bmp)
        DeleteObject(bmp);
      throw E_OUTOFMEMORY;
    }
    old = SelectObject(dc, bmp);
  }
  ~Bitmap() {
    SelectObject(dc, old);
    DeleteObject(bmp);
    DeleteDC(dc);
  }
};
#include "extraVS.h"
#include "extraPS.h"
#include "wing.hpp"
#include "sprites.hpp"
#include "incinerate.hpp"
#include "peel_ps.h"
#include "daily_vs.h"
#include "daily_ps.h"
#include "fusion_vs.h"
#include "fusion_ps.h"
#include "flow_vs.h"
#include "flow_ps.h"
#include "paper.hpp"
struct GPU {
  PaperShaders paper;
  BurnAssets fire;
  ComPtr<ID3D11ShaderResourceView> wing,emitters;
  ComPtr<ID3D11Device> dev;
  ComPtr<ID3D11DeviceContext> ctx;
  ComPtr<IDCompositionDevice> comp;
  ComPtr<IDXGIFactory2> factory;
  ComPtr<ID3D11VertexShader> vs, extraVS, dailyVS, fusionVS, flowVS;
  ComPtr<ID3D11PixelShader> ps, extraPS, peelPS, dailyPS, fusionPS, flowPS;
  ComPtr<ID3D11Buffer> constants;
  ComPtr<ID3D11BlendState> blend;
  ComPtr<ID3D11SamplerState> sampler;
  ComPtr<ID3D11RasterizerState> twoSided;
  bool sharedMemory=false;
  void init() {
    if (dev)
      return;
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    check(D3D11CreateDevice(0, D3D_DRIVER_TYPE_HARDWARE, 0,
                            D3D11_CREATE_DEVICE_BGRA_SUPPORT, &level, 1,
                            D3D11_SDK_VERSION, &dev, 0, &ctx));
    ComPtr<IDXGIDevice1> gd;
    check(dev.As(&gd));
    gd->SetMaximumFrameLatency(1);
    ComPtr<IDXGIAdapter> ad;
    check(gd->GetAdapter(&ad));
    DXGI_ADAPTER_DESC adapter{};
    if(SUCCEEDED(ad->GetDesc(&adapter))) sharedMemory=adapter.DedicatedVideoMemory<1024ull*1024*1024;
    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode=D3D11_FILL_SOLID; raster.CullMode=D3D11_CULL_NONE;
    raster.DepthClipEnable=TRUE;
    check(dev->CreateRasterizerState(&raster,&twoSided));
    check(ad->GetParent(IID_PPV_ARGS(&factory)));
    check(DCompositionCreateDevice(gd.Get(), IID_PPV_ARGS(&comp)));
    check(dev->CreateVertexShader(codevs, sizeof codevs, 0, &vs));
    check(dev->CreatePixelShader(codeps, sizeof codeps, 0, &ps));
    check(dev->CreateVertexShader(extracodevs, sizeof extracodevs, nullptr, &extraVS));
    check(dev->CreatePixelShader(extracodeps, sizeof extracodeps, nullptr, &extraPS));
    check(dev->CreatePixelShader(peel_ps,sizeof peel_ps,nullptr,&peelPS));
    check(dev->CreateVertexShader(daily_vs,sizeof daily_vs,nullptr,&dailyVS));
    check(dev->CreatePixelShader(daily_ps,sizeof daily_ps,nullptr,&dailyPS));
    check(dev->CreateVertexShader(fusion_vs,sizeof fusion_vs,nullptr,&fusionVS));
    check(dev->CreatePixelShader(fusion_ps,sizeof fusion_ps,nullptr,&fusionPS));
    paper.init(dev.Get());
    check(dev->CreateVertexShader(flow_vs,sizeof flow_vs,nullptr,&flowVS));
    check(dev->CreatePixelShader(flow_ps,sizeof flow_ps,nullptr,&flowPS));
    D3D11_BUFFER_DESC cb = {64, D3D11_USAGE_DEFAULT,
                            D3D11_BIND_CONSTANT_BUFFER};
    check(dev->CreateBuffer(&cb, 0, &constants));
    D3D11_BLEND_DESC bd = {};
    auto &a = bd.RenderTarget[0];
    a.BlendEnable = TRUE;
    a.SrcBlend = a.SrcBlendAlpha = D3D11_BLEND_ONE;
    a.DestBlend = a.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    a.BlendOp = a.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    a.RenderTargetWriteMask = 15;
    check(dev->CreateBlendState(&bd, &blend));
    D3D11_SAMPLER_DESC s = {};
    s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    s.MaxLOD = D3D11_FLOAT32_MAX;
    s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    s.ComparisonFunc = D3D11_COMPARISON_NEVER;
    check(dev->CreateSamplerState(&s, &sampler));
    createWing(dev.Get(),ctx.Get(),wing.GetAddressOf());
    ctx->PSSetShaderResources(1,1,wing.GetAddressOf());
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ctx->VSSetShader(vs.Get(), 0, 0);
    ctx->PSSetShader(ps.Get(), 0, 0);
    ctx->PSSetSamplers(0, 1, sampler.GetAddressOf());
    ctx->OMSetBlendState(blend.Get(), nullptr, ~0u);
    ctx->VSSetConstantBuffers(0, 1, constants.GetAddressOf());
    ctx->PSSetConstantBuffers(0, 1, constants.GetAddressOf());
  }
} gpu;
enum Style { Slash = 0, Butterfly = 1, Veil = 2,
  Ember, Mirror, Sakura, Pixels, Glitch, CRT, Ripple, Thunder,
  Accordion, Shredder, Eclipse, PaperPlane, Incinerate, Peel,
  SoftClose, Still, Defocus, Drift, Feather,
  PetalWind, SpringWave, QuickDraw, FlameTide, PanelWave, PaperBall,
  Genie, GravityPull, SilkPull, Magnet, FoldSpace, Membrane, Droplet,
  PaperHome, ReturnPetal, ReturnWave, StyleCount };
constexpr bool isFlow(int id){return id>=Genie && id<=ReturnWave;}
constexpr bool toDock(int id){return id==Genie||id==PaperHome;}
struct Landing {float x=0,y=0,span=0,edge=0;}; // bottom, top, left, right
Landing demoLanding(RECT r,int w,int h,int alt){
  return {w*(alt?.21f:.79f),h*.90f,std::clamp(min(W(r),H(r))*.18f,16.f,72.f),0};
}
constexpr bool isDaily(int id){return id>=SoftClose && id<=Feather;}
constexpr bool isFusion(int id){return id>=PetalWind && id<=PanelWave;}
constexpr bool isPaper(int id){return id==PaperPlane||id==PaperBall||id==PaperHome;}
int variants[StyleCount] = {};
bool reduceMotion=false,subtle=false;
int qualityMode=0; // Auto, efficient, full
bool hasThird(int style){
 return style==Slash||style==Pixels||style==Glitch||style==CRT||style==Accordion||style==Eclipse;
}
int extraInstances(int style,bool full) {
  if(variants[style]==2){
    if(style==Slash)return 6;
    if(style==Pixels)return full?154:70;
    if(style==Accordion)return full?112*6:56*3;
    return 0;
  }
  switch(style) {
    case Incinerate: return variants[Incinerate]?0:(full?52:28);
    case PetalWind: return full?24:15;
    case ReturnPetal: return full?28:17;
    case SpringWave: return variants[SpringWave]?(full?12:8):0;
    case Ember: return full?23:12;
    case Mirror: return full?20*5*2:16*4*2;
    case Sakura: return full?47:27;
    case Pixels: return variants[Pixels]?18*11:36*22;
    case Thunder: return full?14:7;
    case Shredder: return variants[Shredder]?72:192;
    case Eclipse: return 0;
    default: return 0;
  }
}
struct Surface {
  Landing landing{};
  PaperPass paperTargets;
  ComPtr<IDCompositionTarget> target;
  ComPtr<IDCompositionVisual> visual;
  ComPtr<IDXGISwapChain1> swap;
  ComPtr<ID3D11RenderTargetView> view;
  ComPtr<ID3D11ShaderResourceView> frame;
  int w = 0, h = 0, fw = 0, fh = 0;
  void clear() {
    if (target) {
      target->SetRoot(nullptr);
      gpu.comp->Commit();
    }
    *this = Surface();
  }
  void create(HWND hwnd, RECT area) {
    if (!target) {
      check(gpu.comp->CreateTargetForHwnd(hwnd, TRUE, &target));
      check(gpu.comp->CreateVisual(&visual));
      check(target->SetRoot(visual.Get()));
    }
    visual->SetOffsetX(float(area.left));
    visual->SetOffsetY(float(area.top));
    if (!swap || W(area) != w || H(area) != h) {
      view.Reset();
      w = W(area);
      h = H(area);
      if (swap)
        check(swap->ResizeBuffers(2, w, h, DXGI_FORMAT_UNKNOWN, 0));
      else {
        DXGI_SWAP_CHAIN_DESC1 d = {};
        d.Width = w;
        d.Height = h;
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.BufferCount = 2;
        d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
        check(gpu.factory->CreateSwapChainForComposition(gpu.dev.Get(), &d, 0,
                                                         &swap));
        check(visual->SetContent(swap.Get()));
      }
      ComPtr<ID3D11Texture2D> tex;
      check(swap->GetBuffer(0, IID_PPV_ARGS(&tex)));
      check(gpu.dev->CreateRenderTargetView(tex.Get(), 0, &view));
    }
    check(gpu.comp->Commit());
  }
  void upload(Bitmap &b) {
    GdiFlush();
    fw = b.w;
    fh = b.h;
    D3D11_TEXTURE2D_DESC d = {UINT(fw),
                              UINT(fh),
                              1,
                              1,
                              DXGI_FORMAT_B8G8R8A8_UNORM,
                              {1, 0},
                              D3D11_USAGE_IMMUTABLE,
                              D3D11_BIND_SHADER_RESOURCE};
    D3D11_SUBRESOURCE_DATA init = {b.data, UINT(b.w * 4)};
    ComPtr<ID3D11Texture2D> texture;
    check(gpu.dev->CreateTexture2D(&d, &init, &texture));
    frame.Reset();
    check(gpu.dev->CreateShaderResourceView(texture.Get(), nullptr, &frame));
  }
  void render(float t, int style, RECT src, bool wait, bool baseline = false) {
    if (!view || !frame)
      return;
    auto c = gpu.ctx.Get();
    bool burning=!reduceMotion && style==Incinerate;
    if(burning) {
      gpu.fire.prepare(gpu.dev.Get(),c);
      gpu.fire.attach(c,gpu.sampler.Get());
    }
    bool third=variants[style]==2;
    bool extra=reduceMotion||third||style>=Ember;
    // Freeze the quality tier for a given surface size, even while scrubbing.
    bool full=qualityMode==2||(qualityMode==0 && double(W(src))*H(src)<(gpu.sharedMemory?1800000.:4100000.));
    const bool paper=isPaper(style)&&!reduceMotion&&t>0&&t<1;
    const bool mesh=paper&&paperTargets.ensure(gpu.dev.Get(),w,h,full);
    c->RSSetState((mesh||(third&&style==Accordion)||style==Mirror)?gpu.twoSided.Get():nullptr);
    // Cubic time maps. Endpoint slopes belong to the action, not a global preset.
    // Keep geometry, light and particle births on the same clock.
    struct Pace {float start,finish;};
    static constexpr Pace pace[] = {
      {1.30f,.80f},{.85f,.95f},{1.22f,.84f},{1.22f,.99f},{1.27f,.88f},
      {.87f,.80f},{1.05f,.72f},{1.14f,.91f},{.79f,1.18f},{1.29f,.78f},
      {1.48f,.84f},{.98f,.95f},{1.22f,.98f},{1.24f,.89f},{.78f,1.22f},{1.f,1.f},{1.f,1.f}};
    static_assert(_countof(pace)==Peel+1);
    const bool daily=isDaily(style)&&!reduceMotion;
    const bool fusion=isFusion(style)&&!reduceMotion;
    if(fusion&&style==FlameTide){
      gpu.fire.prepareNoise(gpu.dev.Get());
      gpu.fire.attach(c,gpu.sampler.Get());
    }
    const bool flow=isFlow(style)&&!reduceMotion&&!isPaper(style);
    Pace speed=(reduceMotion||daily||fusion||isPaper(style)||flow)?Pace{1,1}:pace[style];
    if(!reduceMotion&&third) speed=style==Eclipse?Pace{1.45f,1.12f}:Pace{1.15f,1.09f};
    t=std::clamp(t,0.f,1.f);
    t+=t*(1-t)*((speed.start-1)*(1-t)+(1-speed.finish)*t);
    auto vertex=extra?gpu.extraVS.Get():gpu.vs.Get();
    if(burning)vertex=gpu.fire.vs.Get();
    if(daily)vertex=gpu.dailyVS.Get();
    if(fusion)vertex=gpu.fusionVS.Get();
    if(flow)vertex=gpu.flowVS.Get();
    c->VSSetShader(vertex,nullptr,0);
    auto pixel=extra?gpu.extraPS.Get():gpu.ps.Get();
    if(burning)pixel=gpu.fire.ps.Get();
    if(style==Peel&&!reduceMotion)pixel=gpu.peelPS.Get();
    if(daily)pixel=gpu.dailyPS.Get();
    if(fusion)pixel=gpu.fusionPS.Get();
    if(flow)pixel=gpu.flowPS.Get();
    c->PSSetShader(pixel,nullptr,0);
    if(!extra && style==Veil && !gpu.emitters)loadEmitterTextures(gpu.dev.Get(),c,gpu.emitters.GetAddressOf());
    // The full-window shader consumes the single flow map. The first six
    // instances are lights, the remaining instances follow the spiral.
    int particles = reduceMotion?0:extra?extraInstances(style,full) : style==Veil ? (full?24:16) : style == Butterfly
        ? std::clamp(W(src) * H(src) / 22000, 14, full?30:18) : 0;
    #ifdef PRISM_OFFSCREEN
    if (baseline) particles = 70;
    #endif
    float payload=float(particles);
    if(fusion&&style==PanelWave){
      const float aspect=float(W(src))/max(1,H(src));
      const float cells=full?148.f:98.f;
      const int nx=std::clamp(int(std::sqrt(cells*aspect)+.5f),5,26);
      const int ny=std::clamp(int(std::sqrt(cells/aspect)+.5f),4,26);
      payload=float(nx*32+ny);
      particles=nx*ny-1;
    }
    const auto slot=landing.span>0?landing:demoLanding(src,w,h,variants[style]);
    float data[16] = {float(w),
                      float(h),
                      float(W(src)),
                      float(H(src)),
                      float(src.left),
                      float(src.top),
                      t,
                      float(mesh?(style==PaperHome?-1:int(style==PaperBall)):flow?style-Genie:fusion?style-PetalWind:daily?style-SoftClose:style),
                      (reduceMotion||(paper&&!mesh))?-1.f:float(variants[style]),
                      payload,subtle?.62f:1.f,full?1.f:0.f,slot.x,slot.y,slot.span,slot.edge};
    c->UpdateSubresource(gpu.constants.Get(), 0, nullptr, data, 0, 0);
    D3D11_VIEWPORT vp = {0, 0, float(w), float(h), 0, 1};
    c->RSSetViewports(1, &vp);
    c->PSSetShaderResources(0, 1, frame.GetAddressOf());
    if(mesh)paperTargets.draw(c,view.Get(),gpu.blend.Get(),gpu.paper,style==PaperBall,full);
    else{
      c->OMSetRenderTargets(1, view.GetAddressOf(), nullptr);
      float clear[4] = {};
      c->ClearRenderTargetView(view.Get(), clear);
      c->DrawInstanced(4, 1 + (t > 0 ? particles : 0), 0, 0);
    }
    ID3D11ShaderResourceView *nil = nullptr;
    c->PSSetShaderResources(0, 1, &nil);
    c->OMSetRenderTargets(0, 0, nullptr);
    if(burning||(fusion&&style==FlameTide))gpu.fire.detach(c);
    #ifndef PRISM_OFFSCREEN
    check(swap->Present(wait ? 1 : 0, 0));
    #endif
  }
} demo, overlay;



