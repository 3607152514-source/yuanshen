// Actual Direct3D pixels. No desktop access, hooks or settings changes.
void checkPeel(){
  scale=1; qualityMode=2; reduceMotion=subtle=false;
  selectEffect(Peel);
  if(ms!=600)throw HRESULT(60);
  constexpr int fw=720,fh=436,steps=36;
  for(int mode=0;mode<4;mode++){
    variants[Peel]=mode%2;
    TestCanvas c(fw,fh);
    Bitmap src(600,338),board(fw*6,fh*7);
    RECT rect{60,49,660,387};
    if(mode<2)printStudy(src);else landscape(src);
    demo.upload(src);
    fill(board.dc,{0,0,board.w,board.h},mode<2?RGB(27,34,45):RGB(198,204,211));
    unsigned long long mark=0;
    for(int i=0;i<=steps;i++){
      c.mass=0;c.clipped=0;
      int count=c.frame(board,src,rect,fw*(i%6),fh*(i/6),Peel,float(i)/steps);
      if(i==16)mark=c.mark;
      if(c.clipped||(i==steps&&count)||(!count&&i<steps-1))throw HRESULT(61);
      printf("peel %d %d %.7f %d %d\n",mode,i,c.mass/(600.*338*255),count,c.opaque);
    }
    c.frame(board,src,rect,fw*5,fh*6,Peel,16.f/steps);
    if(mark!=c.mark)throw HRESULT(62);
    char path[64];sprintf_s(path,"peel%d.bmp",mode);save(board,path);
  }
  variants[Peel]=0;
  for(int i=0;i<3;i++){
    width=i==0?1280:i==1?840:1920;height=i==0?770:i==1?551:1155;
    scale=min(i==2?1.5f:1.f,min(width/880.f,height/595.f));arrange();
    RECT b=rowBounds(Peel);
    if(hitRow({midX(b),midY(b)})!=Peel||b.bottom>pagerRect().top||b.top<rowBounds(Shredder).bottom)throw HRESULT(63);
    phase=.43f;printSample=i!=2;
    TestCanvas c(W(stage),H(stage));
    Bitmap out(width,height),src(W(example),H(example));
    if(printSample)printStudy(src);else landscape(src);
    demo.upload(src);paint(out.dc);
    c.frame(out,src,example,stage.left,stage.top,Peel,phase);
    save(out,i==0?"peelPanel.bmp":i==1?"peelSmall.bmp":"peelLarge.bmp");
  }
  scale=1;qualityMode=1;
  for(int i=0;i<4;i++){
    int w=i==0?139:i==1?488:424, h=i==0?318:i==1?115:274;
    int off=i==3?65:0;
    TestCanvas c(w,h);
    Bitmap src(w+off,h),out(w*3,h);
    fill(src.dc,{0,0,src.w,h},RGB(250,248,243));
    for(int lineNo=0;lineNo<h/24;lineNo++)
      label(src.dc,7,24*lineNo,src.w,L"Prism  ·  揭页  01   The quick brown fox jumps over the lazy dog.",13,card);
    demo.upload(src);
    fill(out.dc,{0,0,out.w,h},RGB(134,155,164));
    for(int j=0;j<3;j++)c.frame(out,src,{-off,0,w,h},j*w,0,Peel,.21f+.193f*j);
    save(out,i==0?"peelTall.bmp":i==1?"peelWide.bmp":i==2?"peelText.bmp":"peelCrop.bmp");
  }
  for(int hz:{60,120,144}){
    TestCanvas c(260,186);
    Bitmap src(236,162),out(260,186);
    RECT rect{12,12,248,174};
    printStudy(src);demo.upload(src);
    for(int dur:{200,600,1200})for(int v=0;v<2;v++){
      variants[Peel]=v;qualityMode=v+1;subtle=dur==1200;
      const int n=(dur*hz+500)/1000;
      double prev=1;unsigned long long mark=0;
      for(int j=0;j<=n;j++){
        c.mass=0;c.clipped=0;
        c.frame(out,src,rect,0,0,Peel,float(j)/n);
        double m=c.mass/(236.*162*255);
        if(m>prev+.002||c.clipped)throw HRESULT(64);
        prev=m;if(j==n/2)mark=c.mark;
      }
      c.frame(out,src,rect,0,0,Peel,float(n/2)/n);
      if(mark!=c.mark)throw HRESULT(65);
    }
  }
  puts("PASS: 4 x 37 poses, replay, endpoints, premultiplied pixels, 3 panel sizes, 18 duration / refresh / direction schedules");
}
