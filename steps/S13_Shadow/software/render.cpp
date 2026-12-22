// S13 · 그림자 맵: 비교와 필터링 (소프트웨어)
// 새로 배우는 것: 비교 샘플러가 하는 일을 직접 구현한다
#include "rasterizer.h"
#include "scene.h"

namespace
{
Scene g_scene;
DepthBuffer g_depth;
DepthBuffer g_shadow;           // 광원 시점의 깊이. 그냥 배열이라 DSV/SRV 구분도, 충돌도 없다

using V2P = Varying<6>;         // 법선 3 + 월드 위치 3
V2P VSMain(const Vertex& i, const PerObject& o, const PerFrame& f)
{
    const Vec3 n = Normalize(TransformDir(i.normal, o.normalMatrix));
    const Vec4 world = Vec4(i.pos, 1) * o.world;
    return { world * f.viewProj, { n.x, n.y, n.z, world.x, world.y, world.z } };
}

// 텍셀 하나와 비교: 1 = 빛, 0 = 그림자. 그림자 맵 밖은 1.0(가장 먼 깊이)으로 친다
float Compare(int x, int y, float depth)
{
    const bool outside = x < 0 || y < 0 || x >= kShadowSize || y >= kShadowSize;
    return depth <= (outside ? 1.0f : g_shadow.At(x, y)) ? 1.0f : 0.0f;
}
// 선형 비교 샘플러(SampleCmp): 주변 2x2를 "각각 비교한 뒤" 그 결과를 Bilinear로 섞는다
float CompareLinear(Vec2 uv, float depth)
{
    const float x = uv.x * kShadowSize - 0.5f, y = uv.y * kShadowSize - 0.5f;
    const int ix = int(std::floor(x)), iy = int(std::floor(y));
    const float fx = x - ix, fy = y - iy;
    const float top = Compare(ix, iy, depth) * (1 - fx) + Compare(ix + 1, iy, depth) * fx;
    const float bottom = Compare(ix, iy + 1, depth) * (1 - fx) + Compare(ix + 1, iy + 1, depth) * fx;
    return top * (1 - fy) + bottom * fy;
}

float Lit(Vec3 worldPos, Vec3 N, const PerFrame& f)
{
    const Vec4  p = Vec4(worldPos + N * f.normalOffset, 1) * f.lightViewProj;
    const Vec2  uv{ p.x * 0.5f + 0.5f, 0.5f - p.y * 0.5f };
    const float depth = p.z - f.bias;

    if (!f.pcf) return Compare(int(std::floor(uv.x * kShadowSize)), int(std::floor(uv.y * kShadowSize)), depth);

    float sum = 0;
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
            sum += CompareLinear(uv + Vec2{ float(x), float(y) } * (1.0f / kShadowSize), depth);
    return sum / 9;
}

Vec3 PSMain(const float* v, const PerObject& o, const PerFrame& f)
{
    const Vec3  N = Normalize({ v[0], v[1], v[2] });
    const float diffuse = Saturate(Dot(N, -f.lightDir));
    const float lit = Lit({ v[3], v[4], v[5] }, N, f);
    const Vec3  ambient = f.shadowAmbient ? f.ambient * lit : f.ambient;
    return o.color.xyz() * (ambient + f.lightColor * (diffuse * lit));
}

// 장면 전체를 frame의 시점으로 그린다. pixel은 깊이 테스트를 통과한 픽셀마다 불린다
template <class PixelFn>
void DrawItems(const std::vector<DrawItem>& items, const PerFrame& frame, DepthBuffer& depth, PixelFn&& pixel)
{
    for (const DrawItem& item : items)
    {
        const MeshData& mesh = g_scene.meshes[item.mesh];
        std::vector<V2P> verts;
        for (const Vertex& v : mesh.vertices) verts.push_back(VSMain(v, item.object, frame));
        for (const SubMesh& part : mesh.parts)
        {
            PerObject object = item.object;
            object.color = Vec4(part.color, 0);
            DrawTriangles(depth, verts, mesh.indices, part.first, part.count, {}, [&](const auto& f) { pixel(f, object); });
        }
    }
}
} // namespace

void Load() { g_scene.Load(); }

void Render(Framebuffer& fb, const FrameInput& in)
{
    PerFrame frame, light;
    const std::vector<DrawItem> items = g_scene.Update(in, frame, light);

    // 패스 1: 광원 시점. 픽셀 함수가 아무 일도 하지 않는다 = PS 없음
    g_shadow.Clear(kShadowSize, kShadowSize);
    DrawItems(items, light, g_shadow, [](const auto&, const PerObject&) {});

    // 패스 2: 카메라 시점
    fb.Clear(EncodeSrgb({ 0.01f, 0.01f, 0.02f }));
    g_depth.Clear(fb.width, fb.height);
    DrawItems(items, frame, g_depth, [&](const auto& f, const PerObject& object) {
        fb.At(f.x, f.y) = EncodeSrgb(PSMain(f.v, object, frame));
    });
}
