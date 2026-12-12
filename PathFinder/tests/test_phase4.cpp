#include "AStar.hpp"
#include "BFS.hpp"
#include "Dijkstra.hpp"
#include "Grid.hpp"

#include <cassert>
#include <iostream>

namespace {

void testWeightedTerrainLowestCostPath() {
    // 5x5 grid: Start at (2, 0), Destination at (2, 4).
    // Direct middle row (row 2, cols 1..3) is Water (cost 10 each -> direct cost = 31).
    // Detour around top row (cols 0..4 via row 0) uses Normal cells (cost 1 each -> cost = 8).
    pf::Grid grid(5, 5);
    grid.setStart({2, 0});
    grid.setDestination({2, 4});

    grid.setTerrain({2, 1}, pf::TerrainType::Water);
    grid.setTerrain({2, 2}, pf::TerrainType::Water);
    grid.setTerrain({2, 3}, pf::TerrainType::Water);
    // Also place Mud on row 1 and row 3 so row 0 / row 4 detour is clearly cheapest
    grid.setTerrain({1, 2}, pf::TerrainType::Mud);
    grid.setTerrain({3, 2}, pf::TerrainType::Mud);

    pf::BFS bfs;
    const auto bfsRes = bfs.runAll(grid);
    assert(bfsRes.found);
    assert(bfsRes.pathLength == 4);
    assert(bfsRes.totalCost == 31);  // 10 + 10 + 10 + 1 (ignores weights)

    pf::Dijkstra dijkstra;
    const auto dijkstraRes = dijkstra.runAll(grid);
    assert(dijkstraRes.found);
    assert(dijkstraRes.totalCost == 8);  // Goes around Water & Mud

    pf::AStar astar;
    const auto astarRes = astar.runAll(grid);
    assert(astarRes.found);
    assert(astarRes.totalCost == dijkstraRes.totalCost);  // Optimal cost = 8
    assert(astarRes.visitedCount <= dijkstraRes.visitedCount);
}

void testNoPossiblePath() {
    pf::Grid grid(5, 5);
    grid.setStart({2, 0});
    grid.setDestination({2, 4});

    for (int r = 0; r < 5; ++r) {
        grid.setTerrain({r, 2}, pf::TerrainType::Obstacle);
    }

    pf::Dijkstra dijkstra;
    pf::AStar astar;
    assert(!dijkstra.runAll(grid).found);
    assert(!astar.runAll(grid).found);
}

void testStartEqualsDestination() {
    pf::Grid grid(5, 5);
    grid.setStart({2, 2});
    grid.setDestination({2, 2});

    pf::Dijkstra dijkstra;
    const auto dRes = dijkstra.runAll(grid);
    assert(dRes.found && dRes.pathLength == 0 && dRes.totalCost == 0);

    pf::AStar astar;
    const auto aRes = astar.runAll(grid);
    assert(aRes.found && aRes.pathLength == 0 && aRes.totalCost == 0);
}

void testBlockedStartOrDestination() {
    pf::Grid grid(5, 5);
    grid.setStart({0, 0});
    grid.setDestination({4, 4});

    pf::Dijkstra dijkstra;
    pf::AStar astar;

    grid.setTerrain({0, 0}, pf::TerrainType::Obstacle);
    assert(!dijkstra.runAll(grid).found);
    assert(!astar.runAll(grid).found);

    grid.setTerrain({0, 0}, pf::TerrainType::Normal);
    grid.setTerrain({4, 4}, pf::TerrainType::Obstacle);
    assert(!dijkstra.runAll(grid).found);
    assert(!astar.runAll(grid).found);
}

void testOneRowAndOneColumnWeightedGrids() {
    // 1x5 row with Mud (cost 5) and Water (cost 10): total = 5 + 10 + 1 + 1 = 17
    pf::Grid oneRow(1, 5);
    oneRow.setStart({0, 0});
    oneRow.setDestination({0, 4});
    oneRow.setTerrain({0, 1}, pf::TerrainType::Mud);
    oneRow.setTerrain({0, 2}, pf::TerrainType::Water);

    pf::Dijkstra dijkstra;
    pf::AStar astar;
    assert(dijkstra.runAll(oneRow).totalCost == 17);
    assert(astar.runAll(oneRow).totalCost == 17);

    // 5x1 column with Mud (cost 5): total = 5 + 1 + 1 + 1 = 8
    pf::Grid oneCol(5, 1);
    oneCol.setStart({0, 0});
    oneCol.setDestination({4, 0});
    oneCol.setTerrain({1, 0}, pf::TerrainType::Mud);
    assert(dijkstra.runAll(oneCol).totalCost == 8);
    assert(astar.runAll(oneCol).totalCost == 8);
}

}  // namespace

int main() {
    testWeightedTerrainLowestCostPath();
    testNoPossiblePath();
    testStartEqualsDestination();
    testBlockedStartOrDestination();
    testOneRowAndOneColumnWeightedGrids();

    std::cout << "All Phase 4 Dijkstra & A* tests passed!\n";
    return 0;
}
