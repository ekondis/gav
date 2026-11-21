# Original Arcade Volleyball gameplay

GAV uses the recovered DOS ball physics, contact rules, and jump table in every
match. **Extra → Ball Speed** defaults to **Normal**, which uses the recovered
ball travel per tick. The faster settings increase ball travel per tick. Each side can have one or two players and can use keyboard or joystick
controls or computer players. Teammates share the side's score and touch count.
The default match uses side-out scoring and a 15-point target with a two-point
lead. Use **Extra → Winning Score** to change the target.

## Running

```sh
cd gav
make
./gav
```

`./gav-original` is an alias build of the same complete application: it also opens
the normal menu. Select **Play** as before. Esc returns from a match to the menu.
Use **Define Keys**, **Set Joystick**, **Extra → Theme**, and other existing menu
options as before. Enable a second player on either side under **Extra**, where
you can also define keys for those players.

The build requires SDL2. It uses SDL2_image when installed, with libpng and
libjpeg as a fallback for theme loading. Run from this directory so the existing
themes are found.

Install SDL2_net for **Extra → Network game**. A host can assign slots marked
**Computer / Net** to remote players. The host runs the same match simulation
as local play and clients render its snapshots in their own themes. Use the
same GAV version for the host and clients.

An optional `--config /path/to/game.ini` selects a portable config file instead
of the default home-directory config. Config entries use whitespace, for example:

```text
original_hz 60
```

Older config files retain player settings, controls, ball speed, and winning
score. The legacy `gameplay` entry is ignored.

60 Hz is a provisional cadence, not a measured DOS fidelity claim. Ordinary late
frames execute all due simulation ticks; stalls over 250 ms act as pauses.

The separate original-asset physics diagnostic is now explicitly named
`gav-physics-demo` (`make physics-demo`). It is a developer tool without the GAV
menu or theme UI and is not the normal gameplay launcher. Its `--test-ticks` and
`--capture` options remain available for isolated rendering checks.

## Verification and fidelity status

Run `make test-original` from this directory. See `tests/README.md` for coverage.
There are 4,500 exact selected-instruction comparisons for physics/player/contact
behavior and 4,000 for original AI, using a separate limited interpreter of the
byte-checked original instruction export. Lifecycle and schedule-independence
checks run with undefined-behavior sanitization.

This establishes substantial arithmetic/control-flow agreement, not complete
DOS playthrough identity. Remaining differences requiring original execution
captures are:

- Actual retrace cadence, scoring audio delays and the 100 ms rally-end pause.
- Menu-derived random seed, retained player history and first serve selection.
  Cold start is deterministic with seed zero and left-side initial serve.
- Keyboard interrupt timing and control changes during the nested rally-settling
  loop. The host samples held controls per tick; CPU direction is retained there.
- Original joystick/mouse calibration and polling behavior; modern joystick
  controls map to digital directions.
- Palette, text, XOR overlap rendering, sound waveform and game-over presentation.

The original binary and data files are unchanged. `OriginalAssets.h` embeds the
supplied AV.DAT, with its hash in the header; regenerate with
`python3 tools/embed_original_assets.py`. Packaging these supplied game assets
requires the same rights as packaging the original asset file.

Evidence and arithmetic notes: `../analysis/gameplay-spec.md`.
Implementation plan: `../GAMEPLAY-PLAN.md`.

The menu again shows the two players taking turns jumping, starting on the right
as in the DOS menu. It uses the recovered jump phases in separate menu state;
entering Play starts a fresh match. Existing theme sprites and menu fonts are kept,
and changing theme/resolution rebuilds only the menu presentation objects.

The default GAV host update is now 60 Hz, matching the default simulation
rate. Host pacing distributes the fractional millisecond remainder
instead of rounding every interval to 16 ms. Explicit saved `fps` settings remain
respected; select 60 in the existing FPS setting if your saved configuration uses
another value. Original DOS cadence still requires runtime measurement.

Key redefinition now retains fresh key-down events until the menu consumes them,
including short taps between menu draws. Key repeats are ignored and menu
activation events are cleared before entering the binding prompts.

A dot beside the score identifies the side that won the previous rally and holds
serve, matching the original. Neither score has a dot before the first rally is
decided; a side-out moves it and a point by the serving side leaves it in place.
