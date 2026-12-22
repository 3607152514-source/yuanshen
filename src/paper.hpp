#pragma once
#include "paper_vs.h"
#include "paper_ps.h"

struct PaperShaders {
  ComPtr<ID3D11VertexShader> vs;
  ComPtr<ID3D11PixelShader> ps;
  void init(ID3D11Device* d){
    check(d->CreateVertexShader(paper_vs,sizeof paper_vs,nullptr,&vs));
    check(d->CreatePixelShader(paper_ps,sizeof paper_ps,nullptr,&ps));
  }
};
// Keep scratch targets per surface so an animating preview and a live close
// never have to resize each other's buffers. The handoff frame needs none.
struct PaperPass {
  ComPtr<ID3D11DepthStencilView> depth;
  ComPtr<ID3D11RenderTargetView> aa;
  int width=0,height=0;
  UINT samples=0;
  void releaseTargets(){
    depth.Reset(); aa.Reset();
    width=height=0;samples=0;
  }
  bool ensure(ID3D11Device* dev,int w,int h,bool full){
    const long long pixels=1LL*w*h;
    UINT requested=full && pixels<=1150000?4:full && pixels<=3100000?2:1;
    if(width==w&&height==h&&samples==requested)return depth!=nullptr;
    releaseTargets();
    width=w;height=h;samples=requested;
    // Revert to direct single-sample rendering on unsupported MSAA modes.
    for(UINT n=requested;n;n/=2){
      UINT colorLevels=0,depthLevels=0;
      if(n>1 && (FAILED(dev->CheckMultisampleQualityLevels(DXGI_FORMAT_B8G8R8A8_UNORM,n,&colorLevels)) ||
          FAILED(dev->CheckMultisampleQualityLevels(DXGI_FORMAT_D16_UNORM,n,&depthLevels)) ||
          !colorLevels||!depthLevels))continue;
      D3D11_TEXTURE2D_DESC desc={UINT(w),UINT(h),1,1,DXGI_FORMAT_D16_UNORM,{n,0},D3D11_USAGE_DEFAULT,D3D11_BIND_DEPTH_STENCIL};
      ComPtr<ID3D11Texture2D> z,color;
      ComPtr<ID3D11DepthStencilView> dv;
      if(FAILED(dev->CreateTexture2D(&desc,nullptr,&z)) ||
         FAILED(dev->CreateDepthStencilView(z.Get(),nullptr,&dv)))continue;
      if(n>1){
        desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
        if(FAILED(dev->CreateTexture2D(&desc,nullptr,&color)) ||
           FAILED(dev->CreateRenderTargetView(color.Get(),nullptr,&aa)))continue;
      }
      depth=std::move(dv);
      return true;
    }
    return false;
  }
  void draw(ID3D11DeviceContext* c, ID3D11RenderTargetView* dest,
            ID3D11BlendState* normalBlend, const PaperShaders& shader,bool ball,bool full){
    auto target=aa?aa.Get():dest;
    c->OMSetRenderTargets(1,&target,depth.Get());
    c->OMSetBlendState(nullptr,nullptr,~0u);
    const float clear[4]={};
    c->ClearRenderTargetView(target,clear);
    c->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,1,0);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(shader.vs.Get(),nullptr,0);
    c->PSSetShader(shader.ps.Get(),nullptr,0);
    c->Draw(6+(ball?6*(full?56*44:36*28):54),0);
    c->OMSetRenderTargets(0,nullptr,nullptr);
    if(aa){
      ComPtr<ID3D11Resource> src,out;
      aa->GetResource(&src);dest->GetResource(&out);
      c->ResolveSubresource(out.Get(),0,src.Get(),0,DXGI_FORMAT_B8G8R8A8_UNORM);
    }
    c->OMSetBlendState(normalBlend,nullptr,~0u);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
  }
};
