#pragma once
#include <wincodec.h>
#pragma comment(lib, "windowscodecs.lib")
// Only load the five source textures when the effect is used.
inline void loadEmitterTextures(ID3D11Device *dev, ID3D11DeviceContext *ctx,
                                ID3D11ShaderResourceView **view) {
  ComPtr<IWICImagingFactory> factory;
  check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(&factory)));
  constexpr int edge = 224;
  D3D11_TEXTURE2D_DESC td = {edge,
                             edge,
                             0,
                             5,
                             DXGI_FORMAT_B8G8R8A8_UNORM,
                             {1, 0},
                             D3D11_USAGE_DEFAULT,
                             D3D11_BIND_SHADER_RESOURCE |
                                 D3D11_BIND_RENDER_TARGET,
                             0,
                             D3D11_RESOURCE_MISC_GENERATE_MIPS};
  ComPtr<ID3D11Texture2D> atlas;
  check(dev->CreateTexture2D(&td, nullptr, &atlas));
  atlas->GetDesc(&td);
  std::vector<BYTE> pixels(edge * edge * 4);
  for (int i = 0; i < 5; i++) {
    HRSRC id = FindResourceW(nullptr, MAKEINTRESOURCEW(101 + i), RT_RCDATA);
    if (!id)
      throw E_FAIL;
    auto data = (BYTE *)LockResource(LoadResource(nullptr, id));
    ComPtr<IWICStream> stream;
    check(factory->CreateStream(&stream));
    check(stream->InitializeFromMemory(data, SizeofResource(nullptr, id)));
    ComPtr<IWICBitmapDecoder> decoder;
    check(factory->CreateDecoderFromStream(
        stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &decoder));
    ComPtr<IWICBitmapFrameDecode> frame;
    check(decoder->GetFrame(0, &frame));
    ComPtr<IWICBitmapScaler> scaler;
    check(factory->CreateBitmapScaler(&scaler));
    check(scaler->Initialize(frame.Get(), edge, edge,
                             WICBitmapInterpolationModeFant));
    ComPtr<IWICBitmapSource> source;
    check(WICConvertBitmapSource(GUID_WICPixelFormat32bppBGRA, scaler.Get(),
                                 &source));
    check(source->CopyPixels(nullptr, edge * 4, UINT(pixels.size()),
                             pixels.data()));
    ctx->UpdateSubresource(atlas.Get(), i * td.MipLevels, nullptr,
                           pixels.data(), edge * 4, 0);
  }
  check(dev->CreateShaderResourceView(atlas.Get(), nullptr, view));
  ctx->GenerateMips(*view);
  ctx->PSSetShaderResources(2, 1, view);
}
