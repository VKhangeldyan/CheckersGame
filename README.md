# Checkers Game

A desktop checkers game built with **C++17** and **SFML 3**, developed as a university coursework project. Play locally against another person or against a computer with three difficulty levels.

Game rules, move generation, and computer-player logic are separated from the SFML interface.

## Features

- Human vs Human and Human vs Computer modes.
- Easy, Medium, and Hard computer opponents.
- Random player colors in Human vs Computer mode, with the human player's pieces placed at the bottom. White always moves first.
- Mandatory captures, multiple captures, backward captures by regular pieces, and flying kings.
- Animated moves, legal-move highlights, piece counters, and board coordinates.
- Scrollable move history, with a multiple-capture sequence recorded as one move.
- Save, load, and Continue Game, including move history, board theme, repetition history, and endgame counters.
- A save prompt when returning to the menu with unsaved changes, plus restart confirmation.
- Classic, Forest, and Slate board themes, with a live menu preview and a remembered menu theme preference.
- Sound effects for moves, captures, promotion, victory, and draws. Sound can be toggled from the menu or during a game.

## Game Rules

### Moving and capturing

- The board has 8 × 8 squares. Each side starts with 12 regular pieces on dark squares.
- A regular piece moves one square diagonally forward into an empty square.
- Regular pieces capture diagonally forward or backward by jumping over an opponent's piece into an empty square.
- Capturing is mandatory. If several captures are available, any legal capture may be chosen.
- If another capture is available after a jump, the same piece must continue. Captured pieces are removed after each jump.
- A regular piece becomes a king when it reaches the opposite end of the board. If this happens during a capture sequence, it can continue capturing as a king.
- A king moves any number of empty squares diagonally, forward or backward. Each jump captures one opponent's piece and ends on an empty square beyond it.
- You win when the opponent has no pieces or no legal moves left.

### Draw rules used in this project

The game uses the following project-specific draw rules:

| Situation | Draw condition |
| --- | --- |
| Repeated position | The same complete position appears for the **fourth time**, with the same piece types and the same side to move. |
| One king against one king | **7 moves per player**, or 14 turns in total, without a capture. |
| Other positions containing only kings | **15 moves per player**, or 30 turns in total, without a capture. |

The initial position counts as its first appearance. Repetition is checked after a complete turn; intermediate jumps in a multiple capture do not count as separate positions.

Endgame counting starts after a qualifying king-only position is reached. A capture resets the counter, and these move limits do not apply while regular pieces remain. A winning move takes priority over a move-limit draw. Repetition can end a game before its endgame move limit is reached.

## Controls

| Input | Action |
| --- | --- |
| Left mouse button | Select a piece, choose its destination, or use a menu button. |
| Mouse wheel over Move History | Scroll through earlier and later history entries. |
| `R` | Request a new game, with confirmation. |
| `Esc` during a game | Return to the menu. If there are unsaved changes, choose Save & Menu, Don't Save, or Cancel. |
| `Esc` on the rules page | Return to the menu. |
| `Esc` in a confirmation dialog | Cancel the pending action. |
| `S` | Save the current game when no move animation is active. |
| `L` | Load the saved game when no move animation is active. This replaces the current game. |
| `M` during a game | Toggle sound. |
| Speaker button in the menu | Toggle the same sound setting. |

## Computer Opponent

| Difficulty | Move selection |
| --- | --- |
| Easy | Chooses a random legal move. |
| Medium | Uses minimax with a search depth of 3 completed turns. |
| Hard | Uses minimax with alpha-beta pruning and a search depth of 5 completed turns. |

Medium and Hard use a material evaluation: a regular piece is worth 100 points and a king 300 points. Terminal wins and losses take priority over material, and a draw is evaluated as zero. Equally rated moves are selected randomly.

Multiple jumps within one turn do not consume separate depth levels. Search is performed on copies of the game state.

## Build and Run on Windows

These instructions use **MSYS2 UCRT64** so that the compiler, SFML libraries, and runtime DLLs come from the same environment. Visual Studio Code can be used as the editor.

### 1. Install the dependencies

