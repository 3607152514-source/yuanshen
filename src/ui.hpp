RECT normalBtn, resetBtn;
COLORREF surface = RGB(22, 28, 42), rule = RGB(47, 57, 76),
         muted = RGB(169, 182, 204);
int midY(RECT r) { return (r.top + r.bottom) / 2; }
int midX(RECT r) { return (r.left + r.right) / 2; }
void box(HDC dc, RECT r, COLORREF color, COLORREF stroke, int rad = 12) {
  fill(dc, r, stroke, px(rad) * 2);
  InflateRect(&r, -1, -1);
  fill(dc, r, color, px(rad) * 2 - 2);
}
void dot(HDC dc, int x, int y, int radius, COLORREF color) {
  fill(dc, {x - radius, y - radius, x + radius + 1, y + radius + 1}, color,
       2 * radius + 1);
}
void poly(HDC dc, COLORREF color, std::initializer_list<POINT> pts) {
  auto br = CreateSolidBrush(color);
  auto prev = SelectObject(dc, br);
  auto pen = SelectObject(dc, GetStockObject(NULL_PEN));
  Polygon(dc, pts.begin(), int(pts.size()));
  SelectObject(dc, pen);
  SelectObject(dc, prev);
  DeleteObject(br);
}
void line(HDC dc, int x, int y, int xx, int yy, COLORREF col, int weight = 1) {
  auto p = CreatePen(PS_SOLID, max(1, px(weight)), col);
  auto old = SelectObject(dc, p);
  MoveToEx(dc, x, y, nullptr);
  LineTo(dc, xx, yy);
  SelectObject(dc, old);
  DeleteObject(p);
}
void sw(HDC dc, int right, int center, bool on, int h) {
  int x = right - h * 2;
  fill(dc, {x, center - h / 2, right, center + h / 2},
       on ? mint : RGB(93, 106, 130), h);
  dot(dc, on ? right - h / 2 : x + h / 2, center, h / 2 - px(3),
      on ? RGB(9, 43, 48) : fg);
}
void slider(HDC dc, RECT r, float v, COLORREF color) {
  int y = midY(r), x = r.left + int(W(r) * v);
  fill(dc, {r.left, y - px(2), r.right, y + px(2)}, RGB(57, 68, 90), px(4));
  fill(dc, {r.left, y - px(2), x, y + px(2)}, color, px(4));
  dot(dc, x, y, px(7), color);
  dot(dc, x, y, px(3), bg);
}
void timeline(HDC dc) {
  int y = midY(progress), x = midX(playBtn);
  fill(dc, {playBtn.left, progress.top, width - px(28), progress.bottom},
       surface);
  dot(dc, x, y, px(18), mint);
  if (running) {
    for (int d : {-5, 2})
      fill(dc, {x + px(d), y - px(6), x + px(d) + px(3), y + px(6)}, bg);
  } else
    poly(dc, bg,
         {{x - px(4), y - px(7)}, {x + px(8), y}, {x - px(4), y + px(7)}});
  slider(dc, progress, phase, mint);
  wchar_t s[48];
  swprintf_s(s, L"%.2f  /  %.2f 秒", phase * ms / 1000., ms / 1000.);
  txt(dc,
      {progress.right + px(12), progress.top, width - px(44), progress.bottom},
      s, 14, fg, false, DT_RIGHT);
}
#include "icons.hpp"
void item(HDC dc, int i) {
  RECT r = rowBounds(i);
  auto &effect = effects[i];
  bool selected = i == selectedEffect;
  int x = r.left + px(18), y = midY(r);
  if (selected) {
    fill(dc, r, RGB(24, 54, 63), px(14));
    fill(dc, {r.left, y - px(10), r.left + px(3), y + px(10)}, mint, px(3));
  }
  if (i >= Ember) extraIcon(dc,i,x,y);
  else if (i == Veil) {
    int xx=x, yy=y;
    for (int j=1; j<=78; ++j) {
      float u=j/78.f, a=.52f-10.7f*u;
      int a1=x+int(round(scale*12*u*cosf(a)));
      int b1=y+int(round(scale*12*u*sinf(a)*.74f));
      line(dc,xx,yy,a1,b1,u<.45f?fg:u<.76f?RGB(88,216,255):indigo,2);
      xx=a1;yy=b1;
    }
    if(i==Veil){
      line(dc,x,y-px(10),x,y+px(10),mint);
      line(dc,x-px(6),y,x+px(6),y,fg);
    }
    dot(dc, x, y, px(2), fg);
  } else if (i == Butterfly) {
    for (int sign : {-1, 1}) {
      int a = x + px(12) * sign, b = x + px(8) * sign, c = x + px(5) * sign;
      poly(dc, RGB(77, 140, 255),
           {{x, y},
            {c, y - px(6)},
            {a, y - px(9)},
            {a - sign * px(2), y - px(2)},
            {b, y},
            {x, y + px(1)}});
      poly(dc, RGB(76, 193, 242),
           {{x, y},
            {b, y + px(1)},
            {c, y + px(4)},
            {b, y + px(9)},
            {c, y + px(6)},
            {x + sign * px(2), y + px(5)}});
      line(dc, x, y, a, y - px(9), mint);
      line(dc, x, y - px(2), x + sign * px(2), y - px(5), fg);
    }
    line(dc, x, y - px(2), x, y + px(4), fg);
  } else {
    line(dc, x - px(11), y + px(8), x + px(11), y - px(8), RGB(41, 83, 148), 5);
    line(dc, x - px(11), y + px(8), x + px(11), y - px(8), mint, 2);
    line(dc, x - px(5), y + px(8), x + px(9), y - px(2), indigo);
    dot(dc, x + px(6), y - px(5), px(2), fg);
  }
  if(isDaily(i)||isFusion(i)){
    static constexpr const wchar_t* hint[]={
      L"四角内收，中心稳定",L"字形和位置保持不变",L"只柔化旧窗口",L"上下轻移几像素",L"边缘先隐去",
      L"樱瓣沿风吹过的边缘翻落",L"从关闭键漾开水纹",L"刀光贯穿，切面错开",L"火线翻卷，纸面烧穿",L"逐格松开，翻转退场"};
    static_assert(_countof(hint)==PanelWave+1-SoftClose);
    bool roomy=H(r)>=px(46);
    const int x1=r.left+px(39);
    txt(dc,{x1,r.top,r.right-px(70),roomy?y+px(2):r.bottom},effect.name,14,selected?mint:fg,true);
    if(roomy)txt(dc,{x1,y,r.right-px(4),r.bottom-px(2)},hint[i-SoftClose],11,dim);
    wchar_t duration[22];
    int value=i==selectedEffect?ms:storedDuration(i);
    swprintf_s(duration,L"%d ms",value?value:defaultDuration(i));
    txt(dc,{r.right-px(75),r.top,r.right-px(11),roomy?y+px(2):r.bottom},duration,11,selected?mint:dim,false,DT_RIGHT);
  }else{
    txt(dc, {r.left + px(35), r.top, r.right - px(3), r.bottom}, effect.name, 13,
        selected ? mint : fg, selected);
  }
}
void paintGallery(HDC dc){
  auto tab=tabsRect();
  box(dc,tab,surface,rule,9);
  for(int p=0;p<pageCount;p++){
    auto r=tabRect(p);
    bool seen=p==galleryPage;
    InflateRect(&r,-px(2),-px(3));
    if(seen)fill(dc,r,RGB(31,70,79),px(8));
    txt(dc,r,pages[p].name,13,seen?mint:muted,seen,DT_CENTER);
    if(!seen&&p==pageOf(selectedEffect))dot(dc,r.right-px(4),midY(r),px(2),mint);
  }
  const auto& page=pages[galleryPage];
  for(int j=0;j<page.count;j++)item(dc,page.ids[j]);
  auto bar=pagerRect();
  wchar_t index[32];swprintf_s(index,L"%d / %d",galleryPage+1,pageCount);
  txt(dc,bar,index,12,dim,true,DT_CENTER);
  for(bool next:{false,true}){
    auto b=pageArrow(next);
    box(dc,b,card,rule,7);
    int sign=next?1:-1;
    int x=next?b.right-px(10):b.left+px(10),y=midY(b);
    line(dc,x-sign*px(4),y-px(4),x,y,dim,1);
    line(dc,x,y,x-sign*px(4),y+px(4),dim,1);
    OffsetRect(&b,-sign*px(6),0);
    txt(dc,b,next?L"下一页":L"上一页",11,fg,false,DT_CENTER);
  }
}
void pairButtons(HDC dc,RECT first,RECT second,bool alt,const wchar_t *a,const wchar_t *b){
  box(dc,{first.left,first.top,second.right,second.bottom},bg,rule,8);
  auto draw=[&](RECT r,bool on,const wchar_t *s){
    InflateRect(&r,-px(3),-px(3));
    if(on) fill(dc,r,RGB(36,80,86),px(10));
    txt(dc,r,s,13,on?mint:muted,on,DT_CENTER);
  };
  draw(first,!alt,a);draw(second,alt,b);
}
void paint(HDC dc) {
  int l = X0(), r = width - px(24), x = px(24), end = l - px(24);
  fill(dc, {0, 0, width, height}, bg);
  fill(dc, {0, 0, width, px(82)}, surface);
  fill(dc, {0, px(82), width, px(82) + 1}, rule);
  // Faceted prism mark
  int y = px(41);
  poly(dc, indigo,
       {{x, y + px(16)}, {x + px(19), y - px(19)}, {x + px(18), y + px(6)}});
  poly(dc, mint,
       {{x + px(19), y - px(19)},
        {x + px(38), y + px(16)},
        {x + px(18), y + px(6)}});
  poly(dc, RGB(138, 124, 255),
       {{x, y + px(16)}, {x + px(38), y + px(16)}, {x + px(18), y + px(6)}});
  label(dc, px(76), px(14), px(200), L"PRISM", 23, fg, true);
  label(dc, px(77), px(45), px(200), L"窗口特效   /   v0.15", 12, dim);
  fill(dc, {l, px(20), l + 1, px(62)}, rule);
  bool flow=isFlow(selectedEffect);
  label(dc, l + px(23), px(12), px(240), flow?L"关闭与最小化":L"窗口关闭特效", 18, fg, true);
  const auto &current = effects[selectedEffect];
  const auto &detail=details[selectedEffect];
  bool alt=variants[selectedEffect]!=0;
  bool third=variants[selectedEffect]==2;
  wchar_t status[64];
  swprintf_s(status, flow?L"收起窗口时播放「%ls · %ls」":L"关闭窗口时播放「%ls · %ls」", current.name, optionName(selectedEffect));
  label(dc, l + px(23), px(43), liveBtn.left - l - px(28),
        reduceMotion?L"已减少动态效果 · 仅平滑淡出":live ? status : L"仅在右侧预览，不影响桌面窗口", 13, muted);
  box(dc, liveBtn, live ? RGB(17, 57, 55) : RGB(35, 43, 60),
      live ? mint : RGB(74, 85, 106), 12);
  txt(dc,
      {liveBtn.left + px(16), liveBtn.top, liveBtn.right - px(82),
       liveBtn.bottom},
      live ? L"已开启" : L"已关闭", 16, live ? mint : fg, true);
  sw(dc, liveBtn.right - px(14), midY(liveBtn), live, px(26));
  label(dc, x, px(102), px(85), settingsOpen?L"动效设置":L"特效列表", 15, fg, true);
  wchar_t num[24];
  swprintf_s(num, L"%d 项", totalEffects);
  if(settingsOpen){
    auto setting=[&](RECT rect,const wchar_t* key,const wchar_t* val){
      box(dc,rect,card,rule,7);
      txt(dc,{rect.left+px(10),rect.top,rect.right-px(63),rect.bottom},key,13,fg,true);
      txt(dc,{rect.right-px(77),rect.top,rect.right-px(10),rect.bottom},val,12,mint,true,DT_RIGHT);
    };
    setting(strengthBtn,L"动效强度",subtle?L"轻柔":L"标准");
    setting(qualityBtn,L"渲染质量",qualityMode==0?L"自动":qualityMode==1?L"精简":L"精细");
    setting(reducedBtn,L"减少动态效果",reduceMotion?L"已开启":L"已关闭");
    if(listArea.bottom-reducedBtn.bottom>px(54)){
      label(dc,x,reducedBtn.bottom+px(9),end-x,L"点击选项切换，按 Esc 返回",11,muted);
      label(dc,x,reducedBtn.bottom+px(30),end-x,L"自动质量根据显卡和窗口面积调整",11,muted);
    }
  }else{
  txt(dc, {x+px(66), px(102), settingsBtn.left-px(5), px(127)}, num, 12, dim, false, DT_CENTER);
  paintGallery(dc);
  }
  box(dc,settingsBtn,settingsOpen?RGB(24,54,63):card,settingsOpen?mint:rule,8);
  int gx=settingsBtn.left+px(18),gy=midY(settingsBtn);
  for(int k=-1;k<=1;k++){
    line(dc,gx-px(8),gy+px(5*k),gx+px(8),gy+px(5*k),muted);
    dot(dc,gx+px(k==0?4:-3),gy+px(5*k),px(2),settingsOpen?mint:fg);
  }
  txt(dc,{gx+px(17),settingsBtn.top,settingsBtn.right,settingsBtn.bottom},
      settingsOpen?L"返回":L"设置",13,settingsOpen?mint:fg,true);
  box(dc, captureBtn, card, rule, 7);
  txt(dc, {x + px(8), captureBtn.top, end - px(50), captureBtn.bottom},
      L"WGC 窗口捕获", 12, fg, true);
  sw(dc, end - px(7), midY(captureBtn), useWgc, px(17));
  label(dc, x, captureBtn.bottom + px(2), end - x,
        useWgc ? L"系统可能显示捕获边框" : L"当前使用后台区域快照", 11, dim);
  y = hideBtn.top - px(94);
  line(dc, x, y, end, y, rule);
  if(settingsOpen){
    label(dc,x,y+px(1),end-x,L"渲染模式",13,fg,true);
    pairButtons(dc,normalBtn,liteBtn,low,L"流畅",L"节能");
    label(dc,x,liteBtn.bottom+px(2),end-x,low?L"上限约 30 帧 / 秒":L"跟随显示器刷新率",11,dim);
  }else{
  label(dc, x, y + px(12), end - x, L"触发方式", 13, fg, true);
  label(dc, x, y + px(38), end - x, flow?L"点击右上角 × 或最小化":L"点击窗口右上角 ×", 12, dim);
  label(dc, x, y + px(58), end - x, L"或按 Alt + F4 / Ctrl + W", 12, dim);
  }
  box(dc, hideBtn, card, rule, 8);
  txt(dc, hideBtn, L"隐藏到系统托盘", 14, fg, false, DT_CENTER);
  box(dc, {l, px(102), r, height - px(67)}, surface, rule, 15);
  label(dc, l + px(20), px(115), px(125), current.name, 18, fg, true);
  if(flow){
    box(dc,reverseBtn,reversePreview?RGB(24,54,63):card,reversePreview?mint:rule,6);
    txt(dc,reverseBtn,reversePreview?L"收起预览":L"还原预览",12,mint,false,DT_CENTER);
  }
  label(dc, l + px(33 + 19 * int(wcslen(current.name))), px(118), (flow?reverseBtn:sampleBtn).left-l-px(40+19*int(wcslen(current.name))),
        reduceMotion?L"减少动态效果已开启":third?extension(selectedEffect).desc:alt?detail.description:current.description, 13, muted);
  txt(dc,
      {repeatBtn.left, repeatBtn.top, repeatBtn.right - px(50),
       repeatBtn.bottom},
      L"循环预览", 13, muted);
  box(dc,sampleBtn,card,rule,6);
  txt(dc,sampleBtn, printSample?L"切换深色":L"切换浅色",12,muted,false,DT_CENTER);
  sw(dc, repeatBtn.right, midY(repeatBtn), looping, px(20));
  TRIVERTEX v[2] = {{stage.left, stage.top, 0x0b00, 0x2000, 0x3000, 0},
                    {stage.right, stage.bottom, 0x2100, 0x1d00, 0x4100, 0}};
  GRADIENT_RECT gr = {0, 1};
  GradientFill(dc, v, 2, &gr, 1, GRADIENT_FILL_RECT_H);
  for (int i = stage.left + px(14); i < stage.right; i += px(24))
    for (int j = stage.top + px(14); j < stage.bottom; j += px(24))
      SetPixelV(dc, i, j, RGB(61, 77, 101));
  if(toDock(selectedEffect)&&!reduceMotion){
    auto slot=demoLanding(example,W(stage),H(stage),alt);
    int cx=stage.left+int(slot.x), cy=stage.top+int(slot.y);
    int hw=int(.5f*slot.span), hh=min(px(14),H(stage)/14);
    fill(dc,{cx-hw-px(7),cy,cx+hw+px(7),cy+hh},RGB(49,63,91),px(8));
    fill(dc,{cx-hw,cy,cx+hw,cy+px(2)},mint,px(2));
  }
  timeline(dc);
  y = height - px(108);
  line(dc, l + px(21), y - px(48), r - px(21), y - px(48), rule);
  line(dc, firstChoice.left - px(22), y - px(32), firstChoice.left - px(22),
       y + px(26), rule);
  label(dc, l + px(21), y - px(40), px(72), L"动画时长", 14, fg, true);
  wchar_t dur[30];
  swprintf_s(dur, L"%.2f 秒", ms / 1000.);
  label(dc, l + px(93), y - px(40), px(91), dur, 14, mint, true);
  txt(dc, resetBtn, L"恢复默认", 12, mint, false, DT_CENTER);
  slider(dc, period, (ms - 200) / 1000.f, mint);
  label(dc, l + px(21), y + px(15), px(69), L"0.2 秒", 11, dim);
  txt(dc, {period.right - px(76), y + px(15), period.right + px(7), y + px(36)},
      L"1.2 秒", 11, dim, false, DT_RIGHT);
  label(dc,firstChoice.left,y-px(41),px(156),hasThird(selectedEffect)?L"动效样式":detail.label,14,fg,true);
  if(hasThird(selectedEffect)){
    RECT bar{firstChoice.left,firstChoice.top,secondChoice.right,secondChoice.bottom};
    box(dc,bar,bg,rule,8);
    for(int j=0;j<3;j++){
      RECT cell{bar.left+W(bar)*j/3,bar.top,bar.left+W(bar)*(j+1)/3,bar.bottom};
      InflateRect(&cell,-px(3),-px(3));bool on=variants[selectedEffect]==j;
      if(on)fill(dc,cell,RGB(36,80,86),px(10));
      txt(dc,cell,j==2?extension(selectedEffect).name:j?detail.alt:detail.base,13,on?mint:muted,on,DT_CENTER);
    }
  }else pairButtons(dc,firstChoice,secondChoice,alt,detail.base,detail.alt);
  txt(dc,{firstChoice.left,y+px(18),secondChoice.right,y+px(38)},
      L"按 V 切换样式",11,dim,false,DT_CENTER);
  label(dc, l, height - px(53), r - l - px(236),
        L"拖动进度看单帧    ·    空格播放或暂停    ·    方向键切换特效", 12,
        muted);
  txt(dc, {r - px(236), height - px(54), r, height - px(29)}, recent, 12, mint,
      false, DT_RIGHT);
  txt(dc, {r - px(255), height - px(29), r, height - px(6)}, telemetry, 11, dim,
      false, DT_RIGHT);
  label(dc, l, height - px(29), r - l - px(260),
        L"快照仅在本机处理，区域快照可能含遮挡内容。", 12, dim);
}
// A built-in landscape for the preview. The real overlay always uses the
// captured window.
void landscape(Bitmap &bitmap) {
  int w = bitmap.w, h = bitmap.h, bar = h / 8;
  auto color = [](float a, float b, float c) {
    auto ch = [](float x) { return DWORD(std::clamp(x, 0.f, 255.f)); };
    return (ch(a) << 16) | (ch(b) << 8) | ch(c);
  };
  auto dst = static_cast<DWORD *>(bitmap.data);
  for (int i = 0; i < w; i++) {
    float u = float(i) / w;
    float hills[4];
    for (int k = 0; k < 4; k++) {
      float n = u + k * 1.73f;
      hills[k] = .55f + .102f * k + .097f * sinf(n * 8) + .039f * sinf(n * 23) +
                 .014f * cosf(n * 54) + .007f * sinf(n * 163);
    }
    float wave = .35f + .11f * sinf(7 * u + .65f) + .035f * sinf(20 * u);
    float ray = .72f + .18f * sinf(u * 34) + .075f * cosf(u * 77) +
                .025f * sinf(u * 300);
    for (int j = bar; j < h; j++) {
      float v = float(j - bar) / (h - bar);
      float dx = (u - .66f) * w / (h - bar), dy = v - .39f,
            d = dx * dx + dy * dy;
      float light = expf(-d * 12),
            curtain =
                expf(-fabsf(v - wave) * (v < wave ? 7 : 19)) * ray * (1 - u);
      float a = 13 + 106 * v + 94 * light + 4 * curtain,
            b = 24 + 118 * v + 59 * light + 184 * curtain,
            c = 65 + 144 * v + 27 * light + 122 * curtain;
      if (d < .0064f) {
        a = 235;
        b = 248;
        c = 255;
      }
      for (int k = 0; k < 4; k++)
        if (v > hills[k]) {
          float m = 1 - k * .25f;
          a = 6 + m * 52;
          b = 12 + m * 63;
          c = 27 + m * 111;
        }
      dst[j * w + i] = color(a, b, c);
    }
  }
  auto dc = bitmap.dc;
  unsigned seed = 193;
  auto rand01 = [&]() {
    seed = 1664525u * seed + 1013904223u;
    return (seed >> 8) / 16777216.f;
  };
  for (int i = 0; i < 75; i++) {
    int x = int(rand01() * w), y = bar + int(rand01() * (h - bar) * .36f);
    if (i % 13 == 0)
      dot(dc, x, y, 1, fg);
    else
      SetPixelV(dc, x, y, RGB(195, 218, 255));
  }
  fill(dc, {0, 0, w, bar}, RGB(34, 43, 62));
  for (int k = 0; k < 3; k++)
    dot(dc, px(16 + k * 13), bar / 2, px(3), k ? indigo : mint);
  txt(dc, {0, 0, w, bar}, L"Aurora.png", 12, fg, false, DT_CENTER);
  int x = w - px(16), y = bar / 2, a = px(4);
  line(dc, x - a, y - a, x + a, y + a, fg);
  line(dc, x - a, y + a, x + a, y - a, fg);
}

