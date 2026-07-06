# Gomoku Final QA Checklist

Use this checklist before final evaluation. Run the automated commands first, then do the manual gameplay pass in a normal graphical session.

## Automated Checks

- [ ] `make` builds the `Gomoku` executable.
- [ ] `make test` passes.
- [ ] `make bench` runs and prints the AI benchmark table.
- [ ] `make ai-report` prints the defense report and benchmark summary.
- [ ] `git diff --check` reports no whitespace errors.
- [ ] Do not run `make bench` and `make ai-report` at the same time because both use the `ai_bench` executable.

## Default Evaluation Settings

- [ ] AI time limit is 450 ms.
- [ ] AI max search depth is 8.
- [ ] Root candidate limit is 20.
- [ ] Inner search candidate limit is 10, narrowed adaptively during search.
- [ ] AI validation mode is off by default.
- [ ] AI console debug output is off by default.
- [ ] UI debug overlay is off by default and toggles with `D`.

## Launch And Close

- [ ] Run `./Gomoku`.
- [ ] Confirm the window opens without crashing.
- [ ] Confirm the 19x19 board, stones area, and status panel are visible.
- [ ] Close the window with the titlebar close button.
- [ ] Run `./Gomoku` again and close with `Esc`.
- [ ] Confirm both close paths exit cleanly.

## Human Vs Human Mode

- [ ] Start in Human vs Human mode.
- [ ] Confirm the status panel shows `Mode: Human vs Human`.
- [ ] Place a Black stone on a valid intersection.
- [ ] Confirm the current player changes to White.
- [ ] Place a White stone on a valid intersection.
- [ ] Confirm the current player changes to Black.
- [ ] Confirm stones are centered exactly on intersections.

## Human Vs AI Mode

- [ ] Press `M` to toggle to Human vs AI.
- [ ] Confirm the status panel shows `Mode: Human vs AI`.
- [ ] Confirm Human is Black and AI is White.
- [ ] Place a legal Black move.
- [ ] Confirm the AI automatically places one legal White move.
- [ ] Confirm the AI does not move after game over.
- [ ] Press `M` again and confirm mode returns to Human vs Human.

## AI Suggestion Mode

- [ ] In Human vs Human mode, press `S`.
- [ ] Confirm one suggested intersection is highlighted.
- [ ] Confirm the window title/status panel shows the suggested coordinate.
- [ ] Confirm suggestion time, completed depth, and effective depth are visible.
- [ ] Place any legal move and confirm the suggestion highlight clears.
- [ ] Press `R` and confirm any suggestion clears.
- [ ] Press `M` and confirm any suggestion clears.

## Restart And Toggles

- [ ] Press `R` after several moves.
- [ ] Confirm the board is empty.
- [ ] Confirm Black is to move.
- [ ] Confirm capture counts reset to zero.
- [ ] Confirm winner, pending endgame state, feedback, suggestion, and AI metrics reset.
- [ ] Press `D` and confirm the debug overlay/details appear.
- [ ] Press `D` again and confirm the debug overlay/details disappear.

## Illegal Move Feedback

- [ ] Click an occupied intersection.
- [ ] Confirm feedback says the move is rejected because the cell is occupied.
- [ ] Click outside the board or far from an intersection.
- [ ] Confirm feedback says the move is outside the board.
- [ ] Confirm rejected moves do not switch turns.

## Win Detection

- [ ] Create a horizontal 5-stone line and confirm the correct winner is shown.
- [ ] Restart.
- [ ] Create a vertical 5-stone line and confirm the correct winner is shown.
- [ ] Restart.
- [ ] Create a diagonal down-right 5-stone line and confirm the correct winner is shown.
- [ ] Restart.
- [ ] Create a diagonal up-right 5-stone line and confirm the correct winner is shown.
- [ ] Restart.
- [ ] Create 6 or more aligned stones and confirm it still wins.
- [ ] Confirm no further stones can be placed after game over.

## Captures

- [ ] Set up and perform a horizontal capture in both directions.
- [ ] Set up and perform a vertical capture in both directions.
- [ ] Set up and perform diagonal captures in both diagonal axes.
- [ ] Confirm exactly two opponent stones are removed.
- [ ] Confirm one flanked stone is not captured.
- [ ] Confirm three or more flanked stones are not captured.
- [ ] Confirm capture counts update in the status panel/window title.
- [ ] Create a move that captures multiple pairs and confirm all captured stones are removed.
- [ ] Reach 10 captured stones for one player and confirm that player wins immediately.

## Endgame Capture Rule

- [ ] Create an unbreakable 5-stone line and confirm it wins immediately.
- [ ] Create a capturable 5-stone line.
- [ ] Confirm the status panel/window title shows that the opponent must capture.
- [ ] On the next move, capture stones from the pending line.
- [ ] Confirm the game continues.
- [ ] Repeat the setup and make the opponent play a non-breaking move.
- [ ] Confirm the original player wins.
- [ ] Repeat the setup and capture an unrelated pair.
- [ ] Confirm the pending line is not cleared unless the capture removes a stone from that line.
- [ ] Confirm a defender reaching 10 captures during the pending defense wins by capture.

## Forbidden Double-Three

- [ ] Press `F1` to clear the board.
- [ ] Press `F2`, then click coordinate `(5, 5)`.
- [ ] Confirm the illegal double-three is rejected and the turn does not switch.
- [ ] Press `F3`, then click coordinate `(5, 5)`.
- [ ] Confirm a legal single free-three is accepted.
- [ ] Press `F4`, then click coordinate `(5, 5)`.
- [ ] Confirm a blocked-three setup is legal.
- [ ] Press `F5`, then click coordinate `(5, 5)`.
- [ ] Confirm double-three-by-capture is allowed and the captured stones are removed.

## AI Visibility

- [ ] In Human vs AI mode, make a Black move and wait for AI.
- [ ] Confirm AI time is visible.
- [ ] Confirm completed depth is visible.
- [ ] Confirm effective depth is visible.
- [ ] Confirm stop reason is visible.
- [ ] Confirm fast-path reason appears for tactical instant responses when applicable.

## Debug Test Setups

- [ ] `F1`: clears the board and sets Black to move.
- [ ] `F2`: known illegal double-three setup.
- [ ] `F3`: known legal single free-three setup.
- [ ] `F4`: known blocked-three legal setup.
- [ ] `F5`: known double-three-by-capture legal setup.
- [ ] Confirm each setup prints instructions to the console.

## Final Known Limits

- Full-width depth 10 is not always completed within the default 450 ms budget.
- The engine uses iterative deepening and returns the best move from the last fully completed depth.
- The AI reports completed normal depth separately from tactical effective depth.
- Tactical extensions and quiescence-like forcing search can reach deeper effective lines than the completed full-width depth.
- Tactical fast paths may report completed depth `0`; this is intentional for immediate wins, capture wins, blocks, and pending-line answers.
- Benchmark timings vary by machine and current load.
- `make bench` and `make ai-report` should not be run concurrently because both build/run `ai_bench`.

## Final Sign-Off

- [ ] Manual QA pass completed.
- [ ] Automated verification completed.
- [ ] README and AI report are consistent with observed benchmark behavior.
- [ ] No known crash on close, restart, mode toggle, suggestion, or game over.
