# Gomoku Defense Guide

This guide is a rehearsal script for the 42 evaluation. It summarizes what to show, what to say, and how to answer likely questions.

## Project Summary

Gomoku is a C++17/SFML implementation of the 42 Gomoku project on a 19x19 board. It supports Human vs Human hotseat play, Human vs AI play, AI move suggestions, captures, endgame capture handling, forbidden double-three validation, and an AI based on iterative-deepening Negamax search.

The main modules are:

- `Board`: stores only the 19x19 cell state.
- `Rules`: detects wins, captures, double-threes, and pending-line capture logic.
- `Game`: owns event handling, turn flow, modes, restart, feedback, and AI calls.
- `UI`: renders the board, stones, suggestion highlight, status panel, and debug overlay.
- `AI`: generates candidates, evaluates positions, and searches moves.

## Mandatory Features Implemented

- 19x19 Gomoku board.
- Human vs Human mode.
- Human vs AI mode.
- AI suggestion in Human vs Human mode.
- 5-or-more alignment wins.
- Captures by flanking exactly two opponent stones.
- Capture win at 10 captured stones.
- Endgame capture rule for breakable five-stone lines.
- Forbidden double-three rule.
- Double-three-by-capture exception.
- Restart, mode toggle, debug overlay, and clean close/Esc exit.
- `make`, `make test`, `make bench`, and `make ai-report`.

## Build And Run

```sh
make
./Gomoku
```

Extra commands:

```sh
make test
make bench
make ai-report
make clean
make fclean
make re
```

Do not run `make bench` and `make ai-report` concurrently because both use the `ai_bench` executable.

## Controls

- `M`: toggle Human vs Human / Human vs AI.
- `S`: request an AI suggestion in Human vs Human.
- `D`: toggle debug overlay.
- `R`: restart.
- `Esc`: quit.
- `F1`: clear board for debug testing.
- `F2`: illegal double-three setup.
- `F3`: legal single free-three setup.
- `F4`: blocked-three setup.
- `F5`: double-three-by-capture setup.

## Game Rules

### Alignment Win

A player wins by making 5 or more stones in a row:

- horizontal
- vertical
- diagonal down-right
- diagonal up-right

Six or more also wins.

### Captures

A player captures exactly two opponent stones when the new move creates this pattern in any of 8 directions:

```text
CurrentPlayer Opponent Opponent CurrentPlayer
```

Only exactly two stones are captured. One stone is not captured, and three or more are not captured by this rule. Captured stones are removed immediately and the capture counter is updated. Capturing 10 stones wins immediately.

### Endgame Capture

A 5-or-more line does not always win immediately. If the opponent can immediately capture stones from that winning line, the game enters a pending state. The opponent must capture from that line on the next move.

- If the opponent captures from the pending line, the game continues.
- If the opponent does not break the pending line, the original player wins.
- If the defender reaches 10 captures while answering the pending line, capture victory has priority.

### Forbidden Double-Three

A move is illegal if it creates two or more free-three alignments. A free-three is a three-stone shape that can become an open four with both ends open.

Exception: if the move also captures at least one pair, the double-three is allowed.

## How To Demonstrate The Game

1. Run:

```sh
make
./Gomoku
```

2. Show the board and status panel.
3. Place a few stones in Human vs Human mode and show turn switching.
4. Click an occupied cell and show illegal feedback.
5. Click outside the board and show outside-board feedback.
6. Press `R` and show full restart.

## Human Vs AI Demo

1. Press `M`.
2. Show the status panel says Human vs AI.
3. Explain Human is Black and AI is White.
4. Place a Black move.
5. Wait for the AI White move.
6. Show AI time, completed depth, effective depth, and stop reason in the status panel.
7. Press `D` to show extra debug metrics: nodes, cutoffs, TT hits, and candidate count.

## Human Vs Human Suggestion Demo

1. Press `M` if needed to return to Human vs Human.
2. Press `S`.
3. Show the highlighted suggested intersection.
4. Show the suggested coordinate and timing/depth information.
5. Place any move and show the suggestion clears.

The suggestion uses the same AI legality path as normal AI moves; it does not place the move automatically.

## Capture Demo

