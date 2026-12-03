# CutsceneFit

Shows Red Dead Redemption 2 cutscenes at their intended framing on any screen
wider than 16:9, as large as the screen allows and never cropped.

Cutscenes are composed for 2.35:1. On a 16:9 screen the game shows them with
bars above and below, as intended. On wider screens it does something worse: it
fits a 16:9 box into the screen and crops that box to 2.35:1, leaving bars on all
four sides and a picture much smaller than the screen. Mods that only remove the
bars show the rest of the rendered scene, which changes the composition.

CutsceneFit narrows the camera's field of view so the 2.35:1 frame fills as much
of the screen as it can without being cropped, and fills what is left with the
game's own bars. Because they are the game's bars, resized, they still slide in
and out with the game's own animation at the start and end of a cutscene. A key
toggles those bars off to show the extra scene the game renders behind them.

Image quality is unchanged. The game renders every frame at full resolution
with the narrower field of view, so nothing is upscaled.

The same applies to the in-game cinematic camera, which uses the same bars.
Menus that the game boxes to 16:9 with side bars only, such as the general
store's outfit preview, are never zoomed. By default they get the same side
bars as cutscenes; `menu_frame` can keep the game's own there or remove them. The
game's videos, which are 16:9 pictures with the game's own bars at the sides,
are left as the game draws them, even while the bars are hidden.
When a video gives way to a cutscene, the zoom starts as the video ends.

It works at any aspect ratio. The plugin computes the frame and the bars from
the game window's measured aspect, so screens between the common sizes below
get the same fit. At 16:9 and narrower the game already frames cutscenes
correctly, so the zoom and the bar sizes are unchanged, but the toggle key still
hides the game's bars.

| Screen | Frame fills | Bars                               |
| ------ | ----------- | ---------------------------------- |
| 16:9   | —           | unchanged from the game            |
| 18:9   | full width  | thinner, above and below           |
| 21:9   | full height | about 28 px each side at 3440x1440 |
| 32:9   | full height | wide, at the sides                 |

**Status:** works in cutscenes and the cinematic camera on `RDR2.exe`
1.0.1491.50, including camera blends, tested at 3440x1440 (21:9), 3440x1200 (2.87:1) and 2880x1440 (18:9).

**Known limitations:**

- When a video ends and a cutscene begins, the game's own bars show for about
  a second before the plugin's narrow bars suddenly replace them. The game
  draws those first bars in a way the plugin does not change.
- The photograph effect that ends some cutscenes, before a chapter screen, is
  drawn by the game into a 16:9 box. Beyond its sides the game repeats the
  effect's edge column, which shows as horizontal streaks between the box and
  the plugin's narrow bars.

## Comparison

