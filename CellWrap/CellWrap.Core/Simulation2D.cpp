#include <cellwrap/Simulation2D.h>

#include <algorithm>
#include <stdexcept>

namespace CellWrap
{
    // next pass read columns as contiguous rows
    static void blurRowsTransposed(const std::vector<float>& src, std::vector<float>& dst, std::size_t width, std::size_t height, std::size_t radius)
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

    Simulation2D::Simulation2D(uint32_t width, uint32_t height)
        : _grid{width, height, {}, {}, {}}
    {
        if (width < 3 || height < 3) { throw std::invalid_argument("at least 3x3"); }

        const auto count = static_cast<std::size_t>(width) * height;
        _grid.Current.resize(count);
        _grid.Solid.resize(count);
        _scratch.resize(count);
        _blurred.resize(count);
        CreateVolume();
    }

    void Simulation2D::SetSolid(uint32_t x, uint32_t y, bool solid)
    {
        if (x == 0 || x >= _grid.Width - 1 || y == 0 || y >= _grid.Height - 1) { throw std::out_of_range("bruh"); }

        const auto i = static_cast<std::size_t>(y) * _grid.Width + x;
        _grid.Solid[i] = solid;
        
        if (solid) { _grid.Current[i] = 1; }
    }

    void Simulation2D::CreateVolume()
    {
        auto& [width, height, current, next, solid] = _grid;
        for (std::size_t y = 1; y < height - 1; ++y)
        {
            std::fill_n(current.data() + y * width + 1, width - 2, uint8_t{1});
        }
        next = current;
    }

    std::size_t Simulation2D::Step(uint32_t radius, float threshold)
    {
        if (radius == 0 || !(threshold >= 0.0f && threshold <= 1.0f)) { throw std::invalid_argument("need a positive radius and a threshold in [0, 1]"); }

        auto& [width, height, current, next, solid] = _grid;
        std::copy(current.begin(), current.end(), _blurred.begin());
        for (int pass = 0; pass < 3; pass++)
        {
            blurRowsTransposed(_blurred, _scratch, width, height, radius);
            blurRowsTransposed(_scratch, _blurred, height, width, radius);
        }

        std::size_t changed = 0;
        for (std::size_t y = 1; y < height - 1; y++)
        {
            for (std::size_t x = 1; x < width - 1; x++)
            {
                const auto i = y * width + x;
                next[i] = solid[i] || _blurred[i] > threshold;
                changed += next[i] != current[i];
            }
        }

        current.swap(next);
        return changed;
    }
}
