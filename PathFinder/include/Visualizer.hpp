#pragma once

#include "Grid.hpp"
#include "Pathfinding.hpp"
#include "Statistics.hpp"

#include <SFML/Graphics.hpp>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace pf {

/**
 * @brief Interactive SFML desktop UI and animation engine for PathFinder.
 *
 * Manages the sidebar controls (algorithm selection, playback, speed, brushes,
 * grid presets, live stats, legend), mouse-driven grid editing, screenshot
 * capture, and the multi-algorithm performance comparison table.
 */
class Visualizer {
public:
    Visualizer();

    /// Enters the main window event, animation, and render loop.
    void run();

private:
    enum class PlaybackState {
        Idle,
        Running,
        Paused,
        Completed
    };

    enum class BrushTool {
        Obstacle,
        Erase,
        Mud,
        Water,
        MoveStart,
        MoveDestination
    };

    enum class SpeedPreset {
        Slow,
        Medium,
        Fast,
        Instant
    };

    enum class ButtonId {
        AlgoBFS,
        AlgoDFS,
        AlgoDijkstra,
        AlgoAStar,
        Run,
        PauseResume,
        ClearSearch,
        ResetGrid,
        CompareAll,
        SpeedSlow,
        SpeedMedium,
        SpeedFast,
        SpeedInstant,
        ToolObstacle,
        ToolErase,
        ToolMud,
        ToolWater,
        ToolStart,
        ToolDest,
        SizeSmall,
        SizeMedium,
        SizeLarge,
        LoadDemo,
        RandomMap,
        SaveScreenshot
    };

    struct UiButton {
        ButtonId id{};
        sf::FloatRect rect{};
        std::string label;
        sf::Color accentColor{59, 130, 246};
        bool isActive = false;
        bool isEnabled = true;
        std::function<void()> onClick;
    };

    static constexpr unsigned int WINDOW_WIDTH = 1360u;
    static constexpr unsigned int WINDOW_HEIGHT = 860u;
    static constexpr float SIDEBAR_WIDTH = 330.0f;
    static constexpr float COMPARISON_HEIGHT = 152.0f;

    bool loadFont();
    void buildUiButtons();
    void syncButtonStates();
    void loadWeightedDemo();
    void generateRandomMap();
    void captureScreenshot();

    void startSearch();
    void compareAllAlgorithms();
    void togglePauseResume();
    void clearSearch();
    void resetGrid();
    void resizeGrid(int rows, int cols);

    void handleEvents();
    void handleKeyPress(sf::Keyboard::Scancode scancode);
    void handleMousePress(sf::Mouse::Button button, sf::Vector2f mousePos);
    void applyGridBrush(GridPos cell, sf::Mouse::Button button);

    void updateAnimation(float dtSeconds);
    void render();
    void drawSidebar(sf::Vector2f mousePos);
    void drawSectionHeader(const std::string& title, float y);
    void drawButton(const UiButton& button, sf::Vector2f mousePos);
    void drawStatsCard();
    void drawLegend();
    void drawComparisonPanel();
    void drawText(const std::string& str, sf::Vector2f pos, unsigned int size, sf::Color color);

    std::string getAlgorithmShortName() const;
    std::string getStatusText() const;

    sf::RenderWindow m_window;
    sf::Font m_font;
    bool m_fontLoaded = false;

    sf::FloatRect m_gridBounds;
    sf::FloatRect m_comparisonBounds;
    Grid m_grid;

    AlgorithmType m_selectedAlgo = AlgorithmType::AStar;
    PlaybackState m_playbackState = PlaybackState::Idle;
    BrushTool m_activeTool = BrushTool::Obstacle;
    SpeedPreset m_speed = SpeedPreset::Fast;

    std::unique_ptr<Pathfinder> m_solver;
    SearchResult m_lastResult{};
    double m_measuredCpuTimeMs = 0.0;
    bool m_hasResult = false;
    Statistics m_statistics;

    std::vector<UiButton> m_buttons;
    bool m_isDraggingGrid = false;
    sf::Mouse::Button m_dragButton = sf::Mouse::Button::Left;

    sf::Clock m_frameClock;
    float m_stepAccumulator = 0.0f;
    int m_screenshotCount = 0;
    std::string m_noticeMessage;
};

}  // namespace pf
