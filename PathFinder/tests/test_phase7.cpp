#include "Grid.hpp"
#include "Statistics.hpp"

#include <array>
#include <cassert>
#include <iostream>

namespace {

constexpr std::array<pf::AlgorithmType, 4> ALL_ALGOS{{
    pf::AlgorithmType::BFS,
    pf::AlgorithmType::DFS,
    pf::AlgorithmType::Dijkstra,
    pf::AlgorithmType::AStar,
}};

void testAllAlgorithmsOnEdgeCases() {
    // 1. Clamping 0x0 or negative dimensions safely to 1x1
    pf::Grid tiny(0, -3);
    assert(tiny.getRows() == 1 && tiny.getCols() == 1);
    for (const auto algo : ALL_ALGOS) {
        auto solver = pf::Statistics::createSolver(algo);
        const auto& res = solver->runAll(tiny);
        assert(res.found && res.pathLength == 0 && res.totalCost == 0);
    }

    // 2. Out-of-bounds screenToGrid check
    const sf::FloatRect bounds({100.0f, 100.0f}, {400.0f, 400.0f});
    assert(!tiny.screenToGrid({10.0f, 10.0f}, bounds).has_value());

    // 3. Large 30x45 grid with obstacle maze + Mud + Water
    pf::Grid large(30, 45);
    for (int r = 2; r < 28; ++r) {
        if (r != 15) {
            large.setTerrain({r, 22}, pf::TerrainType::Obstacle);
        }
    }
    for (int r = 13; r <= 17; ++r) {
        large.setTerrain({r, 21}, pf::TerrainType::Water);
        large.setTerrain({r, 23}, pf::TerrainType::Mud);
    }

    pf::Statistics stats;
    stats.compareAllOnGrid(large, pf::AlgorithmType::AStar);
    const auto& bfs = stats.get(pf::AlgorithmType::BFS);
    const auto& dfs = stats.get(pf::AlgorithmType::DFS);
    const auto& dij = stats.get(pf::AlgorithmType::Dijkstra);
    const auto& astar = stats.get(pf::AlgorithmType::AStar);

    assert(bfs.found && dfs.found && dij.found && astar.found);
    assert(bfs.pathLength <= dfs.pathLength);
    assert(dij.totalCost == astar.totalCost);
    assert(dij.totalCost <= bfs.totalCost);
    assert(astar.visitedCount <= dij.visitedCount);

    // 4. Completely sealed destination -> all 4 algorithms report not found
    large.setTerrain({15, 22}, pf::TerrainType::Obstacle);
    for (int r = 0; r < 3; ++r) {
        large.setTerrain({r, 22}, pf::TerrainType::Obstacle);
    }
    for (int r = 28; r < 30; ++r) {
        large.setTerrain({r, 22}, pf::TerrainType::Obstacle);
    }
    stats.compareAllOnGrid(large, pf::AlgorithmType::BFS);
    for (const auto& entry : stats.getAll()) {
        assert(entry.hasData && !entry.found && entry.pathLength == 0);
    }
}

}  // namespace

int main() {
    testAllAlgorithmsOnEdgeCases();
    std::cout << "All Phase 7 comprehensive edge-case tests passed!\n";
    return 0;
}
