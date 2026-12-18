#pragma once

#include <algorithm>
#include <vector>

namespace CellWrap
{
    // next pass read columns as contiguous rows
    inline void blurRowsTransposed(const std::vector<float>& src, std::vector<float>& dst, std::size_t width, std::size_t height, std::size_t radius)
    {
        const double scale = 1.0 / (2.0 * radius + 1.0);
        for (std::size_t y = 0; y < height; y++)
        {
            const float* row = src.data() + y * width;
            double sum = 0;
            for (std::size_t x = 0; x < std::min(radius, width); x++)
            {
                sum += row[x];
            }

            for (std::size_t x = 0; x < width; x++)
            {
                if (x + radius < width) { sum += row[x + radius]; }
                if (x > radius) { sum -= row[x - radius - 1]; }

                dst[x * height + y] = static_cast<float>(sum * scale);
            }
        }
    }
}
