// S6 · 컬링과 와이어프레임 (소프트웨어)
// 새로 배우는 것: 부호 있는 넓이로 앞/뒷면을 고르고, 선으로도 그려 본다
#include "framebuffer.h"
#include "scene.h"

namespace
{
constexpr float kSub = 256.0f;
struct Fixed { int64_t x, y; };
int64_t Edge(Fixed a, Fixed b, Fixed p) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); }
bool IsTopLeft(Fixed a, Fixed b) { return (a.y == b.y && b.x > a.x) || b.y < a.y; }

struct VSOut { Vec4 pos; Vec3 color; };

VSOut VertexShader(const Vertex& in, const Mat4& worldViewProj)
{
    return { Vec4(in.pos, 1) * worldViewProj, in.color };
}

VSOut Lerp(const VSOut& a, const VSOut& b, float t)
{
    return { Lerp(a.pos, b.pos, t), Lerp(a.color, b.color, t) };
}

// near 평면으로 자르기 (Sutherland–Hodgman). Clip 공간에서 z >= 0인 쪽만 남긴다.
// 삼각형을 평면 하나로 자르면 꼭짓점이 0개, 3개, 4개가 된다.
std::vector<VSOut> ClipNear(const std::vector<VSOut>& in)
{
    std::vector<VSOut> out;
    for (size_t i = 0; i < in.size(); ++i)
    {
        const VSOut& a = in[i];
        const VSOut& b = in[(i + 1) % in.size()];
        const float da = a.pos.z, db = b.pos.z;            // 평면까지의 (부호 있는) 거리
        if (da >= 0) out.push_back(a);                     // 안쪽 점은 유지
        if ((da >= 0) != (db >= 0))                        // 변이 평면을 지나면 교점을 추가
            out.push_back(Lerp(a, b, da / (da - db)));     // 색 같은 속성도 함께 보간한다
    }
    return out;
}

// 화면에 놓인 정점
struct ScreenVertex { Fixed p; float z; Vec3 color; };     // z = NDC 깊이 (0 = near, 1 = far)

std::vector<float> g_depth;                                // 화면과 같은 크기의 깊이 버퍼

ScreenVertex ToScreen(const Framebuffer& fb, const VSOut& v)
{
    // Perspective Divide: 멀수록(w가 클수록) 가운데로 모인다 = 원근
    const float ndcX = v.pos.x / v.pos.w, ndcY = v.pos.y / v.pos.w;
    const float x = (ndcX + 1) * 0.5f * fb.width, y = (1 - ndcY) * 0.5f * fb.height;   // 뷰포트 변환
    return { { std::llround(x * kSub), std::llround(y * kSub) }, v.pos.z / v.pos.w, v.color };
}

// [S6] D3D11_RASTERIZER_DESC에 해당
struct RasterState { bool cullBack = true, frontCCW = false, wireframe = false; };

void DrawLine(Framebuffer& fb, const ScreenVertex& a, const ScreenVertex& b)
{
    // 긴 축을 따라 한 픽셀씩 나아간다 (DDA)
    const float ax = a.p.x / kSub, ay = a.p.y / kSub, bx = b.p.x / kSub, by = b.p.y / kSub;
    const int steps = std::max(1, int(std::ceil(std::max(std::abs(bx - ax), std::abs(by - ay)))));
    for (int i = 0; i <= steps; ++i)
    {
        const float t = float(i) / steps;
        const int x = int(std::floor(ax + (bx - ax) * t)), y = int(std::floor(ay + (by - ay) * t));
        const float z = a.z + (b.z - a.z) * t;
        if (x < 0 || y < 0 || x >= fb.width || y >= fb.height) continue;
        float& stored = g_depth[size_t(y) * fb.width + x];
        if (z >= stored) continue;
        stored = z;
        const Vec3 color = Lerp(a.color, b.color, t);
        fb.At(x, y) = PackColor(color.x, color.y, color.z);
    }
}

