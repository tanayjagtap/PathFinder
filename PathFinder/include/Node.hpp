#pragma once

#include <cstddef>

namespace pf {

/**
 * @brief Integer coordinates of a cell inside the 2D grid.
 */
struct GridPos {
    int row = 0;
    int col = 0;

    bool operator==(const GridPos& other) const noexcept {
        return row == other.row && col == other.col;
    }

    bool operator!=(const GridPos& other) const noexcept {
        return !(*this == other);
    }
};

/**
 * @brief Hash functor so GridPos can be used as a key in std::unordered_map.
 */
struct GridPosHash {
    std::size_t operator()(const GridPos& pos) const noexcept {
        // Combine row and col hashes without colliding simple swaps
        const std::size_t h1 = static_cast<std::size_t>(pos.row);
        const std::size_t h2 = static_cast<std::size_t>(pos.col);
        return h1 * 73856093u ^ h2 * 19349663u;
    }
};

/**
 * @brief Physical terrain of a cell, which determines movement cost and walkability.
 */
enum class TerrainType {
    Normal,   // Cost 1
    Mud,      // Cost 5
    Water,    // Cost 10
    Obstacle  // Impassable
};

/**
 * @brief Traversal state of a cell during or after a pathfinding run.
 */
enum class NodeState {
    Unvisited,
    Frontier,  // Discovered and waiting in queue / stack / priority queue
    Visited,   // Already expanded by the algorithm
    Path       // Part of the final reconstructed path
};

/**
 * @brief Represents a single cell in the pathfinding grid.
 */
class Node {
public:
    Node() = default;
    explicit Node(GridPos position, TerrainType terrain = TerrainType::Normal);

    GridPos getPosition() const noexcept;
    void setPosition(GridPos position) noexcept;

    TerrainType getTerrain() const noexcept;
    void setTerrain(TerrainType terrain) noexcept;

    NodeState getState() const noexcept;
    void setState(NodeState state) noexcept;

    /// Returns true if an algorithm can step onto this cell.
    bool isWalkable() const noexcept;

    /// Returns the movement cost to enter this cell (0 for impassable obstacles).
    int getMovementCost() const noexcept;

    /// Clears traversal state while keeping terrain and obstacles intact.
    void resetSearchState() noexcept;

    /// Resets both terrain and traversal state back to defaults.
    void resetAll() noexcept;

private:
    GridPos m_position{};
    TerrainType m_terrain = TerrainType::Normal;
    NodeState m_state = NodeState::Unvisited;
};

}  // namespace pf
