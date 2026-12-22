// S12 · 그림자 맵: 깊이 패스 (소프트웨어)
// 새로 배우는 것: 같은 래스터라이저로 같은 장면을 두 번 그린다. 첫 번째는 깊이 배열에만 쓴다.
#include "rasterizer.h"
#include "scene.h"

namespace
{
Scene g_scene;
DepthBuffer g_depth;
DepthBuffer g_shadow;           // [S12] 광원 시점의 깊이. 그냥 배열이라 DSV/SRV 구분도, 충돌도 없다

using V2P = Varying<3>;         // 넘길 값: 월드 공간 법선
V2P VSMain(const Vertex& i, const PerObject& o, const PerFrame& f)
{
    const Vec3 n = Normalize(TransformDir(i.normal, o.normalMatrix));
    return { Vec4(i.pos, 1) * o.world * f.viewProj, { n.x, n.y, n.z } };
}

Vec3 PSMain(const float* v, const PerObject& o, const PerFrame& f)
{
    const float diffuse = Saturate(Dot(Normalize({ v[0], v[1], v[2] }), -f.lightDir));
    return o.color.xyz() * (f.ambient + f.lightColor * diffuse);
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

    // 확인용: 그림자 맵을 왼쪽 위에 회색조로
    const int size = int(fb.height * 0.4f);
    for (int y = 0; y < size && y + 8 < fb.height; ++y)
        for (int x = 0; x < size && x + 8 < fb.width; ++x)
        {
            const float d = g_shadow.At(int((x + 0.5f) / size * kShadowSize), int((y + 0.5f) / size * kShadowSize));
            fb.At(x + 8, y + 8) = EncodeSrgb({ d, d, d });
        }
}
