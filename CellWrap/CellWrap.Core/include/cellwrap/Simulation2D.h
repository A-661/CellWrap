#pragma once

#include <cellwrap/Grid2D.h>

namespace CellWrap
{
    class Simulation2D
    {
    public:
        explicit Simulation2D(uint32_t width = 256, uint32_t height = 256);

        [[nodiscard]] const Grid2D& Grid() const noexcept { return _grid; }
        void SetSolid(uint32_t x, uint32_t y, bool solid = true);
        void CreateVolume();
        std::size_t Step(uint32_t radius = 5, float threshold = 0.5f);

    private:
        Grid2D _grid;
        std::vector<float> _scratch;
        std::vector<float> _blurred;
    };
}
