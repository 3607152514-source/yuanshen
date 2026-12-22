#define main ignored
#include "measure.cpp"
#undef main
bool done = false;
LRESULT CALLBACK testproc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_CLOSE) {
    ShowWindow(h, SW_HIDE);
    done = true;
    return 0;
  }
  if (m == WM_PAINT) {
    PAINTSTRUCT ps;
    HDC d = BeginPaint(h, &ps);
    RECT r;
    GetClientRect(h, &r);
    for (int j = 0; j < 12; j++) {
      auto b = CreateSolidBrush(RGB((j * 17) % 227, 128 + 10 * j, 200));
      RECT a = {r.right * j / 12, 0, r.right * (j + 1) / 12, r.bottom};
      FillRect(d, &a, b);
      DeleteObject(b);
    }
    SetTextColor(d, RGB(255, 255, 255));
    SetBkMode(d, TRANSPARENT);
    DrawText(d, L"PRISM    /    MOTION TEST    •    1000 × 600", -1, &r,
             DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    EndPaint(h, &ps);
    return 0;
  }
  return DefWindowProc(h, m, w, l);
}
int main(int argc, char **argv) {
  if (argc < 2)
    return 1;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  auto p = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE,
                       atoi(argv[1]));
  if (!p)
    return 3;
  HINSTANCE hi = GetModuleHandle(0);
  WNDCLASS wc{};
  wc.lpszClassName = L"PrismTest";
  wc.lpfnWndProc = testproc;
  wc.hInstance = hi;
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  RegisterClass(&wc);
  int x = GetSystemMetrics(SM_CXSCREEN) / 2,
      y = GetSystemMetrics(SM_CYSCREEN) / 2;
  auto back = CreateWindow(L"STATIC", L"", WS_POPUP | SS_BLACKRECT | WS_VISIBLE,
                           x - 610, y - 375, 1220, 750, 0, 0, hi, 0);
  auto h = CreateWindow(wc.lpszClassName, L"Motion Sample",
                        WS_OVERLAPPEDWINDOW | WS_VISIBLE, x - 500, y - 300,
                        1000, 600, 0, 0, hi, 0);
  ShowWindow(back, SW_SHOWNOACTIVATE);
  ShowWindow(h, SW_RESTORE);
  ShowWindow(h, SW_SHOW);
  SetForegroundWindow(h);
  ComPtr<ID3D11Device> dev;
  ComPtr<ID3D11DeviceContext> ctx;
  ComPtr<IDXGIOutputDuplication> dup;
  ComPtr<ID3D11Texture2D> buf;
  CHECK(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, 0, 0, nullptr, 0,
                          D3D11_SDK_VERSION, &dev, nullptr, &ctx));
  ComPtr<IDXGIDevice> gd;
  ComPtr<IDXGIAdapter> ad;
  ComPtr<IDXGIOutput> o;
  ComPtr<IDXGIOutput1> oo;
  dev.As(&gd);
  gd->GetAdapter(&ad);
  CHECK(ad->EnumOutputs(0, &o));
  o.As(&oo);
  bool useDX = argc > 2 && SUCCEEDED(oo->DuplicateOutput(dev.Get(), &dup));
  D3D11_TEXTURE2D_DESC d = {1120,
                            700,
                            1,
                            1,
                            DXGI_FORMAT_B8G8R8A8_UNORM,
                            {1, 0},
                            D3D11_USAGE_STAGING,
                            0,
                            D3D11_CPU_ACCESS_READ,
                            0};
  CHECK(dev->CreateTexture2D(&d, 0, &buf));
  LARGE_INTEGER f;
  QueryPerformanceFrequency(&f);
  double deadline = stamp() + 600;
  while (!done && stamp() < deadline) {
    MSG m;
    while (PeekMessage(&m, 0, 0, 0, PM_REMOVE)) {
      TranslateMessage(&m);
      DispatchMessage(&m);
    }
    if (done)
      break;
    DXGI_OUTDUPL_FRAME_INFO info{};
    ComPtr<IDXGIResource> tmp;
    if (!useDX) {
      Sleep(5);
      continue;
    }
    if (SUCCEEDED(dup->AcquireNextFrame(5, &info, &tmp)))
      dup->ReleaseFrame();
  }
  if (!done)
    return 1;
  double start = stamp(), c = cpu(p);
  unsigned prev = 0;
  if (!useDX) {
    HDC screen = GetDC(NULL), dest = CreateCompatibleDC(screen);
    BITMAPINFO bmi = {};
    bmi.bmiHeader = {40, 880, -52, 1, 32, BI_RGB};
    void *raw;
    HBITMAP bm = CreateDIBSection(dest, &bmi, DIB_RGB_COLORS, &raw, 0, 0);
    auto old = SelectObject(dest, bm);
    printf("GDI ");
    while (stamp() - start < .85) {
      BitBlt(dest, 0, 0, 880, 52, screen, x - 440, y - 26, SRCCOPY);
      GdiFlush();
      unsigned hash = 5381, lit = 0;
      for (int i = 0; i < 880 * 52; i += 3) {
        auto pixel = ((unsigned *)raw)[i];
        hash = hash * 33 + pixel;
        lit += ((int)(pixel & 255) - (int)((pixel >> 16) & 255)) > 40;
      }
      if (hash != prev)
        printf("%.2f:%u ", (stamp() - start) * 1000, lit);
      prev = hash;
      Sleep(3);
    }
    SelectObject(dest, old);
    DeleteObject(bm);
    DeleteDC(dest);
    ReleaseDC(NULL, screen);
  } else
    while (stamp() - start < .85) {
      DXGI_OUTDUPL_FRAME_INFO fi{};
      ComPtr<IDXGIResource> res;
      auto hr = dup->AcquireNextFrame(20, &fi, &res);
      if (hr == DXGI_ERROR_WAIT_TIMEOUT)
        continue;
      if (FAILED(hr))
        break;
      if (fi.LastPresentTime.QuadPart) {
        ComPtr<ID3D11Texture2D> src;
        res.As(&src);
        D3D11_BOX box = {(UINT)x - 560, (UINT)y - 350, 0,
                         (UINT)x + 560, (UINT)y + 350, 1};
        ctx->CopySubresourceRegion(buf.Get(), 0, 0, 0, 0, src.Get(), 0, &box);
        D3D11_MAPPED_SUBRESOURCE m{};
        CHECK(ctx->Map(buf.Get(), 0, D3D11_MAP_READ, 0, &m));
        unsigned hash = 5381, lit = 0;
        for (int j = 0; j < 700; j += 8) {
          auto row = (unsigned *)((BYTE *)m.pData + j * m.RowPitch);
          for (int k = 0; k < 1120; k += 8) {
            hash = hash * 33 + row[k];
            lit += ((row[k] >> 8) & 255) > 65;
          }
        }
        ctx->Unmap(buf.Get(), 0);
        if (hash != prev)
          printf("%.2f:%u ",
                 (fi.LastPresentTime.QuadPart / double(f.QuadPart) - start) *
                     1000,
                 lit);
        prev = hash;
      }
      dup->ReleaseFrame();
    }
  PROCESS_MEMORY_COUNTERS_EX mem{};
  GetProcessMemoryInfo(p, (PROCESS_MEMORY_COUNTERS *)&mem, sizeof mem);
  printf("\nCPU %.1f ms WS %.1f MiB\n", cpu(p) - c,
         mem.WorkingSetSize / 1048576.);
  DestroyWindow(h);
  DestroyWindow(back);
}
