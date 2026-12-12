#include "Grid.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace pf {

namespace {

// Consistent 4-directional movement order shared by all algorithms: Up, Right, Down, Left.
constexpr std::array<GridPos, 4> DIRECTIONS{{
    {-1, 0},
    {0, 1},
    {1, 0},
    {0, -1},
}};

sf::Color terrainColor(TerrainType terrain) noexcept {
    switch (terrain) {
        case TerrainType::Normal:
            return sf::Color(232, 237, 243);
        case TerrainType::Mud:
            return sf::Color(168, 118, 72);
        case TerrainType::Water:
            return sf::Color(56, 152, 219);
        case TerrainType::Obstacle:
        default:
            return sf::Color(38, 44, 54);
    }
}

}  // namespace

Grid::Grid(int rows, int cols) {
    resize(rows, cols);
}

int Grid::getRows() const noexcept {
    return m_rows;
}

int Grid::getCols() const noexcept {
    return m_cols;
}

bool Grid::isValid(int row, int col) const noexcept {
    return row >= 0 && row < m_rows && col >= 0 && col < m_cols;
}

bool Grid::isValid(GridPos pos) const noexcept {
    return isValid(pos.row, pos.col);
}

Node& Grid::at(int row, int col) {
    if (!isValid(row, col)) {
        throw std::out_of_range("Grid::at index out of bounds");
    }
    return m_cells[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
}

const Node& Grid::at(int row, int col) const {
    if (!isValid(row, col)) {
        throw std::out_of_range("Grid::at index out of bounds");
    }
    return m_cells[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
}

Node& Grid::at(GridPos pos) {
    return at(pos.row, pos.col);
}

const Node& Grid::at(GridPos pos) const {
    return at(pos.row, pos.col);
}

GridPos Grid::getStart() const noexcept {
    return m_start;
}

GridPos Grid::getDestination() const noexcept {
    return m_destination;
}

bool Grid::setStart(GridPos pos) {
    if (!isValid(pos)) {
        return false;
    }
    m_start = pos;
    return true;
}

bool Grid::setDestination(GridPos pos) {
    if (!isValid(pos)) {
        return false;
    }
    m_destination = pos;
    return true;
}

bool Grid::setTerrain(GridPos pos, TerrainType terrain) {
    if (!isValid(pos)) {
        return false;
    }
    at(pos).setTerrain(terrain);
    return true;
}

void Grid::toggleObstacle(GridPos pos) {
    if (!isValid(pos) || pos == m_start || pos == m_destination) {
        return;
    }

    Node& cell = at(pos);
    if (cell.getTerrain() == TerrainType::Obstacle) {
        cell.setTerrain(TerrainType::Normal);
    } else {
        cell.setTerrain(TerrainType::Obstacle);
    }
}

std::vector<GridPos> Grid::getNeighbors(GridPos pos) const {
    std::vector<GridPos> neighbors;
    neighbors.reserve(4);

    for (const GridPos& dir : DIRECTIONS) {
        const GridPos next{pos.row + dir.row, pos.col + dir.col};
        if (isValid(next) && at(next).isWalkable()) {
            neighbors.push_back(next);
        }
    }

    return neighbors;
}

void Grid::clearSearchState() {
    for (auto& row : m_cells) {
        for (Node& cell : row) {
            cell.resetSearchState();
        }
    }
}

void Grid::resetGrid() {
    for (auto& row : m_cells) {
        for (Node& cell : row) {
            cell.resetAll();
        }
    }
    placeDefaultEndpoints();
}

void Grid::resize(int newRows, int newCols) {
    // Clamp to at least 1x1 so 1-row and 1-column edge-case grids remain valid
    m_rows = std::max(1, newRows);
    m_cols = std::max(1, newCols);

    m_cells.assign(
        static_cast<std::size_t>(m_rows),
        std::vector<Node>(static_cast<std::size_t>(m_cols))
    );

    for (int r = 0; r < m_rows; ++r) {
        for (int c = 0; c < m_cols; ++c) {
            m_cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)].setPosition({r, c});
        }
    }

    placeDefaultEndpoints();
}

