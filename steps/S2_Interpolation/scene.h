#pragma once
#include "math3d.h"

struct Vertex
{
    Vec3 pos;
    Vec3 color;   // [S2] 정점마다 색
};

const Vertex kTriangle[3] = {
    { { 0.0f, 0.7f, 0.0f }, { 1, 0, 0 } },
    { { 0.6f, -0.6f, 0.0f }, { 0, 1, 0 } },
    { { -0.6f, -0.6f, 0.0f }, { 0, 0, 1 } },
};
