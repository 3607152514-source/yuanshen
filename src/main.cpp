#include "gpu.hpp"
#pragma comment(lib, "msimg32.lib")
HWND panel, glass;
NOTIFYICONDATAW tray = {sizeof(tray)};
float scale = 1;
int px(float f) { return int(f * scale + .5f); }
int px(int a) { return px(float(a)); }
int width, height, drag = 0, ms = 600;
wchar_t telemetry[96] = L"";
wchar_t recent[80] = L"";
int selectedEffect = Veil;
bool useWgc = false;
RECT captureBtn{};
bool live = false, looping = false, running = false, ready = false, low = false;
double begin = 0, resume = 0, debounce = 0;
float phase = 0;
RECT stage, example, progress, period, playBtn, repeatBtn, listArea, liveBtn,
    hideBtn, liteBtn;
int X0() { return px(240); }
struct Effect {
  const wchar_t *name;
  const wchar_t *description;
};
constexpr Effect effects[] = {
    {L"极光斩", L"刀光掠过，窗口沿切口向两侧弹开"},
    {L"蓝蝶", L"窗口自上而下化为蝶群，振翅飞散"},
    {L"星幕", L"星光与窗口一同旋入星核"},
    {L"余烬", L"火舌自下而上烧穿窗口，火星随热气升起"},
    {L"碎镜", L"镜面崩裂，碎片旋转着向外弹落"},
    {L"樱吹雪", L"春风拂过窗口，花瓣向右飘散"},
    {L"像素风", L"画面拆成像素块，随风向右上方飞走"},
    {L"失真", L"色彩通道分离，水平信号逐段中断"},
    {L"显像管", L"画面压成一道亮线，收成最后一个光点"},
    {L"涟漪", L"水波从中心扩散，逐圈洗去画面"},
    {L"雷裂", L"闪电劈开窗口，两侧沿裂纹分离"},
    {L"风琴折", L"窗口折出明暗褶皱，向左收拢"},
    {L"碎纸机", L"窗口被切成纸条，依次滑落"},
    {L"日蚀", L"金色日冕沿窗口边缘向中心收缩"},
    {L"纸飞机", L"两次折角，合拢机身，展翼向右上飞出"},
    {L"焚尽", L"纸面从边缘烧穿，焦片翻落，余火升起"},
    {L"揭页", L"从右上角揭起，沿弧面向左下卷走"},
    {L"柔性收束", L"四角轻轻内收，画面逐渐失焦"},
    {L"静隐", L"保持原位和字形，平缓隐去"},
    {L"失焦", L"边缘先变柔，中心随后失焦"},
    {L"轻移", L"上沿带动窗口，向下轻移几像素"},
    {L"羽化", L"四周先变柔，中心在原位隐去"},
    {L"樱落", L"从右上吹开，花瓣随窗口边缘翻落"},
    {L"微澜", L"从关闭键漾开一圈折射波"},
    {L"瞬斩", L"刀锋从右上贯穿，两片沿切口弹开"},
    {L"流火", L"横向点燃，热浪向上翻卷"},
    {L"分格", L"从右上打开接缝，方片依次翻转"},
    {L"揉纸团", L"纸面起褶，向内压紧，翻滚着抛向右上"},
    {L"神灯吸入",L"底边先弯，沿曲线滑进右侧槽位"},
    {L"引力收束",L"标题栏先卷起，沿弧线旋进右上角"},
    {L"丝绸回撤",L"提起右角，褶光沿布面向后传递"},
    {L"磁性吸附",L"右边先动，远端跟随吸合"},
    {L"空间折叠",L"从左揭起，沿竖轴对折收拢"},
    {L"弹性膜",L"拉住右角，四边依次绷紧"},
    {L"液态汇聚",L"边框收圆，凝成一滴滑向右上角"},
    {L"纸翼归巢",L"折翼转向，俯冲进右侧槽位"},
    {L"樱风回流",L"纹理化作花瓣，随风回到右上角"},
    {L"水面回收",L"水纹从右上漾开，带动画面回流"}};
