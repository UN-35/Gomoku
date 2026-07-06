# Gomoku

> A mandatory 42 Gomoku project written in C++17 with SFML.

Gomoku is a polished 19x19 board game implementation with Human vs Human play, Human vs AI play, AI suggestions, captures, endgame capture handling, forbidden double-three validation, and a timed Negamax AI.

The project focuses on correctness first: the game rules, AI candidates, suggestions, and search validation all use the same rule logic.

---

## ✨ Project Overview

- **Language:** C++17
- **Graphics:** SFML
- **Board:** 19x19
- **Modes:** Human vs Human and Human vs AI
- **AI:** Iterative-deepening Negamax with alpha-beta pruning
- **Build:** Makefile
- **Scope:** Mandatory project only

The code is split into small modules so rules, rendering, game flow, and AI search stay separate.

---

## 📸 Screenshots

These UI previews are generated from the current project layout and status panel styling.

| Main gameplay board | Human vs AI |
| --- | --- |
| ![Main gameplay board](docs/screenshots/gameplay-board.png) | ![Human vs AI mode](docs/screenshots/human-vs-ai.png) |

| Suggestion mode | Debug/status panel |
| --- | --- |
| ![AI suggestion highlight](docs/screenshots/suggestion-mode.png) | ![Debug status panel](docs/screenshots/debug-status-panel.png) |

| Rule feedback / pending capture |
| --- |
| ![Rule feedback and pending capturable five](docs/screenshots/rule-feedback.png) |

---

## ✅ Features

- Clean 19x19 Gomoku board
- Stone placement on valid intersections
- Turn switching
- Human vs Human hotseat mode
- Human vs AI mode
- AI suggestion mode in Human vs Human
- Status panel with current mode, player, captures, AI metrics, and feedback
- Debug overlay with search metrics
- Restart and mode toggle
- Safe close window / `Esc` exit

---

## 📏 Mandatory Rules Implemented

- **Alignment win:** 5 or more stones in a row wins.
- **Directions checked:** horizontal, vertical, diagonal down-right, diagonal up-right.
- **Captures:** exactly two opponent stones are removed when flanked:

```text
CurrentPlayer Opponent Opponent CurrentPlayer
```

- **Capture victory:** capturing 10 stones wins immediately.
- **Endgame capture rule:** a 5+ line only wins immediately if the opponent cannot break it by capture.
- **Pending five:** if a line is capturable, the defender must capture from that line on the next move.
- **Forbidden double-three:** moves creating two or more free-threes are rejected.
- **Capture exception:** double-three is legal if the move also captures a pair.
- **Invalid moves:** occupied cells, outside-board clicks, and illegal double-threes are rejected.

---

## 🤖 AI Features

The AI is designed for interactive play under a strict time budget.

- Human is **Black**, AI is **White** in Human vs AI mode.
- AI suggestions use the same search as AI moves.
- AI never intentionally returns occupied or illegal moves.
- Default total AI time budget: **450 ms**
- Default max search depth: **8**
- UI reports:
  - AI thinking time
  - completed depth
  - max effective depth
  - stop reason
  - tactical fast-path reason

### Search Pipeline

1. Tactical fast paths: immediate win, capture win, urgent blocks, pending capture answer.
2. Candidate generation using tactical maps and proximity.
3. Candidate legality filtering through the official rules.
4. Iterative-deepening Negamax search.
5. Alpha-beta pruning, transposition table, and move ordering.
6. Safe fallback if the time budget is nearly exhausted.

---

## 🧠 AI Explanation

### Negamax / Minimax

Minimax explores future moves assuming both players choose their best option. Negamax is a simpler equivalent for two-player zero-sum games: the opponent's score is the negative of the current player's score.

### Alpha-Beta Pruning

Alpha-beta pruning skips branches that cannot improve the final decision. Good candidate ordering makes pruning much more effective.

### Iterative Deepening

The AI searches depth 1, then depth 2, then depth 3, and so on. If the timer expires during a depth, that incomplete depth is discarded and the best move from the last completed depth is used.

### Tactical Maps

Tactical maps mark important cells for the current position:

- immediate wins
- immediate blocks
- captures
- capture wins
- open-four creation
- open-four blocks
- pending endgame capture answers

This avoids repeatedly rescanning the full board for every candidate.

### Evaluator / Heuristic

The evaluator scores the board from the AI player's perspective:

```text
score = myScore - opponentScore
```

It considers:

- five or more
- open four
- closed four
- open three
- broken three
- open two
- capture count
- capture pressure
- opponent threats

### Transposition Table And Zobrist Hashing

Search positions are stored in a transposition table using Zobrist hashes. The hash includes board stones, side to move, capture counts, and pending endgame-capture state.

During search, the hash is updated incrementally with apply/undo simulation.

### Apply/Undo Search

