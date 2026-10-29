# Solo-Projects-Team-54-Go-Game

A C++ Go game developed as the final project for Introduction to Programming.

## Team Members

| Name | Student ID | GitHub |
|---|---|---|
| Nguyen Anh Minh | 26125049 | kaezuharar |
| Bui Nguyen Phuc | 26125058 | bngp179 |

## Overview

The project aims to implement Go on three different size (9x9, 13x13, 19x19) boards with a graphical interface and two game modes:

- **Player vs Player:** Two players share the same device.
- **Player vs AI:** One player competes against an AI with Easy, Medium, and Hard difficulty levels.

## Planned Features

- Stone placement and automatic turn switching.
- Move validation, including suicide and Ko rules.
- Connected group detection, liberty counting, and stone capture.
- End-game detection and scoring.
- New game and reset controls.
- Undo and redo.
- Save and load.
- Customizable board appearance and stone designs.
- Sound effects, background music, and volume controls.

## Planned AI

| Difficulty | Approach |
|---|---|
| Easy | Random legal moves |
| Medium | Shallow Minimax search with Alpha-Beta pruning |
| Hard | Deeper Minimax search with Alpha-Beta pruning |

## Technology

- **Language:** C++17
- **Graphics library:** SFML 2.x (`sfml@2`)
- **Compiler:** Clang (`clang++`) / GCC (`g++`)
- **Version control:** Git and GitHub

## Project Structure

| Path | Purpose |
|---|---|
| `src/main.cpp` | Application entry point |
| `include/Board.h`, `src/Board.cpp` | Board data, connected groups, liberties, and captures |
| `include/Game.h`, `src/Game.cpp` | Game flow, turns, move history, and game state management |
| `include/AI.h`, `src/AI.cpp` | AI move selection |
| `include/UI.h`, `src/UI.cpp` | Rendering and user input |
| `assets/` | Images, fonts, sound effects, and music |
| `docs/` | Project report, work division, testing documentation, and AI usage declaration |
| `videos/` | Demo and presentation videos or links |

## Development Status

The project is in its initial development stage. Features listed above are planned and are not yet confirmed as implemented.

### Initial Milestone (Week 1 Prototype)

- Display a 19×19 board.
- Allow two players to place stones in alternating turns.
- Prevent placement on occupied intersections.

## Build and Run

### Prerequisites
- A C++17 compliant compiler (`clang++` or `g++`).
- SFML 2.x library:
  - **macOS:** Install via Homebrew: `brew install sfml@2`
  - **Windows:** Download SFML 2.6.x (MinGW) and extract to `C:\SFML`

### How to Run

**Option 1: Using Shell Script (macOS / Linux)**
```bash
chmod +x run.sh
./run.sh