constexpr int totalEffects = _countof(effects);
static_assert(totalEffects == StyleCount);
struct Detail { const wchar_t *label, *base, *alt, *description; };
constexpr Detail details[] = {
 {L"刀法",L"斜切",L"十字切",L"两道刀光交错，四块窗口沿切面弹开"},
 {L"蝶翼",L"冰蓝",L"紫晶",L"紫色蝶群从上至下振翅飞散"},
 {L"旋转方向",L"顺时针",L"逆时针",L"蓝色星云逆时针吸入窗口"},
 {L"火焰",L"炽焰",L"幽焰",L"青蓝色火焰吞没窗口"},
 {L"碎片运动",L"炸开",L"聚拢",L"碎片旋转着飞向中心"},
 {L"随风飘散",L"樱花",L"落枫",L"红枫随风翻转，飘向右侧"},
 {L"像素大小",L"细格",L"粗格",L"大颗粒像素向右上方飞散"},
 {L"信号",L"错位",L"倒带",L"跟踪误差使画面倒卷，信号减弱"},
 {L"收束方向",L"横线",L"光标",L"画面压成一根竖直光标，闪烁后熄灭"},
 {L"波源数量",L"单点",L"双点",L"两道水波相遇，带走窗口"},
 {L"闪电",L"紫电",L"金雷",L"金色闪电穿过窗口，向两侧撕开"},
 {L"折叠方式",L"风琴",L"百叶窗",L"横向叶片从上到下依次翻转"},
 {L"纸条宽度",L"窄条",L"宽条",L"切成十二条宽纸带滑落"},
 {L"光环",L"日冕",L"月华",L"冰蓝光环向中心收缩"},
 {L"飞行方向",L"右上",L"左上",L"折起机翼，向左上方飞出"},
 {L"燃烧层次",L"完整",L"仅燃面",L"保留火焰和纸面，关闭灰片和火星"},
 {L"起揭位置",L"右上角",L"左上角",L"从左上角揭起，沿弧面向右下卷走"},
 {L"收束质感",L"柔焦",L"清晰",L"四角轻轻内收，保留文字细节"},
 {L"隐去节奏",L"平缓",L"快退",L"画面保持原位，更早露出下层内容"},
 {L"失焦范围",L"边缘优先",L"全幅",L"整个窗口同步失焦，边框保持原位"},
 {L"轻移方向",L"向下",L"向上",L"下沿带动窗口，向上轻移几像素"},
 {L"羽化范围",L"四周",L"左右",L"从左右两侧向内柔和隐去"},
 {L"风向",L"顺风",L"回旋",L"花瓣从右上卷入回旋的气流"},
 {L"水面",L"清波",L"花漾",L"水线经过窗口，带起一小簇樱瓣"},
 {L"起刀方向",L"右上",L"左下",L"刀锋从左下贯穿，两片沿切口弹开"},
 {L"起火方式",L"横燃",L"右上",L"从关闭键点燃，火线斜向推进"},
 {L"起始位置",L"右上",L"中心",L"从中心传递推力，向四周翻开"},
 {L"抛出方向",L"右上",L"左上",L"揉紧纸张，翻滚着抛向左上"},
 {L"任务栏落点",L"靠右",L"靠左",L"底边先弯，沿曲线滑进左侧槽位"},
 {L"引力中心",L"右上角",L"左上角",L"标题栏反向旋进左上角"},
 {L"牵引方向",L"右上角",L"左上角",L"提起左角，布尾顺着褶皱收回"},
 {L"磁极位置",L"右上角",L"左上角",L"左侧先吸合，右侧随后跟进"},
 {L"折叠方向",L"向右折",L"向上折",L"从下揭起，沿横轴对折收拢"},
 {L"固定点",L"右上角",L"左上角",L"拉住左角，右边最后释放"},
 {L"水滴去向",L"右上角",L"左上角",L"收成一滴，滑向左上角"},
 {L"任务栏落点",L"靠右",L"靠左",L"向左折翼，俯冲进左侧槽位"},
 {L"回风方向",L"右上角",L"左上角",L"花瓣沿反向弧线回到左上角"},
 {L"波源位置",L"右上角",L"左上角",L"水纹从左上漾开，带动画面回流"}
};
static_assert(_countof(details)==totalEffects);
bool settingsOpen=false, printSample=true;
RECT sampleBtn{}, reverseBtn{};
bool reversePreview=false;
float previewTime(){return isFlow(selectedEffect)&&reversePreview?1-phase:phase;}
RECT settingsBtn{}, firstChoice{}, secondChoice{}, strengthBtn{}, qualityBtn{}, reducedBtn{};
struct Extension {const wchar_t *name,*desc;};
Extension extension(int i){
 switch(i){
 case Slash:return {L"切片",L"六个不对称切面沿折线交错滑出"};
 case Pixels:return {L"解构",L"不同大小的纹理块沿分层轨道拆解"};
 case Glitch:return {L"扫描",L"一束扫描线自下而上解析并移除窗口"};
 case CRT:return {L"线框",L"提取内容轮廓，线框向消失点收拢"};
 case Accordion:return {L"丝带",L"沿连续曲面翻转，扭成一条丝带"};
 case Eclipse:return {L"光圈",L"八片光圈叶片咬合，沿内缘依次收束"};
 default:return {L"",L""};
 }
}
const wchar_t* optionName(int i){
 return variants[i]==2?extension(i).name:variants[i]==1?details[i].alt:details[i].base;
}
#include "gallery.hpp"
COLORREF bg = RGB(13, 17, 27), card = RGB(28, 35, 52), fg = RGB(233, 241, 255),
         dim = RGB(151, 172, 201), mint = RGB(105, 235, 224),
         indigo = RGB(107, 143, 255);
