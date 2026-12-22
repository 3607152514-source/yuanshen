#define wWinMain prismEntry
#include "main.cpp"
#undef wWinMain
#include <cstdio>
static void pump(int ms) {
  double until = now() + ms;
  do {
    MSG m;
    while (PeekMessage(&m, 0, 0, 0, PM_REMOVE)) {
      TranslateMessage(&m);
      DispatchMessage(&m);
    }
    Sleep(1);
  } while (now() < until);
}
int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR args, int) {
  bool flow=wcsstr(args,L"--flow")!=nullptr;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  gpu.init();
  HINSTANCE inst = GetModuleHandle(nullptr);
  WNDCLASS wc{};
  wc.lpszClassName = L"PrismTestHost";
  wc.lpfnWndProc = panelProc;
  wc.hInstance = inst;
  RegisterClass(&wc);
  panel =
      CreateWindow(wc.lpszClassName, L"", WS_POPUP, 0, 0, 5, 5, 0, 0, inst, 0);
  glass = CreateWindowEx(WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW |
                             WS_EX_NOACTIVATE | WS_EX_NOREDIRECTIONBITMAP,
                         L"STATIC", L"", WS_POPUP, 0, 0, 2, 2, 0, 0, inst, 0);
  wc.lpszClassName = L"Prism.Smoke.Window";
  wc.lpfnWndProc = DefWindowProc;
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  RegisterClass(&wc);
  HWND sample = CreateWindow(wc.lpszClassName, L"PRISM  /  LOCAL CAPTURE TEST",
                             WS_OVERLAPPEDWINDOW | WS_VISIBLE | SS_CENTER, 50,
                             50, 930, 550, 0, 0, inst, 0);
  FILE *stream{};
  fopen_s(&stream, flow?"flow-handoff.txt":"handoff-test.txt", "w");
  if (!stream)
    return 2;
  live = true;
  capture::worker.start(panel);
  int verified=0;
  for (int test = 0; test < (flow?3:4); test++) {
    reset();
    focus = nullptr;
    ShowWindow(sample, SW_RESTORE);
    ShowWindow(sample, SW_SHOW);
    SetForegroundWindow(sample);
    UpdateWindow(sample);
    double limit = now() + (flow?800:60000);
    while (GetForegroundWindow() != sample && now() < limit)
      pump(20);
    pump(100);
    selectedEffect = flow?(test==0?Genie:test==1?ReturnWave:PaperHome):(test == 1 ? Mirror : PaperPlane);
    useWgc = !flow && (test == 1);
    if(flow){
      if(GetForegroundWindow()!=sample)break;
      RECT client{};GetClientRect(sample,&client);
      auto dc=GetDC(sample);
      fill(dc,client,RGB(20,27,42));
      for(int j=0;j<8;j++)
        fill(dc,{100,83+j*43,450+(j*257)%310,98+j*43},j%2?mint:indigo,6);
      ReleaseDC(sample,dc);
    }
    updateFocus();
    if (focus != sample) {
      fprintf(stream, "test %d lost focus (foreground match %d, visible %d)\n",
              test, GetForegroundWindow() == sample, IsWindowVisible(sample));
      continue;
    }
    pump(120);
    bool mini=flow&&test!=1;
    RECT button=mini?minSpot:hotspot;
    POINT pt{midX(button),midY(button)};
    if(flow)inputEvent(false,false,0,&pt);else requestSnapshot(false, false);
    double t = now();
    while (!readyAt && now() - t < 600)
      pump(3);
    fprintf(stream, "case %d ready=%d mode=%s prepare=%.2fms ", test, !!readyAt,
            usedWgc ? "WGC" : "GDI", snapCost);
    if (test == 3) {
      intent = now() - 47;
      cover();
      fprintf(stream, "late discarded=%d\n",
              !active && !IsWindowVisible(glass));
      continue;
    }
    if(flow){
      if(!readyAt||candidate!=sample||GetForegroundWindow()!=sample)break;
      inputEvent(true,false,0,&pt);
      inputEvent(false,true,0,&pt);
    }else requestSnapshot(true, false);
    fprintf(stream, "behind=%d cover=%.2fms ", IsWindowVisible(glass),
            covered - intent);
    if (!flow && test == 2) {
      pump(355);
      fprintf(stream, "cancel clean=%d\n",
              !active && !IsWindowVisible(glass) && !candidate);
      continue;
    }
    if(mini){
      ShowWindow(sample,SW_MINIMIZE);
      pump(45);
    }else{
      ShowWindow(sample, SW_HIDE);
      winEvent(nullptr, EVENT_OBJECT_HIDE, sample, OBJID_WINDOW, 0, 0, 0);
      pump(4);
    }
    if(flow&&active&&minimizeIntent==mini&&(!mini||overlay.landing.span>0))verified++;
    fprintf(stream, "animated=%d\n", active);
    if (active)
      for (int i = 1; i <= 36; i++)
        overlay.render(i / 36.f, selectedEffect, body, true);
    fflush(stream);
  }
  live = false;
  reset();
  overlay.clear();
  DestroyWindow(sample);
  DestroyWindow(glass);
  DestroyWindow(panel);
  if(flow)fprintf(stream,"flow: %d of 3 handoffs verified\n",verified);
  fclose(stream);
  return flow&&verified!=3?1:0;
}

