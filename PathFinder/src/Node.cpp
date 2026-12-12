#include "Node.hpp"

namespace pf {

Node::Node(GridPos position, TerrainType terrain)
    : m_position(position), m_terrain(terrain), m_state(NodeState::Unvisited) {}

GridPos Node::getPosition() const noexcept {
    return m_position;
}

void Node::setPosition(GridPos position) noexcept {
    m_position = position;
}

TerrainType Node::getTerrain() const noexcept {
    return m_terrain;
}

void Node::setTerrain(TerrainType terrain) noexcept {
    m_terrain = terrain;
}

NodeState Node::getState() const noexcept {
    return m_state;
}

void Node::setState(NodeState state) noexcept {
    m_state = state;
}

bool Node::isWalkable() const noexcept {
    return m_terrain != TerrainType::Obstacle;
}

int Node::getMovementCost() const noexcept {
    switch (m_terrain) {
        case TerrainType::Normal:
            return 1;
        case TerrainType::Mud:
            return 5;
        case TerrainType::Water:
            return 10;
        case TerrainType::Obstacle:
        default:
            return 0;
    }
}

void Node::resetSearchState() noexcept {
    m_state = NodeState::Unvisited;
}

void Node::resetAll() noexcept {
    m_terrain = TerrainType::Normal;
    m_state = NodeState::Unvisited;
}

}  // namespace pf
