#pragma once

#include "Pathfinding.hpp"

#include <stack>
#include <string>

namespace pf {

/**
 * @brief Depth-First Search (DFS) using a LIFO std::stack.
 *
 * Explores as deeply as possible along one branch before backtracking.
 * Does NOT guarantee the shortest path.
 */
class DFS final : public Pathfinder {
public:
    std::string getName() const override;

protected:
    void onInitialize() override;
    bool onStep() override;

private:
    std::stack<GridPos> m_stack;
};

}  // namespace pf
