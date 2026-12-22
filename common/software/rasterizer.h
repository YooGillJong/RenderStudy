#pragma once
#include <vector>
#include "framebuffer.h"

// S1~S7에서 만든 래스터라이저를 어떤 정점 출력(N개의 float)에도 쓸 수 있게 정리한 것.
//   클리핑(S4) → ÷w(S4) → 뷰포트(S1) → 컬링(S6) → 엣지 판정(S1, S2) → 깊이(S5) → 원근 보정 보간(S7) → 픽셀 함수

template <int N>
struct Varying           // 정점 셰이더의 출력
{
    Vec4  pos;           // Clip 좌표
    float v[N] = {};     // 픽셀로 보간해 넘길 값들
};

struct RasterState { bool cullBack = true, wireframe = false; };

struct DepthBuffer
{
    int width = 0, height = 0;
    std::vector<float> d;
    void Clear(int w, int h) { width = w; height = h; d.assign(size_t(w) * h, 1.0f); }
    float& At(int x, int y) { return d[size_t(y) * width + x]; }
    float  At(int x, int y) const { return d[size_t(y) * width + x]; }
};

template <int N>
class TriangleSetup      // 삼각형 하나의 엣지 함수와 속성
{
public:
    bool Init(const Varying<N>* const in[3], int width, int height, const RasterState& state)
    {
        for (int i = 0; i < 3; ++i)
        {
            s_[i] = in[i];
            invW_[i] = 1.0f / in[i]->pos.w;
            z_[i] = in[i]->pos.z * invW_[i];
            x_[i] = std::llround((in[i]->pos.x * invW_[i] + 1) * 0.5f * width * 256.0f);
            y_[i] = std::llround((1 - in[i]->pos.y * invW_[i]) * 0.5f * height * 256.0f);
        }
        int64_t area = Edge(0, 1, x_[2], y_[2]);
        if (area == 0 || (state.cullBack && area < 0)) return false;
        if (area < 0)
        {
            std::swap(s_[1], s_[2]); std::swap(invW_[1], invW_[2]); std::swap(z_[1], z_[2]);
            std::swap(x_[1], x_[2]); std::swap(y_[1], y_[2]);
            area = -area;
        }
        invArea_ = 1.0 / double(area);
        for (int i = 0; i < 3; ++i)      // Top-Left 규칙
        {
            const int a = (i + 1) % 3, b = (i + 2) % 3;
            bias_[i] = ((y_[a] == y_[b] && x_[b] > x_[a]) || y_[b] < y_[a]) ? 0 : -1;
        }
        x0 = int(std::clamp<int64_t>(std::min({ x_[0], x_[1], x_[2] }) >> 8, 0, width));
        x1 = int(std::clamp<int64_t>(std::max({ x_[0], x_[1], x_[2] }) >> 8, -1, width - 1));
        y0 = int(std::clamp<int64_t>(std::min({ y_[0], y_[1], y_[2] }) >> 8, 0, height));
        y1 = int(std::clamp<int64_t>(std::max({ y_[0], y_[1], y_[2] }) >> 8, -1, height - 1));
        return true;
    }
    // 픽셀 중심의 무게중심 좌표. 삼각형 밖이면 false
    bool Barycentric(int x, int y, float l[3]) const
    {
        bool inside = true;
        for (int i = 0; i < 3; ++i)
        {
            const int64_t w = Edge((i + 1) % 3, (i + 2) % 3, int64_t(x) * 256 + 128, int64_t(y) * 256 + 128);
            inside &= w + bias_[i] >= 0;
            l[i] = float(double(w) * invArea_);
        }
        return inside;
    }
    float Depth(const float l[3]) const { return z_[0] * l[0] + z_[1] * l[1] + z_[2] * l[2]; }
    void  Interpolate(const float l[3], float out[N]) const      // 원근 보정
    {
        float q[3] = { l[0] * invW_[0], l[1] * invW_[1], l[2] * invW_[2] };
        const float inv = 1.0f / (q[0] + q[1] + q[2]);
        for (int k = 0; k < N; ++k)
            out[k] = (s_[0]->v[k] * q[0] + s_[1]->v[k] * q[1] + s_[2]->v[k] * q[2]) * inv;
    }
    int x0 = 0, x1 = -1, y0 = 0, y1 = -1;

private:
    int64_t Edge(int a, int b, int64_t px, int64_t py) const
    {
        return (x_[b] - x_[a]) * (py - y_[a]) - (y_[b] - y_[a]) * (px - x_[a]);
    }
    const Varying<N>* s_[3] = {};
    float   invW_[3] = {}, z_[3] = {};
    int64_t x_[3] = {}, y_[3] = {}, bias_[3] = {};
    double  invArea_ = 0;
};

// 픽셀 함수가 받는 것. v = 보간된 값
template <int N>
struct Fragment
{
    int x, y;
    float v[N];
    const TriangleSetup<N>* tri;
    // 옆 픽셀에서의 값 (ddx/ddy를 구할 때 사용, S8). 삼각형 밖이어도 평면을 연장해 계산한다
    void Neighbor(int dx, int dy, float out[N]) const
    {
        float l[3];
        tri->Barycentric(x + dx, y + dy, l);
        tri->Interpolate(l, out);
    }
};

// 인덱스 범위의 삼각형을 그린다. pixel(Fragment)는 깊이 테스트를 통과한 픽셀마다 불린다.
template <int N, class PixelFn>
void DrawTriangles(DepthBuffer& depth, const std::vector<Varying<N>>& verts, const std::vector<uint32_t>& indices,
                   size_t first, size_t count, const RasterState& state, PixelFn&& pixel)
{
    for (size_t i = first; i + 2 < first + count; i += 3)
    {
        // near 클리핑: 최대 4각형
        Varying<N> poly[4];
        int n = 0;
        for (int k = 0; k < 3; ++k)
        {
            const Varying<N>& a = verts[indices[i + k]];
            const Varying<N>& b = verts[indices[i + (k + 1) % 3]];
            if (a.pos.z >= 0) poly[n++] = a;
            if ((a.pos.z >= 0) != (b.pos.z >= 0))
            {
                const float t = a.pos.z / (a.pos.z - b.pos.z);
                poly[n].pos = Lerp(a.pos, b.pos, t);
                for (int m = 0; m < N; ++m) poly[n].v[m] = a.v[m] + (b.v[m] - a.v[m]) * t;
                ++n;
            }
        }
        for (int k = 1; k + 1 < n; ++k)
        {
            const Varying<N>* const tri[3] = { &poly[0], &poly[k], &poly[k + 1] };
            TriangleSetup<N> setup;
            if (!setup.Init(tri, depth.width, depth.height, state)) continue;
            for (int y = setup.y0; y <= setup.y1; ++y)
                for (int x = setup.x0; x <= setup.x1; ++x)
                {
                    float l[3];
                    if (!setup.Barycentric(x, y, l)) continue;
                    // 와이어프레임 근사: 이웃 픽셀 중 하나라도 삼각형 밖이면 가장자리다
                    if (state.wireframe)
                    {
                        float t[3];
                        if (setup.Barycentric(x + 1, y, t) && setup.Barycentric(x - 1, y, t) &&
                            setup.Barycentric(x, y + 1, t) && setup.Barycentric(x, y - 1, t)) continue;
                    }
                    const float z = setup.Depth(l);
                    float& stored = depth.At(x, y);
                    if (z >= stored) continue;
                    stored = z;
                    Fragment<N> f{ x, y, {}, &setup };
                    setup.Interpolate(l, f.v);
                    pixel(f);
                }
        }
    }
}
