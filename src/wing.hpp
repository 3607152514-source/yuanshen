#pragma once
#include <gdiplus.h>
#include <objidl.h>
#pragma comment(lib, "gdiplus.lib")

// Paint the right wing once, in local coordinates relative to the thorax.
// Its premultiplied mip chain is shared by the panel and desktop surfaces.
inline void createWing(ID3D11Device *device, ID3D11DeviceContext *ctx,
                       ID3D11ShaderResourceView **result) {
  using namespace Gdiplus;
  GdiplusStartupInput opts;
  ULONG_PTR token{};
  if (GdiplusStartup(&token, &opts, nullptr) != Ok)
    throw E_FAIL;
  struct Shutdown {
    ULONG_PTR id;
    ~Shutdown() { GdiplusShutdown(id); }
  } shutdown{token};
  constexpr int w = 256, h = 448;
  std::vector<DWORD> pixels(w * h);
  {
    Gdiplus::Bitmap canvas(w, h, w * 4, PixelFormat32bppPARGB,
                           (BYTE *)pixels.data());
    Graphics g(&canvas);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.ScaleTransform(2.f, 2.f);
    g.TranslateTransform(0.f, 112.f);
    Pen rim(Color(255, 110, 219, 255), 2.f), ink(Color(255, 19, 37, 103), 3.f),
        vein(Color(185, 22, 54, 133), 1.6f),
        light(Color(235, 202, 255, 255), 1.1f);
    SolidBrush pearl(Color(255, 222, 255, 255)),
        lagoon(Color(255, 65, 232, 255));
    // Lower wing with a scalloped margin and a long taper.
    GraphicsPath lower;
    lower.AddBezier(2, 0, 25, -6, 57, -3, 73, 3);
    lower.AddBezier(73, 3, 79, 14, 73, 23, 68, 26);
    lower.AddBezier(68, 26, 68, 36, 62, 41, 55, 42);
    lower.AddBezier(55, 42, 52, 48, 59, 66, 67, 82);
    lower.AddBezier(67, 82, 60, 86, 48, 57, 40, 54);
    lower.AddBezier(40, 54, 34, 62, 27, 59, 23, 54);
    lower.AddBezier(23, 54, 11, 57, 5, 35, 2, 0);
    lower.CloseFigure();
    LinearGradientBrush down(Point(4, 3), Point(46, 58),
                             Color(255, 128, 254, 255),
                             Color(255, 39, 46, 155));
    g.FillPath(&down, &lower);
    g.DrawPath(&ink, &lower);
    g.DrawPath(&rim, &lower);
    g.DrawBezier(&vein, 2, 2, 26, 4, 51, 11, 69, 23);
    g.DrawBezier(&vein, 2, 2, 24, 12, 46, 23, 55, 41);
    g.DrawBezier(&vein, 2, 2, 23, 21, 23, 32, 24, 54);
    g.DrawBezier(&light, 4, 3, 24, 14, 35, 40, 43, 48);
    for (auto pt : {Point(65, 16), Point(56, 31), Point(43, 41), Point(30, 50),
                    Point(19, 46)}) {
      g.FillEllipse(&lagoon, pt.X - 4, pt.Y - 4, 8, 8);
      g.FillEllipse(&pearl, pt.X - 2, pt.Y - 2, 4, 4);
    }
    // Swept leading edge, curved tip, dark blue outer band.
    GraphicsPath upper;
    upper.AddBezier(1, -5, 27, -46, 68, -83, 113, -88);
    upper.AddBezier(113, -88, 122, -84, 103, -42, 102, -32);
    upper.AddBezier(102, -32, 97, -28, 99, -19, 91, -15);
    upper.AddBezier(91, -15, 88, -6, 82, -7, 78, 0);
    upper.AddBezier(78, 0, 70, 8, 38, 8, 1, 1);
    upper.CloseFigure();
    LinearGradientBrush blue(Point(19, 2), Point(101, -52),
                             Color(255, 154, 255, 255),
                             Color(255, 14, 40, 121));
    Color colors[] = {Color(255, 185, 255, 255), Color(255, 46, 222, 255),
                      Color(255, 56, 125, 255), Color(255, 23, 41, 113)};
    REAL positions[] = {0, .31f, .68f, 1};
    blue.SetInterpolationColors(colors, positions, 4);
    g.FillPath(&blue, &upper);
    g.DrawPath(&ink, &upper);
    g.DrawPath(&rim, &upper);
    g.DrawBezier(&vein, 3, 0, 40, -30, 76, -39, 110, -82);
    g.DrawBezier(&vein, 3, 0, 48, -19, 64, -18, 98, -33);
    g.DrawBezier(&vein, 3, 0, 50, -6, 70, -4, 88, -12);
    g.DrawBezier(&vein, 37, -16, 50, -19, 52, -32, 49, -43);
    g.DrawBezier(&light, 5, -5, 43, -47, 64, -63, 105, -83);
    g.DrawBezier(&light, 4, 0, 23, 0, 42, 3, 66, 1);
    for (auto pt : {Point(102, -73), Point(97, -61), Point(92, -48),
                    Point(85, -34), Point(78, -21), Point(70, -10)}) {
      g.FillEllipse(&lagoon, pt.X - 4, pt.Y - 5, 8, 10);
      g.FillEllipse(&pearl, pt.X - 2, pt.Y - 3, 5, 6);
    }
    if (g.GetLastStatus() != Ok)
      throw E_FAIL;
  }
  D3D11_TEXTURE2D_DESC desc = {w,
                               h,
                               0,
                               1,
                               DXGI_FORMAT_B8G8R8A8_UNORM,
                               {1, 0},
                               D3D11_USAGE_DEFAULT,
                               D3D11_BIND_SHADER_RESOURCE |
                                   D3D11_BIND_RENDER_TARGET,
                               0,
                               D3D11_RESOURCE_MISC_GENERATE_MIPS};
  ComPtr<ID3D11Texture2D> tex;
  check(device->CreateTexture2D(&desc, nullptr, &tex));
  ctx->UpdateSubresource(tex.Get(), 0, nullptr, pixels.data(), w * 4, 0);
  check(device->CreateShaderResourceView(tex.Get(), nullptr, result));
  ctx->GenerateMips(*result);
}
