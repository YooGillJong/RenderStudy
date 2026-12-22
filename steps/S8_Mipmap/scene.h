#pragma once
#include <vector>
#include "camera.h"

struct Vertex
{
    Vec3 pos;
    Vec2 uv;     // 텍스처의 어디를 붙일지. (0,0) = 왼쪽 위, (1,1) = 오른쪽 아래
};
struct MeshData
{
    std::vector<Vertex>   vertices;
    std::vector<uint32_t> indices;
};

// uv가 -repeat/2 ~ +repeat/2: 1을 넘으면 주소 모드(반복 / 늘이기)가 결과를 정한다
inline MeshData MakeFloor(float half, float y, float repeat)
{
    const float r = repeat * 0.5f;
    return { { { { -half, y, half }, { -r, -r } }, { { half, y, half }, { r, -r } }, { { half, y, -half }, { r, r } }, { { -half, y, -half }, { -r, r } } },
             { 0, 1, 2, 0, 2, 3 } };
}

// 이미지 파일 대신 코드로 만든 64x64 텍스처. 방향을 알 수 있게 왼쪽 위에 F를 그렸다.
struct Image
{
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;     // 텍셀당 4바이트, sRGB로 저장 (일반 이미지 파일과 같다)
};
inline Image MakeTexture()
{
    Image img{ 64, 64, std::vector<uint8_t>(64 * 64 * 4) };
    const char* letter[5] = { "####", "#   ", "### ", "#   ", "#   " };
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
        {
            const bool light = ((x / 8) + (y / 8)) % 2 == 0;
            uint8_t c[3] = { uint8_t(light ? 225 : 60 + x), uint8_t(light ? 215 : 90), uint8_t(light ? 200 : 60 + y) };
            const int lx = (x - 8) / 5, ly = (y - 6) / 5;
            if (x >= 8 && y >= 6 && lx < 4 && ly < 5 && letter[ly][lx] == '#') { c[0] = 235; c[1] = 70; c[2] = 60; }
            uint8_t* p = &img.rgba[(size_t(y) * 64 + x) * 4];
            p[0] = c[0]; p[1] = c[1]; p[2] = c[2]; p[3] = 255;
        }
    return img;
}


// [S8] 밉맵: 2x2 텍셀을 평균 내어 절반 크기를 만드는 일을 1x1까지 반복한다.
// 평균은 선형 값으로 내야 한다. sRGB 숫자를 그대로 평균하면 어두워진다.
inline std::vector<Image> MakeMips(const Image& base)
{
    std::vector<Image> mips{ base };
    while (mips.back().width > 1)
    {
        const Image& src = mips.back();
        Image dst{ src.width / 2, src.height / 2, {} };
        dst.rgba.resize(size_t(dst.width) * dst.height * 4, 255);
        for (int y = 0; y < dst.height; ++y)
            for (int x = 0; x < dst.width; ++x)
                for (int c = 0; c < 3; ++c)
                {
                    float sum = 0;
                    for (int k = 0; k < 4; ++k)
                        sum += SrgbToLinear(src.rgba[((size_t(y) * 2 + k / 2) * src.width + x * 2 + k % 2) * 4 + c] / 255.0f);
                    dst.rgba[(size_t(y) * dst.width + x) * 4 + c] = uint8_t(std::lround(LinearToSrgb(sum / 4) * 255));
                }
        mips.push_back(dst);
    }
    return mips;
}
// [실험 M] 레벨마다 다른 색으로 물들여, 어디서 몇 번 레벨을 읽는지 눈으로 본다
inline std::vector<Image> TintMips(std::vector<Image> mips)
{
    const uint8_t tint[7][3] = { { 255, 255, 255 }, { 255, 90, 90 }, { 255, 190, 60 }, { 90, 220, 90 }, { 70, 190, 255 }, { 110, 110, 255 }, { 230, 100, 230 } };
    for (size_t level = 1; level < mips.size(); ++level)
        for (size_t i = 0; i < mips[level].rgba.size(); ++i)
            if (i % 4 != 3) mips[level].rgba[i] = uint8_t((mips[level].rgba[i] + tint[level % 7][i % 4] * 2) / 3);
    return mips;
}

enum Filter { kPoint = 1, kBilinear = 2, kTrilinear = 3, kAnisotropic = 4 };

struct Scene
{
    MeshData floor = MakeFloor(24.0f, 0, 24);    // 지평선까지 이어지는 바닥
    std::vector<Image> mips = MakeMips(MakeTexture()), tinted = TintMips(mips);
    OrbitCamera camera;

    Scene() { camera.pitch = 0.22f; camera.dist = 5.0f; }
    Mat4 Update(const FrameInput& in)
    {
        camera.Update(in);
        camera.target = { 0, 0.3f, std::fmod(float(in.time) * 0.5f, 2.0f) };   // 천천히 전진: 반짝임이 잘 보인다
        return camera.ViewProj(in);
    }
    static int FilterMode(const FrameInput& in) { return in.digit >= 1 && in.digit <= 4 ? in.digit : int(kTrilinear); }
};
