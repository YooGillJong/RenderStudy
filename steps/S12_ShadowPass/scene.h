#pragma once
#include "assets.h"
#include "camera.h"
#include "obj_loader.h"

constexpr int kShadowSize = 1024;           // [S12] 그림자 맵 해상도. 화면 크기와 무관하다

struct PerFrame
{
    Mat4  viewProj;
    Vec3  lightDir;   float pad0 = 0;       // 빛이 나아가는 방향 (표면 → 광원은 -lightDir)
    Vec3  lightColor; float pad1 = 0;
    Vec3  ambient;    float pad2 = 0;
};
struct PerObject
{
    Mat4 world;
    Mat4 normalMatrix;                      // (World^-1)^T
    Vec4 color;
};
static_assert(sizeof(PerFrame) == 112 && sizeof(PerObject) == 144);

struct DrawItem { int mesh; PerObject object; };    // mesh의 모든 재질에 같은 행렬을 쓴다

struct Scene
{
    std::vector<MeshData> meshes;
    Mat4 fit;
    OrbitCamera camera;

    void Load()
    {
        meshes = { MakePlane(4, SrgbToLinear(Vec3{ 0.55f, 0.57f, 0.60f })), LoadObj(AssetPath("model.obj")) };
        fit = FitToGround(meshes[1], 2.4f);
        camera.target = { 0, 1.0f, 0 };
        camera.dist = 4.2f;
    }
    std::vector<DrawItem> Update(const FrameInput& in, PerFrame& frame, PerFrame& light)
    {
        camera.Update(in);
        frame.viewProj = camera.ViewProj(in);
        const float a = float(in.time) * 0.5f - 0.77f;          // 빛이 천천히 돈다
        frame.lightDir = Normalize({ std::cos(a), -1.0f, std::sin(a) });
        frame.lightColor = { 1.0f, 0.96f, 0.88f };
        frame.ambient = { 0.06f, 0.07f, 0.10f };

        // [S12] 광원의 카메라. 같은 장면을 이 행렬로 한 번 더 그린다.
        // 방향광은 위치가 없으므로 장면에서 10만큼 떨어진 곳에 가상으로 세우고, 평행한 광선이라 직교 투영을 쓴다
        const Vec3  center{ 0, 1, 0 };
        const float extent = in.On('B') ? 30.0f : 7.0f;          // [실험 B] 상자를 크게 → 모델이 텍셀 몇 개로 줄어든다
        light = frame;
        light.viewProj = LookAt(center - frame.lightDir * 10, center, { 0, 1, 0 }) * Ortho(extent, extent, 4, 16);

        return { { 0, { Identity(), Identity(), {} } }, { 1, { fit, NormalMatrix(fit), {} } } };
    }
};
