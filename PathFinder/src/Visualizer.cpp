#include "Visualizer.hpp"

#include <array>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>
#include <utility>

namespace pf {

namespace {

const sf::Color BG_WINDOW(17, 21, 28);
const sf::Color BG_SIDEBAR(25, 31, 42);
const sf::Color BG_CARD(33, 41, 56);
const sf::Color BORDER_SUBTLE(52, 63, 84);
const sf::Color TEXT_PRIMARY(236, 242, 248);
const sf::Color TEXT_MUTED(148, 163, 184);

const sf::Color ACCENT_BLUE(59, 130, 246);
const sf::Color ACCENT_INDIGO(99, 102, 241);
const sf::Color ACCENT_GREEN(34, 197, 94);
const sf::Color ACCENT_AMBER(245, 158, 11);
const sf::Color ACCENT_RED(239, 68, 68);
const sf::Color ACCENT_SLATE(71, 85, 105);

std::string formatMs(double ms) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3) << ms;
    return oss.str();
}

}  // namespace

Visualizer::Visualizer()
    : m_window(
          sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}),
          "PathFinder - Intelligent Pathfinding & Visualization Engine",
          sf::Style::Titlebar | sf::Style::Close
      ),
      m_gridBounds(
          {SIDEBAR_WIDTH + 18.0f, 18.0f},
          {static_cast<float>(WINDOW_WIDTH) - SIDEBAR_WIDTH - 36.0f,
           static_cast<float>(WINDOW_HEIGHT) - COMPARISON_HEIGHT - 48.0f}
      ),
      m_comparisonBounds(
          {SIDEBAR_WIDTH + 12.0f, static_cast<float>(WINDOW_HEIGHT) - COMPARISON_HEIGHT - 12.0f},
          {static_cast<float>(WINDOW_WIDTH) - SIDEBAR_WIDTH - 24.0f, COMPARISON_HEIGHT}
      ),
      m_grid(Grid::DEFAULT_ROWS, Grid::DEFAULT_COLS) {
    m_window.setFramerateLimit(60);
    m_fontLoaded = loadFont();
    buildUiButtons();
    loadWeightedDemo();
    syncButtonStates();
}

void Visualizer::run() {
    m_frameClock.restart();

    while (m_window.isOpen()) {
        const float dt = m_frameClock.restart().asSeconds();
        handleEvents();
        updateAnimation(dt);
        render();
    }
}

bool Visualizer::loadFont() {
    const std::array<const char*, 5> candidates{{
        "assets/segoeui.ttf",
        "assets/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/consola.ttf",
    }};

    for (const char* path : candidates) {
        if (m_font.openFromFile(path)) {
            return true;
        }
    }

    std::cerr << "Warning: Could not load a UI font. Labels will be hidden.\n";
    return false;
}

