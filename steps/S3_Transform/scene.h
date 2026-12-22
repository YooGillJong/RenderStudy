#pragma once
#include "app.h"
#include "math3d.h"

struct Vertex
{
    Vec3 pos;
    Vec3 color;
};
const Vertex kTriangle[3] = {
    { { 0.0f, 0.5f, 0.0f }, { 1, 0.3f, 0.3f } },
    { { 0.433f, -0.25f, 0.0f }, { 0.3f, 1, 0.3f } },
    { { -0.433f, -0.25f, 0.0f }, { 0.3f, 0.5f, 1 } },   // 정삼각형: 찌그러지면 바로 티가 난다
};

// [S3] 움직임은 백엔드와 무관하다. 여기서 행렬까지 만들고, 렌더러는 받아서 곱하기만 한다.
struct Scene
{
    Vec2 position{ 0.6f, 0.1f };

    Mat4 Update(const FrameInput& in)
    {
        // 속도(초당 1.2) x 지난 시간. 프레임 수와 관계없이 같은 속도로 움직인다
        position.x += in.Axis(KEY_LEFT, KEY_RIGHT) * 1.2f * float(in.dt);
        position.y += in.Axis(KEY_DOWN, KEY_UP) * 1.2f * float(in.dt);

        const float size = 0.8f + 0.2f * std::sin(float(in.time) * 2.0f);
        const Mat4 S = Scale(size, size, 1);
        const Mat4 R = RotateZ(float(in.time));
        const Mat4 T = Translate(position.x, position.y, 0);

        // 행 벡터라 왼쪽부터 적용된다: 크기 → 회전 → 이동
        Mat4 world = S * R * T;
        if (in.On('O')) world = S * T * R;      // [실험 O] 이동 → 회전: 원점 주위를 돈다

        // NDC는 가로세로가 모두 -1~1이라 넓은 창에서는 옆으로 늘어난다. x를 (세로/가로)배 해서 되돌린다
        const Mat4 aspect = Scale(1.0f / in.Aspect(), 1, 1);
        return in.On('A') ? world : world * aspect;   // [실험 A]
    }
};
