#include "Grid.hpp"
#include "Statistics.hpp"

#include <cassert>
#include <iostream>

namespace {

void testCompareAllAlgorithmsOnSameWeightedGrid() {
    pf::Grid grid(10, 12);
    grid.setStart({5, 1});
    grid.setDestination({5, 10});

    // Place a Water & Mud barrier in the middle rows so weighted solvers route around it
    for (int r = 3; r <= 7; ++r) {
        for (int c = 5; c <= 6; ++c) {
            grid.setTerrain({r, c}, pf::TerrainType::Water);
        }
    }

    pf::Statistics stats;
    assert(!stats.hasAny());

    stats.compareAllOnGrid(grid, pf::AlgorithmType::AStar);
    assert(stats.hasAny());

    const auto& bfs = stats.get(pf::AlgorithmType::BFS);
    const auto& dfs = stats.get(pf::AlgorithmType::DFS);
    const auto& dijkstra = stats.get(pf::AlgorithmType::Dijkstra);
    const auto& astar = stats.get(pf::AlgorithmType::AStar);

    assert(bfs.hasData && dfs.hasData && dijkstra.hasData && astar.hasData);
    assert(bfs.found && dfs.found && dijkstra.found && astar.found);

    // Timing must be recorded as non-negative milliseconds
    assert(bfs.executionTimeMs >= 0.0);
    assert(dfs.executionTimeMs >= 0.0);
    assert(dijkstra.executionTimeMs >= 0.0);
    assert(astar.executionTimeMs >= 0.0);

    // BFS finds minimum steps; DFS may take a longer path
    assert(bfs.pathLength <= dfs.pathLength);

    // Dijkstra and A* both find the lowest weighted cost (cheaper than cutting through Water)
    assert(dijkstra.totalCost == astar.totalCost);
    assert(dijkstra.totalCost < bfs.totalCost);

    // A* heuristic focuses search so it visits no more nodes than Dijkstra
    assert(astar.visitedCount <= dijkstra.visitedCount);

    // Clearing stats resets all entries
    stats.clear();
    assert(!stats.hasAny());
}

}  // namespace

int main() {
    testCompareAllAlgorithmsOnSameWeightedGrid();
    std::cout << "All Phase 6 Statistics & Comparison tests passed!\n";
    return 0;
}
