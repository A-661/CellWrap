#include <cellwrap/Simulation3D.h>

#include "Blur.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace CellWrap
{
    constexpr int Radius = 10;

    Simulation3D::Simulation3D(uint32_t width, uint32_t height, uint32_t depth)
        : _grid{width, height, depth, {}, {}, {}}
    {
        if (width < 3 || height < 3 || depth < 3) throw std::invalid_argument("at least 3x3x3");

        constexpr std::size_t pad = 2 * Radius;
        if (width + pad > _padded.max_size() / (height + pad) / (depth + pad))
            throw std::length_error("Grid is too large");

        const auto count = static_cast<std::size_t>(width) * height * depth;
        _grid.Current.resize(count);
        _grid.Solid.resize(count);
        _padded.resize((width + pad) * (height + pad) * (depth + pad));
        CreateVolume();
    }

    void Simulation3D::SetSolid(uint32_t x, uint32_t y, uint32_t z, bool solid)
    {
        if (x == 0 || x >= _grid.Width - 1 || y == 0 || y >= _grid.Height - 1 || z == 0 || z >= _grid.Depth - 1)
            throw std::out_of_range("Solid must be inside the grid border");

        const auto i = (static_cast<std::size_t>(z) * _grid.Height + y) * _grid.Width + x;
        _grid.Solid[i] = solid;
        if (solid) _grid.Current[i] = 1;
    }

    void Simulation3D::CreateVolume()
    {
        auto& [width, height, depth, current, next, solid] = _grid;
        const double radius = std::min({width, height, depth}) * 0.5 - 1;
        for (uint32_t z = 1; z < depth - 1; ++z)
        {
            const double dz = z - (depth - 1) * 0.5;
            for (uint32_t y = 1; y < height - 1; ++y)
            {
                const double dy = y - (height - 1) * 0.5;
                for (uint32_t x = 1; x < width - 1; ++x)
                {
                    const double dx = x - (width - 1) * 0.5;
                    const auto i = (static_cast<std::size_t>(z) * height + y) * width + x;
                    current[i] = solid[i] || dx * dx + dy * dy + dz * dz <= radius * radius;
                }
            }
        }
        next = current;
    }

    // line majority
    std::size_t Simulation3D::Step()
    {
        auto& [width, height, depth, current, next, solid] = _grid;
        const auto row = static_cast<std::ptrdiff_t>(width) + 2 * Radius;
        const auto slice = row * (static_cast<std::ptrdiff_t>(height) + 2 * Radius);
        // Zero padding lets each line run its full length even at the edge.
        auto* origin = _padded.data() + Radius * (slice + row + 1);
        for (std::size_t z = 0; z < depth; ++z)
            for (std::size_t y = 0; y < height; ++y)
                std::copy_n(current.data() + (z * height + y) * width, width, origin + z * slice + y * row);

        struct Line { std::ptrdiff_t stride; int reach; };
        Line lines[49];
        int count = 0;
        for (int dz = 0; dz <= 2; ++dz)
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx)
                {
                    // Keep one primitive vector per line, ignoring its opposite and multiples.
                    if (dz == 0 && (dy < 0 || (dy == 0 && dx <= 0))) continue;
                    if (dx % 2 == 0 && dy % 2 == 0 && dz % 2 == 0) continue;
                    const double length = std::sqrt(dx * dx + dy * dy + dz * dz);
                    lines[count++] = {dz * slice + dy * row + dx, static_cast<int>(std::round(Radius / length))};
                }

        next = current;
        std::size_t changed = 0;
        for (std::size_t z = 1; z < depth - 1; ++z)
            for (std::size_t y = 1; y < height - 1; ++y)
                for (std::size_t x = 1; x < width - 1; ++x)
                {
                    const auto i = (z * height + y) * width + x;
                    if (solid[i]) continue;
                    const auto* cell = origin + z * slice + y * row + x;
                    if (cell[-1] == *cell && cell[1] == *cell && cell[-row] == *cell &&
                        cell[row] == *cell && cell[-slice] == *cell && cell[slice] == *cell) continue;

                    bool inside = false;
                    for (const auto& [stride, reach] : lines)
                    {
                        int sum = *cell;
                        for (int j = 1; j <= reach; ++j)
                            sum += cell[j * stride] + cell[-j * stride];

                        if (sum > 0.6 * (2 * reach + 1))
                        {
                            inside = true;
                            break;
                        }
                    }
                    next[i] = inside;
                    changed += next[i] != *cell;
                }

        current.swap(next);
        return changed;
    }

    // expanded 2d method. doesn't work at all
    std::size_t Simulation3D::StepBlur()
    {
        auto& [width, height, depth, current, next, solid] = _grid;
        constexpr int radius = 3;
        _blurred.assign(current.begin(), current.end());
        _scratch.resize(current.size());
        for (int pass = 0; pass < 3; ++pass)
        {
            // XYZ -> YZX -> ZXY -> XYZ
            for (auto length : {width, height, depth})
            {
                blurRowsTransposed(_blurred, _scratch, length, current.size() / length, radius);
                _blurred.swap(_scratch);
            }
        }

        std::size_t changed = 0;
        for (std::size_t z = 1; z < depth - 1; ++z)
            for (std::size_t y = 1; y < height - 1; ++y)
                for (std::size_t x = 1; x < width - 1; ++x)
                {
                    const auto i = (z * height + y) * width + x;
                    next[i] = solid[i] || _blurred[i] > 0.5f;
                    changed += next[i] != current[i];
                }

        current.swap(next);
        return changed;
    }
}
