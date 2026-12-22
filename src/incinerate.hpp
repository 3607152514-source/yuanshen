#pragma once
#include "burn_vs.h"
#include "burn_ps.h"
#include "bake_vs.h"
#include "bake_ps.h"

// Immutable random basis and a 16-bit ignition clock in material coordinates.
// Both are independent of the screenshot and live only while this effect is selected.
struct BurnAssets {
  ComPtr<ID3D11VertexShader> vs;
  ComPtr<ID3D11PixelShader> ps;
  ComPtr<ID3D11ShaderResourceView> paper, grain;
  ComPtr<ID3D11SamplerState> repeat;
  void prepareNoise(ID3D11Device* dev) {
    if(grain)return;
    D3D11_SAMPLER_DESC sampler{};
    sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
    sampler.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.MaxLOD=D3D11_FLOAT32_MAX;
    sampler.ComparisonFunc=D3D11_COMPARISON_NEVER;
    check(dev->CreateSamplerState(&sampler,&repeat));
    constexpr UINT N=256;
    std::vector<UINT> samples(N*N);
    UINT state=8194561;
    for(auto& pixel:samples) {
      state^=state<<13;state^=state>>17;state^=state<<5;pixel=state;
    }
    D3D11_TEXTURE2D_DESC td={N,N,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_IMMUTABLE,D3D11_BIND_SHADER_RESOURCE};
    D3D11_SUBRESOURCE_DATA data={samples.data(),N*4,0};
    ComPtr<ID3D11Texture2D> basis;
    check(dev->CreateTexture2D(&td,&data,&basis));
    check(dev->CreateShaderResourceView(basis.Get(),nullptr,&grain));
  }
  void prepare(ID3D11Device* dev,ID3D11DeviceContext* c) {
    if (paper) return;
    prepareNoise(dev);
    check(dev->CreateVertexShader(burn_vs,sizeof burn_vs,nullptr,&vs));
    check(dev->CreatePixelShader(burn_ps,sizeof burn_ps,nullptr,&ps));
    ComPtr<ID3D11Texture2D> clockMap;
    D3D11_TEXTURE2D_DESC td={1152,768,1,1,DXGI_FORMAT_R16_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET};
    check(dev->CreateTexture2D(&td,nullptr,&clockMap));
    ComPtr<ID3D11RenderTargetView> rt;
    check(dev->CreateRenderTargetView(clockMap.Get(),nullptr,&rt));
    ComPtr<ID3D11VertexShader> setup;
    ComPtr<ID3D11PixelShader> clock;
    check(dev->CreateVertexShader(bake_vs,sizeof bake_vs,nullptr,&setup));
    check(dev->CreatePixelShader(bake_ps,sizeof bake_ps,nullptr,&clock));
    check(dev->CreateShaderResourceView(clockMap.Get(),nullptr,&paper));
    D3D11_VIEWPORT vp={0,0,float(td.Width),float(td.Height),0,1};
    c->RSSetState(nullptr);
    c->RSSetViewports(1,&vp);
    c->VSSetShader(setup.Get(),nullptr,0);
    c->PSSetShader(clock.Get(),nullptr,0);
    c->PSSetSamplers(1,1,repeat.GetAddressOf());
    c->PSSetShaderResources(4,1,grain.GetAddressOf());
    c->OMSetRenderTargets(1,rt.GetAddressOf(),nullptr);
    c->Draw(4,0);
    c->OMSetRenderTargets(0,nullptr,nullptr);
    detach(c);
  }
  void attach(ID3D11DeviceContext* c,ID3D11SamplerState* clamp) {
    ID3D11ShaderResourceView* fields[]={paper.Get(),grain.Get()};
    c->VSSetSamplers(0,1,&clamp);
    c->PSSetSamplers(1,1,repeat.GetAddressOf());
    c->VSSetShaderResources(3,1,fields);
    c->PSSetShaderResources(3,2,fields);
  }
  void detach(ID3D11DeviceContext* c) {
    ID3D11ShaderResourceView* nil[2]={};
    ID3D11SamplerState* noSampler=nullptr;
    c->PSSetShaderResources(3,2,nil);
    c->VSSetShaderResources(3,1,nil);
    c->PSSetSamplers(1,1,&noSampler);
    c->VSSetSamplers(0,1,&noSampler);
  }
};
