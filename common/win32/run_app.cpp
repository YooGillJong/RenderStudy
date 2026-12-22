// S0에서 만든 창 + 메시지 루프를 재사용할 수 있게 정리한 것.
#include "run_app.h"
#include <cstdio>
#include <cwchar>
#include <vector>

namespace
{
IApp*      g_app = nullptr;
FrameInput g_in;
bool       g_minimized = false, g_vsync = true, g_paused = false, g_batch = false;

std::string Utf8(const std::wstring& w)
{
    std::string s(WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), int(s.size()), nullptr, nullptr);
    return s;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_SIZE:
        g_minimized = wParam == SIZE_MINIMIZED || LOWORD(lParam) == 0 || HIWORD(lParam) == 0;
        if (!g_minimized && g_app)
        {
            g_in.width = LOWORD(lParam);
            g_in.height = HIWORD(lParam);
            g_app->Resize(g_in.width, g_in.height);
        }
        return 0;
    case WM_KEYDOWN:
        g_in.held[wParam & 0xFF] = true;
        if (lParam & (1 << 30)) return 0;      // 누르고 있을 때의 자동 반복은 무시
        if (wParam == VK_ESCAPE)               DestroyWindow(hwnd);
        else if (wParam == VK_SPACE)           g_paused = !g_paused;
        else if (wParam == 'V')                g_vsync = !g_vsync;
        else if (wParam < 128)                 ApplyKeys(g_in, std::string(1, char(wParam)));
        return 0;
    case WM_KEYUP:
        g_in.held[wParam & 0xFF] = false;
        return 0;
    case WM_KILLFOCUS:                         // 창을 벗어나면 "눌린 키"가 남지 않게 지운다
        for (bool& h : g_in.held) h = false;
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
} // namespace

std::wstring FromUtf8(const std::string& s)
{
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size()));
    return w;
}

void Fatal(const std::wstring& message)
{
    OutputDebugStringW((message + L"\n").c_str());
    if (g_batch) std::fprintf(stderr, "%s\n", Utf8(message).c_str());
    else         MessageBoxW(nullptr, message.c_str(), L"RenderStudy", MB_OK | MB_ICONERROR);
    ExitProcess(1);
}

void Check(HRESULT hr, const wchar_t* what)
{
    if (SUCCEEDED(hr)) return;
    wchar_t code[64];
    std::swprintf(code, 64, L"\nHRESULT = 0x%08X", static_cast<unsigned>(hr));
    Fatal(std::wstring(what) + L" 실패" + code);
}

int RunApp(HINSTANCE instance, const wchar_t* title, const wchar_t* keys, IApp& app)
{
    // 유니코드 진입점(wWinMain)에서는 __wargv만 채워진다
    std::vector<std::string> args;
    std::vector<char*> argv;
    for (int i = 0; i < __argc; ++i) args.push_back(Utf8(__wargv[i]));
    for (std::string& a : args) argv.push_back(a.data());
    const Options options = ParseOptions(__argc, argv.data());
    g_batch = !options.capture.empty();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"RenderStudy";
    RegisterClassExW(&wc);

    const DWORD style = g_batch ? WS_POPUP : WS_OVERLAPPEDWINDOW;
    RECT rc{ 0, 0, options.width, options.height };
    AdjustWindowRect(&rc, style, FALSE);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, title, style, g_batch ? 0 : CW_USEDEFAULT, 0,
                                rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, instance, nullptr);
    if (!hwnd) Check(HRESULT_FROM_WIN32(GetLastError()), L"CreateWindowEx");

    GetClientRect(hwnd, &rc);
    g_in.width = rc.right;
    g_in.height = rc.bottom;
    ApplyKeys(g_in, options.keys);
    app.Init(hwnd, options);

    if (g_batch)    // 한 장만 그려 저장하고 끝낸다
    {
        g_in.time = options.time;
        app.Render(g_in);
        if (!app.Capture(options.capture)) Fatal(L"캡처 저장 실패");
        return 0;
    }
    g_app = &app;
    ShowWindow(hwnd, SW_SHOW);

    LARGE_INTEGER freq, prev, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);
    double elapsed = 0;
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
        if (g_minimized) { Sleep(16); continue; }

        QueryPerformanceCounter(&now);
        const double real = double(now.QuadPart - prev.QuadPart) / double(freq.QuadPart);
        prev = now;
        g_in.dt = std::min(real, 0.1);          // 창을 끌다 놓았을 때 한 번에 튀지 않게 제한
        if (!g_paused) g_in.time += g_in.dt;

        app.Render(g_in);
        app.Present(g_vsync);

        ++frames;
        elapsed += real;
        if (elapsed >= 0.5)
        {
            wchar_t text[256];
            std::swprintf(text, 256, L"%ls | %.1f ms (%.0f FPS) | %ls", title, elapsed / frames * 1000, frames / elapsed, keys);
            SetWindowTextW(hwnd, text);
            elapsed = 0;
            frames = 0;
        }
    }
    g_app = nullptr;
    return int(msg.wParam);
}