void Rasterize(Framebuffer& fb, ScreenVertex a, ScreenVertex b, ScreenVertex c, const RasterState& state)
{
    // [S6] 화면에서 시계 방향이면 양수, 반시계 방향이면 음수
    int64_t area = Edge(a.p, b.p, c.p);
    if (area == 0) return;
    const bool front = (area > 0) != state.frontCCW;
    if (state.cullBack && !front) return;

    if (state.wireframe)
    {
        DrawLine(fb, a, b);
        DrawLine(fb, b, c);
        DrawLine(fb, c, a);
        return;
    }
    if (area < 0)       // 뒷면도 그릴 때: 순서를 바꿔 안쪽이 양수가 되게 한다
    {
        std::swap(b, c);
        area = -area;
    }

    const int64_t sub = int64_t(kSub);
    const int x0 = int(std::max<int64_t>(0, std::min({ a.p.x, b.p.x, c.p.x }) / sub));
    const int x1 = int(std::min<int64_t>(fb.width - 1, std::max({ a.p.x, b.p.x, c.p.x }) / sub));
    const int y0 = int(std::max<int64_t>(0, std::min({ a.p.y, b.p.y, c.p.y }) / sub));
    const int y1 = int(std::min<int64_t>(fb.height - 1, std::max({ a.p.y, b.p.y, c.p.y }) / sub));

    const int64_t bias0 = IsTopLeft(b.p, c.p) ? 0 : -1;
    const int64_t bias1 = IsTopLeft(c.p, a.p) ? 0 : -1;
    const int64_t bias2 = IsTopLeft(a.p, b.p) ? 0 : -1;

    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
        {
            const Fixed p{ x * sub + sub / 2, y * sub + sub / 2 };
            const int64_t w0 = Edge(b.p, c.p, p), w1 = Edge(c.p, a.p, p), w2 = Edge(a.p, b.p, p);
            if (w0 + bias0 < 0 || w1 + bias1 < 0 || w2 + bias2 < 0)
                continue;
            const float l0 = float(double(w0) / double(area));
            const float l1 = float(double(w1) / double(area));
            const float l2 = float(double(w2) / double(area));

            // z/w는 화면에서 직선으로 변하므로 원근 보정 없이 그대로 보간해도 정확하다
            const float z = a.z * l0 + b.z * l1 + c.z * l2;
            float& stored = g_depth[size_t(y) * fb.width + x];
            if (z >= stored) continue;
            stored = z;

            const Vec3 color = a.color * l0 + b.color * l1 + c.color * l2;
            fb.At(x, y) = PackColor(color.x, color.y, color.z);
        }
}

void DrawMesh(Framebuffer& fb, const MeshData& mesh, const Mat4& worldViewProj, const RasterState& state)
{
    std::vector<VSOut> transformed;                         // 정점마다 VS 한 번 (24번)
    for (const Vertex& v : mesh.vertices)
        transformed.push_back(VertexShader(v, worldViewProj));

    for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) // 인덱스로 결과를 재사용 (36번)
    {
        const std::vector<VSOut> poly = ClipNear({ transformed[mesh.indices[i]], transformed[mesh.indices[i + 1]], transformed[mesh.indices[i + 2]] });
        for (size_t k = 1; k + 1 < poly.size(); ++k)        // 다각형 → 삼각형 팬
            Rasterize(fb, ToScreen(fb, poly[0]), ToScreen(fb, poly[k]), ToScreen(fb, poly[k + 1]), state);
    }
}

Scene g_scene;
} // namespace

void Load() {}

void Render(Framebuffer& fb, const FrameInput& in)
{
    fb.Clear(PackColor(0.10f, 0.10f, 0.15f));
    g_depth.assign(fb.pixels.size(), 1.0f);                 // ClearDepthStencilView(1.0)
    for (const DrawItem& item : g_scene.Update(in))
    {
        RasterState state;
        state.frontCCW = item.mirrored && in.On('B');       // [실험 B] 감김 반전 보정
        state.wireframe = in.On('F');                       // [실험 F]
        state.cullBack = !in.On('C') && !state.wireframe;   // [실험 C]
        DrawMesh(fb, g_scene.meshes[item.mesh], item.transform, state);
    }
}
