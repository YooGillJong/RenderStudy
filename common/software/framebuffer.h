#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "app.h"
#include "math3d.h"

// S0에서 만든 프레임버퍼를 그대로 가져와 S1 이후 단계가 함께 쓴다.
//
// 픽셀 형식: 32비트 0xAARRGGBB
//   리틀 엔디언 메모리에서는 B, G, R, A 바이트 순서가 되어 Win32 DIB(32bpp)와 그대로 호환된다.
//   (DX11 스왑체인의 R8G8B8A8_UNORM은 메모리 순서가 R, G, B, A라서 다르다. 같은 색, 다른 배치)

struct Framebuffer
{
    int width = 0;
    int height = 0;
    std::vector<uint32_t> pixels;   // 행 우선: (x, y) → pixels[y * width + x]

    void Resize(int w, int h)
    {
        width = std::max(w, 0);
        height = std::max(h, 0);
        pixels.assign(static_cast<size_t>(width) * height, 0u);
    }

    // DX11의 ClearRenderTargetView에 해당
    void Clear(uint32_t color) { std::fill(pixels.begin(), pixels.end(), color); }

    uint32_t& At(int x, int y) { return pixels[static_cast<size_t>(y) * width + x]; }
    uint32_t  At(int x, int y) const { return pixels[static_cast<size_t>(y) * width + x]; }
};

// 0~1 실수 색 → 8비트 정수. DX11 UNORM 변환과 같은 규칙(반올림)을 쓴다.
inline uint8_t ToUnorm8(float v)
{
    v = std::clamp(v, 0.0f, 1.0f);
    return static_cast<uint8_t>(std::lround(v * 255.0f));
}

inline uint32_t PackColor(float r, float g, float b, float a = 1.0f)
{
    return (uint32_t(ToUnorm8(a)) << 24) | (uint32_t(ToUnorm8(r)) << 16) |
           (uint32_t(ToUnorm8(g)) << 8)  |  uint32_t(ToUnorm8(b));
}

// 선형 색 → sRGB → 32비트. DX11에서 _SRGB 렌더 타겟에 쓰는 것과 같다 (S7부터 사용).
// 픽셀마다 pow를 부르면 느려서 표를 만들어 쓴다.
inline uint32_t EncodeSrgb(Vec3 c)
{
    static const std::vector<uint8_t> table = [] {
        std::vector<uint8_t> t(8193);
        for (size_t i = 0; i < t.size(); ++i) t[i] = ToUnorm8(LinearToSrgb(float(i) / 8192.0f));
        return t;
    }();
    auto look = [](float v) { return uint32_t(table[size_t(Saturate(v) * 8192.0f + 0.5f)]); };
    return 0xFF000000u | (look(c.x) << 16) | (look(c.y) << 8) | look(c.z);
}

// 결과 확인용: 바이너리 PPM(P6)으로 저장
bool SavePPM(const Framebuffer& fb, const std::string& path);

// 각 단계의 software/render.cpp가 구현하는 함수 두 개
void Load();
void Render(Framebuffer& fb, const FrameInput& in);
