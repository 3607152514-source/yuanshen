#include <algorithm>
#include <cstdio>
#include <d3d11.h>
#include <dwmapi.h>
#include <dxgi1_2.h>
#include <pdh.h>
#include <psapi.h>
#include <string>
#include <vector>
#include <windows.h>
#include <wrl/client.h>
using namespace Microsoft::WRL;
#define CHECK(x)                                                               \
  if (FAILED(x)) {                                                             \
    printf("error line %d\n", __LINE__);                                       \
    return 2;                                                                  \
  }
double stamp() {
  LARGE_INTEGER n, f;
  QueryPerformanceCounter(&n);
  QueryPerformanceFrequency(&f);
  return double(n.QuadPart) / f.QuadPart;
}
double cpu(HANDLE p) {
  FILETIME a, b, c, d;
  GetProcessTimes(p, &a, &b, &c, &d);
  return (double(c.dwLowDateTime) + d.dwLowDateTime +
          4294967296. * (double(c.dwHighDateTime) + d.dwHighDateTime)) /
         1e4;
}
int main(int argc, char **argv) {
  if (argc < 3)
    return 1;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  DWORD pid = atoi(argv[1]);
  auto p = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
  HWND wnd = (HWND)_strtoui64(argv[2], nullptr, 10);
  if (!p || !IsWindow(wnd))
    return 2;
  bool idle = argc > 3 && argv[3][0] == 'i';
  bool native = argc > 3 && argv[3][0] == 'n';
  RECT r{};
  DwmGetWindowAttribute(wnd, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r);
  ComPtr<ID3D11Device> dev;
  ComPtr<ID3D11DeviceContext> ctx;
  ComPtr<IDXGIOutputDuplication> dup;
  ComPtr<ID3D11Texture2D> buf;
  int x = 0, y = 0;
  if (!idle) {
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
    CHECK(oo->DuplicateOutput(dev.Get(), &dup));
    DXGI_OUTPUT_DESC dd;
    o->GetDesc(&dd);
    x = r.left + (r.right - r.left) * (native ? 61 : 70) / 100 - 450 -
        dd.DesktopCoordinates.left;
    y = r.top + (r.bottom - r.top) * 46 / 100 - 288 - dd.DesktopCoordinates.top;
    if (x < 0 || y < 0 ||
        x + 900 > dd.DesktopCoordinates.right - dd.DesktopCoordinates.left ||
        y + 576 > dd.DesktopCoordinates.bottom - dd.DesktopCoordinates.top)
      return 4;
    D3D11_TEXTURE2D_DESC d = {900,
                              576,
                              1,
                              1,
                              DXGI_FORMAT_B8G8R8A8_UNORM,
                              {1, 0},
                              D3D11_USAGE_STAGING,
                              0,
                              D3D11_CPU_ACCESS_READ,
                              0};
    CHECK(dev->CreateTexture2D(&d, 0, &buf));
  }
  PDH_HQUERY q;
  PDH_HCOUNTER gc;
  PdhOpenQueryW(0, 0, &q);
  bool gpu = !PdhAddEnglishCounterW(
      q, L"\\GPU Engine(*)\\Utilization Percentage", 0, &gc);
  if (gpu)
    PdhCollectQueryData(q);
  double gsum = 0;
  int samples = 0;
  SYSTEM_INFO sys;
  GetSystemInfo(&sys);
  LARGE_INTEGER f;
  QueryPerformanceFrequency(&f);
  std::vector<double> frames;
  unsigned prev = 0;
  int missed = 0;
  double start = stamp(), c = cpu(p), next = start + 1;
  while (stamp() - start < 10) {
    if (stamp() > next && gpu) {
      PdhCollectQueryData(q);
      DWORD bytes = 0, count = 0;
      PdhGetFormattedCounterArrayW(gc, PDH_FMT_DOUBLE, &bytes, &count, 0);
      std::vector<BYTE> tmp(bytes);
      auto item = (PDH_FMT_COUNTERVALUE_ITEM_W *)tmp.data();
      if (bytes && !PdhGetFormattedCounterArrayW(gc, PDH_FMT_DOUBLE, &bytes,
                                                 &count, item)) {
        auto prefix = L"pid_" + std::to_wstring(pid) + L"_";
        bool found = false;
        for (unsigned i = 0; i < count; i++)
          if (wcsstr(item[i].szName, prefix.c_str()) == item[i].szName &&
              wcsstr(item[i].szName, L"engtype_3D")) {
            gsum += item[i].FmtValue.doubleValue;
            found = true;
          }
        samples += found;
      }
      next += 1;
    }
    if (idle) {
      Sleep(40);
      continue;
    }
    DXGI_OUTDUPL_FRAME_INFO fi{};
    ComPtr<IDXGIResource> res;
    auto hr = dup->AcquireNextFrame(30, &fi, &res);
    if (hr == DXGI_ERROR_WAIT_TIMEOUT)
      continue;
    if (FAILED(hr))
      return 5;
    if (fi.LastPresentTime.QuadPart) {
      ComPtr<ID3D11Texture2D> src;
      res.As(&src);
      D3D11_BOX box = {(UINT)x, (UINT)y, 0, (UINT)x + 900, (UINT)y + 576, 1};
      ctx->CopySubresourceRegion(buf.Get(), 0, 0, 0, 0, src.Get(), 0, &box);
      D3D11_MAPPED_SUBRESOURCE m{};
      CHECK(ctx->Map(buf.Get(), 0, D3D11_MAP_READ, 0, &m));
      unsigned hash = 5381;
      for (int j = 0; j < 576; j += 6) {
        auto row = (unsigned *)((BYTE *)m.pData + j * m.RowPitch);
        for (int k = 0; k < 900; k += 6)
          hash = hash * 33 + row[k];
      }
      ctx->Unmap(buf.Get(), 0);
      if (hash != prev)
        frames.push_back(double(fi.LastPresentTime.QuadPart) * 1000 /
                         f.QuadPart);
      prev = hash;
      missed += std::max(0, int(fi.AccumulatedFrames) - 1);
    }
    dup->ReleaseFrame();
  }
  double ms = cpu(p) - c, dt = stamp() - start;
  PROCESS_MEMORY_COUNTERS_EX mem{};
  GetProcessMemoryInfo(p, (PROCESS_MEMORY_COUNTERS *)&mem, sizeof mem);
  printf("pid %lu size %ldx%ld minimized %d CPU %.3f%% WS %.1f private %.1f 3D "
         "%.3f%% samples %d time %.3f changes %zu accumulated %d\n",
         pid, r.right - r.left, r.bottom - r.top, IsIconic(wnd),
         ms / (10 * dt * sys.dwNumberOfProcessors),
         mem.WorkingSetSize / 1048576., mem.PrivateUsage / 1048576.,
         samples ? gsum / samples : -1, samples, dt, frames.size(), missed);
  for (auto v : frames)
    printf("%.2f ", v - frames.front());
  puts("");
  return 0;
}
