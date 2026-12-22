#pragma once
#include "assets.h"
#include "camera.h"
#include "obj_loader.h"     // [S9] 파일 → MeshData. 이 단계의 핵심

struct Scene
{
    MeshData model, unflipped;   // [실험 R] 감김을 뒤집지 않고 읽은 것
    Mat4 fit;
    OrbitCamera camera;

    void Load()
    {
        model = LoadObj(AssetPath("model.obj"));
        unflipped = LoadObj(AssetPath("model.obj"), false);
        fit = FitToGround(model, 2.4f);      // 원본은 크기가 약 70이고 원점에서 멀리 떨어져 있다
        camera.target = { 0, 1.1f, 0 };
        camera.dist = 3.6f;
        camera.pitch = 0.3f;
    }
    Mat4 World(const FrameInput& in) const { return fit * RotateY(float(in.time) * 0.5f); }
};

struct PerObject
{
    Mat4 worldViewProj;
    Mat4 normalMatrix;
    Vec4 color;          // 재질 색(선형), w = 1이면 법선을 색으로 표시
};
