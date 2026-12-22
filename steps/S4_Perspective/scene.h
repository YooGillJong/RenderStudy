#pragma once
#include <vector>
#include "camera.h"

struct Vertex
{
    Vec3 pos;
    Vec3 color;
};
struct MeshData
{
    std::vector<Vertex>   vertices;
    std::vector<uint32_t> indices;    // [S4] 정점 번호. 3개가 삼각형 하나
};

// 면 하나 = 정점 4개 + 인덱스 6개. 면마다 색이 다르므로 꼭짓점을 공유하지 못한다 → 정점 24개
inline MeshData MakeCube(float half)
{
    struct Face { Vec3 normal, up, color; };
    const Face faces[6] = {
        { { 1, 0, 0 }, { 0, 1, 0 }, { 0.95f, 0.35f, 0.35f } }, { { -1, 0, 0 }, { 0, 1, 0 }, { 0.35f, 0.80f, 0.45f } },
        { { 0, 1, 0 }, { 0, 0, 1 }, { 0.40f, 0.55f, 0.95f } }, { { 0, -1, 0 }, { 0, 0, 1 }, { 0.95f, 0.85f, 0.35f } },
        { { 0, 0, 1 }, { 0, 1, 0 }, { 0.80f, 0.45f, 0.90f } }, { { 0, 0, -1 }, { 0, 1, 0 }, { 0.35f, 0.85f, 0.90f } },
    };
    MeshData m;
    for (const Face& f : faces)
    {
        const Vec3 r = Cross(f.normal, f.up);     // 바깥에서 봤을 때 오른쪽
        const uint32_t base = uint32_t(m.vertices.size());
        for (Vec3 corner : { f.normal - r - f.up, f.normal - r + f.up, f.normal + r + f.up, f.normal + r - f.up })
            m.vertices.push_back({ corner * half, f.color });
        for (uint32_t i : { 0u, 1u, 2u, 0u, 2u, 3u })   // 바깥에서 봤을 때 시계 방향
            m.indices.push_back(base + i);
    }
    return m;
}
inline MeshData MakeFloor(float half, float y)
{
    const Vec3 c{ 0.32f, 0.33f, 0.40f };
    return { { { { -half, y, half }, c }, { { half, y, half }, c }, { { half, y, -half }, c }, { { -half, y, -half }, c } },
             { 0, 1, 2, 0, 2, 3 } };
}

struct DrawItem
{
    int  mesh;       // meshes의 번호
    Mat4 transform;  // World * View * Projection
};

struct Scene
{
    // 바닥이 카메라 뒤까지 이어진다 → near 평면에서 반드시 잘라야 제대로 그려진다
    std::vector<MeshData> meshes{ MakeFloor(12.0f, -0.9f), MakeCube(0.7f) };
    OrbitCamera camera;

    std::vector<DrawItem> Update(const FrameInput& in)
    {
        camera.Update(in);
        const Mat4 viewProj = camera.ViewProj(in);
        const float t = float(in.time);
        const Mat4 cube = RotateX(t * 0.5f) * RotateY(t * 0.8f);
        // 아직 깊이 버퍼가 없으므로 뒤에 있는 바닥을 먼저 그린다 (S5에서 해결)
        return { { 0, viewProj }, { 1, cube * viewProj } };
    }
};
