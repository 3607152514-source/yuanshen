#pragma once
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <d3d11_4.h>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <memory>
#pragma comment(lib,"windowsapp.lib")
namespace capture {
template<class T> struct AtExit { T fn; ~AtExit(){fn();} };
template<class T> AtExit(T)->AtExit<T>;
namespace cap = winrt::Windows::Graphics::Capture;
namespace dx = winrt::Windows::Graphics::DirectX;
using Access = Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess;
struct Job {
 HWND hwnd{};
 RECT rect{};
 unsigned generation{};
 bool prime{},wgc{};
};
struct Result {
 Job job{};
 ComPtr<ID3D11ShaderResourceView> frame;
 bool graphics{};
 double cost{};
};
// Only prepare the pool on focus; no live desktop stream is kept open.
struct Warm {
 dx::Direct3D11::IDirect3DDevice device{nullptr};
 cap::GraphicsCaptureItem item{nullptr};
 cap::Direct3D11CaptureFramePool pool{nullptr};
 HWND target{};
 void clear() noexcept {
  try { if(pool) pool.Close(); }catch(...){}
  pool=nullptr;item=nullptr;target=nullptr;
 }
 ~Warm(){clear();}
 void prepare(Job j){
  if(target==j.hwnd&&pool&&item&&item.Size().Width==W(j.rect)&&item.Size().Height==H(j.rect))return;
  clear();
  if(!cap::GraphicsCaptureSession::IsSupported() || W(j.rect)*double(H(j.rect))>4200000)return;
  if(!device){
    ComPtr<IDXGIDevice> d;check(gpu.dev.As(&d));
    winrt::com_ptr<IInspectable> obj;
    check(CreateDirect3D11DeviceFromDXGIDevice(d.Get(),obj.put()));
    device=obj.as<dx::Direct3D11::IDirect3DDevice>();
  }
  auto factory=winrt::get_activation_factory<cap::GraphicsCaptureItem,IGraphicsCaptureItemInterop>();
  check(factory->CreateForWindow(j.hwnd,winrt::guid_of<cap::GraphicsCaptureItem>(),winrt::put_abi(item)));
  auto sz=item.Size();
  if(abs(sz.Width-W(j.rect))>2 || abs(sz.Height-H(j.rect))>2){clear();return;}
  pool=cap::Direct3D11CaptureFramePool::CreateFreeThreaded(device,dx::DirectXPixelFormat::B8G8R8A8UIntNormalized,1,sz);
  target=j.hwnd;
 }
 void snapshot(Result &out,const std::atomic<unsigned>&token){
  prepare(out.job);
  if(!pool||token!=out.job.generation)return;
  auto notified=std::make_shared<winrt::handle>(CreateEventW(nullptr,FALSE,FALSE,nullptr));
  if(!*notified)return;
  auto tag=pool.FrameArrived([notified](auto const&,auto const&){ SetEvent(notified->get()); });
  auto session=pool.CreateCaptureSession(item);
  auto close=AtExit{[&]() noexcept {
    try{pool.FrameArrived(tag);session.Close();}catch(...){}
    clear();
  }};
  try{session.IsCursorCaptureEnabled(false);}catch(...){}
  session.StartCapture();
  if(WaitForSingleObject(notified->get(),85)!=WAIT_OBJECT_0 || token!=out.job.generation)return;
  auto frame=pool.TryGetNextFrame();
  if(!frame)return;
  auto sz=frame.ContentSize();
  auto access=frame.Surface().as<Access>();
  ComPtr<ID3D11Texture2D> src,dst;check(access->GetInterface(IID_PPV_ARGS(&src)));
  D3D11_TEXTURE2D_DESC desc{};src->GetDesc(&desc);
  if(sz.Width!=int(desc.Width)||sz.Height!=int(desc.Height)||abs(sz.Width-W(out.job.rect))>2||abs(sz.Height-H(out.job.rect))>2)return;
  desc.MiscFlags=0;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;desc.Usage=D3D11_USAGE_DEFAULT;desc.CPUAccessFlags=0;
  check(gpu.dev->CreateTexture2D(&desc,nullptr,&dst));
  gpu.ctx->CopyResource(dst.Get(),src.Get());
  check(gpu.dev->CreateShaderResourceView(dst.Get(),nullptr,&out.frame));
  out.graphics=true;
  frame.Close();
 }
};
bool valid(const Job &j){
 RECT r{};
 return j.hwnd && IsWindowVisible(j.hwnd)&&!IsIconic(j.hwnd)&&GetForegroundWindow()==j.hwnd&&
 SUCCEEDED(DwmGetWindowAttribute(j.hwnd,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof r))&&EqualRect(&r,&j.rect);
}
void region(Result &out){
 auto r=out.job.rect;
 double k=min(1.,sqrt(2073600./(W(r)*double(H(r)))));
 Bitmap b(max(1,int(W(r)*k)),max(1,int(H(r)*k)));
 if(!valid(out.job))return;
 auto dc=GetDC(nullptr);
 if(!dc)return;
 BOOL ok=StretchBlt(b.dc,0,0,b.w,b.h,dc,r.left,r.top,W(r),H(r),SRCCOPY);
 ReleaseDC(nullptr,dc);
 if(!ok||!valid(out.job))return;
 Surface staged;staged.upload(b);
 out.frame=std::move(staged.frame);
}
struct Worker{
 std::mutex lock;
 std::condition_variable wake;
 std::thread worker;
 Job pending{};
 std::unique_ptr<Result> result;
 bool quit=false,dirty=false;
 std::atomic<unsigned> token{0};
 HWND notify{};
 void start(HWND owner){
  if(worker.joinable())return;
  notify=owner;
  ComPtr<ID3D11Multithread> mt;
  if(SUCCEEDED(gpu.ctx.As(&mt)))mt->SetMultithreadProtected(TRUE);
  worker=std::thread([this](){run();});
 }
 void run(){
  auto init=RoInitialize(RO_INIT_MULTITHREADED);
  {
   Warm warm;
   for(;;){
    Job j;
    {std::unique_lock<std::mutex> l(lock);
     wake.wait(l,[&]{return dirty||quit;});
     if(quit)break;
     dirty=false;j=pending;}
    if(!j.hwnd||!valid(j)){warm.clear();continue;}
    if(j.prime){
      try{if(j.wgc&&SUCCEEDED(init))warm.prepare(j);else warm.clear();}catch(...){warm.clear();}
      continue;
    }
    auto res=std::make_unique<Result>();res->job=j;
    auto t=now();
    if(j.wgc&&SUCCEEDED(init)){
      try{warm.snapshot(*res,token);}catch(...){warm.clear();}
    }
    if(token!=j.generation)continue;
    if(!res->frame){try{region(*res);}catch(...){}}
    res->cost=now()-t;
    {std::lock_guard<std::mutex> l(lock);
     if(quit||token!=j.generation)continue;
     result=std::move(res);}
    PostMessage(notify,WM_APP+3,0,0);
   }
  }
  if(SUCCEEDED(init))RoUninitialize();
 }
 void submit(HWND h,RECT r,bool prime,bool wgc){
  std::lock_guard<std::mutex> l(lock);
  result.reset();pending={h,r,++token,prime,wgc};dirty=true;
  wake.notify_one();
 }
 std::unique_ptr<Result> take(){
  std::lock_guard<std::mutex> l(lock);return std::move(result);
 }
 ~Worker(){
  {std::lock_guard<std::mutex> l(lock);quit=true;++token;wake.notify_one();}
  if(worker.joinable())worker.join();
 }
} worker;
}
