// 창 없이 한 프레임을 그려 이미지로 저장한다 (모든 OS).
//   S1_headless --capture out.ppm --time 1 --keys R --size 640x360
#include <cstdio>
#include "framebuffer.h"

int main(int argc, char** argv)
{
    Options o = ParseOptions(argc, argv);
    if (o.capture.empty()) o.capture = "out.ppm";

    FrameInput in;
    in.width = o.width;
    in.height = o.height;
    in.time = o.time;
    ApplyKeys(in, o.keys);

    Framebuffer fb;
    fb.Resize(o.width, o.height);
    Load();
    Render(fb, in);
    const bool ok = SavePPM(fb, o.capture);
    std::printf("%s %s (%dx%d)\n", ok ? "저장:" : "저장 실패:", o.capture.c_str(), fb.width, fb.height);
    return ok ? 0 : 1;
}
