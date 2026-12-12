#include "BFS.hpp"
#include "DFS.hpp"
#include "Grid.hpp"

#include <cassert>
#include <iostream>

namespace {

void testBfsFindsShortestPathAndDfsMayBeLonger() {
    // Open 10x10 grid with start at (5, 1) and destination at (5, 8)
    pf::Grid grid(10, 10);
    grid.setStart({5, 1});
    grid.setDestination({5, 8});

    pf::BFS bfs;
    const auto bfsResult = bfs.runAll(grid);
    assert(bfsResult.finished);
    assert(bfsResult.found);
    assert(bfsResult.pathLength == 7);  // Straight horizontal Manhattan distance

    pf::DFS dfs;
    const auto dfsResult = dfs.runAll(grid);
    assert(dfsResult.finished);
    assert(dfsResult.found);
    // DFS is not guaranteed to find the shortest path; on this grid it takes a longer route
    assert(dfsResult.pathLength >= bfsResult.pathLength);
}

void testNoPossiblePath() {
    pf::Grid grid(5, 5);
    grid.setStart({2, 0});
    grid.setDestination({2, 4});

    // Build an impassable vertical wall along column 2
    for (int r = 0; r < 5; ++r) {
        grid.setTerrain({r, 2}, pf::TerrainType::Obstacle);
    }

    pf::BFS bfs;
    const auto bfsResult = bfs.runAll(grid);
    assert(bfsResult.finished);
    assert(!bfsResult.found);
    assert(bfsResult.path.empty());

    pf::DFS dfs;
    const auto dfsResult = dfs.runAll(grid);
    assert(dfsResult.finished);
    assert(!dfsResult.found);
    assert(dfsResult.path.empty());
}

void testStartEqualsDestination() {
    pf::Grid grid(5, 5);
    grid.setStart({2, 2});
    grid.setDestination({2, 2});

    pf::BFS bfs;
    const auto bfsResult = bfs.runAll(grid);
    assert(bfsResult.finished);
    assert(bfsResult.found);
    assert(bfsResult.pathLength == 0);
    assert(bfsResult.totalCost == 0);
    assert(bfsResult.path.size() == 1);

    pf::DFS dfs;
    const auto dfsResult = dfs.runAll(grid);
    assert(dfsResult.finished);
    assert(dfsResult.found);
    assert(dfsResult.pathLength == 0);
    assert(dfsResult.totalCost == 0);
    assert(dfsResult.path.size() == 1);
}

void testBlockedStartOrDestination() {
    pf::Grid grid(5, 5);
    grid.setStart({0, 0});
    grid.setDestination({4, 4});

    // Block start
    grid.setTerrain({0, 0}, pf::TerrainType::Obstacle);
    pf::BFS bfs;
    pf::DFS dfs;
    assert(!bfs.runAll(grid).found);
    assert(!dfs.runAll(grid).found);

    // Unblock start, block destination
    grid.setTerrain({0, 0}, pf::TerrainType::Normal);
    grid.setTerrain({4, 4}, pf::TerrainType::Obstacle);
    assert(!bfs.runAll(grid).found);
    assert(!dfs.runAll(grid).found);
}

void testOneRowAndOneColumnGrids() {
    // 1-row grid: 1x6
    pf::Grid oneRow(1, 6);
    oneRow.setStart({0, 0});
    oneRow.setDestination({0, 5});

    pf::BFS bfs;
    pf::DFS dfs;
    assert(bfs.runAll(oneRow).pathLength == 5);
    assert(dfs.runAll(oneRow).pathLength == 5);

    // 1-column grid: 6x1
    pf::Grid oneCol(6, 1);
    oneCol.setStart({0, 0});
    oneCol.setDestination({5, 0});
    assert(bfs.runAll(oneCol).pathLength == 5);
    assert(dfs.runAll(oneCol).pathLength == 5);

    // 1x1 grid edge case
    pf::Grid single(1, 1);
    assert(bfs.runAll(single).found);
    assert(bfs.getResult().pathLength == 0);
}

}  // namespace

int main() {
    testBfsFindsShortestPathAndDfsMayBeLonger();
    testNoPossiblePath();
    testStartEqualsDestination();
    testBlockedStartOrDestination();
    testOneRowAndOneColumnGrids();

    std::cout << "All Phase 3 BFS & DFS tests passed!\n";
    return 0;
}
