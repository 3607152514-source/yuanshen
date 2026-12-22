// Offscreen only. Each sample spans 12 different poses in one effect.
#define main verifyMain
#include "verify.cpp"
#undef main
#include <array>
static ComPtr<ID3D11Query> makeQuery(D3D11_QUERY kind){
  D3D11_QUERY_DESC desc{kind,0};
  ComPtr<ID3D11Query> q;
  check(gpu.dev->CreateQuery(&desc,&q));
  return q;
}
template<class T> static T get(ID3D11Query* q){
  T v{};
  double deadline=now()+3500;
  for(;;){
    auto hr=gpu.ctx->GetData(q,&v,sizeof(v),0);
    if(hr==S_OK)return v;
    check(hr);
    if(now()>deadline)throw E_FAIL;
    Sleep(1);
  }
}
int main(int argc,char** argv){
 try{
  CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
  gpu.init();scale=1;qualityMode=2;
  bool fire=argc>1&&strcmp(argv[1],"fire")==0;
  bool peel=argc>1&&strcmp(argv[1],"peel")==0;
  bool fusion=argc>1&&strcmp(argv[1],"fusion")==0;
  bool paper=argc>1&&strcmp(argv[1],"paper")==0;
  bool flow=argc>1&&strcmp(argv[1],"flow")==0;
  bool daily=flow||fusion||(argc>1&&strcmp(argv[1],"daily")==0);
  int first=fusion?PetalWind:SoftClose;
  bool special=fire||peel;
  bool large=(daily||special||paper)&&argc>2;
  int w=large?1920:1280,h=large?1080:720;
  TestCanvas canvas(w*6/5,h*6/5);
  Bitmap img(w,h);printStudy(img);demo.upload(img);
  RECT r={w/10,h/10,w+w/10,h+h/10};
  auto disjoint=makeQuery(D3D11_QUERY_TIMESTAMP_DISJOINT);
  auto beginTime=makeQuery(D3D11_QUERY_TIMESTAMP);
  auto endTime=makeQuery(D3D11_QUERY_TIMESTAMP);
  struct Case{int id,v;};
  const Case group[]={{Slash,0},{Slash,1},{Slash,2},{Mirror,0},{Mirror,1},{Accordion,2},{Eclipse,2}};
  std::vector<double> stats[10];
  const int cases=paper?4:daily?10:special?4:7;
  auto c=gpu.ctx.Get();
  for(int rep=-1;rep<9;rep++){
   for(int j=0;j<cases;j++){
    int i=(j+rep+cases)%cases;
    auto m=flow?Case{Genie+i,0}:paper?Case{i%2?PaperBall:PaperPlane,0}:daily?Case{first+i/2,i%2}:special?Case{peel?Peel:Incinerate,i%2}:group[i];
    qualityMode=special?2-i/2:2;variants[m.id]=m.v;
    if(paper){
      qualityMode=2-i/2;
      if(!demo.paperTargets.ensure(gpu.dev.Get(),demo.w,demo.h,qualityMode==2))throw E_FAIL;
    }
    c->Begin(disjoint.Get());c->End(beginTime.Get());
    for(int k=0;k<12;k++)demo.render((k+.5f)/12.f,m.id,r,false);
    c->End(endTime.Get());c->End(disjoint.Get());c->Flush();
    auto time=get<D3D11_QUERY_DATA_TIMESTAMP_DISJOINT>(disjoint.Get());
    if(time.Disjoint||!time.Frequency||rep<0)continue;
    auto a=get<UINT64>(beginTime.Get()),b=get<UINT64>(endTime.Get());
    if(b>a)stats[i].push_back(1000.*double(b-a)/time.Frequency/12.);
   }
  }
  for(int i=0;i<cases;i++){
    auto& v=stats[i];if(v.size()<5)throw E_FAIL;
    std::sort(v.begin(),v.end());
    if(paper)printf("paper %dx%d id=%d quality=%d batches=%zu min=%.5f median=%.5f max=%.5f ms\n",w,h,i%2?PaperBall:PaperPlane,2-i/2,v.size(),v.front(),v[v.size()/2],v.back());
    else if(special)printf("%s %dx%d quality=%d variant=%d batches=%zu min=%.5f median=%.5f max=%.5f ms\n",peel?"peel":"fire",w,h,2-i/2,i%2,v.size(),v.front(),v[v.size()/2],v.back());
    else if(daily)printf("%s %dx%d id=%d variant=%d batches=%zu min=%.5f median=%.5f max=%.5f ms\n",flow?"flow":fusion?"fusion":"daily",w,h,flow?Genie+i:first+i/2,flow?0:i%2,v.size(),v.front(),v[v.size()/2],v.back());
    else printf("gpu %d %d %zu %.5f %.5f %.5f\n",group[i].id,group[i].v,v.size(),v.front(),v[v.size()/2],v.back());
  }
 }catch(HRESULT code){printf("FAIL %X\n",code);return 1;}
 return 0;
}
