#pragma once
#include <vector>
#include "camera.h"

struct Vertex
{
    Vec3 pos;
    Vec2 uv;     // [S7] 텍스처의 어디를 붙일지. (0,0) = 왼쪽 위, (1,1) = 오른쪽 아래
};
struct MeshData
{
    std::vector<Vertex>   vertices;
    std::vector<uint32_t> indices;
};

inline MeshData MakeCube(float half)
{
    const Vec3 faces[6][2] = { { { 1, 0, 0 }, { 0, 1, 0 } }, { { -1, 0, 0 }, { 0, 1, 0 } }, { { 0, 1, 0 }, { 0, 0, 1 } },
                               { { 0, -1, 0 }, { 0, 0, 1 } }, { { 0, 0, 1 }, { 0, 1, 0 } }, { { 0, 0, -1 }, { 0, 1, 0 } } };
    MeshData m;
    for (const auto& f : faces)
    {
        const Vec3 n = f[0], u = f[1], r = Cross(n, u);
        const uint32_t base = uint32_t(m.vertices.size());
        m.vertices.push_back({ (n - r - u) * half, { 0, 1 } });
        m.vertices.push_back({ (n - r + u) * half, { 0, 0 } });
        m.vertices.push_back({ (n + r + u) * half, { 1, 0 } });
        m.vertices.push_back({ (n + r - u) * half, { 1, 1 } });
        for (uint32_t i : { 0u, 1u, 2u, 0u, 2u, 3u }) m.indices.push_back(base + i);
    }
    return m;
}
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

struct DrawItem
{
    int  mesh;
    Mat4 transform;
};

struct Scene
{
    std::vector<MeshData> meshes{ MakeFloor(2.5f, -0.9f, 4), MakeCube(0.7f) };
    Image texture = MakeTexture();
    OrbitCamera camera;

    std::vector<DrawItem> Update(const FrameInput& in)
    {
        camera.Update(in);
        const Mat4 viewProj = camera.ViewProj(in);
        return { { 0, viewProj }, { 1, RotateY(float(in.time) * 0.5f) * viewProj } };
    }
};
