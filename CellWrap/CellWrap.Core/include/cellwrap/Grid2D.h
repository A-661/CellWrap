#pragma once
#include <stdint.h>
#include <vector>

namespace CellWrap
{
    struct Grid2D
    {
        uint32_t Width;
        uint32_t Height;

        std::vector<uint8_t> Current;
        std::vector<uint8_t> Next;
        std::vector<uint8_t> Solid; // solid obj mask
    };
}
