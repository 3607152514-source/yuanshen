// Development only. 37 samples including both endpoints for 600 ms at 60 Hz.
void atlas(bool focus){
 scale=1;reduceMotion=false;subtle=false;qualityMode=2;
 TestCanvas canvas(432,256);
 Bitmap sheet(432*6,256*7),img(312,176);
 printStudy(img);demo.upload(img);
 int n=0;
 for(int i=0;i<totalEffects;++i)for(int v=0;v<(hasThird(i)?3:2);v++){
   if(focus && n!=0 && n!=1 && n!=2 && n!=9 && n!=10 && n!=28 && n!=33){n++;continue;}
   variants[i]=v;
   fill(sheet.dc,{0,0,sheet.w,sheet.h},RGB(28,34,41));
   for(int k=0;k<=36;k++){
     canvas.mass=0;canvas.clipped=0;
     int area=canvas.frame(sheet,img,{60,40,372,216},432*(k%6),256*(k/6),i,k/36.f);
     printf("audit %d %d %d %.5f %d\n",n,k,area,canvas.mass/(312.*176*255),canvas.clipped);
   }
   char path[64];sprintf_s(path,"review%02d.bmp",n++);save(sheet,path);
 }
}
