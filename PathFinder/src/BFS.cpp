#include "BFS.hpp"

namespace pf {

std::string BFS::getName() const {
    return "BFS (Breadth-First Search)";
}

void BFS::onInitialize() {
    while (!m_queue.empty()) {
        m_queue.pop();
    }

    m_grid->at(m_start).setState(NodeState::Frontier);
    m_queue.push(m_start);
    m_result.exploredCount = 1;
}

bool BFS::onStep() {
    if (m_queue.empty()) {
        markNoPath();
        return false;
    }

    const GridPos current = m_queue.front();
    m_queue.pop();

    m_grid->at(current).setState(NodeState::Visited);
    ++m_result.visitedCount;

    if (current == m_destination) {
        reconstructPath();
        return false;
    }

    for (const GridPos& next : m_grid->getNeighbors(current)) {
        Node& nextNode = m_grid->at(next);
        if (nextNode.getState() == NodeState::Unvisited) {
            nextNode.setState(NodeState::Frontier);
            m_parent[next] = current;
            m_queue.push(next);
            ++m_result.exploredCount;
        }
    }

    if (m_queue.empty()) {
        markNoPath();
        return false;
    }

    return true;
}

}  // namespace pf
