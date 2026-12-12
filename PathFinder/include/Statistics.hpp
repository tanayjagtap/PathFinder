#pragma once

#include "Grid.hpp"
#include "Pathfinding.hpp"

#include <array>
#include <memory>
#include <string>

namespace pf {

/**
 * @brief Performance and path metrics for one algorithm on the current grid.
 */
struct AlgorithmMetrics {
    AlgorithmType algorithm = AlgorithmType::BFS;
    std::string label;
    bool hasData = false;
    bool found = false;
    double executionTimeMs = 0.0;
    int visitedCount = 0;
    int exploredCount = 0;
    int pathLength = 0;
    int totalCost = 0;
};

/**
 * @brief Collects, benchmarks, and compares performance metrics across
 *        BFS, DFS, Dijkstra, and A* on the same grid configuration.
 */
class Statistics {
public:
    Statistics();

    /// Factory helper shared by Statistics and Visualizer to instantiate any algorithm.
    static std::unique_ptr<Pathfinder> createSolver(AlgorithmType type);

    /// Measures pure CPU execution time in ms on a copy of grid (does not alter grid).
    static double measureExecutionTimeMs(AlgorithmType type, const Grid& grid);

    /// Records the result for a single algorithm run.
    void record(AlgorithmType type, const SearchResult& result);

    /// Runs all 4 algorithms on grid, records all metrics, and leaves displayAlgorithm's state drawn.
    void compareAllOnGrid(Grid& grid, AlgorithmType displayAlgorithm = AlgorithmType::AStar);

    /// Clears all recorded metrics (called when the grid changes).
    void clear();

    bool hasAny() const noexcept;
    const AlgorithmMetrics& get(AlgorithmType type) const noexcept;
    const std::array<AlgorithmMetrics, 4>& getAll() const noexcept;

    /// Returns a formatted ASCII summary table suitable for terminal output.
    std::string formatComparisonTable() const;

private:
    static std::size_t indexOf(AlgorithmType type) noexcept;

    std::array<AlgorithmMetrics, 4> m_entries{};
};

}  // namespace pf
