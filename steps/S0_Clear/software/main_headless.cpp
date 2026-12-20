// S0 · 소프트웨어 렌더러, 창 없이 실행 (Windows, Linux, macOS 공통)
//
// 창 대신 이미지 파일로 "Present"한다. 렌더링 결과를 자동으로 검사할 수도 있다.
//   사용법: S0_software_headless [출력 폴더]
//   결과  : s0_t0.ppm, s0_t2.ppm, s0_resized.ppm 과 검사 결과(PASS/FAIL)

#include <cstdio>
#include <string>

#include "ClearColor.h"
#include "Framebuffer.h"

namespace
{
int g_failures = 0;

void Expect(bool ok, const char* what)
{
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++g_failures;
}

bool AllPixelsAre(const Framebuffer& fb, uint32_t color)
{
    for (uint32_t p : fb.pixels)
        if (p != color)
            return false;
    return true;
}

void PrintColor(const char* label, uint32_t p)
{
    std::printf("  %s = 0x%08X  (R %3u, G %3u, B %3u)\n", label, p,
                (p >> 16) & 0xFF, (p >> 8) & 0xFF, p & 0xFF);
}
} // namespace

int main(int argc, char** argv)
{
    const std::string out = argc > 1 ? std::string(argv[1]) + "/" : std::string();

    Framebuffer fb;
    fb.Resize(320, 180);

    // 프레임 1: t = 0초
    const Rgba c0 = ClearColorAt(0.0);
    const uint32_t p0 = PackColor(c0.r, c0.g, c0.b, c0.a);
    fb.Clear(p0);
    std::printf("프레임 t=0s (%dx%d)\n", fb.width, fb.height);
    PrintColor("지우기 색", p0);
    Expect(AllPixelsAre(fb, p0), "모든 픽셀이 지우기 색");
    Expect(SavePPM(fb, out + "s0_t0.ppm"), "s0_t0.ppm 저장");

    // 프레임 2: t = 2초. 다시 지우면 이전 프레임 색이 남지 않아야 한다
    const Rgba c2 = ClearColorAt(2.0);
    const uint32_t p2 = PackColor(c2.r, c2.g, c2.b, c2.a);
    fb.Clear(p2);
    std::printf("프레임 t=2s\n");
    PrintColor("지우기 색", p2);
    Expect(p2 != p0, "시간이 지나면 색이 바뀜");
    Expect(AllPixelsAre(fb, p2), "이전 프레임 색이 남지 않음");
    Expect(SavePPM(fb, out + "s0_t2.ppm"), "s0_t2.ppm 저장");

    // 창 크기 변경: 버퍼를 다시 만든 뒤 지운다 (DX11의 ResizeBuffers + RTV 재생성)
    fb.Resize(200, 300);
    fb.Clear(p2);
    std::printf("크기 변경 후 (%dx%d)\n", fb.width, fb.height);
    Expect(fb.pixels.size() == 200u * 300u, "픽셀 배열 크기 = 새 크기");
    Expect(AllPixelsAre(fb, p2), "새 버퍼도 지우기 색");
    Expect(SavePPM(fb, out + "s0_resized.ppm"), "s0_resized.ppm 저장");

    // 최소화: 크기 0에서도 터지지 않아야 한다
    fb.Resize(0, 0);
    fb.Clear(p2);
    Expect(fb.pixels.empty(), "0x0 크기에서도 안전");

    std::printf("%s (실패 %d개)\n", g_failures ? "결과: FAIL" : "결과: PASS", g_failures);
    return g_failures ? 1 : 0;
}
