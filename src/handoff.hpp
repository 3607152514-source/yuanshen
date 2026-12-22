#pragma once
#include "capture.hpp"
// All window state stays on the UI thread. The worker only returns a texture.
HWND candidate{}, focus{};
RECT body{}, saved{}, hotspot{}, nearby{}, minSpot{};
bool minimizeIntent=false;
constexpr UINT_PTR MinTimer=14;
// Use work area insets on the monitor containing this window. No shell
// enumeration or title matching on the capture/close path.
Landing workLanding(RECT m,RECT a,bool left,float dpi){
  LONG gap[]={m.bottom-a.bottom,a.top-m.top,a.left-m.left,m.right-a.right};
  int edge=int(std::max_element(gap,gap+4)-gap);
  float k=left?.32f:.68f,x=a.left+k*W(a),y=a.top+k*H(a);
  float span=std::clamp(45.f*dpi,18.f,.3f*max(60,min(W(a),H(a))));
  if(edge==0)y=float(a.bottom);
  if(edge==1)y=float(a.top);
  if(edge==2)x=float(a.left);
  if(edge==3)x=float(a.right);
  return {x,y,span,float(edge)};
}
bool actionConfirmed(){
  return candidate && (minimizeIntent ? IsIconic(candidate)!=FALSE : !IsWindowVisible(candidate));
}
bool active = false, waiting = false, usedWgc = false, pendingClick = false;
int submits = 0;
double launched = 0, intent = 0, covered = 0, snapCost = 0, readyAt = 0;
HWINEVENTHOOK events{}, foregroundHook{}, moveHook{};
constexpr UINT_PTR ArmTimer = 11, DiscardTimer = 12, ReleaseTimer = 13;
void redrawStatus() {
  if (IsWindowVisible(panel) && !IsIconic(panel))
    InvalidateRect(panel, nullptr, FALSE);
}
void reset() {
  KillTimer(panel,MinTimer);minimizeIntent=false;
  KillTimer(panel, ArmTimer);
  KillTimer(panel, DiscardTimer);
  ShowWindow(glass, SW_HIDE);
  active = false;
  waiting = false;
  pendingClick = false;
  candidate = nullptr;
  intent = covered = readyAt = 0;
  overlay.frame.Reset();
  capture::worker.submit(nullptr, {}, false, false);
  if (live)
    SetTimer(panel, ReleaseTimer, 1500, nullptr);
}
void skipSlow() {
  telemetry[0] = 0;
  swprintf_s(recent, L"未及时就绪 · 已跳过");
  reset();
  redrawStatus();
}
void updateFocus() {
  if (!live || active || intent)
    return;
  HWND h = GetForegroundWindow();
  RECT r{};
  if (!h || h == panel || h == glass || IsIconic(h) || !IsWindowVisible(h) ||
      FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r,
                                   sizeof r)) ||
      W(r) < 70 || H(r) < 48) {
    if (candidate || focus)
      reset();
    focus = nullptr;
    hotspot = nearby = minSpot = {};
    return;
  }
  if (h == focus && EqualRect(&saved, &r))
    return;
  if (candidate)
    reset();
  focus = h;
  saved = r;
  float dpi = max(1.f, GetDpiForWindow(h) / 96.f);
  hotspot = {r.right - int(46 * dpi), r.top, r.right, r.top + int(35 * dpi)};
  nearby = hotspot;
  minSpot=hotspot;
  OffsetRect(&minSpot,-2*W(hotspot),0);
  if(!(GetWindowLongPtrW(h,GWL_STYLE)&WS_MINIMIZEBOX))minSpot={};
  InflateRect(&nearby, int(82 * dpi), int(55 * dpi));
  if (useWgc)
    capture::worker.submit(h, r, true, true);
}
void fire() {
  if (!candidate || active)
    return;
  if (!intent || (!minimizeIntent && IsIconic(candidate)) ||
      (minimizeIntent && !IsIconic(candidate))) {
    reset();
    return;
  }
  if (!covered || !overlay.frame) {
    skipSlow();
    return;
  }
  KillTimer(panel, ArmTimer);
  KillTimer(panel, DiscardTimer);
  submits = 0;
  KillTimer(panel,MinTimer);
  active = true;
  candidate = nullptr;
  launched = now();
  SetWindowPos(glass, HWND_TOPMOST, 0, 0, 0, 0,
               SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOMOVE);
}
void CALLBACK winEvent(HWINEVENTHOOK, DWORD ev, HWND h, LONG obj, LONG child,
                       DWORD, DWORD) {
  if (!live || !h || child || obj != OBJID_WINDOW)
    return;
  if (ev == EVENT_SYSTEM_FOREGROUND || ev == EVENT_SYSTEM_MOVESIZEEND) {
    PostMessage(panel, WM_APP + 4, 0, 0);
    return;
  }
  if (h == candidate && ev != EVENT_OBJECT_SHOW)
    PostMessage(panel, WM_APP + 2, (WPARAM)h, 0);
}
void cover() {
  if (!intent || !candidate || !overlay.frame || covered)
    return;
  if (now() - intent > 32 || !IsWindowVisible(candidate) ||
      IsIconic(candidate)) {
    skipSlow();
    return;
  }
  if (!SetWindowPos(glass, candidate, 0, 0, 0, 0,
                    SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_NOSIZE |
                        SWP_NOMOVE)) {
    skipSlow();
    return;
  }
  covered = now();
  SetTimer(panel, ArmTimer,
           pendingClick && GetAsyncKeyState(VK_LBUTTON) < 0 ? 1400 : 240,
           nullptr);
}
void receiveFrame() {
  auto res = capture::worker.take();
  if (!res || !live || active || res->job.hwnd != candidate ||
      res->job.generation != capture::worker.token)
    return;
  waiting = false;
  if (!res->frame || !capture::valid(res->job) ||
      (intent && now() - intent > 32)) {
    if (intent)
      skipSlow();
    else
      reset();
    return;
  }
  RECT r = saved;
  int x = GetSystemMetrics(SM_XVIRTUALSCREEN),
      y = GetSystemMetrics(SM_YVIRTUALSCREEN);
  RECT desk{x, y, x + GetSystemMetrics(SM_CXVIRTUALSCREEN),
            y + GetSystemMetrics(SM_CYVIRTUALSCREEN)};
  RECT crop{};
  if (!IntersectRect(&crop, &r, &desk)) {
    reset();
    return;
  }
  RECT out = crop;
  InflateRect(&out, min(200, W(crop) / 4), min(175, H(crop) / 3));
  overlay.landing={};
  MONITORINFO info={sizeof info};
  if(toDock(selectedEffect)&&!reduceMotion&&GetMonitorInfoW(
       MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST),&info)){
    auto dst=workLanding(info.rcMonitor,info.rcWork,variants[selectedEffect]!=0,
                         max(1.f,GetDpiForWindow(candidate)/96.f));
    int x0=int(dst.x),y0=int(dst.y);
    int pad=int(dst.span*1.25f);
    RECT slot{x0-pad,y0-pad,x0+pad,y0+pad};
    UnionRect(&out,&out,&slot);
    overlay.landing=dst;
  }
  IntersectRect(&out, &out, &desk);
  if(overlay.landing.span>0){
    overlay.landing.x-=out.left;overlay.landing.y-=out.top;
  }
  try {
    SetWindowPos(glass, HWND_NOTOPMOST, out.left, out.top, W(out), H(out),
                 SWP_NOACTIVATE | SWP_NOOWNERZORDER);
    overlay.create(glass, {0, 0, W(out), H(out)});
    overlay.frame = std::move(res->frame);
    body = r;
    OffsetRect(&body, -out.left, -out.top);
    overlay.render(0, selectedEffect, body, false);
    readyAt = now();
    snapCost = res->cost;
    usedWgc = res->graphics;
    cover();
  } catch (...) {
    reset();
    overlay.clear();
  }
}
bool down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }
void requestSnapshot(bool closeClick, bool command) {
  if (closeClick || command) {
    intent = now();
    pendingClick = closeClick;
    KillTimer(panel, DiscardTimer);
    SetTimer(panel, ArmTimer,
             (!overlay.frame || now() - readyAt > 1350)
                 ? 32
                 : (closeClick ? 1400 : 260),
             nullptr);
  }
  if (!candidate || (!waiting && readyAt && now() - readyAt > 1350)) {
    candidate = focus;
    if (readyAt && now() - readyAt > 1350) {
      overlay.frame.Reset();
      readyAt = 0;
    }
    KillTimer(panel, ReleaseTimer);
    waiting = true;
    capture::worker.submit(candidate, saved, false, useWgc);
    if (!intent)
      SetTimer(panel, DiscardTimer, 2400, nullptr);
  }
  if (intent)
    cover();
}
void inputEvent(bool mouseDown = false, bool mouseUp = false, UINT key = 0,
                const POINT *samplePoint = nullptr) {
  bool keyboard = key != 0;
  if (!live || active)
    return;
  if (intent) {
    if (actionConfirmed()) {
      fire();
      return;
    }
    if (mouseUp && pendingClick) {
      POINT p{};
      if(samplePoint)p=*samplePoint;else GetCursorPos(&p);
      if (!PtInRect(minimizeIntent?&minSpot:&hotspot, p))
        reset();
      else{
        SetTimer(panel, ArmTimer, 210, nullptr);
        if(minimizeIntent)SetTimer(panel,MinTimer,10,nullptr);
      }
    }
    return;
  }
  POINT pt{};
  if(samplePoint)pt=*samplePoint;else GetCursorPos(&pt);
  bool alt = down(VK_MENU), ctrl = down(VK_CONTROL);
  bool command = (alt && key == VK_F4) || (ctrl && key == 'W');
  if (keyboard || mouseDown || !focus || focus != GetForegroundWindow())
    updateFocus();
  if (!focus)
    return;
  bool closeClick = mouseDown && PtInRect(&hotspot, pt);
  bool pre = PtInRect(&nearby, pt) || (isFlow(selectedEffect)&&PtInRect(&minSpot,pt)) || alt || ctrl;
  if (!pre) {
    if (candidate)
      reset();
    return;
  }
  if (!candidate || mouseDown || command) {
    updateFocus();
    if (!focus)
      return;
    closeClick = mouseDown && PtInRect(&hotspot, pt);
  }
  minimizeIntent=isFlow(selectedEffect)&&mouseDown&&PtInRect(&minSpot,pt);
  requestSnapshot(closeClick||minimizeIntent, command);
}
void timerEvent(WPARAM id) {
  if(id==MinTimer){
    if(!live||active||!minimizeIntent||!intent||!candidate)KillTimer(panel,MinTimer);
    else if(actionConfirmed())fire();
    return;
  }
  KillTimer(panel, id);
  if (!live)
    return;
  if (id == ArmTimer && intent && !active) {
    if (actionConfirmed())
      fire();
    else if (!covered)
      skipSlow();
    else {
      reset();
      updateFocus();
    }
  } else if (id == DiscardTimer && candidate && !intent)
    reset();
  else if (id == ReleaseTimer && !candidate && !active)
    overlay.clear();
}
void monitor(bool enable) {
  live = enable;
  RAWINPUTDEVICE raw[2] = {
      {1, 2, DWORD(enable ? RIDEV_INPUTSINK : RIDEV_REMOVE),
       enable ? panel : nullptr},
      {1, 6, DWORD(enable ? RIDEV_INPUTSINK : RIDEV_REMOVE),
       enable ? panel : nullptr}};
  if (enable) {
    telemetry[0] = 0;
    swprintf_s(recent, L"等待窗口操作");
    capture::worker.start(panel);
    bool ok = RegisterRawInputDevices(raw, 2, sizeof(RAWINPUTDEVICE)) != FALSE;
    constexpr DWORD flags = WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS;
    events = SetWinEventHook(EVENT_OBJECT_DESTROY, EVENT_OBJECT_HIDE, 0,
                             winEvent, 0, 0, flags);
    foregroundHook =
        SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, 0,
                        winEvent, 0, 0, flags);
    moveHook =
        SetWinEventHook(EVENT_SYSTEM_MOVESIZEEND, EVENT_SYSTEM_MOVESIZEEND, 0,
                        winEvent, 0, 0, flags);
    if (!ok || !events || !foregroundHook) {
      monitor(false);
      swprintf_s(recent, L"监听启动失败");
      return;
    }
    updateFocus();
  } else {
    RegisterRawInputDevices(raw, 2, sizeof(RAWINPUTDEVICE));
    for (auto hook : {events, foregroundHook, moveHook})
      if (hook)
        UnhookWinEvent(hook);
    events = foregroundHook = moveHook = nullptr;
    reset();
    focus = nullptr;
    KillTimer(panel, ReleaseTimer);
    overlay.clear();
  }
  wcscpy_s(tray.szTip, live ? L"Prism · 窗口特效已开启"
                            : L"Prism · 窗口特效已关闭");
  Shell_NotifyIcon(NIM_MODIFY, &tray);
  redrawStatus();
}
