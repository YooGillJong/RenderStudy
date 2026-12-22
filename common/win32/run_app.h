#pragma once
#include <windows.h>
#include "app.h"
#include "study_info.h"     // CMake가 단계마다 만드는 STUDY_TITLE, STUDY_KEYS

// 창에 그리는 프로그램이 구현할 것. DX11과 소프트웨어 버전이 같은 루프를 쓴다.
struct IApp
{
    virtual ~IApp() = default;
    virtual void Init(HWND hwnd, const Options& options) = 0;
    virtual void Resize(int width, int height) = 0;
    virtual void Render(const FrameInput& in) = 0;            // 그리기만 (백버퍼까지)
    virtual bool Capture(const std::string& path) = 0;        // 백버퍼를 PPM으로 저장
    virtual void Present(bool vsync) = 0;
};

int RunApp(HINSTANCE instance, const wchar_t* title, const wchar_t* keys, IApp& app);

// 실패를 알리고 종료한다. 캡처 모드에서는 창 대신 표준 오류로 출력한다.
[[noreturn]] void Fatal(const std::wstring& message);
std::wstring FromUtf8(const std::string& s);
void Check(HRESULT hr, const wchar_t* what);
