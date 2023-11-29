# CardId

A small desktop card reader with a Wong Halves counter. It started as an experiment in recognizing blackjack cards on screen: find the suit, read the rank, keep a shoe count, and work out what the hand actually totals when several aces turn up.

The Qt interface lets you choose a monitor, draw capture regions, calibrate templates, and follow a shoe. The blackjack engine is a separate C++17 library that can be built and tested without Qt, OpenCV, or a screen.

## Build

Requires CMake 3.20+ and a C++17 compiler. The desktop application also requires Qt 5 or 6 (Core, Gui, Widgets) and OpenCV 4 (core, imgproc, imgcodecs).

### Engine and tests only

```sh
cmake -S . -B build/core -DCARDID_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release
ctest --test-dir build/core -C Release --output-on-failure
```

### Windows desktop

Install Visual Studio's Desktop development with C++ workload, CMake, and the dependencies. With an existing vcpkg checkout, for example:

```powershell
vcpkg install qtbase:x64-windows opencv4:x64-windows
cmake -S . -B build/gui -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/gui --config Release
ctest --test-dir build/gui -C Release --output-on-failure
./build/gui/Release/CardId.exe
```

Set `VCPKG_ROOT` to your own vcpkg checkout. Qt 5 installations work too. CMake replaces the old machine-specific Visual Studio project; Visual Studio can open the repository folder directly. The build copies `cards/` beside the executable, so launching from another working directory works. Keep the runtime DLLs and platform plugins alongside the executable when moving a Windows build.

### Linux / other Qt installations

On Debian/Ubuntu, install `qtbase5-dev` and `libopencv-dev`, then:

```sh
cmake -S . -B build/gui -DCMAKE_BUILD_TYPE=Release
cmake --build build/gui
ctest --test-dir build/gui --output-on-failure
./build/gui/CardId
```

For a nonstandard installation, supply `-DCMAKE_PREFIX_PATH=<dependency-prefix>`. Live screen capture depends on Qt's platform backend and OS permissions; Wayland and protected windows may refuse it. The Windows desktop build is locally validated; CI is configured to check the core on Windows/Linux/macOS and the desktop on Linux.

## Configure a table

1. Open **Capture settings** and select the monitor. CardId starts paused.
2. Select **Table** on a screenshot. CardId briefly hides while taking it, allowing calibration on a single monitor.
3. Select the **Dealer** and **Player** regions within the table. They must not overlap. The player region should contain one active hand. Coordinates are fractions of the parent region, so the selection follows resolution changes.
4. Use **Ignore** to exclude a duplicate card display. `0, 0, 0, 0` disables that mask. The rest of the table still contributes to the count, including other players' exposed cards.
5. Choose a template folder and adjust scale, thresholds, and rank crop offsets for the target card artwork. Preview detections are outlined; uncertain cards withhold advice.
6. Choose 1–8 decks, S17/H17, and double-after-split rules. **Apply settings and reset shoe**, then start before any cards are dealt.
7. Use **New round** only after the previous cards disappear. It preserves the shoe count. Use **New shoe** after an actual shuffle. Applying capture settings starts a new shoe too.

Settings are saved through `QSettings` in the local OS preferences, outside the repository. Frames remain in memory; the application does not write screenshots or send screen data anywhere. Pause preserves the count, but resuming is accurate only if no cards were missed. The penetration reminder never resets the count automatically.

For split hands, use the hand controls to indicate whether the current hand is after a split and whether doubling/splitting is still allowed. When a different active hand replaces the previous hand in the same player region, use **Use current active hand** to reset the hand completeness check while preserving the shoe and duplicate tracking. This requires the region to show just that hand. Turn advice off for split aces, multiple simultaneous hands, or rules outside the supported assumptions. Recognition cannot automatically identify separate split hands or infer resplit limits.

## Templates and recognition limits

The included templates match the original card artwork. Configurable capture does **not** make arbitrary card fonts recognizable automatically. Supply matching grayscale templates with these filenames:

- `_Hearts.png`, `_Diamonds.png`, `_Clubs.png`, `_Spades.png`
- `red_a.png` through `red_k.png`, using `2`–`10`, `j`, `q`, `k`
- The same thirteen ranks with the `black_` prefix

