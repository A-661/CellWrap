#include <cellwrap/Simulation2D.h>

#include <cassert>

int main()
{
    CellWrap::Simulation2D sim(6, 5);
    sim.SetSolid(1, 1);
    const auto& grid = sim.Grid();
    const auto initial = grid.Current;

    auto changed = sim.Step(1);
    assert(changed == 9);
    assert(grid.Next == initial);
    assert(grid.Current[7] && grid.Current[14] && grid.Current[15]);

    changed = sim.Step(1);
    assert(changed == 2);
    assert(grid.Current == grid.Solid);
    changed = sim.Step(1);
    assert(changed == 0);

    sim.CreateVolume();
    assert(grid.Current == initial && grid.Solid[7]);
}
