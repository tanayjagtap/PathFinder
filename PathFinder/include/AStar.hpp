#pragma once

#include "Pathfinding.hpp"

#include <string>

namespace pf {

/**
 * @brief A* Search Algorithm using f(n) = g(n) + h(n).
 *
 * Uses Manhattan distance for h(n) on 4-directional weighted grids,
 * guaranteeing the lowest-cost path while guiding search toward the goal.
 */
class AStar final : public WeightedPathfinder {
public:
    std::string getName() const override;

protected:
    int computeHeuristic(GridPos pos) const noexcept override;
};

}  // namespace pf
