#include "Framebuffer.h"
#include <cstdio>

bool SavePPM(const Framebuffer& fb, const std::string& path)
{
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f)
        return false;

    std::fprintf(f, "P6\n%d %d\n255\n", fb.width, fb.height);
    std::vector<uint8_t> row(static_cast<size_t>(fb.width) * 3);
    for (int y = 0; y < fb.height; ++y)
    {
        for (int x = 0; x < fb.width; ++x)
        {
            const uint32_t p = fb.At(x, y);
            row[x * 3 + 0] = static_cast<uint8_t>(p >> 16);   // R
            row[x * 3 + 1] = static_cast<uint8_t>(p >> 8);    // G
            row[x * 3 + 2] = static_cast<uint8_t>(p);         // B
        }
        std::fwrite(row.data(), 1, row.size(), f);
    }
    return std::fclose(f) == 0;
}
