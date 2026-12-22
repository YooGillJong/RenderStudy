#pragma once
#include "assets.h"
#include "camera.h"
#include "obj_loader.h"

struct PerFrame
{
    Mat4  viewProj;
    Vec3  cameraPos;  float shininess = 48;     // [S11] 스페큘러는 보는 위치에 따라 달라진다
    Vec3  lightPos;   float lightRange = 7;     // [S11] 점광원: 방향이 아니라 위치
    Vec3  lightColor; float pad0 = 0;
    Vec3  ambient;    float pad1 = 0;
    int   gouraud = 0, phong = 0, noSpecular = 0, pad2 = 0;
};
struct PerObject
{
    Mat4 world;
    Mat4 normalMatrix;
    Vec4 color;                                 // w = 1이면 조명 없이 색만 (광원 표시용)
};
static_assert(sizeof(PerFrame) == 144 && sizeof(PerObject) == 144);

struct DrawItem { int mesh; PerObject object; };

struct Scene
{
    std::vector<MeshData> meshes;
    Mat4 fit;
    OrbitCamera camera;

    void Load()
    {
        meshes = { MakePlane(4, SrgbToLinear(Vec3{ 0.55f, 0.57f, 0.60f })), LoadObj(AssetPath("model.obj")), MakeBox(0.06f, { 1, 0.95f, 0.8f }) };
        fit = FitToGround(meshes[1], 2.4f);
        camera.target = { 0, 1.0f, 0 };
        camera.dist = 4.2f;
    }
    std::vector<DrawItem> Update(const FrameInput& in, PerFrame& frame)
    {
        camera.Update(in);
        frame.viewProj = camera.ViewProj(in);
        frame.cameraPos = camera.Eye();
        const float a = float(in.time) * 0.8f - 1.6f;
        frame.lightPos = { 1.7f * std::sin(a), 1.7f + 0.5f * std::sin(a * 1.7f), -1.7f * std::cos(a) };
        frame.lightColor = Vec3{ 1.0f, 0.93f, 0.80f } * 5.0f;    // 감쇠로 줄어드는 만큼 세게
        frame.ambient = { 0.03f, 0.035f, 0.05f };
        frame.gouraud = in.On('G');                              // [실험 G]
        frame.phong = in.On('P');                                // [실험 P]
        frame.noSpecular = in.On('O');                           // [실험 O]
        return { { 0, { Identity(), Identity(), {} } },
                 { 1, { fit, NormalMatrix(fit), {} } },
                 { 2, { Translate(frame.lightPos.x, frame.lightPos.y, frame.lightPos.z), Identity(), { 0, 0, 0, 1 } } } };
    }
};