void Visualizer::buildUiButtons() {
    m_buttons.clear();

    const float left = 16.0f;
    const float fullW = SIDEBAR_WIDTH - 32.0f;
    const float halfW = (fullW - 8.0f) * 0.5f;
    const float thirdW = (fullW - 12.0f) / 3.0f;
    const float quarterW = (fullW - 18.0f) * 0.25f;

    auto addBtn = [&](ButtonId id, sf::FloatRect rect, std::string label,
                      sf::Color accent, std::function<void()> cb) {
        m_buttons.push_back(UiButton{id, rect, std::move(label), accent, false, true, std::move(cb)});
    };

    // 1. Algorithm selection (2x2)
    addBtn(ButtonId::AlgoBFS, {{left, 80.0f}, {halfW, 28.0f}}, "BFS", ACCENT_BLUE, [this]() {
        m_selectedAlgo = AlgorithmType::BFS;
        syncButtonStates();
    });
    addBtn(ButtonId::AlgoDFS, {{left + halfW + 8.0f, 80.0f}, {halfW, 28.0f}}, "DFS", ACCENT_BLUE, [this]() {
        m_selectedAlgo = AlgorithmType::DFS;
        syncButtonStates();
    });
    addBtn(ButtonId::AlgoDijkstra, {{left, 114.0f}, {halfW, 28.0f}}, "Dijkstra", ACCENT_BLUE, [this]() {
        m_selectedAlgo = AlgorithmType::Dijkstra;
        syncButtonStates();
    });
    addBtn(ButtonId::AlgoAStar, {{left + halfW + 8.0f, 114.0f}, {halfW, 28.0f}}, "A* Search", ACCENT_BLUE, [this]() {
        m_selectedAlgo = AlgorithmType::AStar;
        syncButtonStates();
    });

    // 2. Playback & Comparison controls
    addBtn(ButtonId::Run, {{left, 170.0f}, {halfW, 28.0f}}, "Run", ACCENT_GREEN, [this]() {
        startSearch();
    });
    addBtn(ButtonId::PauseResume, {{left + halfW + 8.0f, 170.0f}, {halfW, 28.0f}}, "Pause", ACCENT_AMBER, [this]() {
        togglePauseResume();
    });
    addBtn(ButtonId::ClearSearch, {{left, 204.0f}, {halfW, 26.0f}}, "Clear Path", ACCENT_SLATE, [this]() {
        clearSearch();
    });
    addBtn(ButtonId::ResetGrid, {{left + halfW + 8.0f, 204.0f}, {halfW, 26.0f}}, "Reset Grid", ACCENT_RED, [this]() {
        resetGrid();
    });
    addBtn(ButtonId::CompareAll, {{left, 236.0f}, {fullW, 28.0f}}, "Compare All Algorithms", ACCENT_INDIGO, [this]() {
        compareAllAlgorithms();
    });

    // 3. Speed presets
    addBtn(ButtonId::SpeedSlow, {{left, 292.0f}, {quarterW, 26.0f}}, "Slow", ACCENT_BLUE, [this]() {
        m_speed = SpeedPreset::Slow;
        syncButtonStates();
    });
    addBtn(ButtonId::SpeedMedium, {{left + (quarterW + 6.0f), 292.0f}, {quarterW, 26.0f}}, "Med", ACCENT_BLUE, [this]() {
        m_speed = SpeedPreset::Medium;
        syncButtonStates();
    });
    addBtn(ButtonId::SpeedFast, {{left + 2.0f * (quarterW + 6.0f), 292.0f}, {quarterW, 26.0f}}, "Fast", ACCENT_BLUE, [this]() {
        m_speed = SpeedPreset::Fast;
        syncButtonStates();
    });
    addBtn(ButtonId::SpeedInstant, {{left + 3.0f * (quarterW + 6.0f), 292.0f}, {quarterW, 26.0f}}, "Instant", ACCENT_BLUE, [this]() {
        m_speed = SpeedPreset::Instant;
        syncButtonStates();
    });

    // 4. Edit tools (3x2)
    addBtn(ButtonId::ToolObstacle, {{left, 346.0f}, {halfW, 26.0f}}, "Obstacle", ACCENT_BLUE, [this]() {
        m_activeTool = BrushTool::Obstacle;
        syncButtonStates();
    });
    addBtn(ButtonId::ToolErase, {{left + halfW + 8.0f, 346.0f}, {halfW, 26.0f}}, "Erase", ACCENT_BLUE, [this]() {
        m_activeTool = BrushTool::Erase;
        syncButtonStates();
    });
    addBtn(ButtonId::ToolMud, {{left, 378.0f}, {halfW, 26.0f}}, "Mud (5)", ACCENT_BLUE, [this]() {
        m_activeTool = BrushTool::Mud;
        syncButtonStates();
    });
    addBtn(ButtonId::ToolWater, {{left + halfW + 8.0f, 378.0f}, {halfW, 26.0f}}, "Water (10)", ACCENT_BLUE, [this]() {
        m_activeTool = BrushTool::Water;
        syncButtonStates();
    });
    addBtn(ButtonId::ToolStart, {{left, 410.0f}, {halfW, 26.0f}}, "Set Start", ACCENT_GREEN, [this]() {
        m_activeTool = BrushTool::MoveStart;
        syncButtonStates();
    });
    addBtn(ButtonId::ToolDest, {{left + halfW + 8.0f, 410.0f}, {halfW, 26.0f}}, "Set Dest", ACCENT_RED, [this]() {
        m_activeTool = BrushTool::MoveDestination;
        syncButtonStates();
    });

    // 5. Grid sizes & map presets (2 rows x 3 columns)
    addBtn(ButtonId::SizeSmall, {{left, 464.0f}, {thirdW, 26.0f}}, "15x20", ACCENT_BLUE, [this]() {
        resizeGrid(15, 20);
    });
    addBtn(ButtonId::SizeMedium, {{left + (thirdW + 6.0f), 464.0f}, {thirdW, 26.0f}}, "20x30", ACCENT_BLUE, [this]() {
        resizeGrid(20, 30);
    });
    addBtn(ButtonId::SizeLarge, {{left + 2.0f * (thirdW + 6.0f), 464.0f}, {thirdW, 26.0f}}, "30x45", ACCENT_BLUE, [this]() {
        resizeGrid(30, 45);
    });

    addBtn(ButtonId::LoadDemo, {{left, 496.0f}, {thirdW, 26.0f}}, "Demo", ACCENT_SLATE, [this]() {
        loadWeightedDemo();
        syncButtonStates();
    });
    addBtn(ButtonId::RandomMap, {{left + (thirdW + 6.0f), 496.0f}, {thirdW, 26.0f}}, "Random", ACCENT_SLATE, [this]() {
        generateRandomMap();
        syncButtonStates();
    });
    addBtn(ButtonId::SaveScreenshot, {{left + 2.0f * (thirdW + 6.0f), 496.0f}, {thirdW, 26.0f}}, "Shot (S)", ACCENT_SLATE, [this]() {
        captureScreenshot();
    });
}

