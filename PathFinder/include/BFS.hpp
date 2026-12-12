#pragma once

#include "Pathfinding.hpp"

#include <queue>
#include <string>

namespace pf {

/**
 * @brief Breadth-First Search (BFS) using a FIFO std::queue.
 *
 * Explores the grid level-by-level in unweighted steps and guarantees
 * the shortest path in terms of number of edges (steps).
 */
class BFS final : public Pathfinder {
public:
    std::string getName() const override;

protected:
    void onInitialize() override;
    bool onStep() override;

private:
    std::queue<GridPos> m_queue;
};

}  // namespace pf
