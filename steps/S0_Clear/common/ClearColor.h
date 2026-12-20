#pragma once
#include <cmath>

// S0 공통: 시간 t(초)에 따른 "화면 지우기 색".
// DX11과 소프트웨어 렌더러가 같은 함수를 써서, 같은 시각에 같은 색이 나오는지 비교할 수 있다.
// (렌더러와 무관한 장면 데이터는 백엔드 밖에 둔다는 원칙의 첫 적용)

struct Rgba
{
    float r, g, b, a;
};

inline Rgba ClearColorAt(double t)
{
    constexpr double k = 2.0943951023931953;   // 120도: R, G, B 위상을 서로 엇갈리게
    auto channel = [t](double phase) { return static_cast<float>(0.35 + 0.25 * std::sin(t * 0.8 + phase)); };
    return { channel(0.0), channel(k), channel(2.0 * k), 1.0f };
}
