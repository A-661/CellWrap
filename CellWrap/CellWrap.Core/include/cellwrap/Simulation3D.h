#pragma once

#include <cellwrap/Grid3D.h>

namespace CellWrap
{
    class Simulation3D
    {
    public:
        explicit Simulation3D(uint32_t width = 64, uint32_t height = 64, uint32_t depth = 64);

        [[nodiscard]] const Grid3D& Grid() const noexcept { return _grid; }
        void SetSolid(uint32_t x, uint32_t y, uint32_t z, bool solid = true);
        void CreateVolume();
        std::size_t Step();
        std::size_t StepBlur();

    private:
        Grid3D _grid;
        std::vector<uint8_t> _padded;
        std::vector<float> _scratch;
        std::vector<float> _blurred;
    };
}
