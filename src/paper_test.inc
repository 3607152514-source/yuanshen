// Offscreen only. Render both orientations using the very same input and
// shader as the close overlay. No user window is opened or captured.
void checkPaper(bool quick) {
  qualityMode=2;subtle=reduceMotion=false;settingsOpen=false;scale=1;
  selectEffect(PaperPlane);
  if(ms!=820||galleryPage!=pageOf(PaperBall))throw HRESULT(201);
  ms=960;selectEffect(PaperBall);if(ms!=820)throw HRESULT(202);
  ms=910;selectEffect(PaperPlane);if(ms!=960)throw HRESULT(203);
  ms=820;selectEffect(PaperBall);if(ms!=910)throw HRESULT(204);ms=820;
  constexpr int cw=672,ch=392;
  RECT r{84,41,588,351};
  for(int j=0;j<(quick?2:6);j++){
    int id=j%2?PaperBall:PaperPlane;
    selectEffect(id);variants[id]=j/4;
    TestCanvas c(cw,ch);
    Bitmap src(504,310),board(cw*8,ch*8);
    if(j==2||j==3)printStudy(src);else lineStudy(src);
    demo.upload(src);
    fill(board.dc,{0,0,board.w,board.h},j==2||j==3?RGB(221,224,229):RGB(21,23,29));
    unsigned long long mark=0;
    for(int k=0;k<=60;k++){
      c.mass=0;c.clipped=0;
      int visible=c.frame(board,src,r,k%8*cw,k/8*ch,id,k/60.f);
      if(k==33)mark=c.mark;
      if((k>0&&k<55&&!visible)||c.clipped)throw HRESULT(205);
      printf("paper %d %d %.5f %d %d\n",j,k,c.mass/(src.w*src.h*255.),c.opaque,c.clipped);
    }
    c.frame(board,src,r,7*cw,7*ch,id,33.f/60);
    if(c.mark!=mark)throw HRESULT(206);
    char path[36];sprintf_s(path,"paper%d.bmp",j);save(board,path);
  }
  if(quick)return;
  for(int id:{PaperPlane,PaperBall}){
    selectEffect(id);variants[id]=0;
    width=1280;height=770;arrange();
    TestCanvas canvas(W(stage),H(stage));
    Bitmap out(width,height),img(W(example),H(example));
    printStudy(img);demo.upload(img);phase=id==PaperPlane?.633f:.45f;
    paint(out.dc);canvas.frame(out,img,example,stage.left,stage.top,id,phase);
    save(out,id==PaperPlane?"paperPanel.bmp":"ballPanel.bmp");
  }
  for(int k=0;k<24;k++){
    int w=k%3==0?123:k%3==1?312:264,h=k%3==0?196:k%3==1?88:168;
    TestCanvas test(w+80,h+70);
    Bitmap src(w,h),out(w+80,h+70);printStudy(src);demo.upload(src);
    RECT rect{40,35,40+w,35+h};
    qualityMode=1+k%2;subtle=k%4<2;
    fill(out.dc,{0,0,out.w,out.h},bg);
    for(int effect:{PaperPlane,PaperBall}){
      selectEffect(effect);variants[effect]=(k/4)%2;
      for(int i=0;i<=40;i++){
        test.mass=0;test.clipped=0;
        int n=test.frame(out,src,rect,0,0,effect,i/40.f);
        if(!n&&i<36)throw HRESULT(207);
        if(test.clipped)throw HRESULT(210);
      }
    }
    if(!demo.paperTargets.depth)throw HRESULT(208);
    selectEffect(Pixels);if(demo.paperTargets.depth||demo.paperTargets.aa)throw HRESULT(209);
  }
  puts("PASS paper: 366 samples, deterministic pose, 48 runs, 3 shapes, independent durations, surface cleanup");
}