Create this shape where Black can capture two White stones:

```text
Black White White empty
```

Black plays the empty point to make:

```text
Black White White Black
```

Then show:

- the two White stones are removed
- Black capture count increases by 2
- only exactly two stones are removed

Captures work horizontally, vertically, and on both diagonals.

## Endgame Capture Demo

Use a controlled setup or play manually:

1. Create a five-stone line that includes a pair the opponent can capture.
2. Show the status/title message: the line owner has a capturable five and the opponent must capture.
3. Make the opponent capture from that line.
4. Show the pending state clears and the game continues.
5. Repeat and make the opponent play elsewhere.
6. Show the original player wins.

## Forbidden Double-Three Demo

Use the debug setups:

1. Press `F2`.
2. Click coordinate `(5, 5)`.
3. Show the illegal double-three is rejected and the turn does not switch.
4. Press `F5`.
5. Click coordinate `(5, 5)`.
6. Show the same kind of double-three is accepted because it captures a pair.

The console prints the player, coordinate, free-three count, captures, and legal/illegal decision.

## AI Explanation

### Minimax / Negamax

Minimax searches future moves assuming both players try to maximize their result. Negamax is the same idea written in a simpler form for two-player zero-sum games: the score for the opponent is the negative of our score.

This project uses Negamax because it reduces duplicate max/min code and works naturally with alpha-beta pruning.

### Alpha-Beta Pruning

Alpha-beta pruning skips branches that cannot change the final decision. If the current branch is already worse than a move found earlier, it is cut off. Good move ordering makes alpha-beta much stronger.

### Iterative Deepening

The AI searches depth 1, then depth 2, then depth 3, and so on until it reaches max depth or the time budget. If time runs out during a depth, that incomplete depth is discarded and the AI returns the best move from the last fully completed depth.

### Time Budget

The default AI budget is 450 ms for the entire `AI::findBestMove()` call. The same deadline is used for candidate generation, ordering, tactical checks, search, and quiescence. There is also a legal fallback move so the AI can still return something under tiny budgets.

### Candidate Generation

The AI does not search all 361 cells in normal positions. It first preserves urgent tactical moves, then generates candidates near existing stones. Candidate limits are adaptive by game phase and search depth.

Urgent moves include:

- immediate win
- capture win
- block immediate win
- block capture win
- pending endgame capture answer
- important open-four moves

### Tactical Maps

Tactical maps are cached lightweight maps for a board position and side to move. They mark cells that are wins, blocks, captures, capture wins, open-four creation, open-four blocks, and pending-line answers.

They reduce repeated tactical scanning during candidate generation.

### Evaluator / Heuristic

The evaluator scores from the AI perspective:

```text
score = myScore - opponentScore
```

It scores:

- five or more
- open four
- closed four
- open three
- broken three
- open two
- capture advantage
- capture pressure
- opponent threats

Rules still decide legality and terminal wins. The heuristic only estimates non-terminal positions.

### Transposition Table

The transposition table caches searched positions by hash. It stores the depth, score, bound type, and best move. If the same position appears again during the same AI move, the AI can reuse the previous search result or order that best move first.

### Zobrist Hashing

Zobrist hashing gives each board state a compact 64-bit key. The hash includes stones, side to move, capture counts, and pending endgame state. During search, the hash is updated incrementally when applying and undoing moves.

### Apply/Undo

Search uses reversible apply/undo instead of copying the whole game state at every node. Undo restores the placed stone, captured stones, capture counts, current player, winner/game-over state, pending state, hash, and evaluation score.

### Tactical Extensions

For forcing moves, the search may extend one extra ply. Examples are wins, blocks, open fours, capture wins, and pending-line answers. This lets the AI search critical tactical lines deeper without increasing the full branching factor everywhere.

### Quiescence-Like Search

At a leaf, if the position is tactically unstable, the AI can search only forcing responses for a small number of extra plies. This avoids evaluating a position too early when there is an immediate win, block, capture-win, or open-four threat.

### Completed Depth Vs Effective Depth

Completed depth is the last full iterative-deepening depth finished for all selected candidates.