void Visualizer::syncButtonStates() {
    for (UiButton& btn : m_buttons) {
        btn.isActive = false;
        btn.isEnabled = true;

        switch (btn.id) {
            case ButtonId::AlgoBFS:
                btn.isActive = (m_selectedAlgo == AlgorithmType::BFS);
                break;
            case ButtonId::AlgoDFS:
                btn.isActive = (m_selectedAlgo == AlgorithmType::DFS);
                break;
            case ButtonId::AlgoDijkstra:
                btn.isActive = (m_selectedAlgo == AlgorithmType::Dijkstra);
                break;
            case ButtonId::AlgoAStar:
                btn.isActive = (m_selectedAlgo == AlgorithmType::AStar);
                break;
            case ButtonId::PauseResume:
                if (m_playbackState == PlaybackState::Paused) {
                    btn.label = "Resume";
                    btn.isActive = true;
                } else {
                    btn.label = "Pause";
                }
                btn.isEnabled = (m_playbackState == PlaybackState::Running ||
                                 m_playbackState == PlaybackState::Paused);
                break;
            case ButtonId::SpeedSlow:
                btn.isActive = (m_speed == SpeedPreset::Slow);
                break;
            case ButtonId::SpeedMedium:
                btn.isActive = (m_speed == SpeedPreset::Medium);
                break;
            case ButtonId::SpeedFast:
                btn.isActive = (m_speed == SpeedPreset::Fast);
                break;
            case ButtonId::SpeedInstant:
                btn.isActive = (m_speed == SpeedPreset::Instant);
                break;
            case ButtonId::ToolObstacle:
                btn.isActive = (m_activeTool == BrushTool::Obstacle);
                break;
            case ButtonId::ToolErase:
                btn.isActive = (m_activeTool == BrushTool::Erase);
                break;
            case ButtonId::ToolMud:
                btn.isActive = (m_activeTool == BrushTool::Mud);
                break;
            case ButtonId::ToolWater:
                btn.isActive = (m_activeTool == BrushTool::Water);
                break;
            case ButtonId::ToolStart:
                btn.isActive = (m_activeTool == BrushTool::MoveStart);
                break;
            case ButtonId::ToolDest:
                btn.isActive = (m_activeTool == BrushTool::MoveDestination);
                break;
            case ButtonId::SizeSmall:
                btn.isActive = (m_grid.getRows() == 15 && m_grid.getCols() == 20);
                break;
            case ButtonId::SizeMedium:
                btn.isActive = (m_grid.getRows() == 20 && m_grid.getCols() == 30);
                break;
            case ButtonId::SizeLarge:
                btn.isActive = (m_grid.getRows() == 30 && m_grid.getCols() == 45);
                break;
            default:
                break;
        }
    }
}

void Visualizer::loadWeightedDemo() {
    m_playbackState = PlaybackState::Idle;
    m_solver.reset();
    m_hasResult = false;
    m_measuredCpuTimeMs = 0.0;
    m_noticeMessage.clear();
    m_statistics.clear();
    m_grid.resetGrid();

    const int midCol = m_grid.getCols() / 2;
    const int rows = m_grid.getRows();

    for (int r = 3; r < rows - 3; ++r) {
        if (r == 4 || r == 5) {
            continue;
        }
        const GridPos pos{r, midCol};
        if (pos != m_grid.getStart() && pos != m_grid.getDestination()) {
            m_grid.setTerrain(pos, TerrainType::Obstacle);
        }
    }

    for (int r = 3; r <= 6 && r < rows; ++r) {
        for (int c = midCol - 2; c <= midCol + 2; ++c) {
            const GridPos pos{r, c};
            if (!m_grid.isValid(pos) || pos == m_grid.getStart() || pos == m_grid.getDestination()) {
                continue;
            }
            if (m_grid.at(pos).getTerrain() == TerrainType::Obstacle) {
                continue;
            }
            m_grid.setTerrain(pos, (r <= 5) ? TerrainType::Water : TerrainType::Mud);
        }
    }
}

