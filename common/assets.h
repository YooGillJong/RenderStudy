#pragma once
#include <filesystem>
#include <string>
#if defined(_WIN32)
#include <windows.h>
#endif

// 실행 파일 옆 assets/ 폴더의 파일 경로. 작업 디렉터리와 무관하다.
inline std::filesystem::path AssetPath(const std::string& name)
{
    std::filesystem::path dir;
#if defined(_WIN32)
    wchar_t exe[1024];
    GetModuleFileNameW(nullptr, exe, 1024);
    dir = std::filesystem::path(exe).parent_path();
#else
    std::error_code error;
    dir = std::filesystem::read_symlink("/proc/self/exe", error).parent_path();   // Linux. 실패하면 현재 폴더
#endif
    return dir / "assets" / name;
}
