#pragma once
#include "assets.h"
#include "camera.h"
#include "obj_loader.h"

constexpr int kShadowSize = 1024;           // 그림자 맵 해상도. 화면 크기와 무관하다

struct PerFrame
{
    Mat4  viewProj;
    Vec3  lightDir;   float pad0 = 0;       // 빛이 나아가는 방향 (표면 → 광원은 -lightDir)
    Vec3  lightColor; float pad1 = 0;
    Vec3  ambient;    float pad2 = 0;
    Mat4  lightViewProj;                    // [S13] 월드 → 광원 Clip 공간
    float bias = 0, normalOffset = 0;       // [S13] 자기 그림자(줄무늬)를 막는 두 가지 보정
    int   pcf = 1, shadowAmbient = 0;
};
struct PerObject
{
    Mat4 world;
    Mat4 normalMatrix;                      // (World^-1)^T
    Vec4 color;
};
static_assert(sizeof(PerFrame) == 192 && sizeof(PerObject) == 144);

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

        // 광원의 카메라. 같은 장면을 이 행렬로 한 번 더 그린다.
        // 방향광은 위치가 없으므로 장면에서 10만큼 떨어진 곳에 가상으로 세우고, 평행한 광선이라 직교 투영을 쓴다
        const Vec3  center{ 0, 1, 0 };
        const float extent = in.On('B') ? 30.0f : 7.0f;          // [실험 B] 상자를 크게 → 모델이 텍셀 몇 개로 줄어든다
        light = frame;
        light.viewProj = LookAt(center - frame.lightDir * 10, center, { 0, 1, 0 }) * Ortho(extent, extent, 4, 16);

        // [S13] 패스 2의 픽셀 셰이더가 쓸 값
        frame.lightViewProj = light.viewProj;
        frame.bias = 0.0015f;                                    // 광원 깊이 단위 (0~1 = 거리 12)
        frame.normalOffset = 0.02f;                              // 월드 단위
        if (in.digit == 1) frame.bias = frame.normalOffset = 0;  // [실험 1] 보정 없음 → 줄무늬
        if (in.digit == 3) frame.bias = 0.05f;                   // [실험 3] 과한 보정 → 그림자가 떨어진다
        frame.pcf = !in.On('P');                                 // [실험 P] 한 번만 비교 → 계단
        frame.shadowAmbient = in.On('A');                        // [실험 A] 간접광까지 가리면
        return { { 0, { Identity(), Identity(), {} } }, { 1, { fit, NormalMatrix(fit), {} } } };
    }
};
