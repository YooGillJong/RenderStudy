// S0 · 창과 화면 지우기 (DX11)
//
// 이 단계의 흐름
//   초기화 1회 : 창 → Device/Context/SwapChain → 백버퍼에서 RTV 생성
//   매 프레임  : ClearRenderTargetView(백버퍼에 "그리기") → Present(화면에 내보내기)
//   창 크기 변경: RTV 해제 → ResizeBuffers → RTV 재생성
//
// 조작: V = VSync 켜기/끄기 (제목 표시줄의 FPS 확인), Esc = 종료

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <cstdio>
#include <cwchar>

#include "ClearColor.h"

using Microsoft::WRL::ComPtr;

namespace
{
struct App
{
    HWND hwnd = nullptr;
    UINT width = 1280;
    UINT height = 720;
    bool minimized = false;
    bool vsync = true;

    ComPtr<ID3D11Device>           device;      // 리소스를 만드는 공장
    ComPtr<ID3D11DeviceContext>    context;     // 상태 설정 + 명령
    ComPtr<IDXGISwapChain1>        swapChain;   // 백버퍼 소유, 화면과 교체
    ComPtr<ID3D11RenderTargetView> rtv;         // 백버퍼를 "그릴 대상"으로 보는 뷰
};
App g;

void Check(HRESULT hr, const wchar_t* what)
{
    if (SUCCEEDED(hr))
        return;
    wchar_t msg[256];
    std::swprintf(msg, 256, L"%ls 실패\nHRESULT = 0x%08X", what, static_cast<unsigned>(hr));
    OutputDebugStringW(msg);
    MessageBoxW(g.hwnd, msg, L"S0 DX11", MB_OK | MB_ICONERROR);
    ExitProcess(1);
}

// ---------------------------------------------------------------- 초기화

void CreateDeviceAndSwapChain()
{
    UINT flags = 0;
#if defined(_DEBUG)
    flags |= D3D11_CREATE_DEVICE_DEBUG;   // API를 잘못 쓰면 VS 출력 창에 경고
#endif
    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0 };

    auto create = [&](UINT f) {
        return D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, f,
                                 levels, ARRAYSIZE(levels), D3D11_SDK_VERSION,
                                 g.device.ReleaseAndGetAddressOf(), nullptr,
                                 g.context.ReleaseAndGetAddressOf());
    };
    HRESULT hr = create(flags);
    if (hr == DXGI_ERROR_SDK_COMPONENT_MISSING && (flags & D3D11_CREATE_DEVICE_DEBUG))
    {
        // 디버그 레이어는 Windows 선택적 기능 "그래픽 도구(Graphics Tools)"가 있어야 동작한다
        OutputDebugStringW(L"[S0] 디버그 레이어 없음: 일반 디바이스로 계속합니다.\n");
        hr = create(flags & ~D3D11_CREATE_DEVICE_DEBUG);
    }
    Check(hr, L"D3D11CreateDevice");

    // 디바이스를 만든 어댑터(GPU)의 DXGI 팩토리에서 스왑체인을 만든다
    ComPtr<IDXGIDevice>   dxgiDevice;
    ComPtr<IDXGIAdapter>  adapter;
    ComPtr<IDXGIFactory2> factory;
    Check(g.device.As(&dxgiDevice), L"IDXGIDevice 조회");
    Check(dxgiDevice->GetAdapter(&adapter), L"GetAdapter");
    Check(adapter->GetParent(IID_PPV_ARGS(&factory)), L"IDXGIFactory2 조회");

    DXGI_SWAP_CHAIN_DESC1 sd{};
    sd.Width       = g.width;
    sd.Height      = g.height;
    sd.Format      = DXGI_FORMAT_R8G8B8A8_UNORM;    // 채널당 8비트, 0~1 실수로 다룸
    sd.SampleDesc  = { 1, 0 };                      // MSAA 없음
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;                             // 더블 버퍼링
    sd.SwapEffect  = DXGI_SWAP_EFFECT_FLIP_DISCARD; // 현대적인 flip 모델
    Check(factory->CreateSwapChainForHwnd(g.device.Get(), g.hwnd, &sd, nullptr, nullptr, &g.swapChain),
          L"CreateSwapChainForHwnd");
    factory->MakeWindowAssociation(g.hwnd, DXGI_MWA_NO_ALT_ENTER);
}

