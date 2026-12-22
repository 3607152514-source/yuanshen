// No desktop access. Check list interaction, then read back the shipping shaders.
void checkDaily(){
  auto expect=[](bool ok,int error){if(!ok)throw HRESULT(error);};
  auto centerOf=[](RECT r){return POINT{midX(r),midY(r)};};
  ms=680;
  selectEffect(Incinerate);expect(ms==850,81);ms=940;
  selectEffect(SoftClose);expect(ms==200,82);ms=230;
  selectEffect(Feather);expect(ms==200,83);ms=370;
  selectEffect(Incinerate);expect(ms==940,84);
  selectEffect(Peel);expect(ms==680,85);
  selectEffect(SoftClose);expect(ms==230,86);ms=200;
  selectEffect(Feather);expect(ms==370,87);ms=200;
  selectEffect(Veil);ms=600;
  for(int screen=0;screen<3;screen++){
    width=screen==0?1280:screen==1?840:1920;
    height=screen==0?770:screen==1?551:1155;
    scale=min(screen==2?1.5f:1.f,min(width/880.f,height/595.f));
    arrange();
    for(int p=0;p<pageCount;p++){
      int before=selectedEffect,duration=ms;
      browsePage(hitPage(centerOf(tabRect(p))));
      expect(galleryPage==p&&before==selectedEffect&&duration==ms,88);
      auto page=pages[p];
      for(int j=0;j<page.count;++j){
        int id=page.ids[j];auto r=rowBounds(id);
        expect(hitRow(centerOf(r))==id && H(r)>=px(24) && r.top>tabsRect().bottom && r.bottom<pagerRect().top,89);
        if(j)expect(nearbyEffect(1)==id,90);
        selectEffect(id);
        if(j)expect(nearbyEffect(-1)==page.ids[j-1],91);
      }
      for(int id=0;id<StyleCount;id++)if(pageOf(id)!=p){
        RECT b=rowBounds(id);expect(IsRectEmpty(&b),92);
      }
      expect(hitPage(centerOf(pageArrow(true)))==(p+1)%pageCount,93);
      expect(hitPage(centerOf(pageArrow(false)))==(p+pageCount-1)%pageCount,94);
      settingsOpen=true;
      expect(hitPage(centerOf(tabRect(p)))<0&&hitRow(centerOf(rowBounds(selectedEffect)))<0,95);
      settingsOpen=false;
      selectEffect(p==0?Veil:p==1?Peel:p==2?SoftClose:p==3?PetalWind:Genie);
      TestCanvas c(W(stage),H(stage));
      Bitmap out(width,height),src(W(example),H(example));
      phase=p==2?.34f:.23f;printStudy(src);demo.upload(src);paint(out.dc);
      c.frame(out,src,example,stage.left,stage.top,selectedEffect,phase);
      char file[48];sprintf_s(file,"dailyPanel%d%d.bmp",screen,p);save(out,file);
    }
  }
  puts("PASS: independent durations, page selection, arrows, tabs, settings isolation and layout at 3 sizes");
  scale=1;qualityMode=2;subtle=reduceMotion=false;
  constexpr int w=608,h=368;
  Bitmap src(512,288),bgImg(w,h),atlas(w*5,h*5);
  printStudy(src);GdiFlush();
  // A static, uninterrupted desktop under the window exposes edge contamination.
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    float u=float(x)/w,v=float(y)/h;
    float m=.45f+.22f*sinf(3.7f*u+2*v)+.12f*cosf(5*v+5*u);
    float f=v-.84f+.72f*u-.084f*sinf(7*u);
    float k=expf(-fabsf(f)*5)*.66f+.34f*(.5f+.5f*tanhf(130*f));
    float z=expf(-fabsf(f-.25f)*8);
    ((DWORD*)bgImg.data)[y*w+x]=DWORD(16+32*m+24*k+14*z)<<16|
        DWORD(23+53*m+51*k+13*z)<<8|DWORD(43+68*m+43*k+11*z);
  }
  RECT rect{48,40,560,328};
  {
    TestCanvas c(w,h);demo.upload(src);
    for(int j=0;j<10;j++){
      int id=SoftClose+j/2;selectEffect(id);variants[id]=j%2;
      unsigned long long mid=0;
      double prev=1;
      for(int k=0;k<=24;k++){
        int x=k%5*w,y=k/5*h;
        BitBlt(atlas.dc,x,y,w,h,bgImg.dc,0,0,SRCCOPY);
        c.mass=c.clipped=0;
        c.frame(atlas,src,rect,x,y,id,float(k)/24);
        double ratio=c.mass/(512.*288*255);
        expect(!c.clipped&&ratio<prev+.0001,96);
        if(k>0&&k<22)expect(ratio<prev,97);
        prev=ratio;
        if(k%3==0)printf("daily %d %d %d %.6f\n",id,j%2,k,ratio);
        if(k==12)mid=c.mark;
      }
      char path[48];sprintf_s(path,"dailyFrames%d.bmp",j);save(atlas,path);
      c.frame(atlas,src,rect,0,0,id,.5f);expect(c.mark==mid,98);
    }
  }
  // 100 independent exits using 3 sampling schedules, dark and dense content.
  for(int group=0;group<2;group++){
    int a=group?90:316,b=group?194:114;
    RECT area=group?RECT{0,0,a,b}:RECT{-24,0,a-24,b};
    TestCanvas c(a,b);Bitmap sample(a,b),out(a,b);
    if(group)landscape(sample);
    else{
      fill(sample.dc,{0,0,a,b},fg);
      for(int k=0;k<5;k++)label(sample.dc,6,22*k,a-6,L"窗口体验   Prism Native   1234567890",12,bg);
    }
    demo.upload(sample);
    for(int j=0;j<50;j++){
      int id=SoftClose+(j/2)%5;
      int rates[]={60,120,144};int n=(rates[(j+group)%3]+2)/5;
      selectEffect(id);variants[id]=j%2;
      qualityMode=1+(j/10+group)%2;subtle=((j/10+group)%3==0);
      unsigned long long mid=0;long long prev=1LL<<45;
      for(int k=0;k<=n;k++){
        c.mass=0;c.frame(out,sample,area,0,0,id,float(k)/n);
        expect(c.mass<=prev+16,99);prev=c.mass;
        if(k==n/2)mid=c.mark;
      }
      c.frame(out,sample,area,0,0,id,float(n/2)/n);expect(c.mark==mid,100);
    }
  }
  puts("PASS: 10 x 25 poses, monotonic coverage, premultiplied BGRA, exact start and end, repeatability, 100 scheduled exits");
}
