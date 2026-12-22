// S8 · 텍셀 필터링과 밉맵 (소프트웨어)
// 새로 배우는 것: 샘플러 하드웨어가 하는 일 전부. Bilinear, LOD 계산, Trilinear, 비등방성
#include "rasterizer.h"
#include "scene.h"

namespace
{
struct Level { int width, height; std::vector<Vec3> texel; };   // 미리 선형 값으로 풀어 둔다
using Texture = std::vector<Level>;

Texture Decode(const std::vector<Image>& mips)
{
    Texture t;
    for (const Image& m : mips)
    {
        Level l{ m.width, m.height, {} };
        for (size_t i = 0; i < m.rgba.size(); i += 4)
            l.texel.push_back(SrgbToLinear(Vec3{ m.rgba[i] / 255.0f, m.rgba[i + 1] / 255.0f, m.rgba[i + 2] / 255.0f }));
        t.push_back(l);
    }
    return t;
}
Vec3 Texel(const Level& l, int x, int y)       // WRAP
{
    x = ((x % l.width) + l.width) % l.width;
    y = ((y % l.height) + l.height) % l.height;
    return l.texel[size_t(y) * l.width + x];
}

Vec3 SamplePoint(const Level& l, Vec2 uv)
{
    return Texel(l, int(std::floor(uv.x * l.width)), int(std::floor(uv.y * l.height)));
}

// 가장 가까운 텍셀 4개를 거리 비율로 섞는다. 텍셀의 중심이 정수 + 0.5에 있어서 0.5를 뺀다
Vec3 SampleBilinear(const Level& l, Vec2 uv)
{
    const float x = uv.x * l.width - 0.5f, y = uv.y * l.height - 0.5f;
    const int ix = int(std::floor(x)), iy = int(std::floor(y));
    const float fx = x - ix, fy = y - iy;
    return Lerp(Lerp(Texel(l, ix, iy), Texel(l, ix + 1, iy), fx),
                Lerp(Texel(l, ix, iy + 1), Texel(l, ix + 1, iy + 1), fx), fy);
}

// lod = 2.3이면 레벨 2와 3을 각각 Bilinear로 읽어 0.3 비율로 섞는다
Vec3 SampleTrilinear(const Texture& t, Vec2 uv, float lod)
{
    lod = std::clamp(lod, 0.0f, float(t.size() - 1));
    const int level = int(lod);
    const int next = std::min(level + 1, int(t.size()) - 1);
    return Lerp(SampleBilinear(t[level], uv), SampleBilinear(t[next], uv), lod - level);
}

// duvdx, duvdy = 오른쪽/아래 픽셀로 갈 때 uv가 얼마나 변하는가 (HLSL의 ddx, ddy)
Vec3 Sample(const Texture& t, Vec2 uv, Vec2 duvdx, Vec2 duvdy, int filter)
{
    if (filter == kPoint)    return SamplePoint(t[0], uv);
    if (filter == kBilinear) return SampleBilinear(t[0], uv);

    // 픽셀 한 칸이 텍스처에서 차지하는 길이를 텍셀 단위로 잰다
    const float w = float(t[0].width), h = float(t[0].height);
    const float lenX = Length(Vec2{ duvdx.x * w, duvdx.y * h });
    const float lenY = Length(Vec2{ duvdy.x * w, duvdy.y * h });
    const float longer = std::max({ lenX, lenY, 1e-6f }), shorter = std::max(std::min(lenX, lenY), 1e-6f);

    if (filter == kTrilinear)        // 텍셀 4개 폭이면 log2(4) = 레벨 2
        return SampleTrilinear(t, uv, std::log2(longer));

    // 비등방성: 비스듬한 면에서는 이 영역이 길쭉하다. 짧은 쪽에 맞춘 선명한 레벨을 긴 쪽을 따라 여러 번 읽는다
    const int n = int(std::ceil(std::min(longer / shorter, 8.0f)));
    const Vec2 axis = lenX > lenY ? duvdx : duvdy;
    Vec3 sum;
    for (int i = 0; i < n; ++i)
        sum = sum + SampleTrilinear(t, uv + axis * ((i + 0.5f) / n - 0.5f), std::log2(longer / n));
    return sum * (1.0f / n);
}

Scene g_scene;
Texture g_texture, g_tinted;
DepthBuffer g_depth;
} // namespace

void Load()
{
    g_texture = Decode(g_scene.mips);
    g_tinted = Decode(g_scene.tinted);
}

void Render(Framebuffer& fb, const FrameInput& in)
{
    fb.Clear(EncodeSrgb({ 0.10f, 0.13f, 0.20f }));
    g_depth.Clear(fb.width, fb.height);

    const Mat4 worldViewProj = g_scene.Update(in);
    std::vector<Varying<2>> verts;
    for (const Vertex& v : g_scene.floor.vertices)
        verts.push_back({ Vec4(v.pos, 1) * worldViewProj, { v.uv.x, v.uv.y } });

    const Texture& texture = in.On('M') ? g_tinted : g_texture;
    const int filter = Scene::FilterMode(in);
    DrawTriangles(g_depth, verts, g_scene.floor.indices, 0, g_scene.floor.indices.size(), {}, [&](const Fragment<2>& f) {
        // GPU가 PS를 2x2 묶음으로 실행하는 이유: 옆 픽셀의 uv가 있어야 차이를 잴 수 있다
        float right[2], down[2];
        f.Neighbor(1, 0, right);
        f.Neighbor(0, 1, down);
        const Vec2 uv{ f.v[0], f.v[1] };
        const Vec2 duvdx{ right[0] - uv.x, right[1] - uv.y }, duvdy{ down[0] - uv.x, down[1] - uv.y };
        fb.At(f.x, f.y) = EncodeSrgb(Sample(texture, uv, duvdx, duvdy, filter));
    });
}
