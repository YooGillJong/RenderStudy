#pragma once
#include "math3d.h"

// 정점 = 위치 하나. 좌표는 이미 NDC다: x, y는 -1~1, 위쪽이 +y.
struct Vertex
{
    Vec3 pos;
};

// 화면에서 봤을 때 시계 방향 (위 → 오른쪽 아래 → 왼쪽 아래) = D3D의 앞면
const Vertex kTriangle[3] = {
    { { 0.0f, 0.5f, 0.0f } },
    { { 0.5f, -0.5f, 0.0f } },
    { { -0.5f, -0.5f, 0.0f } },
};
// [실험 R] 같은 점을 반시계 방향으로 나열한 것
const Vertex kReversed[3] = { kTriangle[0], kTriangle[2], kTriangle[1] };
