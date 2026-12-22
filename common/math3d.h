#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// 모든 백엔드가 함께 쓰는 수학. 규약은 하나로 고정한다.
//   행 벡터 (v * M), 왼손 좌표계(+z가 화면 안쪽), NDC z = 0~1  → Direct3D와 같다.
//   HLSL에서는 #pragma pack_matrix(row_major)로 맞춰 전치 없이 그대로 올린다.

constexpr float kPi = 3.14159265358979f;

struct Vec2 { float x = 0, y = 0; };
struct Vec3 { float x = 0, y = 0, z = 0; };
struct Vec4
{
    float x = 0, y = 0, z = 0, w = 0;
    Vec4() = default;
    Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    Vec4(Vec3 v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}
    Vec3 xyz() const { return { x, y, z }; }
};

inline Vec2 operator+(Vec2 a, Vec2 b) { return { a.x + b.x, a.y + b.y }; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return { a.x - b.x, a.y - b.y }; }
inline Vec2 operator*(Vec2 a, float s) { return { a.x * s, a.y * s }; }
inline float Length(Vec2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }

inline Vec3 operator+(Vec3 a, Vec3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline Vec3 operator-(Vec3 a) { return { -a.x, -a.y, -a.z }; }
inline Vec3 operator*(Vec3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
inline Vec3 operator*(Vec3 a, Vec3 b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }   // 성분별 곱
inline float Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 Cross(Vec3 a, Vec3 b)
{
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
inline float Length(Vec3 a) { return std::sqrt(Dot(a, a)); }
inline Vec3 Normalize(Vec3 a)
{
    const float len = Length(a);
    return len > 1e-12f ? a * (1.0f / len) : a;
}
inline Vec3 Lerp(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
inline Vec4 Lerp(Vec4 a, Vec4 b, float t)
{
    return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t };
}
inline float Saturate(float v) { return std::clamp(v, 0.0f, 1.0f); }

struct Mat4 { float m[4][4] = {}; };

inline Mat4 operator*(const Mat4& a, const Mat4& b)
{
    Mat4 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            for (int k = 0; k < 4; ++k)
                r.m[i][j] += a.m[i][k] * b.m[k][j];
    return r;
}
inline Vec4 operator*(Vec4 v, const Mat4& a)
{
    return { v.x * a.m[0][0] + v.y * a.m[1][0] + v.z * a.m[2][0] + v.w * a.m[3][0],
             v.x * a.m[0][1] + v.y * a.m[1][1] + v.z * a.m[2][1] + v.w * a.m[3][1],
             v.x * a.m[0][2] + v.y * a.m[1][2] + v.z * a.m[2][2] + v.w * a.m[3][2],
             v.x * a.m[0][3] + v.y * a.m[1][3] + v.z * a.m[2][3] + v.w * a.m[3][3] };
}

inline Mat4 Scale(float x, float y, float z)
{
    return { { { x, 0, 0, 0 }, { 0, y, 0, 0 }, { 0, 0, z, 0 }, { 0, 0, 0, 1 } } };
}
inline Mat4 Identity() { return Scale(1, 1, 1); }
inline Mat4 Translate(float x, float y, float z)
{
    return { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { x, y, z, 1 } } };
}
inline Mat4 RotateX(float a)
{
    const float c = std::cos(a), s = std::sin(a);
    return { { { 1, 0, 0, 0 }, { 0, c, s, 0 }, { 0, -s, c, 0 }, { 0, 0, 0, 1 } } };
}
inline Mat4 RotateY(float a)
{
    const float c = std::cos(a), s = std::sin(a);
    return { { { c, 0, -s, 0 }, { 0, 1, 0, 0 }, { s, 0, c, 0 }, { 0, 0, 0, 1 } } };
}
inline Mat4 RotateZ(float a)
{
    const float c = std::cos(a), s = std::sin(a);
    return { { { c, s, 0, 0 }, { -s, c, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } } };
}
inline Mat4 LookAt(Vec3 eye, Vec3 target, Vec3 up)
{
    const Vec3 z = Normalize(target - eye);
    const Vec3 x = Normalize(Cross(up, z));
    const Vec3 y = Cross(z, x);
    return { { { x.x, y.x, z.x, 0 }, { x.y, y.y, z.y, 0 }, { x.z, y.z, z.z, 0 },
               { -Dot(x, eye), -Dot(y, eye), -Dot(z, eye), 1 } } };
}
inline Mat4 Perspective(float fovY, float aspect, float n, float f)
{
    const float h = 1.0f / std::tan(fovY * 0.5f);
    const float q = f / (f - n);
    return { { { h / aspect, 0, 0, 0 }, { 0, h, 0, 0 }, { 0, 0, q, 1 }, { 0, 0, -n * q, 0 } } };
}
inline Mat4 Ortho(float width, float height, float n, float f)
{
    const float q = 1.0f / (f - n);
    return { { { 2 / width, 0, 0, 0 }, { 0, 2 / height, 0, 0 }, { 0, 0, q, 0 }, { 0, 0, -n * q, 1 } } };
}
inline Mat4 Transpose(const Mat4& a)
{
    Mat4 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            r.m[i][j] = a.m[j][i];
    return r;
}
// 법선용 역전치 행렬. 3x3의 여인수 행렬 / 행렬식 = 역행렬의 전치.
inline Mat4 NormalMatrix(const Mat4& a)
{
    const Vec3 r0{ a.m[0][0], a.m[0][1], a.m[0][2] };
    const Vec3 r1{ a.m[1][0], a.m[1][1], a.m[1][2] };
    const Vec3 r2{ a.m[2][0], a.m[2][1], a.m[2][2] };
    const Vec3 c0 = Cross(r1, r2), c1 = Cross(r2, r0), c2 = Cross(r0, r1);
    const float inv = 1.0f / Dot(r0, c0);
    return { { { c0.x * inv, c0.y * inv, c0.z * inv, 0 }, { c1.x * inv, c1.y * inv, c1.z * inv, 0 },
               { c2.x * inv, c2.y * inv, c2.z * inv, 0 }, { 0, 0, 0, 1 } } };
}
inline Vec3 TransformDir(Vec3 v, const Mat4& a) { return (Vec4(v, 0) * a).xyz(); }

// sRGB <-> 선형 (S7부터 사용)
inline float SrgbToLinear(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
inline float LinearToSrgb(float c)
{
    c = Saturate(c);
    return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}
inline Vec3 SrgbToLinear(Vec3 c) { return { SrgbToLinear(c.x), SrgbToLinear(c.y), SrgbToLinear(c.z) }; }
