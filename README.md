# PathFinder – Intelligent Pathfinding and Algorithm Visualization Engine

A **C++17** and **SFML 3** desktop application that visualizes how classic graph traversal and shortest-path algorithms explore a weighted 2D grid, compares their performance side-by-side, and renders the resulting path in real time.

---

## Key Features

- **4 Pathfinding Algorithms** sharing identical 4-directional movement rules (**Up, Right, Down, Left**):
  - **BFS (Breadth-First Search):** Unweighted level-order traversal (`std::queue`) — guarantees minimum step count.
  - **DFS (Depth-First Search):** Depth-first traversal (`std::stack`) — explores deeply along branches and demonstrates that DFS does **not** guarantee the shortest path.
  - **Dijkstra's Algorithm:** Weighted min-heap search (`std::priority_queue`) over $g(n)$ — guarantees the lowest-cost path across variable terrain.
  - **A\* Search:** Informed min-heap search using $f(n) = g(n) + h(n)$ with **Manhattan distance** $h(n) = |\Delta r| + |\Delta c|$ — guarantees the lowest-cost path while expanding significantly fewer nodes than Dijkstra.
- **Interactive Weighted Grid:**
  - Click and drag to draw **Obstacles** (impassable), **Mud** (cost `5`), **Water** (cost `10`), or erase back to **Normal** (cost `1`).
  - Relocate **Start** and **Destination** cells interactively.
  - Resize dynamically between `15x20`, `20x30`, and `30x45`, load the **Weighted Demo**, or generate a **Random** weighted maze.
- **Real-Time Playback & Benchmarking:**
  - Step-by-step animation with **Slow**, **Med**, **Fast**, and **Instant** speed presets, plus **Run / Pause / Resume / Clear / Reset**.
  - **Compare All Algorithms** mode runs BFS, DFS, Dijkstra, and A\* on the exact same grid and displays **Execution Time (ms)**, **Visited Nodes**, **Explored Nodes**, **Path Length**, and **Total Cost**.
  - Built-in **Screenshot capture (`Shot (S)` / `S` key)** saves PNGs directly to `assets/`.

---

## Algorithm & Complexity Summary

Let $V = R \times C$ be the number of grid cells and $E \le 4V$ be the number of 4-directional edges.

| Algorithm | Data Structure | Weighted? | Optimal Path? | Time Complexity | Space Complexity |
| :--- | :--- | :---: | :---: | :---: | :---: |
| **BFS** | `std::queue` (FIFO) | No | Shortest steps (unweighted) | $O(V + E) = O(R \cdot C)$ | $O(V)$ |
| **DFS** | `std::stack` (LIFO) | No | **No** (not shortest) | $O(V + E) = O(R \cdot C)$ | $O(V)$ |
| **Dijkstra** | `std::priority_queue` | Yes | Lowest cost | $O((V + E)\log V)$ | $O(V)$ |
| **A\*** | `std::priority_queue` + Manhattan $h(n)$ | Yes | Lowest cost | $O((V + E)\log V)$ | $O(V)$ |

### Terrain Cost Table

| Terrain | Movement Cost | Color |
| :--- | :---: | :--- |
| **Normal** | `1` | Light Slate |
| **Mud** | `5` | Warm Brown |
| **Water** | `10` | Ocean Blue |
| **Obstacle** | Impassable | Dark Charcoal |

---

## Project Architecture

```text
PathFinder/
├── CMakeLists.txt              # C++17 build configuration (Core lib, App, CTest suites)
├── README.md                   # Project documentation
├── include/
│   ├── Node.hpp                # GridPos, TerrainType, NodeState, Node cell model
│   ├── Grid.hpp                # 2D matrix, 4-dir neighbor rules, resize, SFML grid renderer
│   ├── Pathfinding.hpp         # Pathfinder & WeightedPathfinder base classes, SearchResult
│   ├── BFS.hpp                 # Breadth-First Search interface
│   ├── DFS.hpp                 # Depth-First Search interface
│   ├── Dijkstra.hpp            # Dijkstra's Algorithm interface
│   ├── AStar.hpp               # A* Search interface
│   ├── Statistics.hpp          # Timing, metrics tracking, and same-grid comparison
│   └── Visualizer.hpp          # SFML 3 sidebar UI, animation loop, screenshot capture
├── src/
│   ├── main.cpp                # Application entry point
│   ├── Node.cpp
│   ├── Grid.cpp
│   ├── BFS.cpp
│   ├── DFS.cpp
│   ├── Dijkstra.cpp
│   ├── AStar.cpp
│   ├── Statistics.cpp
│   └── Visualizer.cpp
├── assets/                     # Saved screenshots (press 'S' or click 'Shot (S)')
└── tests/
    ├── test_phase3.cpp         # BFS/DFS & basic edge-case tests
    ├── test_phase4.cpp         # Dijkstra/A* weighted terrain & edge-case tests
    ├── test_phase6.cpp         # Same-grid Statistics comparison tests
    └── test_phase7.cpp         # Full 4-algorithm edge-case & clamp tests
```

---

## Build & Run (Windows 10/11 + MSYS2 UCRT64)

### Prerequisites
- **MSYS2 UCRT64** with C++17 GCC, CMake, Ninja, and SFML 3:
  ```bash
  pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-sfml
  ```
  *(Note: If system SFML 3 is not found, `CMakeLists.txt` automatically downloads and builds SFML 3.0.0 via `FetchContent`.)*

### Configure, Build, Test & Launch
```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/bin/PathFinder.exe
```

---

## Controls & Keyboard Shortcuts

- **Left-Click / Drag on Grid:** Apply active brush (`Obstacle`, `Erase`, `Mud (5)`, `Water (10)`, `Set Start`, `Set Dest`)
- **Right-Click / Drag on Grid:** Erase cell back to `Normal`
- **`Space`:** Run / Pause / Resume active algorithm
- **`Tab`:** Compare all 4 algorithms on the current grid
- **`M`:** Generate a random weighted obstacle/terrain map
- **`S`:** Save a PNG screenshot to `assets/screenshot_<N>.png`
- **`C`:** Clear search colors (keep obstacles & terrain)
- **`R`:** Reset entire grid
- **`Esc`:** Quit application

---

## Screenshots

![PathFinder Application](assets/screenshot_1.png)

*(Tip: Click **Compare All Algorithms** or press `Tab` and then press `S` / click **Shot (S)** to capture and update screenshots in `assets/`.)*

---

## Edge Cases Tested

All 4 algorithms (`BFS`, `DFS`, `Dijkstra`, `A*`) are verified via `ctest` across:
- Unreachable destination (completely blocked by obstacles)
- `Start == Destination` (0 steps, 0 cost)
- Blocked `Start` or blocked `Destination`
- `1xN` (one-row), `Nx1` (one-column), and `1x1` / clamped grids
- High-cost `Water` (`10`) and `Mud` (`5`) detours where unweighted BFS takes the expensive path while Dijkstra and A\* find the lowest-cost path
