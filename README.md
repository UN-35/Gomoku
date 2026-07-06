# Gomoku

Gomoku is a C++17/SFML implementation of the 42 Gomoku project. It supports a 19x19 board, Human vs Human hotseat mode, Human vs AI mode, move suggestions, captures, forbidden double-three handling, and an AI built around iterative-deepening Negamax search.

## 42 Subject Summary

The project implements Gomoku on a 19x19 board with the expected subject rules: alignment wins, captures, forbidden double-threes, Human vs Human play, Human vs AI play, and an AI suggestion feature. The code is split into clear modules:

- `Board`: board storage
- `Rules`: rule checks, captures, wins, double-three logic
- `Game`: event handling and game flow
- `UI`: SFML rendering
- `AI`: candidate generation, evaluation, and search

## Requirements

- C++17 compiler
- `make`
- SFML development package

On Debian/Ubuntu:

```sh
sudo apt install libsfml-dev
```

## Build And Run

```sh
make
./Gomoku
```

## Extra Commands

```sh
make test       # run rule and AI validation tests
make bench      # run AI benchmark positions
make ai-report  # print an AI defense report and benchmark table
make clean      # remove object files
make fclean     # remove objects and generated executables
make re         # rebuild from clean
```

## Controls

- `M`: toggle Human vs Human / Human vs AI
- `S`: request an AI suggestion in Human vs Human mode
- `D`: toggle debug overlay
- `R`: restart
- `Esc`: quit
- Close window: quit

In Human vs AI mode, the human plays Black and the AI plays White.

## Implemented Rules

- The board is 19x19.
- A player wins by aligning 5 or more stones horizontally, vertically, or diagonally.
- Captures remove exactly two opponent stones when they are flanked:

```text
CurrentPlayer Opponent Opponent CurrentPlayer
```

- Capturing 10 opponent stones wins immediately.
- Endgame capture rule: a 5-or-more alignment wins only if the opponent cannot immediately capture stones from that line. If the opponent can break the line, the game continues and the opponent must answer.
- Forbidden double-three rule: a move is illegal if it creates two or more free-three alignments.
- Double-three by capture exception: a double-three move is allowed if it also captures at least one pair.
- Occupied cells and clicks outside valid intersections are rejected.

## UI And Debug Visibility

The right-side status panel shows:

- current mode
- current player or winner
- Black and White capture counts
- pending capturable-five obligation
- illegal move feedback
- last AI thinking time
- completed search depth
- effective tactical depth
- stop reason
- fast-path reason when applicable
- suggestion coordinate and suggestion search metrics

Press `D` to show additional debug details such as nodes, cutoffs, transposition-table hits, and candidate counts.

## AI Architecture

The AI is designed to be correct first and fast enough for interactive play.

### Candidate Generation

The AI does not search every empty cell in normal positions. It uses a two-stage candidate pipeline:

1. Tactical map cells first:
   - immediate wins
   - immediate blocks
   - captures
   - capture wins
   - open-four creation
   - open-four blocks
   - pending endgame capture answers
2. Proximity candidates near existing stones.

Candidates are filtered through the official legality path, including occupied cells and forbidden double-threes.

### Tactical Maps

Tactical maps are lightweight per-position maps keyed by Zobrist hash and side to move. They cache important tactical facts for each plausible cell so the AI does not repeatedly rescan the board for every candidate.

The maps track:

- occupied-neighborhood cells
- immediate win cells
- immediate block cells
- capture cells
- capture-win cells
- open-four creation cells
- open-four block cells
- pending endgame capture answers

### Evaluator

The evaluator is line-based and incremental during search. It scores rows, columns, diagonals, and anti-diagonals, then updates only affected lines after simulated moves.

### Search

The search uses:

- Negamax Minimax
- alpha-beta pruning
- iterative deepening
- a total time budget
- transposition table
- Zobrist hashing
- apply/undo simulation
- tactical extensions
- quiescence-like forcing search

Default search settings currently use a 450 ms time budget and max depth 8. The AI returns the best move from the last fully completed depth if time expires.

### Default AI Settings

Evaluation-safe runtime defaults are:

| Setting | Default |
| --- | ---: |
| AI time limit | 450 ms |
| Max search depth | 8 |
| Root candidate limit | 20 |
| Inner search candidate limit | 10 |
| Validation mode | off |
| AI console debug | off |
| UI debug overlay | off, toggled with `D` |

The fixed root and inner limits are upper-level knobs. During search, adaptive profiles narrow candidates further by game phase and depth while preserving urgent tactical moves.

