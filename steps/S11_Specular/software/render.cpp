// S11 · 스페큘러와 점광원 (소프트웨어)
// HLSL의 VSMain / PSMain과 한 줄씩 짝지어 읽어 보세요.
#include "rasterizer.h"
#include "scene.h"

namespace
{
Scene g_scene;
DepthBuffer g_depth;

Vec3 Shade(Vec3 position, Vec3 N, const PerObject& o, const PerFrame& f)
{
    const Vec3  toLight = f.lightPos - position;
    const float d = Length(toLight);
    const Vec3  L = toLight * (1 / d);
    const Vec3  V = Normalize(f.cameraPos - position);

    const float ratio = d / f.lightRange;
    const float window = Saturate(1 - ratio * ratio * ratio * ratio);
    const float attenuation = window * window / (d * d + 1);

    const float diffuse = Saturate(Dot(N, L));
    float specular = 0;
    if (diffuse > 0 && !f.noSpecular)
    {
        if (f.phong)
        {
            const Vec3 R = N * (2 * Dot(N, L)) - L;          // reflect(-L, N)
            specular = std::pow(Saturate(Dot(R, V)), f.shininess / 4);
        }
        else
            specular = std::pow(Saturate(Dot(N, Normalize(L + V))), f.shininess);
    }
    const Vec3 albedo = o.color.xyz();
    const float s = 0.35f * specular;
    return albedo * f.ambient + (albedo * diffuse + Vec3{ s, s, s }) * f.lightColor * attenuation;
}

using V2P = Varying<9>;         // 월드 위치 3 + 법선 3 + 정점 조명 3
V2P VSMain(const Vertex& i, const PerObject& o, const PerFrame& f)
{
    const Vec4 world = Vec4(i.pos, 1) * o.world;
    const Vec3 n = Normalize(TransformDir(i.normal, o.normalMatrix));
    const Vec3 lit = f.gouraud ? Shade(world.xyz(), n, o, f) : Vec3{};      // [실험 G]
    return { world * f.viewProj, { world.x, world.y, world.z, n.x, n.y, n.z, lit.x, lit.y, lit.z } };
}

Vec3 PSMain(const float* v, const PerObject& o, const PerFrame& f)
{
    if (o.color.w > 0.5f) return o.color.xyz();
    if (f.gouraud)        return { v[6], v[7], v[8] };
    return Shade({ v[0], v[1], v[2] }, Normalize({ v[3], v[4], v[5] }), o, f);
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
        for (const SubMesh& part : mesh.parts)
        {
            PerObject object = item.object;
            object.color = Vec4(part.color, object.color.w);
            std::vector<V2P> verts;      // 정점 조명은 재질 색이 필요하므로 재질마다 VS를 돌린다
            for (const Vertex& v : mesh.vertices) verts.push_back(VSMain(v, object, frame));
            DrawTriangles(g_depth, verts, mesh.indices, part.first, part.count, {}, [&](const Fragment<9>& f) {
                fb.At(f.x, f.y) = EncodeSrgb(PSMain(f.v, object, frame));
            });
        }
    }
}