void CreateBackBufferRTV()
{
    // 백버퍼는 스왑체인이 가진 "텍스처". 거기에 그리려면 RTV(뷰)를 만들어야 한다.
    ComPtr<ID3D11Texture2D> backBuffer;
    Check(g.swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer)), L"GetBuffer");
    Check(g.device->CreateRenderTargetView(backBuffer.Get(), nullptr, &g.rtv), L"CreateRenderTargetView");
}

void Resize(UINT w, UINT h)
{
    if (!g.swapChain || w == 0 || h == 0 || (w == g.width && h == g.height))
        return;

    // 백버퍼를 참조하는 것이 하나라도 남아 있으면 ResizeBuffers가 실패한다
    g.context->OMSetRenderTargets(0, nullptr, nullptr);
    g.rtv.Reset();   // [실험 1] 이 줄을 주석 처리하고 창 크기를 바꿔 보세요

    Check(g.swapChain->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0), L"ResizeBuffers");
    g.width = w;
    g.height = h;
    CreateBackBufferRTV();
}

// ---------------------------------------------------------------- 프레임

void RenderFrame(double seconds)
{
    const Rgba c = ClearColorAt(seconds);
    const float color[4] = { c.r, c.g, c.b, c.a };

    // Clear는 RTV를 인자로 직접 받으므로 OMSetRenderTargets 없이도 동작한다.
    // (S1에서 Draw를 할 때부터 바인딩이 필요하다)
    g.context->ClearRenderTargetView(g.rtv.Get(), color);

    // 백버퍼 → 화면. 1이면 모니터 수직 동기를 1번 기다린다 (VSync)
    const HRESULT hr = g.swapChain->Present(g.vsync ? 1 : 0, 0);   // [실험 2] V 키로 비교
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
        Check(g.device->GetDeviceRemovedReason(), L"Present (디바이스 제거됨)");
}

void UpdateTitle(double fps)
{
    wchar_t title[128];
    std::swprintf(title, 128, L"S0 DX11 · %ux%u · %.0f FPS · VSync %ls (V)",
                  g.width, g.height, fps, g.vsync ? L"켜짐" : L"꺼짐");
    SetWindowTextW(g.hwnd, title);
}

// ---------------------------------------------------------------- 창

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_SIZE:
        g.minimized = (wParam == SIZE_MINIMIZED);   // 최소화되면 크기가 0x0이 된다
        if (!g.minimized)
            Resize(LOWORD(lParam), HIWORD(lParam));
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) DestroyWindow(hwnd);
        if (wParam == 'V')       g.vsync = !g.vsync;
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void CreateMainWindow(HINSTANCE instance)
{
    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = instance;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"S0_DX11";
    RegisterClassExW(&wc);

    // 바깥 테두리가 아니라 "그리는 영역(클라이언트)"이 width x height가 되도록 보정
    RECT rc{ 0, 0, static_cast<LONG>(g.width), static_cast<LONG>(g.height) };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g.hwnd = CreateWindowExW(0, wc.lpszClassName, L"S0 DX11", WS_OVERLAPPEDWINDOW,
                             CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                             nullptr, nullptr, instance, nullptr);
    if (!g.hwnd)
        Check(HRESULT_FROM_WIN32(GetLastError()), L"CreateWindowEx");
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    CreateMainWindow(instance);
    CreateDeviceAndSwapChain();
    CreateBackBufferRTV();
    ShowWindow(g.hwnd, SW_SHOW);

    LARGE_INTEGER freq, start, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);
    double lastTitle = 0.0;
    int frames = 0;

    MSG msg{};
    while (msg.message != WM_QUIT)
    {
        // 쌓인 메시지를 먼저 모두 처리하고, 남는 시간에 한 프레임을 그린다.
        // [실험 3] PeekMessageW(..., PM_REMOVE)를 GetMessageW(&msg, nullptr, 0, 0)로 바꿔 보세요
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            continue;
        }
        if (g.minimized)
        {
            Sleep(16);
            continue;
        }

        QueryPerformanceCounter(&now);
        const double seconds = static_cast<double>(now.QuadPart - start.QuadPart) / freq.QuadPart;
        RenderFrame(seconds);

        ++frames;
        if (seconds - lastTitle >= 0.5)
        {
            UpdateTitle(frames / (seconds - lastTitle));
            lastTitle = seconds;
            frames = 0;
        }
    }
    return static_cast<int>(msg.wParam);
}
