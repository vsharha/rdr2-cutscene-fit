CutsceneFit shows Red Dead Redemption 2 cutscenes at their intended framing on
any screen wider than 16:9, as large as the screen allows and never cropped. It
narrows the camera's field of view so the 2.35:1 frame fills as much of the
screen as it can, and fills what is left with the game's own bars.

Tested on `RDR2.exe` 1.0.1491.50 at 3440x1440, 3440x1200 and 2880x1440.

## Changes in 1.0.5

- The game's videos still show the game's own bars even when bars are hidden
  with the End key or `bars=0`.
- Cutscenes started from a mission replay now zoom and resize bars immediately.
  Before, a video handle opened without playing kept the plugin inactive for up
  to ten seconds, and cutscenes entering with full bars had no opening cut for
  `zoom_start=cut` to catch.
- Cutscenes and cinematic camera shots whose opening camera cut arrives one
  frame before the letterbox enables now zoom from the start instead of staying
  unzoomed and zooming in when returning to gameplay.

## Requirements

- Red Dead Redemption 2 on PC, story mode only, version 1.0.1491.50. On other
  versions the plugin finds its code by byte patterns and stays inactive if any
  of them does not match exactly once.
- An ASI loader, such as the one in Script Hook RDR2 or Lenny's Mod Loader from
  rdr2mods.com. Script Hook itself is not needed.

The plugin does not detect Red Dead Online. Remove it before playing Online.

## Installing

Copy `CutsceneFit.asi` into the game folder, next to `RDR2.exe`. Copy
`CutsceneFit.ini` there too to change the settings. On Linux under Proton, add
`WINEDLLOVERRIDES="dinput8=n,b" %command%` to the game's launch options so Wine
loads the ASI loader's `dinput8.dll`.

The End key shows or hides the bars, on any screen.
