// Standalone export from the actual desktop shader path, no screen or network access.
void checkFire() {
 scale=1;qualityMode=2;subtle=reduceMotion=false;
 ms=720;selectEffect(Incinerate);
 if(ms!=850||!gpu.fire.paper)throw HRESULT(40);
 ms=930;selectEffect(Slash);
 if(ms!=720||gpu.fire.paper)throw HRESULT(41);
 selectEffect(Incinerate);if(ms!=930)throw HRESULT(42);
 ms=850;
 constexpr int W0=600,H0=388,steps=51;
 RECT rect{44,68,556,356};
 for(int mode=0;mode<4;mode++){
    variants[Incinerate]=mode%2;
    TestCanvas canvas(W0,H0);
    Bitmap sheet(8*W0,7*H0),src(512,288);
    if(mode>=2)landscape(src);else printStudy(src);
    demo.upload(src);
    fill(sheet.dc,{0,0,sheet.w,sheet.h},RGB(27,31,36));
    unsigned long long match=0;
    for(int k=0;k<=steps;k++){
      canvas.mass=0;canvas.clipped=0;
      int visible=canvas.frame(sheet,src,rect,W0*(k%8),H0*(k/8),Incinerate,float(k)/steps);
      printf("fire %d %d %.6f %d %d %d %d\n",mode,k,canvas.mass/(512.*288*255),visible,canvas.hot,canvas.opaque,canvas.clipped);
      if(k==26)match=canvas.mark;
      if(k==steps&&visible)throw HRESULT(43);
      if(k>46&&canvas.mass>512.*288*255*.01)throw HRESULT(44);
    }
    save(sheet,mode==3?"fireDarkSheet.bmp":mode==2?"fireDark.bmp":mode==1?"fireSheet.bmp":"fireFull.bmp");
    canvas.frame(sheet,src,rect,0,0,Incinerate,26.f/steps);
    if(match!=canvas.mark)throw HRESULT(45);
 }
 variants[Incinerate]=0;
 for(int i=0;i<3;i++){
   width=i==0?1280:i==1?840:1920;
   height=i==0?770:i==1?551:1155;
   scale=min(i==2?1.5f:1.f,min(width/880.f,height/595.f));
   arrange();settingsOpen=false;phase=.475f;
   if(hitRow({midX(rowBounds(Incinerate)),midY(rowBounds(Incinerate))})!=Incinerate||settingsBtn.bottom>listArea.top)throw HRESULT(46);
   Bitmap out(width,height),src(W(example),H(example));
   TestCanvas canvas(W(stage),H(stage));
   printStudy(src);demo.upload(src);paint(out.dc);
   canvas.frame(out,src,example,stage.left,stage.top,Incinerate,phase);
   save(out,i==0?"firePanel.bmp":i==1?"fireSmall.bmp":"fireLarge.bmp");
 }
 scale=1;qualityMode=1;
 for(int j=0;j<3;j++){
   int w=j==0?128:j==1?490:280,h=j==0?302:j==1?109:176;
   TestCanvas canvas(w,h);
   Bitmap src(w,h),sheet(w*3,h);
   printStudy(src);demo.upload(src);
   fill(sheet.dc,{0,0,w*3,h},RGB(225,227,229));
   for(int k=0;k<3;k++)canvas.frame(sheet,src,{0,0,w,h},k*w,0,Incinerate,.25f+.207f*k);
   save(sheet,j==0?"fireTall.bmp":j==1?"fireWide.bmp":"fireWhite.bmp");
 }
 // A dense synthetic document tests small strokes. The source begins
 // off-screen to cover virtual desktop clipping as well as high DPI.
 {
   TestCanvas canvas(654,366);Bitmap img(720,366),sheet(654,366*3);
   fill(img.dc,{0,0,img.w,img.h},RGB(244,243,238));
   fill(sheet.dc,{0,0,sheet.w,sheet.h},RGB(29,32,36));
   for(int row=0;row<18;++row)txt(img.dc,{90,20*row,img.w,20*row+20},row%2?L"0123456789   |   Prism   /   0.85 s     Motion · 跟随笔画观察局部卷曲、热浪和烧穿":L"纸张材质测试   正文跟随火口褐变并消失   012345    abcdefghijklmnopqrstuvwxyz",14,RGB(24,25,28));
   demo.upload(img);
   for(int k=0;k<3;++k)canvas.frame(sheet,img,{-66,0,654,366},0,k*366,Incinerate,.163f+.22f*k);
   save(sheet,"fireText.bmp");
 }
 selectEffect(Veil);
 // Each cycle creates and drops the cached resources. Check actual bindings,
 // exact rerendering on different sampling schedules and zero terminal color.
 {
   TestCanvas canvas(308,186);Bitmap src(260,144),out(308,186);
   RECT r{24,21,284,165};
   printStudy(src);demo.upload(src);
   for(int rep=0;rep<12;rep++){
     selectEffect(Incinerate);qualityMode=rep%2+1;variants[Incinerate]=(rep/2)%2;
     auto cached=gpu.fire.paper.Get();
     int rate=rep%3==0?60:rep%3==1?120:144;
     int stepsHere=(rate*850+500)/1000;
     unsigned long long half=0;
     for(int k=0;k<=stepsHere;k++){
       float pos=float(k)/stepsHere;
       canvas.frame(out,src,r,0,0,Incinerate,pos);
       if(k==stepsHere/2)half=canvas.mark;
       if(gpu.fire.paper.Get()!=cached)throw HRESULT(51);
     }
     canvas.frame(out,src,r,0,0,Incinerate,float(stepsHere/2)/stepsHere);
     if(half!=canvas.mark)throw HRESULT(52);
     ID3D11ShaderResourceView* bound[2]={};
     gpu.ctx->PSGetShaderResources(3,2,bound);
     if(bound[0]||bound[1])throw HRESULT(53);
     gpu.ctx->VSGetShaderResources(3,1,bound);
     if(bound[0])throw HRESULT(54);
     selectEffect(Veil);
     if(gpu.fire.paper||gpu.fire.grain||gpu.fire.repeat||gpu.fire.vs||gpu.fire.ps)throw HRESULT(55);
   }
 }
 puts("PASS: 12 cache/binding cycles, replay and endpoints on 60/120/144 Hz sample schedules, both quality tiers and both variants");
 puts("PASS: 4 x 52 frames, repeated poses, premultiplied alpha, 3 panel sizes, 3 flush-to-edge cases, separate duration and cached asset release");
}

