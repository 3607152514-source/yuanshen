#define PRISM_OFFSCREEN
#include "main.cpp"
#include <cstdio>
void save(Bitmap& bmp,const char* name) {
 GdiFlush();
 FILE* fp; if(fopen_s(&fp,name,"wb"))throw E_FAIL;
 int n=bmp.w*bmp.h*4;
 BITMAPFILEHEADER f={0x4D42,DWORD(n+54),0,0,54};
 BITMAPINFOHEADER head={40,bmp.w,-bmp.h,1,32,BI_RGB};
 fwrite(&f,14,1,fp);fwrite(&head,40,1,fp);fwrite(bmp.data,n,1,fp);fclose(fp);
}
struct TestCanvas{ 
 unsigned long long mark=0; int hot=0,opaque=0; long long mass=0;int clipped=0;
 ComPtr<ID3D11Texture2D> tex,read;
 TestCanvas(int w,int h){
   demo.clear();demo.w=w;demo.h=h;
   D3D11_TEXTURE2D_DESC d={UINT(w),UINT(h),1,1,DXGI_FORMAT_B8G8R8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET};
   check(gpu.dev->CreateTexture2D(&d,nullptr,&tex));
   check(gpu.dev->CreateRenderTargetView(tex.Get(),nullptr,&demo.view));
   d.BindFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
   check(gpu.dev->CreateTexture2D(&d,nullptr,&read));
 }
 int frame(Bitmap& out, Bitmap& img, RECT rect,int left,int top,int id,float t){
   GdiFlush();
   demo.render(t,id,rect,false);
   auto c=gpu.ctx.Get(); c->CopyResource(read.Get(),tex.Get());
   D3D11_MAPPED_SUBRESOURCE data{};
   check(c->Map(read.Get(),0,D3D11_MAP_READ,0,&data));
   int visible=0;hot=opaque=0;mark=0;
   for(int y=0;y<demo.h;y++){
     auto src=(BYTE*)data.pData+y*data.RowPitch;
     auto dst=(BYTE*)out.data+((top+y)*out.w+left)*4;
     for(int x=0;x<demo.w;x++,src+=4,dst+=4){
       if(id==Incinerate||id==Peel||isDaily(id)||isFusion(id)||isPaper(id)||isFlow(id)){
         if(src[2]>src[3]+1||src[1]>src[3]+1||src[0]>src[3]+1){
           printf("premult error id=%d variant=%d t=%g at %d,%d in %dx%d BGRA=%d,%d,%d,%d\n",id,variants[id],t,x,y,demo.w,demo.h,src[0],src[1],src[2],src[3]);
           c->Unmap(read.Get(),0);throw HRESULT(49);
         }
         hot+=src[2]>214&&src[2]>src[1]+54;opaque+=src[3]>248;mark=mark*1000003ull+*reinterpret_cast<const DWORD*>(src);
       }
       mass+=src[3];if(src[3])visible++;if(src[3]>32 && (!x||!y||x==demo.w-1||y==demo.h-1))clipped++;
       if(t==0||t==1){
         int sx=x-rect.left,sy=y-rect.top;
         bool inside=sx>=0&&sy>=0&&sx<img.w&&sy<img.h;
         if(t==1&&(src[0]|src[1]|src[2]|src[3]))throw HRESULT(12);
         if(t==0&&src[3]!=(inside?255:0))throw HRESULT(13);
         if(t==0&&inside&&memcmp(src,(BYTE*)img.data+4*(sy*img.w+sx),3))throw HRESULT(14);
       }
       for(int j=0;j<3;j++)dst[j]=min(255,src[j]+dst[j]*(255-src[3])/255);
     }
   }
   c->Unmap(read.Get(),0);
   return visible;
 }
};
#include "audit.inc"
#include "burn_test.inc"
#include "peel_test.inc"
#include "daily_test.inc"
#include "fusion_test.inc"
#include "paper_test.inc"
#include "flow_test.inc"
int main(int argc,char** argv){
 int id=-1,k=-1;
 try{
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);gpu.init();
 if(argc>1 && strcmp(argv[1],"flow")==0){checkFlow(argc>2);return 0;}
 if(argc>1 && strcmp(argv[1],"paper")==0){checkPaper(argc>2);return 0;}
 if(argc>1 && strcmp(argv[1],"fusion")==0){checkFusion(argc==2);return 0;}
 if(argc>1 && strcmp(argv[1],"daily")==0){checkDaily();return 0;}
 if(argc>1 && strcmp(argv[1],"peel")==0){checkPeel();return 0;}
 if(argc>1 && strcmp(argv[1],"fire")==0){checkFire();return 0;}
 if(argc>1)atlas(strcmp(argv[1],"focus")==0);
 for(int compactMode=0;compactMode<=1;compactMode++){
   width=compactMode?840:1280;height=compactMode?551:770;
   scale=min(1.f,min(width/880.f,height/595.f));
   arrange();
   settingsOpen=false;
   for(id=0;id<totalEffects;id++){
     browsePage(pageOf(id));
     auto rect=rowBounds(id);
     if(hitRow({midX(rect),midY(rect)})!=id||rect.bottom>pagerRect().top||rect.top<tabsRect().bottom)throw HRESULT(17);
   }
   settingsOpen=compactMode;
   selectedEffect=compactMode?Accordion:Pixels; variants[selectedEffect]=2;
   browsePage(pageOf(selectedEffect));
   if(hitRow({midX(settingsBtn),midY(settingsBtn)})!=-1 || settingsBtn.bottom>=captureBtn.top || firstChoice.left<=period.right)throw HRESULT(18);
   phase=compactMode?.59f:.48f;
   TestCanvas canvas(W(stage),H(stage));
   Bitmap out(width,height),img(W(example),H(example));
   printStudy(img);demo.upload(img);paint(out.dc);
   canvas.frame(out,img,example,stage.left,stage.top,selectedEffect,phase);
   save(out,compactMode?"compact.bmp":"panel.bmp");
 }
 scale=1;
 for(int alt=0;alt<4;alt++) for(int run=0;run<3;run++){
   int w=run==0?234:run==1?108:264,h=run==0?140:run==1?158:80;
   TestCanvas canvas(300,182);
   RECT r={(300-w)/2,(182-h)/2,(300+w)/2,(182+h)/2};
   Bitmap sheet(960,222*((totalEffects+2)/3)),img(w,h);
   landscape(img);demo.upload(img);
   for(k=0;k<=40;k++){
     if(run && k%10!=0)continue;
     fill(sheet.dc,{0,0,960,sheet.h},bg);
     for(id=0;id<totalEffects;id++){
       if(alt==2&&!hasThird(id))continue;
       reduceMotion=alt==3;subtle=run==1;qualityMode=run==0?0:run;
       variants[id]=alt==3?0:alt;int i=id,x=i%3*320,y=i/3*222;
       fill(sheet.dc,{x+4,y+4,x+316,y+218},card,14);
       txt(sheet.dc,{x+8,y+7,x+312,y+35},alt?optionName(id):effects[id].name,15,fg,true,DT_CENTER);
       int px=canvas.frame(sheet,img,r,x+10,y+35,id,k/40.f);
       if(k==10&&px==0)throw HRESULT(15);
       if(k%10==0)printf("case %d style %d frame %d pixels %d\n",run,id,k,px);
     }
     if(!run && alt<2 && (k==16||k==23)){
       char name[80];sprintf_s(name,alt?"anim%02d.bmp":"default%02d.bmp",k);save(sheet,name);
     }
   }
 }

 scale=1;reduceMotion=false;subtle=false;qualityMode=2;
 {
   TestCanvas c(414,226);
   Bitmap src(312,176),board(864,828);
   printStudy(src);
   demo.upload(src);
   int ids[]={Pixels,Slash,Glitch,CRT,Accordion,Eclipse};
   for(int k=0;k<=40;k++){
     fill(board.dc,{0,0,864,828},RGB(13,17,22));
     for(int j=0;j<6;j++){
       int x=9+j%2*432,y=6+j/2*276;
       int style=ids[j];variants[style]=2;
       fill(board.dc,{x,y,x+414,y+264},RGB(28,34,41),9);
       wchar_t title[54];swprintf_s(title,L"%02d   /   %ls    ·    %ls",j+1,effects[style].name,optionName(style));
       txt(board.dc,{x+20,y+4,x+395,y+38},title,14,fg,true,DT_LEFT);
       c.frame(board,src,{51,25,363,201},x,y+38,style,k/40.f);
     }
     char name[50];sprintf_s(name,"study%02d.bmp",k);save(board,name);
   }
 }
 printf("PASS: %d visual styles and %d low-motion checks, 3 aspect ratios, pixel-perfect opening, transparent ending, %d gallery pages, 2 panel sizes.\n",2*totalEffects+6,totalEffects,pageCount);
 return 0;
 }catch(HRESULT hr){printf("FAIL id=%d frame=%d error=%X\n",id,k,hr);return 1;}
}