void fill(HDC dc, RECT r, COLORREF c, int radius = 0) {
  auto b = CreateSolidBrush(c);
  if (!radius)
    FillRect(dc, &r, b);
  else {
    auto a = SelectObject(dc, b);
    auto p = SelectObject(dc, GetStockObject(NULL_PEN));
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
    SelectObject(dc, p);
    SelectObject(dc, a);
  }
  DeleteObject(b);
}
void txt(HDC dc, RECT r, const wchar_t *t, int size, COLORREF color,
         bool bold = false, int align = DT_LEFT) {
  auto font = CreateFontW(-px(size), 0, 0, 0, bold ? 650 : 400, 0, 0, 0,
                          DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                          L"Microsoft YaHei UI");
  auto old = SelectObject(dc, font);
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, color);
  DrawTextW(dc, t, -1, &r,
            align | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
  SelectObject(dc, old);
  DeleteObject(font);
}
void label(HDC dc, int x, int y, int len, const wchar_t *s, int sz,
           COLORREF col, bool bold = false) {
  txt(dc, {x, y, x + len, y + px(sz + 10)}, s, sz, col, bold);
}
constexpr int defaultDuration(int id){
  constexpr int flowsMs[]={500,340,460,300,420,360,440,760,500,420};
  static_assert(_countof(flowsMs)==_countof(flows));
  if(isFlow(id))return flowsMs[id-Genie];
  constexpr int durations[]={360,300,320,420,360};
  static_assert(_countof(durations)==PanelWave+1-PetalWind);
  return isFusion(id)?durations[id-PetalWind]:isDaily(id)?200:id==Incinerate?850:isPaper(id)?820:600;
}
int normalDuration=600, fireDuration=850;
int dailyDurations[PanelWave+1-SoftClose]={};
int planeDuration=0,ballDuration=0;
int& storedDuration(int id){
  static int flowDurations[_countof(flows)]={};
  if(isFlow(id))return flowDurations[id-Genie];
  if(isPaper(id))return id==PaperPlane?planeDuration:ballDuration;
  return (isDaily(id)||isFusion(id))?dailyDurations[id-SoftClose]:id==Incinerate?fireDuration:normalDuration;
}
#include "ui.hpp"
void drawPreview(bool wait = false) {
  if (ready && !IsIconic(panel) && IsWindowVisible(panel))
    demo.render(previewTime(), selectedEffect, example, wait);
}
void arrange() {
  int r = width - px(24), l = X0(), x = px(24), end = l - px(24);
  liveBtn = {r - px(158), px(16), r, px(66)};
  hideBtn = {x, height - px(63), end, height - px(24)};
  captureBtn = {x, hideBtn.top - px(161), end, hideBtn.top - px(127)};
  listArea = {px(14), px(139), l - px(14), captureBtn.top - px(6)};

  settingsBtn = {end-px(78),px(98),end,px(132)};
  int optionsTop=listArea.top+px(4);
  int optionHeight=min<int>(px(55),(listArea.bottom-optionsTop-px(10))/3);
  strengthBtn={x,optionsTop,end,optionsTop+optionHeight-px(5)};
  qualityBtn=strengthBtn;OffsetRect(&qualityBtn,0,optionHeight);
  reducedBtn=qualityBtn;OffsetRect(&reducedBtn,0,optionHeight);
  normalBtn = {x,hideBtn.top-px(67),l/2,hideBtn.top-px(31)};
  liteBtn = {l/2,normalBtn.top,end,normalBtn.bottom};
  repeatBtn = {r - px(130), px(109), r - px(20), px(149)};
  sampleBtn={repeatBtn.left-px(94),px(115),repeatBtn.left-px(15),px(143)};
  reverseBtn=isFlow(selectedEffect)?RECT{sampleBtn.left-px(88),px(115),sampleBtn.left-px(8),px(143)}:RECT{};
  stage = {l + px(14), px(156), r - px(14), height - px(215)};
  playBtn = {l + px(17), stage.bottom + px(9), l + px(59),
             stage.bottom + px(51)};
  progress = {playBtn.right + px(18), playBtn.top, r - px(149), playBtn.bottom};
  int y = height - px(108);
  firstChoice = {r - px(237), y - px(18), r - px(129), y + px(18)};
  secondChoice = {firstChoice.right, firstChoice.top, r - px(21), firstChoice.bottom};
  period = {l + px(28), y - px(10), firstChoice.left - px(46), y + px(20)};
  resetBtn = {period.right - px(66), y - px(42), period.right + px(8),
              y - px(14)};
  int w = min(px(446), min(int(W(stage) * .69), int(H(stage) * 1.18))),
      h = int(w * .6166);
  int x0 = (W(stage) - w) / 2, y0 = (H(stage) - h) * 2 / 3;
  if(isFlow(selectedEffect)) y0=(H(stage)-h)/(toDock(selectedEffect)?4:2);
  example = {x0, y0, x0 + w, y0 + h};
}
void layout() {
  RECT c;
  GetClientRect(panel, &c);
  width = W(c);
  height = H(c);
  if (width < 200 || height < 150)
    return;
  scale =
      min(GetDpiForWindow(panel) / 96.f, min(width / 880.f, height / 595.f));
  arrange();
  int w=W(example), h=H(example);
  demo.create(panel, stage);
  Bitmap b(w, h);
  if(printSample) printStudy(b); else landscape(b);
  demo.upload(b);
  InvalidateRect(panel, 0, FALSE);
  drawPreview();
}
// Keep the original shared control for the classic gallery, independent
// controls for Incinerate and each daily interaction.
void selectEffect(int id){
  int page=pageOf(id);
  if(page<0)return;
  if(page!=galleryPage)browsePage(page);
  if(id==selectedEffect)return;
  storedDuration(selectedEffect)=ms;
  if(isPaper(selectedEffect)&&!isPaper(id)){
    demo.paperTargets.releaseTargets();overlay.paperTargets.releaseTargets();
  }
  if(selectedEffect==Incinerate||selectedEffect==FlameTide)gpu.fire=BurnAssets{};
  if(id==Incinerate&&!reduceMotion)gpu.fire.prepare(gpu.dev.Get(),gpu.ctx.Get());
  if(id==FlameTide&&!reduceMotion)gpu.fire.prepareNoise(gpu.dev.Get());
  ms=storedDuration(id)?storedDuration(id):defaultDuration(id);
  selectedEffect=id;
  if(!isFlow(id))reversePreview=false;
  if(width>0&&height>0)arrange();
}
void play() {
  running = true;
  resume = debounce = 0;
  phase = 0;
  begin = now();
  InvalidateRect(panel, nullptr, FALSE);
}
void pausePreview() {

  running = false;
  resume = debounce = 0;
  {
    RECT area = {X0(), progress.top, width, progress.bottom};
    InvalidateRect(panel, &area, FALSE);
  }
}
#include "handoff.hpp"
void reveal() {
  ShowWindow(panel, SW_RESTORE);
  SetForegroundWindow(panel);
}
void togglePlay() {
  if (running) {
    pausePreview();
    return;
  }
  if (phase >= 1 || phase <= 0) {
    play();
    return;
  }
  running = true;
  begin = now() - phase * ms;
  debounce = resume = 0;
}
void scrub(int x) {
  auto bar = drag == 1 ? progress : period;
  float v = std::clamp(float(x - bar.left) / W(bar), 0.f, 1.f);
  if (drag == 1) {
    pausePreview();
    phase = v;
    drawPreview();
  } else {
    ms = 200 + int(round(v * 100)) * 10;
    running = false;
    resume = 0;
    debounce = now() + 120;
  }
  if (drag == 2) {
    RECT area = {X0(), progress.top, width, height};
    InvalidateRect(panel, &area, FALSE);
    if((isDaily(selectedEffect)||isFusion(selectedEffect))&&!settingsOpen&&pageOf(selectedEffect)==galleryPage){
      RECT row=rowBounds(selectedEffect);
      InvalidateRect(panel,&row,FALSE);
    }
  }
}
LRESULT CALLBACK panelProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  try {
    switch (m) {
    case WM_GETMINMAXINFO:
      ((MINMAXINFO *)l)->ptMinTrackSize = {850, 600};
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_SIZE:
      if (ready) {
        if (w == SIZE_MINIMIZED) {
          running = false;
          demo.clear();
        } else {
          layout();
          if (looping)
            play();
        }
      }
      return 0;
    case WM_DPICHANGED: {
      RECT r = *(RECT *)l;
      SetWindowPos(h, 0, r.left, r.top, W(r), H(r),
                   SWP_NOZORDER | SWP_NOACTIVATE);
      return 0;
    }
    case WM_PAINT: {
      PAINTSTRUCT p;
      auto dc = BeginPaint(h, &p);
      if (ready && width && height) {
        if (p.rcPaint.top >= progress.top - px(4) &&
            p.rcPaint.bottom <= progress.top + px(42))
          timeline(dc);
        else {
          RECT dirty = p.rcPaint;
          if (!IsRectEmpty(&dirty)) {
            Bitmap buffer(W(dirty), H(dirty));
            SetViewportOrgEx(buffer.dc, -dirty.left, -dirty.top, nullptr);
            paint(buffer.dc);
            BitBlt(dc, dirty.left, dirty.top, W(dirty), H(dirty), buffer.dc,
                   dirty.left, dirty.top, SRCCOPY);
          }
        }
      }
      EndPaint(h, &p);
      return 0;
    }
    case WM_MOUSEWHEEL: {
      POINT pt{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
      ScreenToClient(h, &pt);
      if (!settingsOpen && PtInRect(&listArea, pt)) {
        wheelDelta += GET_WHEEL_DELTA_WPARAM(w);
        int step=-wheelDelta/WHEEL_DELTA;
        wheelDelta %= WHEEL_DELTA;
        if(!step)return 0;
        if(pt.y<=tabsRect().bottom||pt.y>=pagerRect().top){
          browsePage(galleryPage+step);
          InvalidateRect(h,&listArea,FALSE);return 0;
        }
        int next=nearbyEffect(step);
        if(next != selectedEffect) { selectEffect(next); play(); }
      }
      return 0;
    }
    case WM_LBUTTONDOWN: {
      POINT pt{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
      RECT sample = example;
      OffsetRect(&sample, stage.left, stage.top);
      if (PtInRect(&sample, pt))
        play();
      else if(int p=hitPage(pt);p>=0){
        browsePage(p);
        InvalidateRect(h,&listArea,FALSE);
        return 0;
      }
      else if (int i = hitRow(pt); i >= 0) {
        selectEffect(i);
        play();
      } else if(PtInRect(&reverseBtn,pt)){
        reversePreview=!reversePreview;play();
      } else if(PtInRect(&sampleBtn,pt)){
        printSample=!printSample;
        Bitmap b(W(example),H(example));
        if(printSample)printStudy(b);else landscape(b);
        demo.upload(b);
        play();
      } else if (PtInRect(&repeatBtn, pt)) {
        looping = !looping;
        resume = 0;
        if (looping) play();
        else if(!running && phase>=1&&!reversePreview){phase=0;drawPreview();}
      } else if (PtInRect(&playBtn, pt))
        togglePlay();
      else if(PtInRect(&settingsBtn,pt)){settingsOpen=!settingsOpen;wheelDelta=0;}
      else if(settingsOpen && PtInRect(&strengthBtn,pt)){subtle=!subtle;play();}
      else if(settingsOpen && PtInRect(&qualityBtn,pt)){qualityMode=(qualityMode+1)%3;play();}
      else if(settingsOpen && PtInRect(&reducedBtn,pt)){
        reduceMotion=!reduceMotion;
        if(reduceMotion){demo.paperTargets.releaseTargets();overlay.paperTargets.releaseTargets();}
        play();
      }
      else if(PtInRect(&firstChoice,pt)||PtInRect(&secondChoice,pt)){
        int choices=hasThird(selectedEffect)?3:2;
        int span=secondChoice.right-firstChoice.left;
        variants[selectedEffect]=std::clamp(int((pt.x-firstChoice.left)*choices/span),0,choices-1);
        play();
      }
      else if (settingsOpen && (PtInRect(&liteBtn, pt) || PtInRect(&normalBtn, pt)))
        low = PtInRect(&liteBtn, pt);
      else if (PtInRect(&resetBtn, pt)) {
        ms = defaultDuration(selectedEffect);
        play();
      } else if (PtInRect(&liveBtn, pt))
        monitor(!live);
      else if (PtInRect(&captureBtn, pt)) {
        if (live)
          monitor(false);
        useWgc = !useWgc;
        telemetry[0] = 0;
        swprintf_s(recent, L"打开右上角开关即可启用");
      } else if (PtInRect(&hideBtn, pt)) {
        ShowWindow(h, SW_MINIMIZE);
        ShowWindow(h, SW_HIDE);
      } else if (PtInRect(&progress, pt) || PtInRect(&period, pt)) {
        drag = PtInRect(&progress, pt) ? 1 : 2;
        SetCapture(h);
        scrub(pt.x);
      }
      InvalidateRect(h, 0, FALSE);
      return 0;
    }
    case WM_SETCURSOR: {
      if (LOWORD(l) == HTCLIENT) {
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(h, &p);
        RECT sample = example;
        OffsetRect(&sample, stage.left, stage.top);
        if (hitPage(p)>=0 || hitRow(p) >= 0 || (settingsOpen&&(PtInRect(&strengthBtn,p)||PtInRect(&qualityBtn,p)||PtInRect(&reducedBtn,p))) || (settingsOpen && (PtInRect(&normalBtn,p)||PtInRect(&liteBtn,p)))) {
          SetCursor(LoadCursor(0, IDC_HAND));
          return TRUE;
        }
        for (auto r : {sample, sampleBtn, reverseBtn, captureBtn, liveBtn, playBtn, repeatBtn, hideBtn,
                       settingsBtn, firstChoice, secondChoice, period, progress, resetBtn})
          if (PtInRect(&r, p)) {
            SetCursor(LoadCursor(0, IDC_HAND));
            return TRUE;
          }
      }
      break;
    }
    case WM_MOUSEMOVE:
      if (drag)
        scrub(GET_X_LPARAM(l));
      return 0;
    case WM_CAPTURECHANGED:
      drag = 0;
      return 0;
    case WM_LBUTTONUP:
      if (drag) {
        scrub(GET_X_LPARAM(l));
        ReleaseCapture();
        drag = 0;
      }
      return 0;
    case WM_KEYDOWN:
      if(w==VK_ESCAPE && settingsOpen){
        settingsOpen=false; InvalidateRect(h,nullptr,FALSE);
      } else if(w=='B' && isFlow(selectedEffect) && !(l & (1L << 30))){
        reversePreview=!reversePreview;play();
      } else if(w=='V' && !(l & (1L << 30))){
        variants[selectedEffect]=(variants[selectedEffect]+1)%(hasThird(selectedEffect)?3:2); play();
      } else if(!settingsOpen && (w==VK_PRIOR||w==VK_NEXT)){
        browsePage(galleryPage+(w==VK_NEXT?1:-1));
        InvalidateRect(h,&listArea,FALSE);
      } else if (!settingsOpen && (w == VK_UP || w == VK_DOWN || w == VK_LEFT || w == VK_RIGHT)) {
        int cols=pages[galleryPage].columns;
        int next=nearbyEffect(w==VK_UP?-cols:w==VK_DOWN?cols:w==VK_LEFT?-1:1);
        if(next!=selectedEffect) { selectEffect(next); play(); }
      } else if (w == VK_F8) {
        if (!(l & (1L << 30)))
          monitor(!live);
      } else if (w == VK_SPACE)
        togglePlay();
      else if (w == 'R')
        play();
      return 0;
    case WM_TIMER:
      timerEvent(w);
      return 0;
    case WM_INPUT: {
      if (live && !active) {
        RAWINPUT raw{};
        UINT bytes = sizeof raw;
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &raw, &bytes,
                            sizeof(RAWINPUTHEADER)) == bytes) {
          if (raw.header.dwType == RIM_TYPEMOUSE) {
            auto flags = raw.data.mouse.usButtonFlags;
            inputEvent(flags & RI_MOUSE_LEFT_BUTTON_DOWN,
                       flags & RI_MOUSE_LEFT_BUTTON_UP);
          } else if (raw.header.dwType == RIM_TYPEKEYBOARD) {
            auto key = raw.data.keyboard.VKey;
            if (key == VK_MENU || key == VK_CONTROL || key == VK_F4 ||
                key == 'W')
              inputEvent(false, false,
                         (raw.data.keyboard.Flags & RI_KEY_BREAK) ? VK_MENU
                                                                  : key);
          }
        }
      }
      break;
    }
    case WM_APP + 4:
      if (actionConfirmed())
        fire();
      updateFocus();
      return 0;
    case WM_APP + 3:
      receiveFrame();
      return 0;
    case WM_APP + 2:
      if (candidate == (HWND)w && actionConfirmed())
        fire();
      return 0;
    case WM_APP + 1:
      if (l == WM_LBUTTONUP)
        reveal();
      if (l == WM_RBUTTONUP) {
        auto menu = CreatePopupMenu();
        AppendMenu(menu, 0, 1, L"显示面板");
        AppendMenu(menu, live ? MF_CHECKED : 0, 2,
                   live ? L"窗口特效已开启（点击关闭）"
                        : L"窗口特效已关闭（点击开启）");
        AppendMenu(menu, 0, 3, L"退出");
        POINT pt;
        GetCursorPos(&pt);
        SetForegroundWindow(panel);
        int action = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x,
                                    pt.y, 0, h, 0);
        DestroyMenu(menu);
        if (action == 1)
          reveal();
        if (action == 2)
          monitor(!live);
        if (action == 3)
          DestroyWindow(h);
      }
      return 0;
    case WM_DESTROY:
      ready = false;
      monitor(false);
      demo.clear();
      Shell_NotifyIcon(NIM_DELETE, &tray);
      PostQuitMessage(0);
      return 0;
    }
  } catch (HRESULT) {
    PostMessage(h, WM_CLOSE, 0, 0);
  }
  return DefWindowProc(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR args, int) {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  auto single = CreateMutex(nullptr, FALSE, L"Local\\Prism.Native.15");
  if (GetLastError() == ERROR_ALREADY_EXISTS) {
    auto prev = FindWindow(L"Prism.Native.15.Panel", 0);
    if (prev)
      PostMessage(prev, WM_APP + 1, 0, WM_LBUTTONUP);
    return 0;
  }
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  try {
    gpu.init();
    WNDCLASS wc{};
    wc.lpszClassName = L"Prism.Native.15.Panel";
    wc.hInstance = inst;
    wc.lpfnWndProc = panelProc;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClass(&wc);
    RECT work;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0);
    bool compare = wcsstr(args, L"--compare") != nullptr;
    scale = GetDpiForSystem() / 96.f;
    int w = min(W(work), px(1280) + 16), h = min(H(work), px(800) + 8);
    int x = work.left + (W(work) - w) / 2, y = work.top + (H(work) - h) / 2;
    panel = CreateWindow(wc.lpszClassName, L"Prism Native  ·  窗口特效  0.15",
                         WS_OVERLAPPEDWINDOW, x, y, w, h, 0, 0, inst, 0);
    BOOL dark = TRUE;
    DwmSetWindowAttribute(panel, 20, &dark, sizeof dark);
    wc.lpszClassName = L"Prism.Glass";
    wc.lpfnWndProc = DefWindowProc;
    RegisterClass(&wc);
    glass = CreateWindowEx(WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW |
                               WS_EX_NOACTIVATE | WS_EX_NOREDIRECTIONBITMAP,
                           wc.lpszClassName, L"", WS_POPUP, 0, 0, 2, 2, 0, 0,
                           inst, 0);
    if (!glass || !panel)
      throw E_FAIL;
    tray.hWnd = panel;
    tray.uID = 1;
    tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    tray.uCallbackMessage = WM_APP + 1;
    tray.hIcon = wc.hIcon;
    wcscpy_s(tray.szTip, L"Prism · 窗口特效已关闭");
    Shell_NotifyIcon(NIM_ADD, &tray);
    if (compare) {
      selectedEffect = Slash;
      ms = 500;
      looping = true;
    }
    if(!compare && (!*args || wcsstr(args,L"--flow")))selectEffect(Genie);
    if(!compare && wcsstr(args,L"--incinerate")) selectEffect(Incinerate);
    if(!compare && wcsstr(args,L"--peel")) selectEffect(Peel);
    if(!compare && wcsstr(args,L"--daily")) selectEffect(SoftClose);
    if(!compare && wcsstr(args,L"--fusion")) selectEffect(PetalWind);
    if(!compare && wcsstr(args,L"--paper")) selectEffect(PaperPlane);
    ready = true;
    ShowWindow(panel, SW_SHOW);
    layout();
    play();
    useWgc = wcsstr(args, L"--wgc") != nullptr;
    if (wcsstr(args, L"--live"))
      monitor(true);
    double last = 0;
    bool quit = false;
    while (!quit) {
      MSG msg;
      while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
          quit = true;
          break;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
      }
      if (quit)
        break;
      auto time = now();
      if (resume && time >= resume) {
        if(looping) play();
        else { resume=0; phase=reversePreview?1.f:0.f; drawPreview(); InvalidateRect(panel,nullptr,FALSE); }
      }
      if (debounce && time >= debounce) play();
      if (active || running) {
        if (low && time - last < 29) {
          MsgWaitForMultipleObjects(0, 0, 0, 4, QS_ALLINPUT);
          continue;
        }
        last = time;
        if (active) {
          float t = float((time - launched) / ms);
          if (t >= 1) {
            swprintf_s(recent, L"%ls  %.1f ms  ·  %d 帧 / %.2f 秒",
                       usedWgc ? L"WGC" : L"GDI", covered - intent, submits,
                       (time - launched) / 1000.);
            swprintf_s(telemetry, L"抓帧 %.1f ms  ·  提交覆盖 %.1f ms",
                       snapCost, covered - intent);
            reset();
            updateFocus();
            if (IsWindowVisible(panel) && !IsIconic(panel))
              InvalidateRect(panel, 0, FALSE);
          } else {
            overlay.render(t, selectedEffect, body, true);
            submits++;
          }
        }
        if (running) {
          phase = std::clamp(float((time - begin) / ms), 0.f, 1.f);
          if (phase >= 1) {
            running = false;
            phase = 1;
            resume = time + (looping?370:230);
          }
          drawPreview(true);
          RECT a = {X0(), progress.top, width, progress.bottom};
          InvalidateRect(panel, &a, FALSE);
        }
      } else
        MsgWaitForMultipleObjects(0, 0, 0, (resume || debounce) ? 10 : INFINITE,
                                  QS_ALLINPUT);
    }
  } catch (HRESULT e) {
    wchar_t err[128];
    swprintf_s(err, L"DirectX 初始化或提交失败  0x%08X", unsigned(e));
    MessageBox(0, err, L"Prism", MB_OK | MB_ICONERROR);
    return 1;
  }
  CloseHandle(single);
  CoUninitialize();
  return 0;
}



