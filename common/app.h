#pragma once
#include <algorithm>
#include <cstdlib>
#include <string>

// 한 프레임을 그릴 때 필요한 입력. 두 백엔드가 같은 구조체를 받는다.
struct FrameInput
{
    int    width = 1, height = 1;
    double time = 0;            // 시작 후 지난 시간(초). Space로 멈출 수 있다
    double dt = 0;              // 이전 프레임부터 지난 시간(초)
    int    digit = 0;           // 마지막으로 누른 숫자 키 (없으면 0)
    bool   toggle[128] = {};    // 'A'~'Z': 누를 때마다 켜짐/꺼짐 (실험 스위치)
    bool   held[256] = {};      // 지금 눌려 있는 키 (Win32 가상 키 코드)

    bool  On(char key) const { return toggle[static_cast<unsigned char>(key)]; }
    float Axis(int neg, int pos) const { return float(held[pos]) - float(held[neg]); }
    float Aspect() const { return float(width) / float(height); }
};
enum { KEY_LEFT = 0x25, KEY_UP = 0x26, KEY_RIGHT = 0x27, KEY_DOWN = 0x28 };

// 명령줄 옵션: 창을 조작하지 않고 특정 시각의 화면을 파일로 저장할 때 쓴다.
//   --capture out.ppm  --time 1.5  --keys RN  --size 640x360  --warp
struct Options
{
    std::string capture;
    std::string keys;           // 켜 둘 실험 스위치. 숫자도 가능
    double time = 1.0;
    int    width = 960, height = 540;
    bool   warp = false;        // DX11: GPU 대신 WARP(CPU) 사용
};

inline Options ParseOptions(int argc, char** argv)
{
    Options o;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        const bool hasValue = i + 1 < argc;
        if (a == "--capture" && hasValue)   o.capture = argv[++i];
        else if (a == "--keys" && hasValue) o.keys = argv[++i];
        else if (a == "--time" && hasValue) o.time = std::atof(argv[++i]);
        else if (a == "--warp")             o.warp = true;
        else if (a == "--size" && hasValue)
        {
            const std::string s = argv[++i];
            const size_t x = s.find('x');
            if (x != std::string::npos)
            {
                o.width = std::max(1, std::atoi(s.substr(0, x).c_str()));
                o.height = std::max(1, std::atoi(s.substr(x + 1).c_str()));
            }
        }
    }
    return o;
}

inline void ApplyKeys(FrameInput& in, const std::string& keys)
{
    for (char c : keys)
    {
        if (c >= '0' && c <= '9')      in.digit = c - '0';
        else if (c >= 'A' && c <= 'Z') in.toggle[static_cast<int>(c)] ^= true;
    }
}
