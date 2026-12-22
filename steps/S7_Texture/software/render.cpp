// S7 · 텍스처 매핑 (소프트웨어)
// 새로 배우는 것: 원근 보정 보간, UV → 텍셀, 주소 모드, sRGB
#include "framebuffer.h"
#include "scene.h"

namespace
{
constexpr float kSub = 256.0f;
struct Fixed { int64_t x, y; };
int64_t Edge(Fixed a, Fixed b, Fixed p) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); }
bool IsTopLeft(Fixed a, Fixed b) { return (a.y == b.y && b.x > a.x) || b.y < a.y; }

struct VSOut { Vec4 pos; Vec2 uv; };

VSOut VertexShader(const Vertex& in, const Mat4& worldViewProj)
{
    return { Vec4(in.pos, 1) * worldViewProj, in.uv };
}

VSOut Lerp(const VSOut& a, const VSOut& b, float t)
{
    return { Lerp(a.pos, b.pos, t), a.uv + (b.uv - a.uv) * t };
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
            out.push_back(Lerp(a, b, da / (da - db)));     // UV 같은 속성도 함께 보간한다
    }
    return out;
}

// 화면에 놓인 정점
struct ScreenVertex { Fixed p; float z; float invW; Vec2 uv; };   // [S7] 원근 보정을 위해 1/w를 가져간다

std::vector<float> g_depth;                                // 화면과 같은 크기의 깊이 버퍼

ScreenVertex ToScreen(const Framebuffer& fb, const VSOut& v)
{
    // Perspective Divide: 멀수록(w가 클수록) 가운데로 모인다 = 원근
    const float ndcX = v.pos.x / v.pos.w, ndcY = v.pos.y / v.pos.w;
    const float x = (ndcX + 1) * 0.5f * fb.width, y = (1 - ndcY) * 0.5f * fb.height;   // 뷰포트 변환
    return { { std::llround(x * kSub), std::llround(y * kSub) }, v.pos.z / v.pos.w, 1 / v.pos.w, v.uv };
}

// [S7] ---------------------------------------------------------- 텍스처
struct TextureOptions { bool affine, clamp, asUnorm; };

const Image* g_texture = nullptr;

int Address(int i, int size, bool clamp)
{
    if (clamp) return std::clamp(i, 0, size - 1);           // CLAMP: 가장자리 텍셀을 늘인다
    return ((i % size) + size) % size;                      // WRAP: 반복. 음수도 0~size-1로 만든다
}

// Point 샘플링: uv가 속한 텍셀 하나를 그대로 읽는다
Vec3 SamplePoint(Vec2 uv, const TextureOptions& options)
{
    const int x = Address(int(std::floor(uv.x * g_texture->width)), g_texture->width, options.clamp);
    const int y = Address(int(std::floor(uv.y * g_texture->height)), g_texture->height, options.clamp);
    const uint8_t* p = &g_texture->rgba[(size_t(y) * g_texture->width + x) * 4];
    const Vec3 stored{ p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f };
    return options.asUnorm ? stored : SrgbToLinear(stored); // [실험 G] _SRGB 뷰가 하는 일
}

void Rasterize(Framebuffer& fb, const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c, const TextureOptions& options)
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

            // z/w는 화면에서 직선으로 변하므로 원근 보정 없이 그대로 보간해도 정확하다
            const float z = a.z * l0 + b.z * l1 + c.z * l2;
            float& stored = g_depth[size_t(y) * fb.width + x];
            if (z >= stored) continue;
            stored = z;

            // [S7] 화면에서 직선으로 변하는 것은 uv가 아니라 uv/w와 1/w다.
            // 둘을 보간한 뒤 나누면 3D 표면 위의 올바른 uv가 된다.
            float q0 = l0 * a.invW, q1 = l1 * b.invW, q2 = l2 * c.invW;
            const float sum = q0 + q1 + q2;
            q0 /= sum; q1 /= sum; q2 /= sum;
            if (options.affine) { q0 = l0; q1 = l1; q2 = l2; }       // [실험 P] 보정하지 않으면

            const Vec2 uv = a.uv * q0 + b.uv * q1 + c.uv * q2;
            fb.At(x, y) = EncodeSrgb(SamplePoint(uv, options));
        }
}

void DrawMesh(Framebuffer& fb, const MeshData& mesh, const Mat4& worldViewProj, const TextureOptions& options)
{
    std::vector<VSOut> transformed;                         // 정점마다 VS 한 번 (24번)
    for (const Vertex& v : mesh.vertices)
        transformed.push_back(VertexShader(v, worldViewProj));

    for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) // 인덱스로 결과를 재사용 (36번)
    {
        const std::vector<VSOut> poly = ClipNear({ transformed[mesh.indices[i]], transformed[mesh.indices[i + 1]], transformed[mesh.indices[i + 2]] });
        for (size_t k = 1; k + 1 < poly.size(); ++k)        // 다각형 → 삼각형 팬
            Rasterize(fb, ToScreen(fb, poly[0]), ToScreen(fb, poly[k]), ToScreen(fb, poly[k + 1]), options);
    }
}

Scene g_scene;
} // namespace

void Load() { g_texture = &g_scene.texture; }

void Render(Framebuffer& fb, const FrameInput& in)
{
    fb.Clear(EncodeSrgb({ 0.01f, 0.01f, 0.02f }));          // 이제 선형 값이다. 쓸 때 감마를 입힌다
    g_depth.assign(fb.pixels.size(), 1.0f);                 // ClearDepthStencilView(1.0)
    const TextureOptions options{ in.On('P'), in.On('K'), in.On('G') };
    for (const DrawItem& item : g_scene.Update(in))
        DrawMesh(fb, g_scene.meshes[item.mesh], item.transform, options);
}
