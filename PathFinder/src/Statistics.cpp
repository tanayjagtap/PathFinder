#include "Statistics.hpp"

#include "AStar.hpp"
#include "BFS.hpp"
#include "DFS.hpp"
#include "Dijkstra.hpp"

#include <iomanip>
#include <sstream>

namespace pf {

Statistics::Statistics() {
    clear();
}

std::unique_ptr<Pathfinder> Statistics::createSolver(AlgorithmType type) {
    switch (type) {
        case AlgorithmType::BFS:
            return std::make_unique<BFS>();
        case AlgorithmType::DFS:
            return std::make_unique<DFS>();
        case AlgorithmType::Dijkstra:
            return std::make_unique<Dijkstra>();
        case AlgorithmType::AStar:
        default:
            return std::make_unique<AStar>();
    }
}

double Statistics::measureExecutionTimeMs(AlgorithmType type, const Grid& grid) {
    Grid gridCopy = grid;
    auto solver = createSolver(type);
    return solver->runAll(gridCopy).executionTimeMs;
}

std::size_t Statistics::indexOf(AlgorithmType type) noexcept {
    switch (type) {
        case AlgorithmType::BFS:
            return 0;
        case AlgorithmType::DFS:
            return 1;
        case AlgorithmType::Dijkstra:
            return 2;
        case AlgorithmType::AStar:
        default:
            return 3;
    }
}

void Statistics::record(AlgorithmType type, const SearchResult& result) {
    AlgorithmMetrics& entry = m_entries[indexOf(type)];
    entry.hasData = true;
    entry.found = result.found;
    entry.executionTimeMs = result.executionTimeMs;
    entry.visitedCount = result.visitedCount;
    entry.exploredCount = result.exploredCount;
    entry.pathLength = result.pathLength;
    entry.totalCost = result.totalCost;
}

void Statistics::compareAllOnGrid(Grid& grid, AlgorithmType displayAlgorithm) {
    constexpr std::array<AlgorithmType, 4> allAlgorithms{{
        AlgorithmType::BFS,
        AlgorithmType::DFS,
        AlgorithmType::Dijkstra,
        AlgorithmType::AStar,
    }};

    // Run non-displayed algorithms first, then run displayAlgorithm last so its path remains visible
    for (const AlgorithmType algo : allAlgorithms) {
        if (algo == displayAlgorithm) {
            continue;
        }
        auto solver = createSolver(algo);
        record(algo, solver->runAll(grid));
    }

    auto finalSolver = createSolver(displayAlgorithm);
    record(displayAlgorithm, finalSolver->runAll(grid));
}

void Statistics::clear() {
    m_entries[0] = AlgorithmMetrics{AlgorithmType::BFS, "BFS"};
    m_entries[1] = AlgorithmMetrics{AlgorithmType::DFS, "DFS"};
    m_entries[2] = AlgorithmMetrics{AlgorithmType::Dijkstra, "Dijkstra"};
    m_entries[3] = AlgorithmMetrics{AlgorithmType::AStar, "A* Search"};
}

bool Statistics::hasAny() const noexcept {
    for (const auto& entry : m_entries) {
        if (entry.hasData) {
            return true;
        }
    }
    return false;
}

const AlgorithmMetrics& Statistics::get(AlgorithmType type) const noexcept {
    return m_entries[indexOf(type)];
}

const std::array<AlgorithmMetrics, 4>& Statistics::getAll() const noexcept {
    return m_entries;
}

std::string Statistics::formatComparisonTable() const {
    std::ostringstream oss;
    oss << "\n=== PathFinder Performance Comparison ===\n"
        << std::left << std::setw(12) << "Algorithm"
        << std::setw(8) << "Found"
        << std::setw(12) << "Time(ms)"
        << std::setw(10) << "Visited"
        << std::setw(10) << "Explored"
        << std::setw(10) << "Length"
        << std::setw(10) << "Cost" << "\n"
        << std::string(72, '-') << "\n";

    for (const auto& m : m_entries) {
        oss << std::left << std::setw(12) << m.label;
        if (!m.hasData) {
            oss << std::setw(8) << "-"
                << std::setw(12) << "-"
                << std::setw(10) << "-"
                << std::setw(10) << "-"
                << std::setw(10) << "-"
                << std::setw(10) << "-" << "\n";
            continue;
        }

        std::ostringstream timeStream;
        timeStream << std::fixed << std::setprecision(3) << m.executionTimeMs;

        oss << std::setw(8) << (m.found ? "Yes" : "No")
            << std::setw(12) << timeStream.str()
            << std::setw(10) << m.visitedCount
            << std::setw(10) << m.exploredCount
            << std::setw(10) << (m.found ? std::to_string(m.pathLength) : "-")
            << std::setw(10) << (m.found ? std::to_string(m.totalCost) : "-") << "\n";
    }

    return oss.str();
}

}  // namespace pf
