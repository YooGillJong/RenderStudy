#pragma once
#include <vector>
#include "math3d.h"

// 렌더러와 무관한 CPU 메시 (S9부터 사용)
struct Vertex
{
    Vec3 pos;
    Vec3 normal;
    Vec2 uv;
};
struct SubMesh             // 재질 하나로 그릴 인덱스 범위
{
    uint32_t first = 0, count = 0;
    Vec3 color{ 1, 1, 1 };  // 선형 색
};
struct MeshData
{
    std::vector<Vertex>   vertices;
    std::vector<uint32_t> indices;
    std::vector<SubMesh>  parts;
};

inline MeshData MakePlane(float half, Vec3 color)
{
    const Vec3 n{ 0, 1, 0 };
    return { { { { -half, 0, half }, n, { 0, 0 } }, { { half, 0, half }, n, { 1, 0 } }, { { half, 0, -half }, n, { 1, 1 } }, { { -half, 0, -half }, n, { 0, 1 } } },
             { 0, 1, 2, 0, 2, 3 }, { { 0, 6, color } } };
}
inline MeshData MakeBox(float half, Vec3 color)
{
    const Vec3 faces[6][2] = { { { 1, 0, 0 }, { 0, 1, 0 } }, { { -1, 0, 0 }, { 0, 1, 0 } }, { { 0, 1, 0 }, { 0, 0, 1 } },
                               { { 0, -1, 0 }, { 0, 0, 1 } }, { { 0, 0, 1 }, { 0, 1, 0 } }, { { 0, 0, -1 }, { 0, 1, 0 } } };
    MeshData m;
    for (const auto& f : faces)
    {
        const Vec3 n = f[0], u = f[1], r = Cross(n, u);
        const uint32_t b = uint32_t(m.vertices.size());
        m.vertices.push_back({ (n - r - u) * half, n, { 0, 1 } });
        m.vertices.push_back({ (n - r + u) * half, n, { 0, 0 } });
        m.vertices.push_back({ (n + r + u) * half, n, { 1, 0 } });
        m.vertices.push_back({ (n + r - u) * half, n, { 1, 1 } });
        for (uint32_t i : { 0u, 1u, 2u, 0u, 2u, 3u }) m.indices.push_back(b + i);
    }
    m.parts = { { 0, 36, color } };
    return m;
}
// 모델마다 제각각인 크기와 위치를 맞춘다: 바닥이 y = 0, 가장 긴 변이 size
inline Mat4 FitToGround(const MeshData& mesh, float size)
{
    if (mesh.vertices.empty()) return Identity();
    Vec3 lo = mesh.vertices[0].pos, hi = lo;               // 바운딩 박스(AABB)
    for (const Vertex& v : mesh.vertices)
    {
        lo = { std::min(lo.x, v.pos.x), std::min(lo.y, v.pos.y), std::min(lo.z, v.pos.z) };
        hi = { std::max(hi.x, v.pos.x), std::max(hi.y, v.pos.y), std::max(hi.z, v.pos.z) };
    }
    const Vec3 e = hi - lo;
    const float s = size / std::max({ e.x, e.y, e.z, 1e-6f });
    return Translate(-(lo.x + hi.x) / 2, -lo.y, -(lo.z + hi.z) / 2) * Scale(s, s, s);
}
