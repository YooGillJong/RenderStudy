// S9 · OBJ 파일 로딩과 사영 (소프트웨어)
// 로더(common/obj_loader.h)와 장면은 DX11과 완전히 같은 코드다. 그리는 쪽만 다르다.
#include "rasterizer.h"
#include "scene.h"

namespace
{
Scene g_scene;
DepthBuffer g_depth;
} // namespace

void Load() { g_scene.Load(); }

void Render(Framebuffer& fb, const FrameInput& in)
{
    fb.Clear(EncodeSrgb({ 0.01f, 0.01f, 0.02f }));
    g_depth.Clear(fb.width, fb.height);
    g_scene.camera.Update(in);

    const Mat4 world = g_scene.World(in);
    const Mat4 worldViewProj = world * g_scene.camera.ViewProj(in);
    const Mat4 normalMatrix = NormalMatrix(world);
    const MeshData& mesh = in.On('R') ? g_scene.unflipped : g_scene.model;

    // VS: 정점마다 한 번. 넘길 값은 법선 3개 + uv 2개
    std::vector<Varying<5>> verts;
    for (const Vertex& v : mesh.vertices)
    {
        const Vec3 n = TransformDir(v.normal, normalMatrix);
        verts.push_back({ Vec4(v.pos, 1) * worldViewProj, { n.x, n.y, n.z, v.uv.x, v.uv.y } });
    }

    RasterState state;
    state.wireframe = in.On('F');
    for (const SubMesh& part : mesh.parts)
        DrawTriangles(g_depth, verts, mesh.indices, part.first, part.count, state, [&](const Fragment<5>& f) {
            Vec3 color;
            if (in.On('B'))
                color = Normalize({ f.v[0], f.v[1], f.v[2] }) * 0.5f + Vec3{ 0.5f, 0.5f, 0.5f };
            else
            {
                const int cell = int(std::floor(f.v[3] * 4)) + int(std::floor(f.v[4] * 4));
                color = part.color * (cell % 2 == 0 ? 1.0f : 0.6f);
            }
            fb.At(f.x, f.y) = EncodeSrgb(color);
        });
}