void Visualizer::generateRandomMap() {
    m_playbackState = PlaybackState::Idle;
    m_solver.reset();
    m_hasResult = false;
    m_measuredCpuTimeMs = 0.0;
    m_noticeMessage.clear();
    m_statistics.clear();
    m_grid.resetGrid();

    std::random_device rd;
    std::mt19937 rng(rd());
    std::uniform_int_distribution<int> roll(0, 99);

    for (int r = 0; r < m_grid.getRows(); ++r) {
        for (int c = 0; c < m_grid.getCols(); ++c) {
            const GridPos pos{r, c};
            if (pos == m_grid.getStart() || pos == m_grid.getDestination()) {
                continue;
            }
            const int v = roll(rng);
            if (v < 22) {
                m_grid.setTerrain(pos, TerrainType::Obstacle);
            } else if (v < 34) {
                m_grid.setTerrain(pos, TerrainType::Mud);
            } else if (v < 42) {
                m_grid.setTerrain(pos, TerrainType::Water);
            }
        }
    }
}

void Visualizer::captureScreenshot() {
    // Render a fresh frame before reading back the window framebuffer
    render();

    sf::Texture texture;
    if (!texture.resize(m_window.getSize())) {
        std::cerr << "Failed to allocate screenshot texture.\n";
        return;
    }

    texture.update(m_window);
    const sf::Image image = texture.copyToImage();

    std::error_code ec;
    std::filesystem::create_directories("assets", ec);

    ++m_screenshotCount;
    const std::string filePath =
        "assets/screenshot_" + std::to_string(m_screenshotCount) + ".png";

    if (image.saveToFile(filePath)) {
        m_noticeMessage = "Saved " + filePath;
        std::cout << "Screenshot saved to " << filePath << "\n";
    } else {
        m_noticeMessage = "Screenshot failed";
        std::cerr << "Failed to save screenshot to " << filePath << "\n";
    }
}

void Visualizer::startSearch() {
    m_noticeMessage.clear();
    m_solver = Statistics::createSolver(m_selectedAlgo);
    m_stepAccumulator = 0.0f;

    if (m_speed == SpeedPreset::Instant) {
        m_lastResult = m_solver->runAll(m_grid);
        m_measuredCpuTimeMs = m_lastResult.executionTimeMs;
        m_hasResult = true;
        m_playbackState = PlaybackState::Completed;
        m_statistics.record(m_selectedAlgo, m_lastResult);
    } else {
        // Measure pure CPU solve time independently of animation frame-rate delays
        m_measuredCpuTimeMs = Statistics::measureExecutionTimeMs(m_selectedAlgo, m_grid);
        m_solver->reset(m_grid);
        m_lastResult = m_solver->getResult();
        m_lastResult.executionTimeMs = m_measuredCpuTimeMs;
        m_hasResult = true;

        if (m_solver->isFinished()) {
            m_playbackState = PlaybackState::Completed;
            m_statistics.record(m_selectedAlgo, m_lastResult);
        } else {
            m_playbackState = PlaybackState::Running;
        }
    }

    syncButtonStates();
}

void Visualizer::compareAllAlgorithms() {
    m_noticeMessage.clear();
    m_solver.reset();
    m_stepAccumulator = 0.0f;
    m_statistics.compareAllOnGrid(m_grid, m_selectedAlgo);

    const auto& selectedMetrics = m_statistics.get(m_selectedAlgo);
    m_lastResult = SearchResult{};
    m_lastResult.finished = true;
    m_lastResult.found = selectedMetrics.found;
    m_lastResult.executionTimeMs = selectedMetrics.executionTimeMs;
    m_lastResult.visitedCount = selectedMetrics.visitedCount;
    m_lastResult.exploredCount = selectedMetrics.exploredCount;
    m_lastResult.pathLength = selectedMetrics.pathLength;
    m_lastResult.totalCost = selectedMetrics.totalCost;
    m_measuredCpuTimeMs = selectedMetrics.executionTimeMs;
    m_hasResult = true;
    m_playbackState = PlaybackState::Completed;

    std::cout << m_statistics.formatComparisonTable() << std::flush;
    syncButtonStates();
}

void Visualizer::togglePauseResume() {
    if (m_playbackState == PlaybackState::Running) {
        m_playbackState = PlaybackState::Paused;
    } else if (m_playbackState == PlaybackState::Paused) {
        m_playbackState = PlaybackState::Running;
    }
    syncButtonStates();
}

void Visualizer::clearSearch() {
    m_playbackState = PlaybackState::Idle;
    m_solver.reset();
    m_hasResult = false;
    m_measuredCpuTimeMs = 0.0;
    m_noticeMessage.clear();
    m_grid.clearSearchState();
    syncButtonStates();
}