Instead of copying the whole game state at every node, the search applies a move, explores the child node, then undoes the move exactly. Undo restores stones, captures, winner state, pending state, hash, and incremental evaluation.

### Completed Depth vs Effective Depth

- **Completed depth:** the last full iterative-deepening depth that finished within the time limit.
- **Effective depth:** the deepest tactical line reached through extensions or quiescence-like forcing search.

The AI does **not** claim to always complete full-width depth 10. It reports the depth it actually completed and can search deeper only on forcing tactical lines.

---

## 🛠️ Build And Run

### Requirements

- C++17 compiler
- `make`
- SFML development package

On Debian/Ubuntu:

```sh
sudo apt install libsfml-dev
```

### Build

```sh
make
```

### Run

```sh
./Gomoku
```

---

## 🎮 Controls

| Key | Action |
| --- | --- |
| `M` | Toggle Human vs Human / Human vs AI |
| `S` | Ask for an AI suggestion in Human vs Human |
| `D` | Toggle debug overlay |
| `R` | Restart game |
| `Esc` | Quit |
| Close window | Quit |

Debug test setups:

| Key | Setup |
| --- | --- |
| `F1` | Clear board |
| `F2` | Illegal double-three test |
| `F3` | Legal single free-three test |
| `F4` | Blocked-three test |
| `F5` | Double-three-by-capture test |

---

## 📦 Makefile Commands

```sh
make           # build Gomoku
make test      # run rule and AI validation tests
make bench     # run AI benchmark positions
make ai-report # print AI architecture summary and benchmark table
make clean     # remove object files
make fclean    # remove objects and generated executables
make re        # rebuild from clean
```

Do not run `make bench` and `make ai-report` at the same time because both use the `ai_bench` executable.

---

## 📊 Benchmark / Performance

Current measured behavior with the default **450 ms** AI time budget:

| Position | Completed Depth | Max Effective Depth |
| --- | ---: | ---: |
| Empty | 5 | 6 |
| Early game | 4 | 5 |
| Midgame | 3 | 6 |
| Capture-heavy | 4 | 5 |

Tactical fast-path positions can return with completed depth `0`. That is intentional: if the AI finds an immediate win or mandatory block, it can play without full-width search. The UI and benchmark report the fast-path reason.

---

## 🗂️ Project Structure

```text
.
├── includes/
│   ├── AI.hpp
│   ├── Board.hpp
│   ├── Evaluator.hpp
│   ├── Game.hpp
│   ├── Rules.hpp
│   ├── UI.hpp
│   └── Zobrist.hpp
├── src/
│   ├── AI.cpp
│   ├── Board.cpp
│   ├── Evaluator.cpp
│   ├── Game.cpp
│   ├── Rules.cpp
│   ├── UI.cpp
│   ├── Zobrist.cpp
│   └── main.cpp
├── tests/
│   ├── ai_bench.cpp
│   └── rules_tests.cpp
├── docs/
│   ├── DEFENSE_GUIDE.md
│   ├── FINAL_QA_CHECKLIST.md
│   └── screenshots/
├── Makefile
└── README.md
```

---

## 🧪 Testing And Validation

`make test` covers:

- alignment wins in all directions
- 6+ alignment wins
- no false win with 4 stones
- captures in all directions
- multiple captures
- no capture of 1 or 3 stones
- capture victory
- endgame capture pending state
- forbidden double-three
- double-three-by-capture exception
- AI legal move checks
- AI apply/undo restoration
- Zobrist hash restoration
- AI timing fallback behavior

The AI also has an optional validation mode used by tests to compare optimized candidate generation and tactical maps against official rule checks.

---

## 🧾 Defense Notes

For evaluation, the shortest explanation is:

- The game rules are centralized in `Rules`.
- `Board` only stores cells.
- `Game` handles input and turn flow.
- `UI` only renders state.
- `AI` searches legal candidate moves using Negamax.
- Alpha-beta pruning and move ordering reduce the search tree.
- Iterative deepening keeps the AI responsive under 450 ms.
- Zobrist hashing and a transposition table cache repeated positions.
- Apply/undo avoids expensive full state copies during search.
- Completed depth is honest full-width depth; effective depth includes tactical extensions.

More detailed rehearsal notes are available in:

```text
docs/DEFENSE_GUIDE.md
```

---

## ⚠️ Known Limits

- The AI does not always complete full-width depth 10 under the 450 ms budget.
- Search depth depends on position complexity and tactical urgency.
- Tactical fast paths can return at completed depth `0` when a direct win/block is enough.
- The benchmark is optional and can be verbose.
- No bonus features are claimed.

---

## 👤 Author / 42

This repository is prepared as a 42 Gomoku mandatory project submission.

The implementation aims to be easy to evaluate: build commands are simple, tests are included, and AI depth/timing are visible both in the UI and benchmark output.
