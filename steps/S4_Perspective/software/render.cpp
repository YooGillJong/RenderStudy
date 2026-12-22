// S4 · 3D 큐브, 카메라, 원근 (소프트웨어)
// 새로 배우는 것: near 클리핑 → ÷w → 뷰포트 변환. GPU가 VS 다음에 몰래 해 주던 일이다.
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

// [S4] near 평면으로 자르기 (Sutherland–Hodgman). Clip 공간에서 z >= 0인 쪽만 남긴다.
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
struct ScreenVertex { Fixed p; Vec3 color; };

ScreenVertex ToScreen(const Framebuffer& fb, const VSOut& v)
{
    // [S4] Perspective Divide: 멀수록(w가 클수록) 가운데로 모인다 = 원근
    const float ndcX = v.pos.x / v.pos.w, ndcY = v.pos.y / v.pos.w;
    // 뷰포트 변환. 정수 범위를 넘지 않게 제한한다 (클리핑을 끄는 실험에서 값이 폭발한다)
    const float x = std::clamp((ndcX + 1) * 0.5f * fb.width, -1e6f, 1e6f);
    const float y = std::clamp((1 - ndcY) * 0.5f * fb.height, -1e6f, 1e6f);
    return { { std::llround(x * kSub), std::llround(y * kSub) }, v.color };
}

void Rasterize(Framebuffer& fb, const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c)
{
    const int64_t area = Edge(a.p, b.p, c.p);
    if (area <= 0)
        return;     // 뒷면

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

            const Vec3 color = a.color * l0 + b.color * l1 + c.color * l2;
            fb.At(x, y) = PackColor(color.x, color.y, color.z);
        }
}

void DrawMesh(Framebuffer& fb, const MeshData& mesh, const Mat4& worldViewProj, bool clip)
{
    std::vector<VSOut> transformed;                         // 정점마다 VS 한 번 (24번)
    for (const Vertex& v : mesh.vertices)
        transformed.push_back(VertexShader(v, worldViewProj));

    for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) // 인덱스로 결과를 재사용 (36번)
    {
        std::vector<VSOut> poly = { transformed[mesh.indices[i]], transformed[mesh.indices[i + 1]], transformed[mesh.indices[i + 2]] };
        if (clip) poly = ClipNear(poly);
        for (size_t k = 1; k + 1 < poly.size(); ++k)        // 다각형 → 삼각형 팬
            Rasterize(fb, ToScreen(fb, poly[0]), ToScreen(fb, poly[k]), ToScreen(fb, poly[k + 1]));
    }
}

Scene g_scene;
} // namespace

void Load() {}

void Render(Framebuffer& fb, const FrameInput& in)
{
    fb.Clear(PackColor(0.10f, 0.10f, 0.15f));
    for (const DrawItem& item : g_scene.Update(in))
        DrawMesh(fb, g_scene.meshes[item.mesh], item.transform, !in.On('C'));   // [실험 C] 클리핑 끄기
}