void Visualizer::resetGrid() {
    m_playbackState = PlaybackState::Idle;
    m_solver.reset();
    m_hasResult = false;
    m_measuredCpuTimeMs = 0.0;
    m_noticeMessage.clear();
    m_statistics.clear();
    m_grid.resetGrid();
    syncButtonStates();
}

void Visualizer::resizeGrid(int rows, int cols) {
    m_grid.resize(rows, cols);
    loadWeightedDemo();
    syncButtonStates();
}

void Visualizer::handleEvents() {
    while (const std::optional event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        } else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            handleKeyPress(keyPressed->scancode);
        } else if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            const sf::Vector2f pos(
                static_cast<float>(mousePressed->position.x),
                static_cast<float>(mousePressed->position.y)
            );
            handleMousePress(mousePressed->button, pos);
        } else if (const auto* mouseReleased = event->getIf<sf::Event::MouseButtonReleased>()) {
            if (mouseReleased->button == m_dragButton) {
                m_isDraggingGrid = false;
            }
        } else if (const auto* mouseMoved = event->getIf<sf::Event::MouseMoved>()) {
            if (m_isDraggingGrid) {
                const sf::Vector2f pos(
                    static_cast<float>(mouseMoved->position.x),
                    static_cast<float>(mouseMoved->position.y)
                );
                if (const auto cell = m_grid.screenToGrid(pos, m_gridBounds)) {
                    applyGridBrush(*cell, m_dragButton);
                }
            }
        }
    }
}

void Visualizer::handleKeyPress(sf::Keyboard::Scancode scancode) {
    if (scancode == sf::Keyboard::Scancode::Escape) {
        m_window.close();
    } else if (scancode == sf::Keyboard::Scancode::Space) {
        if (m_playbackState == PlaybackState::Running || m_playbackState == PlaybackState::Paused) {
            togglePauseResume();
        } else {
            startSearch();
        }
    } else if (scancode == sf::Keyboard::Scancode::C) {
        clearSearch();
    } else if (scancode == sf::Keyboard::Scancode::R) {
        resetGrid();
    } else if (scancode == sf::Keyboard::Scancode::Tab) {
        compareAllAlgorithms();
    } else if (scancode == sf::Keyboard::Scancode::M) {
        generateRandomMap();
        syncButtonStates();
    } else if (scancode == sf::Keyboard::Scancode::S) {
        captureScreenshot();
    }
}

void Visualizer::handleMousePress(sf::Mouse::Button button, sf::Vector2f mousePos) {
    if (button == sf::Mouse::Button::Left && mousePos.x < SIDEBAR_WIDTH) {
        for (const UiButton& btn : m_buttons) {
            if (btn.isEnabled && btn.rect.contains(mousePos)) {
                if (btn.onClick) {
                    btn.onClick();
                }
                return;
            }
        }
        return;
    }

    if (button == sf::Mouse::Button::Left || button == sf::Mouse::Button::Right) {
        if (const auto cell = m_grid.screenToGrid(mousePos, m_gridBounds)) {
            m_isDraggingGrid = true;
            m_dragButton = button;
            applyGridBrush(*cell, button);
        }
    }
}

void Visualizer::applyGridBrush(GridPos cell, sf::Mouse::Button button) {
    if (m_playbackState != PlaybackState::Idle) {
        clearSearch();
    }
    m_noticeMessage.clear();
    m_statistics.clear();

    if (button == sf::Mouse::Button::Right) {
        if (cell != m_grid.getStart() && cell != m_grid.getDestination()) {
            m_grid.setTerrain(cell, TerrainType::Normal);
        }
        return;
    }

    switch (m_activeTool) {
        case BrushTool::MoveStart:
            if (cell != m_grid.getDestination()) {
                m_grid.setStart(cell);
                m_grid.setTerrain(cell, TerrainType::Normal);
            }
            break;
        case BrushTool::MoveDestination:
            if (cell != m_grid.getStart()) {
                m_grid.setDestination(cell);
                m_grid.setTerrain(cell, TerrainType::Normal);
            }
            break;
        case BrushTool::Obstacle:
            if (cell != m_grid.getStart() && cell != m_grid.getDestination()) {
                m_grid.setTerrain(cell, TerrainType::Obstacle);
            }
            break;
        case BrushTool::Erase:
            if (cell != m_grid.getStart() && cell != m_grid.getDestination()) {
                m_grid.setTerrain(cell, TerrainType::Normal);
            }
            break;
        case BrushTool::Mud:
            if (cell != m_grid.getStart() && cell != m_grid.getDestination()) {
                m_grid.setTerrain(cell, TerrainType::Mud);
            }
            break;
        case BrushTool::Water:
            if (cell != m_grid.getStart() && cell != m_grid.getDestination()) {
                m_grid.setTerrain(cell, TerrainType::Water);
            }
            break;
    }
}