Rank crop offsets are measured from the suit's top-left corner in unscaled template pixels. Width/height padding is added to the suit template dimensions. Scale applies to templates and those offsets together. Missing/blank templates and invalid regions are rejected before configuration takes effect. Templates load once per configuration, not every frame.

The tracker waits for consecutive stable frames, then counts the maximum simultaneous multiplicity of each rank/suit within a round. Moving, resizing, disappearing, and reappearing cards do not repeatedly increment the shoe. Identical cards that never appear together cannot be distinguished reliably and may be undercounted. Incorrect high-confidence matches can still corrupt a count; compare the preview with the table and reset if needed. Manual round boundaries are intentional.

Counts require a continuous shoe and observation of every exposed card. Hidden burns, missed cards, mid-shoe starts, independent reshuffles, or continuous shufflers make the remaining-deck estimate inaccurate. This is an educational recognition/counting experiment, not a validated betting system.

## Counting and hand logic

| Rank | Wong Halves value |
| --- | ---: |
| 2, 7 | +0.5 |
| 3, 4, 6 | +1 |
| 5 | +1.5 |
| 8 | 0 |
| 9 | −0.5 |
| 10, J, Q, K, A | −1 |

The engine stores integer half-units, so fractional weights do not accumulate rounding error. A complete deck balances to zero.

`remaining decks = (52 × decks − observed cards) / 52`

`true count = running count / remaining decks`

`observed penetration = observed cards / (52 × decks)`

An exhausted shoe reports **N/A** for true count. Unknown ranks and impossible rank inventories leave the counter unchanged; recognition also checks the number of copies of an exact rank/suit. Aces count as one first, then one ace becomes eleven only if the hand remains at or below 21.

Advice implements total-dependent **4–8-deck basic strategy** for U.S. dealer-hole-card/peek games, with S17/H17 and DAS options. The library additionally supports late surrender and explicit action availability. The UI uses no surrender. Counts work with 1–8 decks; advice is disabled below four. Count-index deviations are not implemented: the old numeric strings were not executable decision rules. Strategy reference: [Wizard of Odds, four to eight decks](https://wizardofodds.com/games/blackjack/strategy/4-decks/).

## Validation

CTest runs four suites with the desktop build:

- **blackjack_logic:** exhaustive hands up to four cards against an independent ace-assignment oracle, complete basic-strategy tables, action restrictions, inventory rejection, reset/exhaustion, and 400 fully shuffled shoes checked card by card.
- **card_tracking:** repeated frames, movement-independent identity, duplicate cards, temporary disappearance, confirmation timing, and round boundaries.
- **image_recognition:** synthetic fixtures through the real OpenCV pipeline, invalid/partial regions, failed configuration, scaling, blackout, count integration, missing-card advice suppression, and all 52 suit/rank composites from the bundled assets in grayscale/BGR/BGRA.
- **gui_startup:** creates the actual Qt interface with an offscreen backend and exits without capturing or saving settings.

The game simulation deals 2,400 shoes across 1/2/6/8 decks, 50/75/90% cut points, S17/H17, splits, doubles, surrender, and dealer-hole-card reveal. Each observation is checked against an independent count/inventory oracle; cut cards end play after the current round. Single-/double-deck simulation uses the same legal play policy to exercise the counter, not to claim optimal strategy for those rules.

One MSVC Release run completed **71,068 rounds**, consuming **385,932 cards**, averaging **5.39–5.45 cards per round**, with **4.67% initial player blackjacks**. Six single-deck rounds at 90% penetration ran out of cards and were safely aborted; no overdraw or division by zero occurred. The suite performs over three million assertions. Seeded shuffles are repeatable within a standard-library implementation; exact aggregate totals can differ between compilers.

These tests validate logic and controlled recognition fixtures. They do not establish accuracy on a live casino feed or predict profitability.

## Publication checks

```sh
python scripts/privacy_scan.py
python scripts/privacy_scan.py --history --ref HEAD
```

The scanner checks tracked content and reachable history for common credentials, personal home paths, private/generated files, and image provenance metadata without printing secret values. It is a heuristic, not a guarantee. The asset sanitizer removes metadata without changing compressed image pixels. `.gitignore` excludes captures, local configuration, credentials, and builds. Ordinary Git author attribution remains part of the history.
