#pragma once

#include <span>
#include <stdint.h>
#include <vector>

namespace CellWrap
{
    struct Point2D
    {
        float X, Y;
    };

    struct Segment2D
    {
        Point2D A, B;
    };

    // nonzero cells are inside, int coordinates mark cell centers
    // zero border closes the contours, diagonally touching cells stay separate
    [[nodiscard]] std::vector<Segment2D> MarchingSquares(std::span<const uint8_t> cells, uint32_t width, uint32_t height);
}
