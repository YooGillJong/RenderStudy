#pragma once
#include "app.h"
#include "math3d.h"

// 원점을 바라보며 도는 카메라. 방향키 = 회전, W/S = 가까이/멀리
struct OrbitCamera
{
    float yaw = 0.6f, pitch = 0.45f, dist = 4.5f;
    Vec3  target{ 0, 0, 0 };

    void Update(const FrameInput& in)
    {
        const float dt = static_cast<float>(in.dt);
        yaw += in.Axis(KEY_RIGHT, KEY_LEFT) * 1.5f * dt;
        // 정확히 위/아래를 보면 LookAt의 up과 평행해져 행렬이 깨지므로 ±90도 전에 멈춘다
        pitch = std::clamp(pitch + in.Axis(KEY_DOWN, KEY_UP) * 1.2f * dt, -1.5f, 1.5f);
        dist = std::clamp(dist + in.Axis('W', 'S') * 3.0f * dt, 0.3f, 30.0f);
    }
    Vec3 Eye() const
    {
        return target + Vec3{ -std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch) } * dist;
    }
    Mat4 View() const { return LookAt(Eye(), target, { 0, 1, 0 }); }
    static Mat4 Projection(const FrameInput& in) { return Perspective(kPi / 3, in.Aspect(), 0.1f, 100.0f); }
    Mat4 ViewProj(const FrameInput& in) const { return View() * Projection(in); }
};
