// S10 · 법선과 디퓨즈 조명 (소프트웨어)
// HLSL의 VSMain / PSMain과 한 줄씩 짝지어 읽어 보세요.
#include "rasterizer.h"
#include "scene.h"

namespace
{
Scene g_scene;
DepthBuffer g_depth;

using V2P = Varying<3>;         // 넘길 값: 월드 공간 법선
V2P VSMain(const Vertex& i, const PerObject& o, const PerFrame& f)
{
    const Vec3 n = Normalize(TransformDir(i.normal, o.normalMatrix));
    return { Vec4(i.pos, 1) * o.world * f.viewProj, { n.x, n.y, n.z } };
}

Vec3 PSMain(const float* v, const PerObject& o, const PerFrame& f)
{
    const Vec3 interpolated{ v[0], v[1], v[2] };
    const Vec3 N = f.skipNormalize ? interpolated : Normalize(interpolated);
    if (f.showNormals) return N * 0.5f + Vec3{ 0.5f, 0.5f, 0.5f };

    const float diffuse = Saturate(Dot(N, -f.lightDir));
    return o.color.xyz() * (f.ambient + f.lightColor * diffuse);
}
} // namespace

void Load() { g_scene.Load(); }

void Render(Framebuffer& fb, const FrameInput& in)
{
    fb.Clear(EncodeSrgb({ 0.01f, 0.01f, 0.02f }));
    g_depth.Clear(fb.width, fb.height);

    PerFrame frame;
    for (DrawItem& item : g_scene.Update(in, frame))
    {
        const MeshData& mesh = g_scene.meshes[item.mesh];
        std::vector<V2P> verts;
        for (const Vertex& v : mesh.vertices) verts.push_back(VSMain(v, item.object, frame));
        for (const SubMesh& part : mesh.parts)
        {
            PerObject object = item.object;
            object.color = Vec4(part.color, object.color.w);
            DrawTriangles(g_depth, verts, mesh.indices, part.first, part.count, {}, [&](const Fragment<3>& f) {
                fb.At(f.x, f.y) = EncodeSrgb(PSMain(f.v, object, frame));
            });
        }
    }
}
