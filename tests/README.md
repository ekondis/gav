# Original gameplay validation

Run from the workspace root:

```sh
python3 analysis/original-oracle.py
python3 gav/tests/differential_original.py
python3 gav/tests/differential_ai.py
sh gav/tests/run_lifecycle.sh
```

The differential runner compiles a temporary headless C++ probe (requires `g++`)
and checks 4,500 deterministic fixtures against the original player-motion,
ball-integration and player/net-contact instruction sequences. No SDL or external
Python packages are needed. The random seed is fixed; a failure prints the first
input and both complete result records.

`analysis/original-oracle.py` is a limited 16-bit instruction interpreter. It uses
the existing audited Ghidra instruction export, checks each included instruction's
bytes against the original EXE, and implements the instruction subset needed by
these three routines, the two computer-player routines and their movement helper. It fails on unsupported instructions and limits execution
steps. It does not reimplement the decompiler's physics formulas. Its instruction
semantics are still a separate implementation which can contain bugs; byte
verification does not independently verify Ghidra's textual decoding. The earlier
independent ndisasm audit supplies additional evidence about instruction lengths.

Coverage includes original jump phases and held/opposing controls; fractional
ball coordinates; positive and negative slow velocities; velocity caps; wall,
ceiling and floor boundaries; contact latches and boost; all net-tip profile rows;
and net-side crossing history. Comparison includes positions, velocities, phases, player animation/history,
contact latches, fixed-point/history state, touch count, serve activation and the
ball-movement return value. Sound state, full rally/scoring flow, keyboard interrupt timing, graphics and refresh cadence are outside the physics differential suite. Injected states exercise selected routines independently;
they do not establish that every case is naturally reachable in a match.

This is instruction-level differential evidence for the recovered mechanics, not
a complete original DOS playthrough or proof of identical perceived gameplay.

The AI differential runner adds 4,000 exact fixtures against the two original AI
routines and their helper, including all six service plans, both courts, signed
perturbation state and interception conditions. It compares selected controls,
minimum-ball-height history and serve phase.

The lifecycle executable checks serve gating and update order, fourth-contact
faults, side-out, win-by-two, reset state, special service plan, complete-state
save/restore continuation and 6,000-tick replays under five simulated host frame
schedules. It runs with undefined-behavior sanitization. These lifecycle checks
assert rules recovered from the executable; they do not interpret the original
scoring routine with its graphics/sound/library dependencies. The host-schedule
check proves fixed-tick core independence, not the SDL adapter's real-time cadence.

## Full menu and theme smoke test

After `make original`, run `sh tests/run_ui_smoke.sh` from `gav` (or pass the full
path from the workspace root). It runs the actual `gav` executable with SDL's
dummy drivers, activates Play through the existing menu, draws an original-physics
match through the existing theme/score renderer, presses Esc and returns to the
menu. `GAV_UI_SAVE_DIR=/tmp/gav-ui-captures` retains the three captures for review.
The test uses a temporary explicit config and does not change user settings.

`python3 tests/differential_menu.py` compares 1,200 menu ticks against the actual
063f turn-taking instructions and shared 0e7a jump routine. It verifies right-first
alternation, per-tick position/phase/frame, reset and separation from match state.
The UI smoke also checks visible player-region changes during each player's turn,
menu navigation and Play/Esc return.

## Key redefinition

`sh gav/tests/run_key_redefinition.sh` builds a harness using the real input pump,
key-definition menu and application theme/font initialization. It checks six
short down/up taps separated by input polls but not menu draws, intervening mouse
events, ignored repeat events, a batch of six taps before a menu draw, prompt
completion, and idle reentry without replaying stale input. Before the fix the
first short tap failed because only the most recent SDL event survived.

`sh gav/tests/run_score_indicator.sh` checks the existing themed score renderer:
no initial dot, a visible dot for either serving side, and removal when the side
changes. The indicator is driven by original simulation `serving` (0/1); initial
sentinels 2/3 intentionally show no dot. Lifecycle tests cover service changes and
points without changing service.
