#include "DFS.hpp"

namespace pf {

std::string DFS::getName() const {
    return "DFS (Depth-First Search)";
}

void DFS::onInitialize() {
    while (!m_stack.empty()) {
        m_stack.pop();
    }

    m_grid->at(m_start).setState(NodeState::Frontier);
    m_stack.push(m_start);
    m_result.exploredCount = 1;
}

bool DFS::onStep() {
    if (m_stack.empty()) {
        markNoPath();
        return false;
    }

    const GridPos current = m_stack.top();
    m_stack.pop();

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
            m_stack.push(next);
            ++m_result.exploredCount;
        }
    }

    if (m_stack.empty()) {
        markNoPath();
        return false;
    }

    return true;
}

}  // namespace pf
