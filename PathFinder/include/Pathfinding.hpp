#pragma once

#include "Grid.hpp"
#include "Node.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <queue>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pf {

/**
 * @brief Supported pathfinding algorithms.
 */
enum class AlgorithmType {
    BFS,
    DFS,
    Dijkstra,
    AStar
};

/**
 * @brief Outcome and metrics collected from a pathfinding run.
 */
struct SearchResult {
    bool finished = false;
    bool found = false;
    int visitedCount = 0;       // Nodes popped and expanded
    int exploredCount = 0;      // Nodes discovered (entered frontier)
    int pathLength = 0;         // Number of edges/steps from start to destination
    int totalCost = 0;          // Sum of terrain costs along the path
    double executionTimeMs = 0.0;
    std::vector<GridPos> path;
};

/**
 * @brief Abstract base class for all step-by-step pathfinding algorithms.
 *
 * Centralizes edge-case handling (blocked endpoints, start == destination),
 * path reconstruction, and timing so every algorithm stays focused on traversal.
 */
class Pathfinder {
public:
    virtual ~Pathfinder() = default;

    /// Human-readable algorithm name for UI and console output.
    virtual std::string getName() const = 0;

    /// Prepares the algorithm to search on the given grid from start to destination.
    void reset(Grid& grid) {
        m_grid = &grid;
        m_grid->clearSearchState();

        m_start = m_grid->getStart();
        m_destination = m_grid->getDestination();
        m_result = SearchResult{};
        m_parent.clear();

        // Edge case: out-of-bounds or blocked start/destination
        if (!m_grid->isValid(m_start) || !m_grid->isValid(m_destination) ||
            !m_grid->at(m_start).isWalkable() || !m_grid->at(m_destination).isWalkable()) {
            m_result.finished = true;
            m_result.found = false;
            return;
        }

        // Edge case: start and destination are the same walkable cell
        if (m_start == m_destination) {
            m_grid->at(m_start).setState(NodeState::Path);
            m_result.finished = true;
            m_result.found = true;
            m_result.visitedCount = 1;
            m_result.exploredCount = 1;
            m_result.path = {m_start};
            m_result.pathLength = 0;
            m_result.totalCost = 0;
            return;
        }

        onInitialize();
    }

    /**
     * @brief Performs one expansion step of the algorithm.
     * @return true if the algorithm still has work to do; false once finished.
     */
    bool step() {
        if (!m_grid || m_result.finished) {
            return false;
        }
        return onStep();
    }

    /**
     * @brief Runs the algorithm to completion in one call and records wall-clock time.
     */
    const SearchResult& runAll(Grid& grid) {
        const auto startTime = std::chrono::steady_clock::now();
        reset(grid);
        while (!m_result.finished) {
            step();
        }
        const auto endTime = std::chrono::steady_clock::now();
        m_result.executionTimeMs =
            std::chrono::duration<double, std::milli>(endTime - startTime).count();
        return m_result;
    }

    bool isFinished() const noexcept {
        return m_result.finished;
    }

    const SearchResult& getResult() const noexcept {
        return m_result;
    }

protected:
    virtual void onInitialize() = 0;
    virtual bool onStep() = 0;

    /// Traces parent links from destination back to start, marks Path cells, and computes cost.
    void reconstructPath() {
        std::vector<GridPos> path;
        GridPos current = m_destination;
        path.push_back(current);

        while (current != m_start) {
            const auto it = m_parent.find(current);
            if (it == m_parent.end()) {
                m_result.finished = true;
                m_result.found = false;
                return;
            }
            current = it->second;
            path.push_back(current);
        }

        std::reverse(path.begin(), path.end());

        int totalCost = 0;
        for (std::size_t i = 0; i < path.size(); ++i) {
            m_grid->at(path[i]).setState(NodeState::Path);
            if (i > 0) {
                totalCost += m_grid->at(path[i]).getMovementCost();
            }
        }

        m_result.path = std::move(path);
        m_result.pathLength = static_cast<int>(m_result.path.size()) - 1;
        m_result.totalCost = totalCost;
        m_result.finished = true;
        m_result.found = true;
    }

    void markNoPath() noexcept {
        m_result.finished = true;
        m_result.found = false;
    }

    Grid* m_grid = nullptr;
    GridPos m_start{};
    GridPos m_destination{};
    SearchResult m_result{};
    std::unordered_map<GridPos, GridPos, GridPosHash> m_parent;
};

/**
 * @brief Shared priority-queue best-first engine for weighted shortest-path algorithms.
 *
 * Dijkstra uses heuristic(pos) = 0, so f(n) = g(n).
 * A* uses Manhattan distance for heuristic(pos), so f(n) = g(n) + h(n).
 */
class WeightedPathfinder : public Pathfinder {
protected:
    struct QueueEntry {
        int fCost = 0;
        int hCost = 0;
        int gCost = 0;
        GridPos pos{};

        // Min-heap ordering: smallest fCost first; break ties by smallest hCost (closest to goal)
        bool operator>(const QueueEntry& other) const noexcept {
            if (fCost != other.fCost) {
                return fCost > other.fCost;
            }
            return hCost > other.hCost;
        }
    };

    virtual int computeHeuristic(GridPos pos) const noexcept = 0;

    void onInitialize() override {
        while (!m_pq.empty()) {
            m_pq.pop();
        }
        m_gScore.clear();

        const int hStart = computeHeuristic(m_start);
        m_gScore[m_start] = 0;
        m_grid->at(m_start).setState(NodeState::Frontier);
        m_pq.push({hStart, hStart, 0, m_start});
        m_result.exploredCount = 1;
    }

    bool onStep() override {
        while (!m_pq.empty()) {
            const QueueEntry current = m_pq.top();
            m_pq.pop();

            Node& currentNode = m_grid->at(current.pos);
            // Skip stale heap entries whose cell was already expanded or superseded by a cheaper path
            if (currentNode.getState() == NodeState::Visited ||
                current.gCost > m_gScore[current.pos]) {
                continue;
            }

            currentNode.setState(NodeState::Visited);
            ++m_result.visitedCount;

            if (current.pos == m_destination) {
                reconstructPath();
                return false;
            }

            for (const GridPos& next : m_grid->getNeighbors(current.pos)) {
                Node& nextNode = m_grid->at(next);
                if (nextNode.getState() == NodeState::Visited) {
                    continue;
                }

                const int tentativeG = current.gCost + nextNode.getMovementCost();
                const auto it = m_gScore.find(next);
                if (it == m_gScore.end() || tentativeG < it->second) {
                    if (nextNode.getState() == NodeState::Unvisited) {
                        ++m_result.exploredCount;
                    }
                    m_gScore[next] = tentativeG;
                    m_parent[next] = current.pos;
                    nextNode.setState(NodeState::Frontier);

                    const int h = computeHeuristic(next);
                    m_pq.push({tentativeG + h, h, tentativeG, next});
                }
            }

            if (m_pq.empty()) {
                markNoPath();
                return false;
            }
            return true;
        }

        markNoPath();
        return false;
    }

private:
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> m_pq;
    std::unordered_map<GridPos, int, GridPosHash> m_gScore;
};

}  // namespace pf
