# Solo-Projects-Team-54-Go-Game

A C++17 Go (Weiqi / Baduk / Cờ Vây) game with an SFML 2 graphical interface, developed as the final project for **Introduction to Programming**.

## Team Members

| Name | Student ID | GitHub |
|---|---|---|
| Nguyen Anh Minh | 26125049 | kaezuharar |
| Bui Nguyen Phuc | 26125058 | bngp179 |

## Overview

The game implements Chinese Rules Go on three standard board sizes (**9×9**, **13×13**, and **19×19**) with a responsive wooden graphical interface and two game modes:

- **2 Players (PvP):** Two players alternate turns on the same device.
- **Player vs AI (PvAI):** Player can choose **Black** (first) or **White** (second) against an AI across **Easy**, **Medium**, and **Hard** difficulty levels.

## Features

- **Core Go Rules:** Connected group & liberty detection (BFS), opponent capture resolution prior to suicide checks, and **Positional SuperKo** enforcement.
- **Interactive Hover Preview:** Live translucent stone preview on legal intersections and red warning indicator on illegal moves (occupied, suicide, or SuperKo).
- **End-Game & Chinese Area Scoring:**
  - Two consecutive passes transition the match into the **Scoring Phase** (`SCORING`).
  - Interactive **Dead / Alive Stone Marking** by clicking stone groups, with live territory overlay and score calculation (`live stones + territory + 7.5 Komi`).
  - Option to **Resume** play from scoring or **Confirm** the final result to display the Victory Banner.
- **Match Controls:** New game setup (size, mode, stone color, AI difficulty), board reset, multi-step **Undo / Redo** (automatically paired across AI turns), and **Save / Load** (`saves/savegame.txt` with `GO_SAVE_V3` state, AI settings & SuperKo history validation).
- **Visual Themes & Responsive Window:**
  - Three wooden board themes (*Classic Kaya*, *Warm Hinoki*, *Aged Walnut*) with flat modern stones and last-move / capture animations.
  - Frosted-glass Main Menu powered by an embedded 2-pass Separable Gaussian Blur GLSL shader (with automatic non-shader fallback).
  - Dynamic layout scaling across resolutions and `F11` Fullscreen toggle.
- **Audio System:** Sound effects for stone placement, capture, pass, and game over, with selectable pitch themes (*Wood* / *Jade*), mute toggle, and volume cycling (`25%`–`100%`).

## AI Levels

| Difficulty | Approach |
|---|---|
| **Easy** | Random legal moves with self-eye avoidance (`isSimpleEye`) and smart passing when ahead |
| **Medium** | Tactical candidate filtering & heuristic scoring (`quickMoveScore`) with shallow Minimax search |
| **Hard** | Deeper Minimax search with **Alpha-Beta pruning** and a `1500 ms` per-move time budget |

## Controls & Shortcuts

| Input | Action |
|---|---|
| `Left Click` | Place stone (`PLAYING`) / Toggle dead stone group (`SCORING`) |
| `P` | Pass turn (`PLAYING`) / Confirm final score (`SCORING`) |
| `Enter` | Confirm final score (`SCORING`) |
| `Space` | Resume playing from `SCORING` phase |
| `Z` / `Y` | Undo / Redo move |
| `R` | Reset current board |
| `T` | Cycle wooden board theme |
| `F11` | Toggle Fullscreen / Windowed mode |
| `Esc` | Close Victory Banner or return to Main Menu |

## Technology

- **Language:** C++17
- **Graphics & Audio Library:** SFML 2.x (`sfml-graphics`, `sfml-window`, `sfml-system`, `sfml-audio`)
- **Compiler:** Clang (`clang++`) on macOS/Linux, MinGW-w64 GCC (`g++`) on Windows
- **Version Control:** Git and GitHub

## Project Structure

| Path | Purpose |
|---|---|
| `src/main.cpp` | Application entry point |
| `include/Board.h`, `src/Board.cpp` | Board state, groups, liberties, captures, Positional SuperKo, and Chinese scoring |
| `include/Game.h`, `src/Game.cpp` | Turn flow, phases (`PLAYING`, `SCORING`, `GAME_OVER`), Undo/Redo snapshots, Save/Load, and AI turn coordination |
| `include/AI.h`, `src/AI.cpp` | AI evaluation heuristics, candidate generation, Minimax, and Alpha-Beta pruning |
| `include/UI.h`, `src/UI.cpp` | SFML rendering, Gaussian blur menu shader, responsive layout, input handling, and audio |
| `assets/` | Fonts (`arial.ttf`) and WAV sound effects (`assets/sounds/`) |
| `saves/` | Local saved game file (`savegame.txt`, ignored by Git) |
| `docs/` | Project report, work division, testing documentation, and AI usage declaration |
| `videos/` | Demo and presentation videos or links |

## Build and Run

### Prerequisites

- A **C++17** compliant compiler (`clang++` or `g++`).
- **SFML 2.6.x**:
  - **macOS (Homebrew):**
    ```bash
    brew install sfml@2
    ```
  - **Windows (MinGW-w64 UCRT64):**
    - Install MSYS2 MinGW-w64 (`C:\msys64\ucrt64\bin`).
    - Extract SFML 2.6.x (MinGW) to `C:\SFML` (ensure `C:\SFML\bin` contains the SFML DLLs and `openal32.dll`).

### Option 1: macOS / Linux

```bash
chmod +x run.sh
./run.sh
```

### Option 2: Windows (Command Prompt / PowerShell)

```bat
run.bat
```

*(Note: To build without SFML Audio if an audio device/library is unavailable, omit `-DENABLE_SFML_AUDIO` and `-lsfml-audio` from the compile command.)*