### Transposition Table And Zobrist Hashing

Search positions are hashed using Zobrist hashing. The hash includes board stones, side to move, capture counts, and pending endgame-capture state. During search, hashes are updated incrementally through apply/undo.

The transposition table stores:

- depth
- score
- bound type
- best move

### Apply/Undo Search

Search simulation uses reversible `applySearchMove` / `undoSearchMove` logic instead of copying full game states at every node. Undo restores:

- placed stone
- captured stones
- capture counts
- current player
- winner/game-over state
- pending endgame-capture state
- Zobrist hash
- incremental evaluation score

### Tactical Extensions And Quiescence

The AI can extend search on forcing moves such as wins, blocks, open-four threats, capture wins, and pending-line answers. At unstable leaves, it can run a limited forcing search instead of evaluating immediately.

This is why the AI reports both:

- completed iterative-deepening depth
- max effective depth including extensions/quiescence

### Validation Mode

The AI includes an optional validation mode used by tests. It checks:

- returned AI moves against official legality
- optimized candidates against official legality
- cached move analysis against official legality
- tactical maps against slow reference checks
- apply/undo restoration of board, captures, pending state, winner, hash, and evaluation

### Benchmark Mode

`make bench` runs predefined positions:

- empty
- early game
- midgame
- open-four threat
- capture-heavy
- crowded

The output includes completed depth, effective depth, stop reason, fast-path reason, nodes, cutoffs, cache metrics, and candidate metrics.

## Heuristic Summary

The evaluator scores from the AI player's perspective:

```text
score = myScore - opponentScore
```

Patterns considered include:

- five or more: decisive
- open four: very strong
- closed four: strong
- open three: strong development threat
- broken three: useful tactical shape
- open two: light shape potential
- captures: material and tactical advantage
- capture pressure: near capture-win states are urgent
- opponent threats: heavily negative and prioritized for blocking

The heuristic does not replace rules. Terminal wins, capture wins, legal moves, captures, double-three restrictions, and endgame capture rules are handled separately by rule/search logic.

## Current Performance

Current measured benchmark behavior with a 450 ms time budget:

| Position | Completed Depth | Max Effective Depth |
| --- | ---: | ---: |
| Empty | 5 | 6 |
| Early | 4 | 5 |
| Midgame | 3 | 6 |
| Capture-heavy | 4 | 5 |

Tactical fast-path positions can return at completed depth `0` because no full-width search is needed. In those cases the UI and benchmark report the fast-path reason, such as `block-immediate-win`, and an effective tactical depth.

The AI does not claim to always reach full-width depth 10. It uses iterative deepening under a time budget and reports the depth it actually completed. Forcing tactical lines can reach higher effective depth through extensions and quiescence.

## How To Explain This During Defense

### Minimax

Minimax searches possible move sequences by assuming both players try to maximize their own result. This AI uses the Negamax form, which is a simpler equivalent for two-player zero-sum games.

### Alpha-Beta

Alpha-beta pruning avoids searching branches that cannot improve the current result. Good move ordering makes pruning stronger.

### Heuristic

At leaf nodes, the evaluator estimates position strength using Gomoku patterns: fives, fours, threes, twos, captures, capture pressure, and opponent threats.

### Candidate Generation

Searching all 361 cells every node is too expensive. The AI first preserves urgent tactical moves, then limits search to strong legal candidates near existing stones.

### Double-Three

A move that creates two or more free-threes is illegal unless it captures. The AI validates this before accepting candidates or returning a move.

### Endgame Capture

A five is not automatically final if the opponent can immediately capture stones from that line. The game tracks a pending win and requires the opponent to answer by capture; otherwise the original player wins.

### Why Full-Width Depth 10 Is Expensive

Even after candidate limiting, Gomoku has a large branching factor. Full-width depth 10 would require searching too many move sequences under a 450 ms interactive budget. The AI therefore uses iterative deepening, alpha-beta pruning, tactical maps, and strict time control.

### Effective Tactical Depth

The AI reports completed full-width depth separately from effective depth. Completed depth is the last full iterative-deepening depth finished. Effective depth includes tactical extensions and quiescence-like forcing search, so forcing lines can be examined deeper without expanding every quiet branch.

## Project Status

Implemented:

- Human vs Human
- Human vs AI
- AI suggestions
- captures
- capture win
- alignment win
- endgame capture rule
- forbidden double-three
- double-three capture exception
- iterative-deepening Negamax AI
- alpha-beta pruning
- tactical extensions
- validation tests
- benchmark and defense report tools
