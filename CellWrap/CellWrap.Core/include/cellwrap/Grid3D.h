#pragma once

#include <stdint.h>
#include <vector>

namespace CellWrap
{
    struct Grid3D
    {
        uint32_t Width;
        uint32_t Height;
        uint32_t Depth;

        // (z * Height + y) * Width + x, with an empty outer layer
        std::vector<uint8_t> Current;
        std::vector<uint8_t> Next;
        std::vector<uint8_t> Solid;
    };
}
