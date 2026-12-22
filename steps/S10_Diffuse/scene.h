#pragma once
#include "assets.h"
#include "camera.h"
#include "obj_loader.h"

// 상수 버퍼는 갱신 빈도로 나눈다: 프레임마다 한 번 / 물체(재질)마다 한 번.
// HLSL의 cbuffer와 배치가 같아야 한다. float3 뒤에는 float 하나를 채워 16바이트를 맞춘다.
struct PerFrame
{
    Mat4  viewProj;
    Vec3  lightDir;   float pad0 = 0;       // 빛이 나아가는 방향 (표면 → 광원은 -lightDir)
    Vec3  lightColor; float pad1 = 0;
    Vec3  ambient;    float pad2 = 0;
    int   showNormals = 0, skipNormalize = 0, pad3[2] = {};
};
struct PerObject
{
    Mat4 world;
    Mat4 normalMatrix;                      // (World^-1)^T
    Vec4 color;
};
static_assert(sizeof(PerFrame) == 128 && sizeof(PerObject) == 144);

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
    std::vector<DrawItem> Update(const FrameInput& in, PerFrame& frame)
    {
        camera.Update(in);
        frame.viewProj = camera.ViewProj(in);
        const float a = float(in.time) * 0.5f - 0.77f;          // 빛이 천천히 돈다
        frame.lightDir = Normalize({ std::cos(a), -1.0f, std::sin(a) });
        frame.lightColor = { 1.0f, 0.96f, 0.88f };
        frame.ambient = { 0.06f, 0.07f, 0.10f };
        frame.showNormals = in.On('B');                         // [실험 B]
        frame.skipNormalize = in.On('H');                       // [실험 H]

        Mat4 world = fit;
        if (in.On('X')) world = world * Scale(1.7f, 0.45f, 1.0f);   // [실험 X] 축마다 다른 배율
        // [실험 M] 법선에 World를 그대로 쓰면? X와 함께 켜야 차이가 보인다
        const Mat4 normalMatrix = in.On('M') ? world : NormalMatrix(world);
        return { { 0, { Identity(), Identity(), {} } }, { 1, { world, normalMatrix, {} } } };
    }
};
