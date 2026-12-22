// 소프트웨어 렌더러의 창 출력. S0의 StretchDIBits Present를 공통 루프에 연결한 것.
#include "framebuffer.h"
#include "win32/run_app.h"

namespace
{
struct SoftwareApp final : IApp
{
    HWND hwnd = nullptr;
    Framebuffer fb;

    void Init(HWND h, const Options&) override
    {
        hwnd = h;
        RECT rc{};
        GetClientRect(h, &rc);
        fb.Resize(rc.right, rc.bottom);
        Load();
    }
    void Resize(int w, int h) override { fb.Resize(w, h); }
    void Render(const FrameInput& in) override { ::Render(fb, in); }
    bool Capture(const std::string& path) override { return SavePPM(fb, path); }
    void Present(bool) override
    {
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = fb.width;
        bi.bmiHeader.biHeight = -fb.height;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        HDC dc = GetDC(hwnd);
        StretchDIBits(dc, 0, 0, fb.width, fb.height, 0, 0, fb.width, fb.height, fb.pixels.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
        ReleaseDC(hwnd, dc);
    }
};
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    SoftwareApp app;
    return RunApp(instance, L"" STUDY_TITLE " Software", L"" STUDY_KEYS, app);
}
