#include <cellwrap/MarchingSquares.h>

#include <stdexcept>

namespace CellWrap
{
    std::vector<Segment2D> MarchingSquares(std::span<const uint8_t> cells, uint32_t width, uint32_t height)
    {
        if (cells.size() != static_cast<uint64_t>(width) * height)
            throw std::invalid_argument("Cell count must match width and height");
        if (width < 2 || height < 2) return {};

        std::vector<Segment2D> segments;
        for (std::size_t y = 0; y + 1 < height; ++y)
        {
            for (std::size_t x = 0; x + 1 < width; ++x)
            {
                const auto i = y * width + x;
                const int mask = (cells[i] ? 1 : 0) | (cells[i + 1] ? 2 : 0) |
                    (cells[i + width + 1] ? 4 : 0) | (cells[i + width] ? 8 : 0);
                if (mask == 0 || mask == 15) continue;

                const float cx = static_cast<float>(x) + 0.5f;
                const float cy = static_cast<float>(y) + 0.5f;
                const Point2D left{cx - 0.5f, cy}, right{cx + 0.5f, cy};
                const Point2D bottom{cx, cy - 0.5f}, top{cx, cy + 0.5f};
                
                // bruh what a great code
                switch (mask)
                {
                case 1: case 14: segments.push_back({left, bottom}); break;
                case 2: case 13: segments.push_back({bottom, right}); break;
                case 3: case 12: segments.push_back({left, right}); break;
                case 4: case 11: segments.push_back({right, top}); break;
                case 6: case 9:  segments.push_back({bottom, top}); break;
                case 7: case 8:  segments.push_back({top, left}); break;
                // diagonally touching inside cells stay separate
                case 5:
                    segments.push_back({left, bottom});
                    segments.push_back({right, top});
                    break;
                case 10:
                    segments.push_back({bottom, right});
                    segments.push_back({top, left});
                    break;
                }
            }
        }
        return segments;
    }
}
