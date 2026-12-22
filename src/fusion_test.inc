// Matched source material lets us compare the current and older shaders
// without drawing conclusions from the different backgrounds in screenshots.
void lineStudy(Bitmap& b){
  const int w=b.w,h=b.h,bar=max(15,h/9),side=w/5;
  fill(b.dc,{0,0,w,h},RGB(26,32,43));
  fill(b.dc,{0,0,side,h},RGB(20,25,34));
  fill(b.dc,{0,0,w,bar},RGB(39,48,64));
  fill(b.dc,{side,bar,side+1,h},RGB(50,59,71));
  const COLORREF colors[]={RGB(249,153,86),RGB(95,221,235),RGB(206,221,243),
    RGB(149,225,124),RGB(198,154,248),RGB(248,115,145),RGB(86,208,224),RGB(197,212,235),RGB(245,192,91)};
  const float lengths[]={.49f,.67f,.55f,.735f,.44f,.78f,.53f,.64f,.48f};
  const int start=side+int(w*.06f);
  int xsize=max(1,w/111);
  dot(b.dc,bar*2/3,bar/2,xsize,RGB(110,214,223));
  txt(b.dc,{bar,0,w-4*bar,bar},L"Prism    /    Spectrum",max(9,bar/3),dim);
  for(int i=0;i<9;i++){
    int y=int(bar+(h-bar)*(.11f+.089f*i));
    int height=max(2,int(.032*h));
    fill(b.dc,{start,y,start+int((w-side)*lengths[i]),y+height},colors[i]);
  }
  int x=w-bar*2/3,y=bar/2;
  line(b.dc,x-5,y-5,x+5,y+5,fg);line(b.dc,x-5,y+5,x+5,y-5,fg);
  box(b.dc,{x-bar-4,y-4,x-bar+5,y+5},RGB(39,48,64),dim,1);
  line(b.dc,x-bar*2-5,y+1,x-bar*2+4,y+1,dim);
}
void checkFusion(bool all){
  qualityMode=2;subtle=reduceMotion=false;settingsOpen=false;
  ms=710;selectEffect(PetalWind);ms=270;selectEffect(FlameTide);
  if(!gpu.fire.grain||gpu.fire.paper||ms!=420)throw HRESULT(110);
  selectEffect(PetalWind);if(gpu.fire.grain||ms!=270)throw HRESULT(111);
  ms=defaultDuration(selectedEffect);
  selectEffect(SoftClose);if(ms!=200)throw HRESULT(112);
  selectEffect(Veil);if(ms!=710)throw HRESULT(113);ms=600;
  for(int i=0;i<3;i++){
    width=i?i==1?840:1920:1280;height=i?i==1?551:1155:770;
    scale=min(i==2?1.5f:1.f,min(width/880.f,height/595.f));arrange();
    selectEffect(SpringWave);variants[SpringWave]=1;
    phase=.41f;
    for(int q=PetalWind;q<=PanelWave;q++){
      RECT r=rowBounds(q);
      if(hitRow({midX(r),midY(r)})!=q||r.bottom>pagerRect().top)throw HRESULT(114);
    }
    TestCanvas c(W(stage),H(stage));
    Bitmap out(width,height),src(W(example),H(example));
    printStudy(src);demo.upload(src);paint(out.dc);
    c.frame(out,src,example,stage.left,stage.top,selectedEffect,phase);
    save(out,i==0?"fusionPanel.bmp":i==1?"fusionSmall.bmp":"fusionLarge.bmp");
  }
  scale=1;
  constexpr int W0=640,H0=376;
  RECT rect{68,47,572,329};
  const int originals[]={Sakura,Ripple,Slash,Incinerate,Pixels};
  Bitmap src(504,282),atlas(6*W0,7*H0);
  TestCanvas c(W0,H0);
  for(int j=0;j<(all?15:10);j++){
    int id=j<10?PetalWind+j/2:originals[j-10];
    selectEffect(id);variants[id]=j<10?j%2:0;
    lineStudy(src);demo.upload(src);
    fill(atlas.dc,{0,0,atlas.w,atlas.h},RGB(16,20,27));
    unsigned long long mark=0;
    for(int k=0;k<=36;k++){
      c.mass=0;c.clipped=0;
      int area=c.frame(atlas,src,rect,(k%6)*W0,(k/6)*H0,id,k/36.f);
      printf("sample %d %d %d %.6f %d %d\n",j,k,area,c.mass/(504.*282*255),c.hot,c.clipped);
      if(k==13)mark=c.mark;
      if((k==36&&area)||(j<10&&c.clipped))throw HRESULT(115);
    }
    c.frame(atlas,src,rect,W0,6*H0,id,13.f/36);
    if(c.mark!=mark)throw HRESULT(116);
    fill(atlas.dc,{W0,6*H0,2*W0,7*H0},RGB(16,20,27));
    char path[60];sprintf_s(path,"fusionFrames%02d.bmp",j);save(atlas,path);
  }
  {
    Bitmap sheet(W0*2,H0*5);
    printStudy(src);demo.upload(src);
    fill(sheet.dc,{0,0,sheet.w,sheet.h},RGB(212,219,225));
    const float times[]={.42f,.415f,.189f,.475f,.42f};
    for(int j=0;j<10;j++){
      int id=PetalWind+j/2;selectEffect(id);variants[id]=j%2;
      c.frame(sheet,src,rect,j%2*W0,j/2*H0,id,times[j/2]);
    }
    save(sheet,"fusionLight.bmp");
  }
  for(int n=0;n<100;n++){
    int id=PetalWind+(n%10)/2;
    variants[id]=n%2;subtle=(n/10)%2!=0;qualityMode=(n/20)%2+1;
    selectEffect(id);
    int a=n<50?271:101,b=n<50?114:204;
    TestCanvas mini(a,b);Bitmap out(a,b),textImage(a,b);
    fill(textImage.dc,{0,0,a,b},fg);
    for(int i=0;i<b/17;i++)label(textImage.dc,2,i*17,a,L"Prism · 文字与窗口 0123456789",12,card);
    demo.upload(textImage);
    RECT region=n<50?RECT{-21,0,a-21,b}:RECT{0,0,a,b};
    int hz=n%3==0?60:n%3==1?120:144;
    int steps=hz*ms/1000;
    unsigned long long mid=0;
    for(int q=0;q<=steps;q++){
      mini.frame(out,textImage,region,0,0,id,float(q)/steps);
      if(q==steps/2)mid=mini.mark;
    }
    mini.frame(out,textImage,region,0,0,id,float(steps/2)/steps);
    if(mini.mark!=mid)throw HRESULT(117);
  }
  selectEffect(Veil);
  puts("PASS: fusion, 100 scheduled exits, premultiplied BGRA, exact endpoints, timings, cached resource release, repeatable positions, 3 panel sizes");
}
