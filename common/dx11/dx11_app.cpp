#include "dx11_app.h"
#include <cstdio>
#include <cstring>

void Dx11App::Init(HWND hwnd, const Options& options)
{
    RECT rc{};
    GetClientRect(hwnd, &rc);
    width = rc.right;
    height = rc.bottom;

    UINT flags = 0;
#if defined(_DEBUG)
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    auto create = [&](UINT f) {
        return D3D11CreateDevice(nullptr, options.warp ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, nullptr, f,
                                 &level, 1, D3D11_SDK_VERSION, device.ReleaseAndGetAddressOf(), nullptr,
                                 context.ReleaseAndGetAddressOf());
    };
    HRESULT hr = create(flags);
    if (hr == DXGI_ERROR_SDK_COMPONENT_MISSING) hr = create(flags & ~D3D11_CREATE_DEVICE_DEBUG);
    Check(hr, L"D3D11CreateDevice");

    ComPtr<IDXGIDevice> dxgi;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    Check(device.As(&dxgi), L"IDXGIDevice");
    Check(dxgi->GetAdapter(&adapter), L"GetAdapter");
    Check(adapter->GetParent(IID_PPV_ARGS(&factory)), L"IDXGIFactory2");

    DXGI_SWAP_CHAIN_DESC1 sd{};
    sd.Width = width;
    sd.Height = height;
    sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.SampleDesc = { 1, 0 };
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    Check(factory->CreateSwapChainForHwnd(device.Get(), hwnd, &sd, nullptr, nullptr, &swapChain_), L"CreateSwapChainForHwnd");
    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);

    capturing_ = !options.capture.empty();
    CreateTargets();
    Load();
}

ComPtr<ID3D11Texture2D> Dx11App::BackBuffer()
{
    ComPtr<ID3D11Texture2D> back;
    if (!capturing_)
    {
        Check(swapChain_->GetBuffer(0, IID_PPV_ARGS(&back)), L"GetBuffer");
        return back;
    }
    if (!offscreen_)
    {
        D3D11_TEXTURE2D_DESC t{};
        t.Width = width;
        t.Height = height;
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_R8G8B8A8_TYPELESS;
        t.SampleDesc = { 1, 0 };
        t.BindFlags = D3D11_BIND_RENDER_TARGET;
        Check(device->CreateTexture2D(&t, nullptr, &offscreen_), L"오프스크린 텍스처 생성");
    }
    return offscreen_;
}

void Dx11App::CreateTargets()
{
    ComPtr<ID3D11Texture2D> back = BackBuffer();
    D3D11_RENDER_TARGET_VIEW_DESC d{};
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
    Check(device->CreateRenderTargetView(back.Get(), &d, &rtv), L"CreateRenderTargetView");

    // 같은 백버퍼를 "sRGB로 쓰는" 두 번째 뷰. flip 모델은 스왑체인 포맷에 _SRGB를 허용하지 않아 뷰로 만든다.
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    Check(device->CreateRenderTargetView(back.Get(), &d, &rtvSrgb), L"CreateRenderTargetView (sRGB)");
    if (useDepth_) CreateDepth();
}

void Dx11App::CreateDepth()
{
    D3D11_TEXTURE2D_DESC t{};
    t.Width = width;
    t.Height = height;
    t.MipLevels = t.ArraySize = 1;
    t.Format = DXGI_FORMAT_D32_FLOAT;
    t.SampleDesc = { 1, 0 };
    t.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    ComPtr<ID3D11Texture2D> tex;
    Check(device->CreateTexture2D(&t, nullptr, &tex), L"깊이 텍스처 생성");
    Check(device->CreateDepthStencilView(tex.Get(), nullptr, dsv.ReleaseAndGetAddressOf()), L"DSV 생성");
}

void Dx11App::Resize(int w, int h)
{
    if (!swapChain_ || (w == width && h == height)) return;
    context->OMSetRenderTargets(0, nullptr, nullptr);
    rtv.Reset();
    rtvSrgb.Reset();
    dsv.Reset();
    Check(swapChain_->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0), L"ResizeBuffers");
    width = w;
    height = h;
    CreateTargets();
    OnResize();
}

void Dx11App::Present(bool vsync)
{
    const HRESULT hr = swapChain_->Present(vsync ? 1 : 0, 0);
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
        Check(device->GetDeviceRemovedReason(), L"Present (디바이스 제거됨)");
}

