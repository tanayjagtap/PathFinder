#pragma once

#include "Pathfinding.hpp"

#include <string>

namespace pf {

/**
 * @brief Dijkstra's Algorithm using a min-priority queue over g(n).
 *
 * Considers terrain movement costs and guarantees the lowest-cost path.
 */
class Dijkstra final : public WeightedPathfinder {
public:
    std::string getName() const override;

protected:
    int computeHeuristic(GridPos pos) const noexcept override;
};

}  // namespace pf
