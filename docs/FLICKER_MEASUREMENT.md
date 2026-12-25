# Menu flicker: measured, 2026-12-03

Capture method: `FF6-diag.bat` (GL presenter frame dump via `SNESRECOMP_GLDUMP_DIR`).
Ctrl+S starts a 60-frame burst of the composed frame *after* the GPU compositor.
Window is 1920x1080 with a 4:3 picture, so one native SNES scanline is ~4.8 window rows.

Three bursts, 60 consecutive frames each. The first ~12 frames of every burst are
contaminated by the screenshot confirmation flash (YAVG falls 148 -> 63); only the
steady tail is analysed.

## Burst A - Items screen

- Consecutive frames **pixel-identical**: 0 differing rows in every pair tested.
- YAVG steady at 63.14-63.18 with a single 63.32 blip.

Conclusion: the Items flicker is **not in the composed picture**. Whatever moves is
added after this point - present/swap, OSD, or the stream - not by the renderer.

## Burst B - Equip screen (the "darker bar per row, jiggly")

- YAVG oscillates between three levels: 65.41 / 65.74 / 66.10.
- 97 of 1080 rows differ between consecutive frames, in 5-row bands on a ~48-row pitch.
- The bands do **not** move: their **values change**, a whole band at a time.
  Rows 482-486 are 90 in one frame and 99 in the next; rows 487-491 switch 107 -> 115
  later in the same burst; rows 96-100 switch 141.8 -> 144.5.
- The changes are sparse and intermittent, not a strict two-frame alternation.

The band pitch and height are the menu panel's zebra shading, and 5 window rows is
one native SNES scanline. Each event is therefore **one scanline of the vertical
shading gradient taking its neighbour's value** - a recorded HDMA/raster write
landing a line early or late for that line. That points at the `ppu.c` raster
journal / HDMA replay (`ppu_rasterBeginPicture`, "apply entries through the
preceding line"), not at the menu code, and not at our two patches: the upstream-only
build (`FF6-clean.bat`) shows it identically.

## Burst C - Items after backing out to USE/ARRANGE/RARE and pressing A

- Pixel-identical across frames, YAVG constant 62.87.

Conclusion: the unusable-menu bug is a **logic** fault, not a drawing one. The screen
stops responding while the picture stays static, which is consistent with the menu
state machine or a cursor index being corrupted with nothing repainting afterwards.

## Summary

Items, Equip-style screens and the phantom cursor are **three different defects**:

| Symptom | Layer | Evidence |
|---|---|---|
| Items "flicker" | presentation, after the composed frame | 60 frames pixel-identical |
| Row bars jiggling | raster/HDMA replay, one scanline | 5-row bands changing value |
| Menu becomes unusable | game logic / input, nothing redrawn | static picture, dead input |

## Repeating the capture

`FF6-diag.bat` on either machine, sit on the screen, press Ctrl+S once per burst
(60 frames each, ~8 MB per frame at 1080p). Frames land in `C:\FF6Recomp\gldump\`
as `gl_NNNNN.bmp`; bursts are the contiguous runs of 60 consecutive numbers.
The `SNESRECOMP_GLDUMP_*` variables are read once at start-up and the hook is
inert when `SNESRECOMP_GLDUMP_DIR` is unset, so the normal build pays nothing.


## Follow-up — 2026-12-25, Linux build on upstream main 953078cc

Headless composed-frame dump (`SNESRECOMP_FRAME_BMP_DIR`, 256x224), scripted
route through the Narshe battery save (same save the #441 retest uses):

| Screen | Frames examined | Finding |
|---|---|---|
| Equip | 4600-4659, all 60 consecutive | 0 rows / 0 pixels differ between any consecutive pair; frame 4600 is byte-identical to the dump at 4518 (steady 140+ frames). The 5-row band jiggle is gone. |
| Items | 4420-4479, all 60 consecutive | Static except a 7x6 px element at (232-238, 96-101) toggling every 16 frames (32/28 split) — a UI blink, not flicker. |

Conclusion: the Equip row-bar jiggle (PPU raster journal line order) is fixed on
current main, consistent with upstream `#478` "Draw a line with the PPU writes
made before its picture starts" (2026-12-22). The Items "flicker" was, and
remains, a post-composition/present-path effect — not measurable headless;
Tom confirmed on a live Moonlight stream of the Linux build: no flicker, menu
cursor correct.
