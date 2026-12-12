#include "AStar.hpp"

#include <cstdlib>

namespace pf {

std::string AStar::getName() const {
    return "A* Search";
}

int AStar::computeHeuristic(GridPos pos) const noexcept {
    // Manhattan distance: minimum 4-directional steps remaining (each step costs >= 1)
    return std::abs(pos.row - m_destination.row) + std::abs(pos.col - m_destination.col);
}

}  // namespace pf