The same cutscene frame on a 21:9 screen, taken with the
[comparison build](#comparison-build).

The game as shipped: bars on all four sides.

![The game as shipped](images/1-game.jpg)

Bars removed, as other mods do: the whole screen is used, but the camera is
unchanged, so the shot shows more of the scene than it was composed for. The
tinted area is outside the intended shot.

![Bars removed](images/2-bars_removed.jpg)

CutsceneFit: the 2.35:1 shot from the first image, filling the full height, with
narrow bars at the sides.

![CutsceneFit](images/3-fit.jpg)

CutsceneFit with the bars toggled off: the same framing, with the scene the game
renders behind the side bars.

![CutsceneFit with the bars toggled off](images/4-fit_no_bars.jpg)

## Requirements

- Red Dead Redemption 2 on PC, story mode only, version 1.0.1491.50. On other
  versions the plugin finds its code by byte patterns and stays inactive if
  any of them does not match exactly once.
- An ASI loader, such as the one in
  [Script Hook RDR2](http://www.dev-c.com/rdr2/scripthookrdr2/) or
  [Lenny's Mod Loader](https://www.rdr2mods.com/downloads/rdr2/tools/76-lennys-mod-loader-rdr/)
  from rdr2mods.com. Script Hook itself is not needed.

The plugin does not detect Red Dead Online. Remove it before playing Online.

## Installing

Releases are on the
[GitHub releases page](https://github.com/vsharha/rdr2-cutscene-fit/releases).
Each contains the plugin, a sample `CutsceneFit.ini` and the licence notices.

Copy `CutsceneFit.asi` into the game folder, next to `RDR2.exe`. On Linux under
Proton, add `WINEDLLOVERRIDES="dinput8=n,b" %command%` to the game's launch
options so Wine loads the ASI loader's `dinput8.dll`.

## Settings

An optional `CutsceneFit.ini` next to `CutsceneFit.asi` changes the defaults.
It is read once when the game starts.

```ini
[CutsceneFit]
enabled=1
bars=1
toggle_key=End
zoom_start=cut
menu_frame=cinematic
aspect=0
log=1
```

| Key          | Meaning                                                                                                                                                                  |
| ------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `enabled`    | `1` installs the plugin's hooks, `0` loads it and does nothing.                                                                                                          |
| `bars`       | `1` shows the bars when the game starts, `0` hides them, on any screen. Videos still show the game's own bars.                                                          |
| `toggle_key` | Key that shows or hides the bars on any screen: a name (`F1`–`F24`, `A`–`Z`, `0`–`9`, `End`, `Home`, `Insert`, `Delete`, `PageUp`, `PageDown`, arrow keys, …) or a virtual-key code such as `0x23`. |
| `zoom_start` | `cut` narrows the field of view from the first camera cut after the letterbox appears. `letterbox` narrows it whenever the letterbox is enabled. The zoom eases out as the bars slide out. A letterbox with side bars only, which the game uses to box menus to 16:9, is never zoomed. |
| `menu_frame` | Side bars in menus that the game boxes to 16:9, such as shops. `cinematic` gives them the same side bars as cutscenes, framing 2.35:1. `original` keeps the game's own, framing 16:9. `off` removes them. Menus are never zoomed. |
| `aspect`     | Screen aspect ratio. `0` measures the game window's client area once a second.                                                                                           |
| `log`        | `1` writes `CutsceneFit.log` next to the `.asi`, `0` writes nothing.                                                                                                      |

## Building

Requires CMake and MinGW-w64 (`mingw-w64-gcc` on Arch-based systems). The
build also works with MSVC. CMake downloads
[MinHook](https://github.com/TsudaKageyu/minhook) 1.3.4 during configuration.

```sh
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The `.asi` files are written to `build/bin/`. To make the release zip, run:

```sh
cmake --build build --target package
```

It writes `build/CutsceneFit-<version>.zip`. With MSVC, configure with
`cmake -B build -A x64` and build with `cmake --build build --config Release`.

The plugin is in [`src/`](src/) and shared code in [`common/`](common/). Under
[`tools/`](tools/), `dump`, `watch` and `zoom` are research tools for finding game
code, each building its own `.asi`. `compare` holds the capture script of the
[comparison build](#comparison-build) and `reload` the loader of the
[reload build](#reload-build). None of them is needed to use the plugin. Tests
that run on the build machine are in [`tests/`](tests/).

### Reload build

Replaces the plugin while the game runs, so a change needs a rebuild instead of
a restart of the game. Build it in a separate directory:

```sh
cmake -B build-reload -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=Release -DCUTSCENEFIT_RELOAD=ON
cmake --build build-reload
```

It writes two files to `build-reload/bin/`:

- `CutsceneFit.dll`, the plugin. It is not named `.asi`, so an ASI loader never
  loads it on its own.
- `CutsceneFitReload.asi`, which loads and reloads it.

Copy only `CutsceneFitReload.asi` into the game folder, and take
`CutsceneFit.asi` out of it so that the plugin is not loaded twice. The plugin
still reads `CutsceneFit.ini` and writes `CutsceneFit.log` in the game folder.
After the first load it appends to the log instead of starting it again.

At game start `CutsceneFitReload.asi` loads `CutsceneFit.dll` from the build
directory; under Wine and Proton it finds that directory on the `Z:` drive. After
each `cmake --build build-reload` it reloads the plugin once the file has been
unchanged for half a second, and F9 reloads it at any time. A reload stops the
plugin, which removes its hooks and its patch and waits until no game thread is
inside a hook. The loader then unloads it and loads a fresh copy, which searches
for its patterns as at game start. The copies are made in
`%TEMP%\CutsceneFitReload` so that the build can overwrite the original. The
loader writes `CutsceneFitReload.log` next to itself.

A reload starts the plugin from its settings again, so the bars are shown or
hidden as `bars` in the ini says. A change to the loader itself still needs a
restart of the game. With `-DCUTSCENEFIT_COMPARE=ON` as well, the comparison
build's Script Hook script is unregistered on each reload.

Settings in `CutsceneFitReload.ini` next to `CutsceneFitReload.asi`, section
`[reload]`:

| Key       | Meaning                                                                                                        |
| --------- | -------------------------------------------------------------------------------------------------------------- |
| `payload` | Path of `CutsceneFit.dll`. Default: the file this build writes.                                                |
| `key`     | Reloads the plugin. A key name or code, as for `toggle_key`. Default `F9`.                                     |
| `watch`   | `1` reloads when `payload` changes, `0` only on the key. Default `1`.                                          |

### Tests

The tests build with the host compiler, not MinGW, from their own directory:

```sh
cmake -S tests -B build-tests
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

`signatures` runs the plugin's pattern search on `dumps/RDR2.dump.exe`, an image
written by [dump.asi](#dumpasi). It fails unless every pattern matches exactly
once, at the offset recorded for 1.0.1491.50, and the matches agree with the
letterbox layout in [`src/layout.h`](src/layout.h). Without the dump it is
reported as skipped. Configure with `-DCUTSCENEFIT_DUMP=<path>` to use a dump
elsewhere.

### Comparison build

Takes the screenshots in [Comparison](#comparison). Build it in a separate
directory:

```sh
cmake -B build-compare -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=Release -DCUTSCENEFIT_COMPARE=ON
cmake --build build-compare
```

It writes the same `CutsceneFit.asi` name. A key switches through four states
of the same frame: the game as shipped, bars removed, CutsceneFit, and
CutsceneFit with the bars toggled off. For each state it unpauses the game for
three frames, so the game updates its bars, then pauses it again while the
screenshot is taken. Pausing requires Script Hook RDR2; without it the sequence
runs without pausing.

On Linux, run the game inside gamescope and start
`tools/compare/capture.sh <game-folder> <output-directory>` before pressing the
key. The script takes a gamescope screenshot of each state and tells the plugin
when to move on.

Settings in `[CutsceneFit]`, in this build only:

| Key               | Meaning                                                                                                                                           |
| ----------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- |
| `compare_key`     | Starts or cancels the sequence. Default `F11`.                                                                                                    |
| `compare_hold_ms` | How long a state waits for the capture script's first answer. Default `1500`; set `10000` when using the script, because saving a screenshot can take longer. |
| `compare_freeze`  | `1` pauses the game during the sequence, `0` does not. Default `1`.                                                                               |

### dump.asi

Writes the game's unpacked code to a file that Ghidra can load. Copy
`build/bin/dump.asi` into the game folder and start the game. The plugin waits
until the game has unpacked its code, then writes `RDR2.dump.exe` next to
`dump.asi` (about 115 MB) and records the path in `dump.log`. If the game
folder is not writable, both go to `%LOCALAPPDATA%\CutsceneFit` instead.

An optional `dump.ini` next to `dump.asi` changes the defaults:

```ini
[dump]
output=D:\dumps\RDR2.dump.exe
max_wait_seconds=300
settle_seconds=10
```

Dumps and Ghidra projects are ignored by Git.

### watch.asi

Finds the instructions that write the drawn camera's field of view, using
hardware write watchpoints. F9 arms or disarms the watchpoints, F10 logs which
camera slots hold a field of view. Hits go to `watch.log` and `watch.trace`. The
settings in `watch.ini` are listed at the top of
[`tools/watch/dllmain.cpp`](tools/watch/dllmain.cpp).

### zoom.asi

Tests narrowing the field of view at the call to the viewport builder and
records the last 600 frames. F7 cycles the mode between off, always and
letterbox, F8 writes the last 300 recorded frames to `zoom.log` (up to 600 with
`dump_frames`), F6 removes or reinstalls
the hook. The settings in `zoom.ini` are listed at the top of
[`tools/zoom/dllmain.cpp`](tools/zoom/dllmain.cpp).

## License

MIT. Parts are adapted from
[rdr2-ultrawide-proper-black-bar-fix](https://github.com/ReneSchimmelpfennig/rdr2-ultrawide-proper-black-bar-fix),
also MIT.

The plugin includes [MinHook](https://github.com/TsudaKageyu/minhook), under the
BSD 2-Clause license. The release zip includes `LICENSE` and
`THIRD-PARTY-NOTICES.txt`, which carry the notices for MinHook and
rdr2-ultrawide-proper-black-bar-fix.