void Dx11App::BeginBackBuffer(const float color[4], bool srgb)
{
    ID3D11RenderTargetView* target = srgb ? rtvSrgb.Get() : rtv.Get();
    context->ClearRenderTargetView(target, color);
    if (dsv) context->ClearDepthStencilView(dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    context->OMSetRenderTargets(1, &target, dsv.Get());
    const D3D11_VIEWPORT vp{ 0, 0, float(width), float(height), 0, 1 };
    context->RSSetViewports(1, &vp);
}

ComPtr<ID3DBlob> Dx11App::Compile(const wchar_t* file, const char* entry, const char* profile, const char* define)
{
    wchar_t exe[1024];
    GetModuleFileNameW(nullptr, exe, 1024);
    std::wstring path(exe);
    path = path.substr(0, path.find_last_of(L"\\/") + 1) + L"shaders\\" + file;

    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_WARNINGS_ARE_ERRORS;
#if defined(_DEBUG)
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif
    const D3D_SHADER_MACRO macros[] = { { define, "1" }, { nullptr, nullptr } };
    ComPtr<ID3DBlob> code, errors;
    const HRESULT hr = D3DCompileFromFile(path.c_str(), define ? macros : nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                          entry, profile, flags, 0, &code, &errors);
    if (FAILED(hr) && errors)       // 문법 오류면 컴파일러 메시지를 그대로 보여준다
    {
        const char* text = static_cast<const char*>(errors->GetBufferPointer());
        Fatal(L"셰이더 컴파일 실패: " + path + L"\n" + std::wstring(text, text + std::strlen(text)));
    }
    Check(hr, (L"셰이더 파일 열기 " + path).c_str());
    return code;
}

ComPtr<ID3D11VertexShader> Dx11App::MakeVS(ID3DBlob* code)
{
    ComPtr<ID3D11VertexShader> s;
    Check(device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &s), L"CreateVertexShader");
    return s;
}
ComPtr<ID3D11PixelShader> Dx11App::MakePS(ID3DBlob* code)
{
    ComPtr<ID3D11PixelShader> s;
    Check(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &s), L"CreatePixelShader");
    return s;
}

ComPtr<ID3D11Buffer> Dx11App::MakeBuffer(const void* data, size_t bytes, UINT bindFlags)
{
    D3D11_BUFFER_DESC d{};
    d.ByteWidth = UINT(bytes);
    d.Usage = D3D11_USAGE_IMMUTABLE;
    d.BindFlags = bindFlags;
    const D3D11_SUBRESOURCE_DATA init{ data, 0, 0 };
    ComPtr<ID3D11Buffer> b;
    Check(device->CreateBuffer(&d, &init, &b), L"CreateBuffer");
    return b;
}
ComPtr<ID3D11Buffer> Dx11App::MakeConstantBuffer(size_t bytes)
{
    D3D11_BUFFER_DESC d{};
    d.ByteWidth = UINT((bytes + 15) / 16 * 16);     // 16바이트 배수여야 한다
    d.Usage = D3D11_USAGE_DYNAMIC;
    d.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ComPtr<ID3D11Buffer> b;
    Check(device->CreateBuffer(&d, nullptr, &b), L"상수 버퍼 생성");
    return b;
}
void Dx11App::UpdateBuffer(ID3D11Buffer* buffer, const void* data, size_t bytes)
{
    D3D11_MAPPED_SUBRESOURCE m{};
    Check(context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m), L"Map");
    std::memcpy(m.pData, data, bytes);
    context->Unmap(buffer, 0);
}
ComPtr<ID3D11RasterizerState> Dx11App::MakeRasterizer(D3D11_FILL_MODE fill, D3D11_CULL_MODE cull, bool frontCCW)
{
    D3D11_RASTERIZER_DESC d{};
    d.FillMode = fill;
    d.CullMode = cull;
    d.FrontCounterClockwise = frontCCW;
    d.DepthClipEnable = TRUE;
    ComPtr<ID3D11RasterizerState> s;
    Check(device->CreateRasterizerState(&d, &s), L"CreateRasterizerState");
    return s;
}

bool Dx11App::Capture(const std::string& path)
{
    // GPU 텍스처는 CPU가 바로 읽을 수 없다. STAGING 텍스처로 복사한 뒤 Map한다.
    ComPtr<ID3D11Texture2D> back = BackBuffer(), staging;
    D3D11_TEXTURE2D_DESC d{};
    back->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING;
    d.BindFlags = 0;
    d.MiscFlags = 0;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    Check(device->CreateTexture2D(&d, nullptr, &staging), L"스테이징 텍스처 생성");
    context->CopyResource(staging.Get(), back.Get());

    D3D11_MAPPED_SUBRESOURCE m{};
    Check(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &m), L"Map (읽기)");
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    std::fprintf(f, "P6\n%u %u\n255\n", d.Width, d.Height);
    for (UINT y = 0; y < d.Height; ++y)
    {
        const auto* row = static_cast<const unsigned char*>(m.pData) + size_t(y) * m.RowPitch;
        for (UINT x = 0; x < d.Width; ++x) std::fwrite(row + x * 4, 1, 3, f);
    }
    context->Unmap(staging.Get(), 0);
    return std::fclose(f) == 0;
}