void Visualizer::updateAnimation(float dtSeconds) {
    if (m_playbackState != PlaybackState::Running || !m_solver) {
        return;
    }

    float stepsPerSecond = 60.0f;
    switch (m_speed) {
        case SpeedPreset::Slow:
            stepsPerSecond = 8.0f;
            break;
        case SpeedPreset::Medium:
            stepsPerSecond = 40.0f;
            break;
        case SpeedPreset::Fast:
            stepsPerSecond = 180.0f;
            break;
        case SpeedPreset::Instant:
            stepsPerSecond = 10000.0f;
            break;
    }

    m_stepAccumulator += dtSeconds * stepsPerSecond;
    while (m_stepAccumulator >= 1.0f && !m_solver->isFinished()) {
        m_solver->step();
        m_stepAccumulator -= 1.0f;
    }

    m_lastResult = m_solver->getResult();
    m_lastResult.executionTimeMs = m_measuredCpuTimeMs;
    m_hasResult = true;

    if (m_solver->isFinished()) {
        m_playbackState = PlaybackState::Completed;
        m_statistics.record(m_selectedAlgo, m_lastResult);
        syncButtonStates();
    }
}

void Visualizer::render() {
    m_window.clear(BG_WINDOW);

    const sf::Vector2i rawMouse = sf::Mouse::getPosition(m_window);
    const sf::Vector2f mousePos(static_cast<float>(rawMouse.x), static_cast<float>(rawMouse.y));

    sf::RectangleShape gridFrame({m_gridBounds.size.x + 12.0f, m_gridBounds.size.y + 12.0f});
    gridFrame.setPosition({m_gridBounds.position.x - 6.0f, m_gridBounds.position.y - 6.0f});
    gridFrame.setFillColor(sf::Color(20, 25, 34));
    gridFrame.setOutlineThickness(1.0f);
    gridFrame.setOutlineColor(BORDER_SUBTLE);
    m_window.draw(gridFrame);

    m_grid.draw(m_window, m_gridBounds);
    drawComparisonPanel();
    drawSidebar(mousePos);

    m_window.display();
}

void Visualizer::drawSidebar(sf::Vector2f mousePos) {
    sf::RectangleShape panel({SIDEBAR_WIDTH, static_cast<float>(WINDOW_HEIGHT)});
    panel.setPosition({0.0f, 0.0f});
    panel.setFillColor(BG_SIDEBAR);
    m_window.draw(panel);

    sf::RectangleShape divider({1.0f, static_cast<float>(WINDOW_HEIGHT)});
    divider.setPosition({SIDEBAR_WIDTH - 1.0f, 0.0f});
    divider.setFillColor(BORDER_SUBTLE);
    m_window.draw(divider);

    drawText("PathFinder", {16.0f, 10.0f}, 22u, TEXT_PRIMARY);
    drawText("Algorithm Visualization Engine", {16.0f, 38.0f}, 12u, TEXT_MUTED);

    drawSectionHeader("ALGORITHM", 62.0f);
    drawSectionHeader("PLAYBACK & BENCHMARK", 152.0f);
    drawSectionHeader("SPEED", 274.0f);
    drawSectionHeader("EDIT TOOLS (LEFT DRAG / RIGHT ERASE)", 328.0f);
    drawSectionHeader("GRID SIZE & PRESETS", 446.0f);
    drawSectionHeader("LIVE STATS", 534.0f);
    drawSectionHeader("LEGEND", 698.0f);

    for (const UiButton& btn : m_buttons) {
        drawButton(btn, mousePos);
    }

    drawStatsCard();
    drawLegend();
}

void Visualizer::drawSectionHeader(const std::string& title, float y) {
    drawText(title, {16.0f, y}, 11u, TEXT_MUTED);
}