Install [MSYS2](https://www.msys2.org/), then open **MSYS2 UCRT64** and update the packages:

```bash
pacman -Syu
```

If the updater asks to close the terminal, follow the prompt, reopen MSYS2 UCRT64, and run the update command again.

Install Git, GCC, and SFML:

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sfml
```

The project uses the SFML 3 API and links the Graphics, Window, Audio, and System modules. See the [SFML UCRT64 package](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-sfml) and [SFML documentation](https://www.sfml-dev.org/learn/) for dependency details.

### 2. Get the project

```bash
git clone https://github.com/VKhangeldyan/CheckersGame.git
cd CheckersGame
```

### 3. Build

Run this Bash command from the project directory:

```bash
g++ -std=c++17 -O2 -I . \
    main.cpp UI/MainMenu.cpp Game/CheckersGame.cpp \
    Computer/ComputerPlayer.cpp Storage/GameStorage.cpp \
    -o main.exe \
    -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system
```

The source files are listed explicitly so that separate test programs with their own `main()` are not included in the game build. The `-I .` option adds the project root to the header search path, allowing includes such as `#include "Game/CheckersGame.hpp"` from any source directory.

### 4. Run

```bash
./main.exe
```

Run the game from the project directory, with `assets` beside the executable. Asset paths and local save paths are relative to the working directory.

If using Git Bash instead of the UCRT64 terminal, and MSYS2 is installed in its default location, first make its compiler and runtime DLLs available in that terminal:

```bash
export PATH="/c/msys64/ucrt64/bin:$PATH"
```

A locally configured VS Code build task can also be used with `Ctrl + Shift + B`. Its source-file paths must follow the layout below, and `${workspaceFolder}` must be added as an include directory with `-I`. The `.vscode` directory contains machine-specific settings and is ignored by Git.

## Required Assets

Keep these files in the following locations:

```text
assets/fonts/DejaVuSans.ttf
assets/sounds/move.wav
assets/sounds/capture.wav
assets/sounds/promotion.wav
assets/sounds/win.wav
assets/sounds/draw.wav
```

The font is required to open the interface. A missing sound file is reported in the terminal; the game continues without that effect.

## Saving and Preferences

| File | Purpose |
| --- | --- |
| `saveGame.txt` | The single saved-game slot. Saving another game replaces this slot. |
| `saveGame.txt.tmp` | Temporary file used while writing a new save. |
| `boardTheme.txt` | The menu's most recently selected board theme. |

A saved game includes its board, turn, selected piece, capture-chain state, result, move history, repetition history, endgame counter, game mode, difficulty, player colors, and board theme.

Loading a saved game restores its own theme. The menu's preferred theme is kept separately and is used for new games. Sound toggling applies to the current application session.

The current save format is version 5. Older formats are accepted; information absent from an older file uses its default values. Saving writes to a temporary file first and replaces the main save only after the write succeeds.

## Source Organization

Source files are grouped into `Game/`, `Computer/`, `UI/`, and `Storage/`. Keep these directory names exactly as shown. `main.cpp`, `README.md`, `.gitignore`, and the `assets/` directory remain in the project root.

| Files | Responsibility |
| --- | --- |
| `Game/CheckersGame.hpp` / `Game/CheckersGame.cpp` | Board state, move validation, captures, promotion, move history, wins, and draws. |
| `Computer/ComputerPlayer.hpp` / `Computer/ComputerPlayer.cpp` | Random move selection, minimax, and alpha-beta search. |
| `Storage/GameStorage.hpp` / `Storage/GameStorage.cpp` | Saved-game serialization, loading, and format checks. |
| `Game/GameSettings.hpp` | Game mode, difficulty, theme identifiers, and player settings. |
| `UI/MainMenu.hpp` / `UI/MainMenu.cpp` | Menu drawing, selections, and button actions. |
| `UI/BoardTheme.hpp` | SFML color palettes for each board theme. |
| `Storage/BoardThemeStorage.hpp` | Saving and loading the preferred menu theme. |
| `main.cpp` | Window, event handling, game flow, animations, sounds, dialogs, and the information panel. |

The game-state and computer-player components do not depend on SFML. This allows their behavior to be tested separately from the graphical interface.

## Troubleshooting

- **A project header cannot be found:** build from the project directory, keep `-I .` in the terminal command, and check the capitalization of `Game`, `Computer`, `UI`, and `Storage`. For a VS Code task, use `"-I", "${workspaceFolder}"`.
- **The font cannot be opened:** check the asset path and start the program from the project directory.
- **A sound does not play:** check its filename and extension, the terminal message, and the speaker or `M` setting.
- **Missing DLLs or a startup failure:** run from MSYS2 UCRT64, or add its `bin` directory to `PATH`. Use the compiler and SFML from the same installation; outdated DLLs beside the executable can override the installed ones.
- **A save cannot be loaded:** check that it is a supported, complete save file in the working directory. Save and load errors are displayed in the game.
