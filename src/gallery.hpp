#pragma once
// Browsing has no side effects on the selected style or the live overlay.
struct GalleryPage {
  const wchar_t* name;
  int columns;
  const int* ids;
  int count;
};
constexpr int lights[]={Slash,Butterfly,Veil,Ember,Sakura,Ripple,Thunder,Eclipse,Incinerate};
constexpr int forms[]={Mirror,Pixels,Glitch,CRT,Accordion,Shredder,PaperPlane,PaperBall,Peel};
constexpr int quiet[]={SoftClose,Still,Defocus,Drift,Feather};
constexpr int fusionStyles[]={PetalWind,SpringWave,QuickDraw,FlameTide,PanelWave};
constexpr int flows[]={Genie,GravityPull,SilkPull,Magnet,FoldSpace,Membrane,Droplet,PaperHome,ReturnPetal,ReturnWave};
constexpr GalleryPage pages[]={
  {L"光影",2,lights,_countof(lights)},
  {L"形变",2,forms,_countof(forms)},
  {L"日常",1,quiet,_countof(quiet)},
  {L"融合",1,fusionStyles,_countof(fusionStyles)},
  {L"牵引",2,flows,_countof(flows)}
};
constexpr int pageCount=_countof(pages);
constexpr int slotOf(int page,int id){
  for(int j=0;j<pages[page].count;j++)if(pages[page].ids[j]==id)return j;
  return -1;
}
constexpr int pageOf(int id){
  for(int j=0;j<pageCount;j++)if(slotOf(j,id)>=0)return j;
  return -1;
}
constexpr bool catalogComplete(){
  int entries=0;
  for(auto page:pages)entries+=page.count;
  for(int i=0;i<totalEffects;i++)if(pageOf(i)<0)return false;
  return entries==totalEffects;
}
static_assert(catalogComplete(),"Each effect needs exactly one visible slot");
int galleryPage=pageOf(Veil),wheelDelta=0;
void browsePage(int page){
  galleryPage=(page%pageCount+pageCount)%pageCount;
  wheelDelta=0;
}
RECT tabsRect(){
  return {px(20),listArea.top, X0()-px(20),listArea.top+px(31)};
}
RECT tabRect(int index){
  auto r=tabsRect();
  int w=W(r);
  return {r.left+index*w/pageCount,r.top,r.left+(index+1)*w/pageCount,r.bottom};
}
RECT pagerRect(){
  return {px(22),listArea.bottom-px(32),X0()-px(22),listArea.bottom-px(2)};
}
RECT pageArrow(bool next){
  RECT r=pagerRect();
  if(next)r.left=r.right-px(61);else r.right=r.left+px(61);
  return r;
}
int hitPage(POINT pt){
  if(settingsOpen)return -1;
  for(int i=0;i<pageCount;++i){
    RECT r=tabRect(i);if(PtInRect(&r,pt))return i;
  }
  for(bool next:{false,true}){
    RECT r=pageArrow(next);
    if(PtInRect(&r,pt))return (galleryPage+(next?1:pageCount-1))%pageCount;
  }
  return -1;
}
RECT rowBounds(int id){
  const auto& page=pages[galleryPage];
  int slot=slotOf(galleryPage,id);
  if(slot<0)return {};
  int rows=(page.count+page.columns-1)/page.columns;
  int top=tabsRect().bottom+px(5);
  int room=pagerRect().top-px(4)-top;
  int pitch=min(px(page.columns==1?70:72),room/rows);
  int y=top+slot/page.columns*pitch;
  int gap=px(4), w=(W(listArea)+gap)/page.columns;
  int left=listArea.left+(slot%page.columns)*w;
  return {left,y,left+w-gap,y+pitch-px(2)};
}
int hitRow(POINT pt) {
  if(settingsOpen||!PtInRect(&listArea,pt))return -1;
  const auto& page=pages[galleryPage];
  for(int i=0;i<page.count;i++){
    int id=page.ids[i];RECT b=rowBounds(id);
    if(PtInRect(&b,pt))return id;
  }
  return -1;
}
int nearbyEffect(int step){
  const auto& page=pages[galleryPage];
  int slot=slotOf(galleryPage,selectedEffect);
  if(slot<0)slot=step<0?page.count-1:0;
  else slot=std::clamp(slot+step,0,page.count-1);
  return page.ids[slot];
}
