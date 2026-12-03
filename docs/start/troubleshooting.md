# Troubleshooting

## The game does not start, or starts without graphics

- Make sure the whole folder is present: `HouseOfMice.exe` needs the DLLs, the `axslc` folder and `Content\hom` beside it.
- If you built it yourself, `Content\hom` comes from `Tools/prepare_assets.py`. Without it the packaging script stops with
  "no assets".
- The game opens no console window (register P12); a missing console is not a fault.

## There are blurred bars beside the picture

The original drew only the iPad's 768x1024 canvas. On a screen of another shape the port centres that canvas unchanged and, by
default, fills the rest with a blurred, darkened copy of it (register P2). For black bars instead, start the PC build with
`--letterbox` (or the environment variable `HOM_SCREEN_FILL=letterbox`). Android always uses the blurred fill. Layout, camera limits and touch areas are the same in both.

## Motion looks slightly behind or uneven

The game advances 60 ticks per second, as the original did on its 60 Hz iPad. On a 60 Hz display each frame shows the newest
tick. On other refresh rates (75 Hz, 144 Hz and so on) the port draws between the last two ticks, which keeps motion even but
runs up to one tick (about 17 ms) behind (register P8). The game's result is the same at every refresh rate: this was checked by
playing all 80 recorded inputs at 75, 144 and 500 frames per second against the scripted mode, tick for tick. Variable refresh
rate displays and real vsync at rates other than 60 Hz have not been measured.

## After F11 the window has a different size

Leaving fullscreen restores the starting window (80% of 768x1024), not the size the window had before.

## The score totals use a different font

The original's "Grand Total" and "Area Total" use Apple's HelveticaNeue-Bold, which cannot be included. If it was not supplied
when the assets were built, Arial bold is used instead (register A2).

## A touch on Android does nothing in the door or level grid

Fixed in the current build. Android reports a resting finger's slight drift as movement, and the original's grid turns any
movement into a drag. The grids now accept movement only after the finger leaves an 8 dp radius (register P1).

## The red rail thumb vanished when slid (sewer 9 and 10)

Fixed in the current build. Android and the engine could report a move to the point the finger was already on; the original's
rail code divides by the move's length, which iOS never sends as zero. The input adapter now drops such moves, as iOS does
(register P1, blocker ledger B36).

## The aim-path hint turned on by accident, or a cannon fired when toggling it

See [controls](controls.md#aim-path-hint-optional). On Android the first finger of a three-finger press reaches the game as a
normal touch. Toggle the hint with three fingers away from cannons and buttons, or use the Options logo.

## An Android update will not install

The port's APKs are all signed with the same public key (in `Signing/`; see `Signing/README.md`). An APK signed with another key cannot replace an
installed copy; Android then requires an uninstall, which deletes the save. The game has no save export, so check where an APK
comes from before uninstalling for it.

## Starting over

Close the game and delete the save file listed in [download and run](download-and-run.md#save-data).

## Reporting a difference from the original

Open an issue with what you did, what happened, what the original does, and the platform, its version and, on Android, the
ABI. A recording of the original is the most useful evidence. The project's own way of running the original (the oracle) is kept
outside this repository.