void Visualizer::drawButton(const UiButton& button, sf::Vector2f mousePos) {
    const bool hovered = button.isEnabled && button.rect.contains(mousePos);

    sf::Color fillColor = BG_CARD;
    sf::Color outlineColor = BORDER_SUBTLE;
    sf::Color labelColor = TEXT_PRIMARY;

    if (!button.isEnabled) {
        fillColor = sf::Color(28, 33, 44);
        labelColor = sf::Color(95, 108, 128);
    } else if (button.isActive) {
        fillColor = button.accentColor;
        outlineColor = sf::Color(255, 255, 255, 90);
    } else if (hovered) {
        fillColor = sf::Color(45, 56, 76);
        outlineColor = button.accentColor;
    }

    sf::RectangleShape box(button.rect.size);
    box.setPosition(button.rect.position);
    box.setFillColor(fillColor);
    box.setOutlineThickness(1.0f);
    box.setOutlineColor(outlineColor);
    m_window.draw(box);

    if (!m_fontLoaded) {
        return;
    }

    sf::Text text(m_font, button.label, 12u);
    text.setFillColor(labelColor);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x * 0.5f,
                    bounds.position.y + bounds.size.y * 0.5f});
    text.setPosition({button.rect.position.x + button.rect.size.x * 0.5f,
                      button.rect.position.y + button.rect.size.y * 0.5f});
    m_window.draw(text);
}

void Visualizer::drawStatsCard() {
    sf::RectangleShape card({SIDEBAR_WIDTH - 32.0f, 136.0f});
    card.setPosition({16.0f, 552.0f});
    card.setFillColor(BG_CARD);
    card.setOutlineThickness(1.0f);
    card.setOutlineColor(BORDER_SUBTLE);
    m_window.draw(card);

    const std::string timeStr =
        m_hasResult ? (formatMs(m_measuredCpuTimeMs) + " ms") : "-";
    const std::string visitedStr = m_hasResult ? std::to_string(m_lastResult.visitedCount) : "-";
    const std::string exploredStr = m_hasResult ? std::to_string(m_lastResult.exploredCount) : "-";
    const std::string lengthStr =
        (m_hasResult && m_lastResult.finished && m_lastResult.found)
            ? std::to_string(m_lastResult.pathLength) + " steps"
            : "-";
    const std::string costStr =
        (m_hasResult && m_lastResult.finished && m_lastResult.found)
            ? std::to_string(m_lastResult.totalCost)
            : "-";

    drawText("Status: " + getStatusText(), {28.0f, 560.0f}, 13u, TEXT_PRIMARY);
    drawText("Algorithm: " + getAlgorithmShortName(), {28.0f, 581.0f}, 12u, TEXT_MUTED);
    drawText("CPU Time: " + timeStr, {28.0f, 603.0f}, 12u, ACCENT_AMBER);
    drawText("Visited: " + visitedStr, {28.0f, 625.0f}, 13u, TEXT_PRIMARY);
    drawText("Explored: " + exploredStr, {168.0f, 625.0f}, 13u, TEXT_PRIMARY);
    drawText("Path Len: " + lengthStr, {28.0f, 647.0f}, 13u, TEXT_PRIMARY);
    drawText("Cost: " + costStr, {168.0f, 647.0f}, 13u, TEXT_PRIMARY);
    if (!m_noticeMessage.empty()) {
        drawText(m_noticeMessage, {28.0f, 669.0f}, 11u, ACCENT_GREEN);
    }
}

void Visualizer::drawLegend() {
    sf::RectangleShape card({SIDEBAR_WIDTH - 32.0f, 114.0f});
    card.setPosition({16.0f, 716.0f});
    card.setFillColor(BG_CARD);
    card.setOutlineThickness(1.0f);
    card.setOutlineColor(BORDER_SUBTLE);
    m_window.draw(card);

    struct LegendItem {
        sf::Color color;
        const char* label;
    };

    const std::array<LegendItem, 9> items{{
        {sf::Color(46, 204, 113), "Start"},
        {sf::Color(231, 76, 60), "Dest"},
        {sf::Color(38, 44, 54), "Obstacle"},
        {sf::Color(232, 237, 243), "Normal (1)"},
        {sf::Color(168, 118, 72), "Mud (5)"},
        {sf::Color(56, 152, 219), "Water (10)"},
        {sf::Color(125, 211, 252), "Frontier"},
        {sf::Color(99, 102, 241), "Visited"},
        {sf::Color(250, 204, 21), "Path"},
    }};

    sf::RectangleShape swatch({12.0f, 12.0f});
    swatch.setOutlineThickness(1.0f);
    swatch.setOutlineColor(sf::Color(15, 23, 42));

    for (std::size_t i = 0; i < items.size(); ++i) {
        const int col = static_cast<int>(i % 3);
        const int row = static_cast<int>(i / 3);
        const float x = 26.0f + static_cast<float>(col) * 98.0f;
        const float y = 730.0f + static_cast<float>(row) * 32.0f;

        swatch.setPosition({x, y + 2.0f});
        swatch.setFillColor(items[i].color);
        m_window.draw(swatch);

        drawText(items[i].label, {x + 18.0f, y}, 12u, TEXT_PRIMARY);
    }
}