Grid::Layout Grid::computeLayout(const sf::FloatRect& bounds) const noexcept {
    if (m_rows <= 0 || m_cols <= 0 || bounds.size.x <= 0.0f || bounds.size.y <= 0.0f) {
        return {};
    }

    const float maxCellW = bounds.size.x / static_cast<float>(m_cols);
    const float maxCellH = bounds.size.y / static_cast<float>(m_rows);
    const float cellSize = std::floor(std::min(maxCellW, maxCellH));
    if (cellSize <= 0.0f) {
        return {};
    }

    const float totalW = cellSize * static_cast<float>(m_cols);
    const float totalH = cellSize * static_cast<float>(m_rows);
    const float originX = bounds.position.x + (bounds.size.x - totalW) * 0.5f;
    const float originY = bounds.position.y + (bounds.size.y - totalH) * 0.5f;

    return {cellSize, originX, originY};
}

void Grid::placeDefaultEndpoints() noexcept {
    if (m_rows == 1 && m_cols == 1) {
        m_start = {0, 0};
        m_destination = {0, 0};
        return;
    }

    m_start = {m_rows / 2, std::min(m_cols - 1, m_cols / 4)};
    m_destination = {m_rows / 2, std::max(0, (3 * m_cols) / 4)};

    // Ensure distinct default endpoints on very narrow grids (e.g., 1x2 or 2x1)
    if (m_start == m_destination) {
        m_start = {0, 0};
        m_destination = {m_rows - 1, m_cols - 1};
    }
}

sf::Color Grid::resolveCellColor(GridPos pos) const noexcept {
    if (pos == m_start) {
        return sf::Color(46, 204, 113);  // Emerald Green
    }
    if (pos == m_destination) {
        return sf::Color(231, 76, 60);   // Crimson Red
    }

    const Node& cell = at(pos);
    switch (cell.getState()) {
        case NodeState::Path:
            return sf::Color(250, 204, 21);   // Bright Amber
        case NodeState::Visited:
            return sf::Color(99, 102, 241);   // Indigo
        case NodeState::Frontier:
            return sf::Color(125, 211, 252);  // Sky Cyan
        case NodeState::Unvisited:
        default:
            return terrainColor(cell.getTerrain());
    }
}

void Grid::draw(sf::RenderTarget& target, const sf::FloatRect& bounds) const {
    const Layout layout = computeLayout(bounds);
    if (layout.cellSize <= 0.0f) {
        return;
    }

    const float gap = (layout.cellSize >= 6.0f) ? 1.0f : 0.0f;
    sf::RectangleShape cellShape({layout.cellSize - gap, layout.cellSize - gap});

    for (int r = 0; r < m_rows; ++r) {
        for (int c = 0; c < m_cols; ++c) {
            const float x = layout.originX + static_cast<float>(c) * layout.cellSize;
            const float y = layout.originY + static_cast<float>(r) * layout.cellSize;

            cellShape.setPosition({x, y});
            cellShape.setFillColor(resolveCellColor({r, c}));
            target.draw(cellShape);
        }
    }
}

std::optional<GridPos> Grid::screenToGrid(sf::Vector2f point, const sf::FloatRect& bounds) const {
    const Layout layout = computeLayout(bounds);
    if (layout.cellSize <= 0.0f) {
        return std::nullopt;
    }

    const float localX = point.x - layout.originX;
    const float localY = point.y - layout.originY;
    if (localX < 0.0f || localY < 0.0f) {
        return std::nullopt;
    }

    const int col = static_cast<int>(localX / layout.cellSize);
    const int row = static_cast<int>(localY / layout.cellSize);
    if (!isValid(row, col)) {
        return std::nullopt;
    }

    return GridPos{row, col};
}

}  // namespace pf
