// S1 · 첫 삼각형 (소프트웨어)
// 새로 배우는 것: 엣지 함수로 "이 픽셀이 삼각형 안인가"를 직접 판정한다.
#include "framebuffer.h"
#include "scene.h"

namespace
{
// 점 p가 직선 a→b의 어느 쪽에 있는가 (2D 외적).
// 화면 좌표는 y가 아래로 커지므로, 시계 방향 삼각형의 안쪽에서 양수가 된다.
float Edge(Vec2 a, Vec2 b, Vec2 p)
{
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}
} // namespace

void Load() {}

void Render(Framebuffer& fb, const FrameInput& in)
{
    fb.Clear(PackColor(0.10f, 0.10f, 0.15f));

    // --- IA: 정점 3개를 읽는다
    const Vertex* v = in.On('R') ? kReversed : kTriangle;   // [실험 R]

    // --- VS(그대로 통과) + 뷰포트 변환: NDC → 픽셀. NDC는 위가 +y, 화면은 아래가 +y라 뒤집는다
    Vec2 s[3];
    for (int i = 0; i < 3; ++i)
        s[i] = { (v[i].pos.x + 1) * 0.5f * fb.width, (1 - v[i].pos.y) * 0.5f * fb.height };

    // --- RS: 부호 있는 넓이(x2). 0 이하면 뒷면이거나 납작한 삼각형 → 버린다
    if (Edge(s[0], s[1], s[2]) <= 0)
        return;

    // 삼각형을 감싸는 사각형만 검사한다 (화면 밖은 제외)
    const int x0 = std::max(0, int(std::floor(std::min({ s[0].x, s[1].x, s[2].x }))));
    const int x1 = std::min(fb.width - 1, int(std::ceil(std::max({ s[0].x, s[1].x, s[2].x }))));
    const int y0 = std::max(0, int(std::floor(std::min({ s[0].y, s[1].y, s[2].y }))));
    const int y1 = std::min(fb.height - 1, int(std::ceil(std::max({ s[0].y, s[1].y, s[2].y }))));

    // --- PS: 항상 같은 색
    const uint32_t red = PackColor(1.0f, 0.25f, 0.2f);

    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
        {
            const Vec2 p{ x + 0.5f, y + 0.5f };   // 픽셀의 중심에서 판정한다
            if (Edge(s[0], s[1], p) >= 0 && Edge(s[1], s[2], p) >= 0 && Edge(s[2], s[0], p) >= 0)
                fb.At(x, y) = red;                // --- OM: 기록
        }
}