// High contrast sample with lettering, a neutral field, specular ribs and
// one chromatic accent. Built only on resize or on sample change.
void printStudy(Bitmap& b){
 int w=b.w,h=b.h;
 float f=w/312.f;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    float u=(x-w*.725f)/(.513f*w),v=(y-h*.60f)/(.513f*w);
    float r=sqrtf(u*u+v*v),a=atan2f(v,u);
    float ridge=r+.046f*sinf(3*a+4*r)+.018f*sinf(5*a-4*r);
    float d=ridge*19-floorf(ridge*19);
    float m=std::clamp((.82f-ridge)*.51f*w,0.f,1.f);
    float k=(.32f+.68f*d)*(.48f+.52f*cosf(a+2.1f+5.7f*r));
    float red=226*(1-m)+m*(24+117*k),g=225*(1-m)+m*(35+149*k),blue=216*(1-m)+m*(41+156*k);
    float mark=hypotf(x-.685f*w,y-.594f*h);
    float opacity=std::clamp(.055f*w-mark+.5f,0.f,1.f);
    ((DWORD*)b.data)[w*y+x]=(int(red+(230-red)*opacity)<<16)|(int(g+(97-g)*opacity)<<8)|int(blue+(47-blue)*opacity);
 }
 int bar=h/8;
 fill(b.dc,{0,0,w,bar},RGB(39,46,53));
 for(int x=9;x<=28;x+=8)dot(b.dc,int(x*f),bar/2,max(1,int(2*f)),x==9?RGB(244,117,67):RGB(146,160,169));
 txt(b.dc,{0,0,w,bar},L"Study  01.png",min(13,int(10*f/scale)),fg,false,DT_CENTER);
 txt(b.dc,{int(.044f*w),int(.22f*h),w,int(.43f*h)},L"FORM",int(28*f/scale),RGB(18,28,32),true);
 txt(b.dc,{int(.05f*w),int(.432f*h),w,int(.54f*h)},L"MOTION   /   01",max(6,int(10*f/scale)),RGB(49,52,53),true);
 fill(b.dc,{int(.05f*w),int(.56f*h),int(.154f*w),int(.56f*h)+max(1,int(3*f))},RGB(224,88,43));
}
