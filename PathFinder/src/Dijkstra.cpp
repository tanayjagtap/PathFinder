#include "Dijkstra.hpp"

namespace pf {

std::string Dijkstra::getName() const {
    return "Dijkstra's Algorithm";
}

int Dijkstra::computeHeuristic(GridPos /*pos*/) const noexcept {
    // Dijkstra uses f(n) = g(n) with no heuristic estimate toward the destination
    return 0;
}

}  // namespace pf