Effective depth includes tactical extensions and quiescence. A move can have completed depth 3 but effective depth 5 or 6 in forcing lines.

### Why Full-Width Depth 10 Is Expensive

Gomoku has a large branching factor. Even after candidate limiting, a full-width depth 10 search can require too many positions for a 450 ms interactive budget. This AI uses iterative deepening and reports the depth it actually completes. It does not claim to always complete full-width depth 10.

## Defense Q&A

### Why Negamax instead of plain Minimax?

Negamax is equivalent to Minimax for two-player zero-sum games, but the implementation is simpler because both players use the same search function with score negation.

### How does alpha-beta improve performance?

It prunes branches that cannot improve the current result. With good move ordering, the AI avoids searching many losing or irrelevant continuations.

### How do you avoid searching all 361 cells?

Candidate generation preserves urgent tactical moves, then searches legal proximity moves near existing stones. It also uses adaptive limits and tactical maps to keep the branching factor manageable.

### How do you detect captures?

After a stone is placed, the rules check all 8 directions for exactly:

```text
CurrentPlayer Opponent Opponent CurrentPlayer
```

The two opponent stones are removed and the capture count is increased.

### How do you detect double-three?

The move is simulated on a temporary board. For each of the 4 main directions, the rules check whether the new stone creates a free-three that can become an open four. If two or more directions create free-threes, the move is illegal unless it also captures.

### How do you handle endgame capture?

When a player forms 5 or more, the game finds the winning line. If the opponent has an immediate legal capture that removes a stone from that line, the game stores a pending win. The opponent must capture that line next turn or the original player wins.

### How do you guarantee AI does not play illegal moves?

AI candidates and returned moves are filtered through the same official rule logic as gameplay: occupied checks, double-three checks, capture exception, pending-line obligations, and game-over handling. Tests also include validation mode and random AI legality checks.

### What does the heuristic score?

It scores alignment patterns, captures, capture pressure, and opponent threats. Fives and capture wins are handled as terminal or tactical cases, while the heuristic estimates non-terminal positions.

### Why does tactical fast path show depth 0?

Because no full-width search was needed. If there is an immediate win, capture win, required block, or pending-line answer, the AI returns that forcing move immediately and records the fast-path reason.

### Does your AI always reach depth 10?

No. It has max depth 8 by default and does not claim full-width depth 10 under 450 ms. It uses iterative deepening, returns the last completed depth, and may reach higher effective tactical depth through extensions.

### What would you improve next?

The next improvements would be stronger pattern evaluation, incremental tactical maps, better move ordering, a persistent transposition table, opening knowledge, and more optimized depth search.

## Live Demo Script

1. Build:

```sh
make
```

2. Launch:

```sh
./Gomoku
```

3. Show Human vs Human:
   - place Black
   - place White
   - show turn switching

4. Show suggestion:
   - press `S`
   - show highlighted suggestion and coordinate
   - place a move and show suggestion clears

5. Show Human vs AI:
   - press `M`
   - place Black
   - wait for AI White
   - show AI time/depth/effective depth

6. Show debug metrics:
   - press `D`
   - point out nodes, cutoffs, TT hits, and candidate count

7. Show capture:
   - set up `Black White White empty`
   - Black plays the empty point
   - show the pair removed and capture count updated

8. Show forbidden double-three:
   - press `F2`
   - click `(5, 5)`
   - show rejection
   - press `F5`
   - click `(5, 5)`
   - show allowed by capture exception

9. Show tests:

```sh
make test
```

10. Show benchmark:

```sh
make bench
```

11. Show AI report:

```sh
make ai-report
```

## Honest Performance Summary

Default settings are 450 ms, max depth 8, root candidate limit 20, and inner candidate limit 10. Validation and AI console debug are off by default; UI debug overlay is off until `D` is pressed.

Typical 450 ms benchmark behavior is:

| Position | Completed Depth | Effective Depth |
| --- | ---: | ---: |
| Empty | 5 | 6 |
| Early | 4 | 5 |
| Midgame | around 3 | up to 6 in tactical lines |
| Capture-heavy | 4 | 5 |

These numbers can vary by machine load. The important point for defense is that the AI reports actual completed depth and effective tactical depth honestly.
