#pragma once

#include "Node.hpp"

#include <SFML/Graphics.hpp>
#include <optional>
#include <vector>

namespace pf {

/**
 * @brief 2D grid of Node cells with start/destination points, obstacles,
 *        shared 4-directional movement rules, and SFML rendering.
 */
class Grid {
public:
    static constexpr int DEFAULT_ROWS = 20;
    static constexpr int DEFAULT_COLS = 30;

    explicit Grid(int rows = DEFAULT_ROWS, int cols = DEFAULT_COLS);

    int getRows() const noexcept;
    int getCols() const noexcept;

    /// Returns true when (row, col) lies inside [0, rows) x [0, cols).
    bool isValid(int row, int col) const noexcept;
    bool isValid(GridPos pos) const noexcept;

    Node& at(int row, int col);
    const Node& at(int row, int col) const;
    Node& at(GridPos pos);
    const Node& at(GridPos pos) const;

    GridPos getStart() const noexcept;
    GridPos getDestination() const noexcept;

    /// Moves start/destination to pos if in bounds; returns false if out of bounds.
    bool setStart(GridPos pos);
    bool setDestination(GridPos pos);

    /// Sets the terrain of pos if in bounds.
    bool setTerrain(GridPos pos, TerrainType terrain);

    /// Toggles Obstacle/Normal on pos (does not overwrite start or destination).
    void toggleObstacle(GridPos pos);

    /// Returns up to 4 walkable neighbors (Up, Right, Down, Left) in consistent order.
    std::vector<GridPos> getNeighbors(GridPos pos) const;

    /// Clears Frontier/Visited/Path states while keeping obstacles, terrain, start, and destination.
    void clearSearchState();

    /// Resets all cells to Normal & Unvisited and restores default start/destination positions.
    void resetGrid();

    /// Resizes the grid (clamped to >= 1x1) and resets cells and default endpoints.
    void resize(int newRows, int newCols);

    /// Renders all cells centered inside the target rectangle.
    void draw(sf::RenderTarget& target, const sf::FloatRect& bounds) const;

    /// Converts a window pixel coordinate into a GridPos, or std::nullopt if outside the grid.
    std::optional<GridPos> screenToGrid(sf::Vector2f point, const sf::FloatRect& bounds) const;

private:
    struct Layout {
        float cellSize = 0.0f;
        float originX = 0.0f;
        float originY = 0.0f;
    };

    Layout computeLayout(const sf::FloatRect& bounds) const noexcept;
    void placeDefaultEndpoints() noexcept;
    sf::Color resolveCellColor(GridPos pos) const noexcept;

    int m_rows = 0;
    int m_cols = 0;
    std::vector<std::vector<Node>> m_cells;
    GridPos m_start{0, 0};
    GridPos m_destination{0, 0};
};

}  // namespace pf
