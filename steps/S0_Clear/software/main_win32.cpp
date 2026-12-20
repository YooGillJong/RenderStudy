// S0 · 창과 화면 지우기 (소프트웨어 렌더러, Windows 창 출력)
//
// DX11 버전과 같은 구조를 GPU 없이 만든다.
//   백버퍼 = Framebuffer(픽셀 배열)
//   Clear  = 배열을 한 색으로 채우기
//   Present = StretchDIBits로 배열을 창에 복사
//
// 조작: Esc = 종료

#include <windows.h>
#include <cstdio>
#include <cwchar>

#include "ClearColor.h"
#include "Framebuffer.h"

namespace
{
HWND        g_hwnd = nullptr;
Framebuffer g_fb;
bool        g_minimized = false;

void Present(HWND hwnd, const Framebuffer& fb)
{
    BITMAPINFO bi{};
    bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth       = fb.width;
    bi.bmiHeader.biHeight      = -fb.height;   // 음수 = 위에서 아래로 (배열의 0행이 화면 맨 위)
    bi.bmiHeader.biPlanes      = 1;
    bi.bmiHeader.biBitCount    = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    HDC dc = GetDC(hwnd);
    // 원본(배열) 크기 → 대상(창) 크기. 둘이 다르면 늘려서 그린다.
    StretchDIBits(dc, 0, 0, rc.right, rc.bottom, 0, 0, fb.width, fb.height,
                  fb.pixels.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
    ReleaseDC(hwnd, dc);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_SIZE:
        g_minimized = (wParam == SIZE_MINIMIZED);
        if (!g_minimized && LOWORD(lParam) > 0 && HIWORD(lParam) > 0)
            g_fb.Resize(LOWORD(lParam), HIWORD(lParam));   // [실험 1] 이 줄을 주석 처리하고 창 크기를 바꿔 보세요
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    const int width = 1280, height = 720;
    g_fb.Resize(width, height);

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = instance;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"S0_Software";
    RegisterClassExW(&wc);

    RECT rc{ 0, 0, width, height };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"S0 Software", WS_OVERLAPPEDWINDOW,
                             CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                             nullptr, nullptr, instance, nullptr);
    if (!g_hwnd)
        return 1;
    ShowWindow(g_hwnd, SW_SHOW);

    LARGE_INTEGER freq, start, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);
    double lastTitle = 0.0;
    int frames = 0;

    MSG msg{};
    while (msg.message != WM_QUIT)
    {
        if (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            continue;
        }
        if (g_minimized)
        {
            Sleep(16);
            continue;
        }

        QueryPerformanceCounter(&now);
        const double seconds = static_cast<double>(now.QuadPart - start.QuadPart) / freq.QuadPart;

        const Rgba c = ClearColorAt(seconds);
        g_fb.Clear(PackColor(c.r, c.g, c.b, c.a));   // DX11: ClearRenderTargetView
        Present(g_hwnd, g_fb);                       // DX11: Present

        ++frames;
        if (seconds - lastTitle >= 0.5)
        {
            wchar_t title[128];
            // 소프트웨어 렌더러에는 VSync가 없다. 그래서 CPU가 할 수 있는 만큼 빠르게 돈다.
            std::swprintf(title, 128, L"S0 Software · 배열 %dx%d · %.0f FPS",
                          g_fb.width, g_fb.height, frames / (seconds - lastTitle));
            SetWindowTextW(g_hwnd, title);
            lastTitle = seconds;
            frames = 0;
        }
    }
    return static_cast<int>(msg.wParam);
}
