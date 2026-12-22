// S2 · 정점 색 보간 (소프트웨어)
// 새로 배우는 것: 엣지 함수 값 → 무게중심 좌표 → 색 섞기.
// 겸사겸사 GPU와 똑같은 픽셀을 덮도록 고정소수점 좌표와 Top-Left 규칙을 넣는다.
#include "framebuffer.h"
#include "scene.h"

namespace
{
// [S2] 고정소수점: 픽셀을 256칸으로 나눈 정수 좌표. 반올림 오차 없이 판정하기 위해서다.
constexpr float kSub = 256.0f;
struct Fixed { int64_t x, y; };
Fixed ToFixed(Vec2 p) { return { std::llround(p.x * kSub), std::llround(p.y * kSub) }; }

int64_t Edge(Fixed a, Fixed b, Fixed p)
{
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}

// [S2] Top-Left 규칙: 변 위에 정확히 놓인 픽셀은 위쪽/왼쪽 변일 때만 포함한다.
// 시계 방향 삼각형에서 위쪽 변은 오른쪽으로, 왼쪽 변은 위로 향한다.
bool IsTopLeft(Fixed a, Fixed b) { return (a.y == b.y && b.x > a.x) || b.y < a.y; }
} // namespace

void Load() {}

void Render(Framebuffer& fb, const FrameInput& in)
{
    fb.Clear(PackColor(0.10f, 0.10f, 0.15f));

    const Vertex* v = kTriangle;
    Fixed s[3];
    for (int i = 0; i < 3; ++i)
        s[i] = ToFixed({ (v[i].pos.x + 1) * 0.5f * fb.width, (1 - v[i].pos.y) * 0.5f * fb.height });

    const int64_t area = Edge(s[0], s[1], s[2]);
    if (area <= 0)
        return;

    const int64_t sub = int64_t(kSub);
    const int x0 = int(std::max<int64_t>(0, std::min({ s[0].x, s[1].x, s[2].x }) / sub));
    const int x1 = int(std::min<int64_t>(fb.width - 1, std::max({ s[0].x, s[1].x, s[2].x }) / sub));
    const int y0 = int(std::max<int64_t>(0, std::min({ s[0].y, s[1].y, s[2].y }) / sub));
    const int y1 = int(std::min<int64_t>(fb.height - 1, std::max({ s[0].y, s[1].y, s[2].y }) / sub));

    // 위쪽/왼쪽 변이 아니면 0을 "밖"으로 만들기 위해 1을 뺀다
    const int64_t bias0 = IsTopLeft(s[1], s[2]) ? 0 : -1;
    const int64_t bias1 = IsTopLeft(s[2], s[0]) ? 0 : -1;
    const int64_t bias2 = IsTopLeft(s[0], s[1]) ? 0 : -1;

    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
        {
            const Fixed p{ x * sub + sub / 2, y * sub + sub / 2 };
            // w0은 정점 0의 "맞은편 변(1→2)"에서 잰 값. p가 정점 0에 가까울수록 커진다
            const int64_t w0 = Edge(s[1], s[2], p);
            const int64_t w1 = Edge(s[2], s[0], p);
            const int64_t w2 = Edge(s[0], s[1], p);
            if (w0 + bias0 < 0 || w1 + bias1 < 0 || w2 + bias2 < 0)
                continue;

            // [S2] 넓이로 나누면 합이 1인 가중치(무게중심 좌표)가 된다
            const float l0 = float(double(w0) / double(area));
            const float l1 = float(double(w1) / double(area));
            const float l2 = float(double(w2) / double(area));

            Vec3 color = v[0].color * l0 + v[1].color * l1 + v[2].color * l2;
            if (in.On('N')) color = v[0].color;   // [실험 N] nointerpolation: 첫 정점의 값

            fb.At(x, y) = PackColor(color.x, color.y, color.z);
        }
}