void Visualizer::drawComparisonPanel() {
    sf::RectangleShape panel(m_comparisonBounds.size);
    panel.setPosition(m_comparisonBounds.position);
    panel.setFillColor(BG_SIDEBAR);
    panel.setOutlineThickness(1.0f);
    panel.setOutlineColor(BORDER_SUBTLE);
    m_window.draw(panel);

    const float baseX = m_comparisonBounds.position.x + 16.0f;
    const float baseY = m_comparisonBounds.position.y + 8.0f;

    drawText("PERFORMANCE COMPARISON (SAME GRID)", {baseX, baseY}, 12u, TEXT_MUTED);
    drawText("[Space] Run/Pause  [Tab] Compare All  [M] Random  [S] Screenshot  [C] Clear  [R] Reset",
             {baseX + 335.0f, baseY}, 11u, TEXT_MUTED);

    const std::array<float, 7> colX{{
        baseX,
        baseX + 160.0f,
        baseX + 270.0f,
        baseX + 420.0f,
        baseX + 555.0f,
        baseX + 695.0f,
        baseX + 840.0f,
    }};

    const float headerY = baseY + 22.0f;
    const std::array<const char*, 7> headers{{
        "Algorithm", "Path Found", "Time (ms)", "Visited", "Explored", "Path Length", "Total Cost"
    }};
    for (std::size_t c = 0; c < headers.size(); ++c) {
        drawText(headers[c], {colX[c], headerY}, 12u, TEXT_MUTED);
    }

    sf::RectangleShape line({m_comparisonBounds.size.x - 32.0f, 1.0f});
    line.setPosition({baseX, headerY + 20.0f});
    line.setFillColor(BORDER_SUBTLE);
    m_window.draw(line);

    const auto& allMetrics = m_statistics.getAll();
    for (std::size_t r = 0; r < allMetrics.size(); ++r) {
        const AlgorithmMetrics& m = allMetrics[r];
        const float rowY = headerY + 26.0f + static_cast<float>(r) * 23.0f;

        if (m.algorithm == m_selectedAlgo) {
            sf::RectangleShape highlight({m_comparisonBounds.size.x - 24.0f, 21.0f});
            highlight.setPosition({baseX - 4.0f, rowY - 2.0f});
            highlight.setFillColor(sf::Color(59, 130, 246, 35));
            m_window.draw(highlight);
        }

        const sf::Color rowColor = (m.algorithm == m_selectedAlgo) ? TEXT_PRIMARY : TEXT_MUTED;
        drawText(m.label, {colX[0], rowY}, 13u, rowColor);

        if (!m.hasData) {
            for (std::size_t c = 1; c < colX.size(); ++c) {
                drawText("-", {colX[c], rowY}, 13u, TEXT_MUTED);
            }
            continue;
        }

        drawText(m.found ? "Yes" : "No", {colX[1], rowY}, 13u,
                 m.found ? ACCENT_GREEN : ACCENT_RED);
        drawText(formatMs(m.executionTimeMs), {colX[2], rowY}, 13u, rowColor);
        drawText(std::to_string(m.visitedCount), {colX[3], rowY}, 13u, rowColor);
        drawText(std::to_string(m.exploredCount), {colX[4], rowY}, 13u, rowColor);
        drawText(m.found ? (std::to_string(m.pathLength) + " steps") : "-", {colX[5], rowY}, 13u, rowColor);
        drawText(m.found ? std::to_string(m.totalCost) : "-", {colX[6], rowY}, 13u, rowColor);
    }
}

void Visualizer::drawText(const std::string& str, sf::Vector2f pos, unsigned int size, sf::Color color) {
    if (!m_fontLoaded) {
        return;
    }

    sf::Text text(m_font, str, size);
    text.setFillColor(color);
    text.setPosition(pos);
    m_window.draw(text);
}

std::string Visualizer::getAlgorithmShortName() const {
    switch (m_selectedAlgo) {
        case AlgorithmType::BFS:
            return "BFS (Unweighted)";
        case AlgorithmType::DFS:
            return "DFS (Non-optimal)";
        case AlgorithmType::Dijkstra:
            return "Dijkstra (Weighted)";
        case AlgorithmType::AStar:
        default:
            return "A* (Manhattan)";
    }
}

std::string Visualizer::getStatusText() const {
    switch (m_playbackState) {
        case PlaybackState::Idle:
            return "Ready";
        case PlaybackState::Running:
            return "Running...";
        case PlaybackState::Paused:
            return "Paused";
        case PlaybackState::Completed:
            return (m_hasResult && m_lastResult.found) ? "Path Found!" : "No Path Found";
        default:
            return "Ready";
    }
}

}  // namespace pf
