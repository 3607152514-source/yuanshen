// Same renderer as preview and overlay. No desktop capture.
void checkFlow(bool quick){
 scale=1;qualityMode=2;subtle=reduceMotion=settingsOpen=false;
 constexpr int w=600,h=368;
 for(int j=0;j<(quick?10:20);j++){
   int id=Genie+j%10;
   selectEffect(id);
   if(ms!=defaultDuration(id))throw HRESULT(281);
   variants[id]=j/10;
   TestCanvas c(w,h);
   int top=toDock(id)?23:57;
   RECT r{96,top,504,top+252};
   Bitmap src(408,252),board(w*8,h*8);
   if(j<10)lineStudy(src);else printStudy(src);
   demo.upload(src);
   fill(board.dc,{0,0,board.w,board.h},j<10?RGB(12,16,24):RGB(197,203,213));
   unsigned long long mark=0;
   for(int k=0;k<=60;k++){
     int x=k%8*w,y=k/8*h;
     if(toDock(id)){
       auto dst=demoLanding(r,w,h,variants[id]);
       int a=x+int(dst.x),b=y+int(dst.y),l=int(dst.span*.5f);
       fill(board.dc,{a-l-7,b,a+l+7,b+12},RGB(59,74,99),8);
       fill(board.dc,{a-l,b,a+l,b+2},mint);
     }
     c.mass=c.clipped=0;
     int n=c.frame(board,src,r,x,y,id,k/60.f);
     if(k==29)mark=c.mark;
     printf("flow %d %d %.6f %d %d\n",j,k,c.mass/(src.w*src.h*255.),n,c.clipped);
     if(k<50&&!n)throw HRESULT(282);
   }
   c.frame(board,src,r,7*w,7*h,id,29.f/60);
   if(c.mark!=mark)throw HRESULT(283);
   char path[36];sprintf_s(path,"flow%02d.bmp",j);save(board,path);
 }
 for(int j=0;j<2;j++){
   width=j?880:1280;height=j?595:770;selectEffect(j?ReturnPetal:Genie);variants[selectedEffect]=0;arrange();
   TestCanvas c(W(stage),H(stage));
   Bitmap out(width,height),img(W(example),H(example));
   printStudy(img);demo.upload(img);phase=.517f;
   paint(out.dc);c.frame(out,img,example,stage.left,stage.top,selectedEffect,previewTime());
   save(out,j?"flowSmall.bmp":"flowPanel.bmp");
   reversePreview=true;if(abs(previewTime()-.483f)>.00001)throw HRESULT(284);reversePreview=false;
 }
 if(!quick){
   for(int j=0;j<4;j++){
     TestCanvas c(350,260);
     Bitmap src(240,160),out(350,260);printStudy(src);demo.upload(src);
     demo.landing={j<2?120.f:j==2?3.f:347.f,j<2?(j==1?2.f:258.f):143.f,24,float(j)};
     for(int id:{Genie,PaperHome}){
       variants[id]=j%2;
       for(int k=0;k<=30;k++)
         if(!c.frame(out,src,{55,50,295,210},0,0,id,k/30.f)&&k<28)throw HRESULT(285);
     }
   }
   selectEffect(Genie);ms=270;selectEffect(PaperHome);ms=790;
   selectEffect(Genie);if(ms!=270)throw HRESULT(286);
   selectEffect(PaperHome);if(ms!=790)throw HRESULT(287);
 }
 puts("PASS flow: poses, two panel sizes, endpoints, preview reversal, duration checks.");
}
