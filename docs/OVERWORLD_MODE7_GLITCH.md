# Overworld Mode 7 glitch — recovered notes (2026-12-21, pre-wipe)

**Status: OPEN, investigation interrupted by the 2026-12-22 host crash/wipe.**
These notes were recovered 2026-12-25 from the old Hermes data
(`old-hermes-data-20261222/state.db`, session `20261123_125925_3e96af` "FF6 Recomp",
messages 59361–59494, 2026-12-21 03:23–04:34 UTC — the last thing before the wipe).
The original video clips and the working scratch scripts are gone; the save survives
(see "Test save" below).

## Symptom (from Tom's play session on the Windows laptop build)

- On the overworld (Mode 7 world map), **while walking**, strange textures flash across
  the screen; **standing still is normal**. Only while moving.
- Video showed: at intervals the **top ~40% of the screen** goes to **vertical colour
  stripes** — solid columns of terrain colours with sharp edges — with the character
  sprite still drawn cleanly on top. Starts at the very top edge. Goes away the moment
  you stop.
- Tom's description: the flashing textures are textures **also currently on screen**,
  "just warped and out of place, and small", and seem to move **opposite** the direction
  of walking.
- One screenshot (`212203`) showed a patch of lake/water tile content sitting inside a
  mountain block (upper-left), grid-aligned with everything else — the right kind of
  tiles, the wrong region of the map.

## What was ruled out (tests on the laptop, 2026-12-21)

1. **Exact beam timing — ruled out.** `FF6-exact.bat` (`SNESRECOMP_BEAM_EXACT=1`):
   glitch unchanged; the mode engaged (`fps=43`). So it is NOT the mid-frame
   register-write drift that causes the Items flicker.
2. **HD Mode 7 upscaler — ruled out.** `FF6-nohd.bat` wrote `config.local.ini` with
   `Mode7Enabled = 0` (world map then through the plain span renderer): still glitches,
   only the "shape" of the flashing changes slightly. Fault sits below both renderers —
   in the Mode 7 map data/parameters, or in the plain Mode 7 drawing itself.
3. Palette / INIDISP / layer enables: measured (at the item-menu black frame) — INIDISP
   never leaves `$0F`, palette identical across frames, only `$2131` colour-math written.
   (Items-flicker investigation, same session — not the overworld.)

## Headless work (Windows build, laptop overworld save)

- The laptop save was pulled to `saves/laptop_save.srm` (8192 bytes; 12/20 21:22).
  A copy survives (below).
- Route used taps like `520:start,1150:a,1250:a,2100:a,2200:left:1200`.
- **Trap found: with the build's default `qol.ini` (`Encounters = on`), the scripted
  "walk" triggered a Sand Ray battle at ~frame 2705 — every early measurement
  (Mode 7 registers written 184×/frame, all zeros at line 225; changing hashes) was
  battle-screen data, not the overworld.** The laptop's own `qol.ini` has
  `Encounters = off`.
- With encounters off the scripted load reaches the world map (~frame 2244, 60 fps,
  3000 presentations), but **the desktop build stops calling the frame-present hook
  from ~frame 2244 on** — hash/raw probes went silent exactly when the map appears.
  Cause: those probes sat in the non-enhanced draw path (`g_screen_buffer` →
  `glTexSubImage2D`), while the world map draws through the HD Mode 7 path
  (`enhanced` → `hd_image`, `SnesMode7HdMakeTransform`). Laptop `config.ini` has
  `Mode7Scale = 8`, `Mode7Supersample = 1`.
- Where it stopped: a size probe was moved up into the draw function to check whether
  the present is skipped/redirected at the map transition. Next step was to get the
  probe firing during an actual world-map walk and log writes to `$211B–$2120`
  (M7A–M7D, M7X, M7Y) on the frames that show the stripes.

## Working hypothesis at the break

Textures right, projection wrong (warped, smaller, drifting backwards against the
walk) ⇒ a band of scanlines is drawn with a **stale or partly-updated Mode 7 matrix**
(or centre) during scroll — the map content is fine, the transform isn't the current
frame's. Same family as the raster-journal problems but on the Mode 7 parameters.
Note: upstream landed the general PPU line-journal ordering fix (#478, 2026-12-22)
after this — worth re-testing on current main before digging deeper.

## Test save

Two world-map saves were recovered from leftover build directories (both load to
`bgmode = 7` at frame 4017 in the standard Linux build):

- `saves/worldmap_laptop_20261221.srm` (md5 `416f6f58…`) — the laptop overworld save
  this investigation used: World of Balance, Terra on foot by the water, minimap.
  Source: `build-mingw/saves/save.srm`, mtime 2026-12-21 04:33.
- `saves/worldmap_20261124.srm` (md5 `430ff690…`) — older world-map oracle save
  (Nov 24), Terra on foot at a town. Source: `build-c0/Release/saves/save.srm`.

Stored at `/opt/data/workspace/ff6/saves/` (host hermes data workspace).

Route to load either headlessly: same 12× (wait 140, press a 8) save-load block as
the other routes; frame 4017 shows the map standing still.

## Tools

- `tools/oracle/mode7_route.sh` — load world save, board airship, fly; dumps bgmode
  and matrix write counts (`$211B–$2120` per frame, distinct values).
- `tools/oracle/world_probe.sh` — load world save, dump, press X, dump (bank `$EE`
  interrupt owner; `$1503` = `EE` on the map).


## Retest on current main, 2026-12-25 (Linux build, upstream main 953078cc)

Standard Linux build (`build-linux`), world save `worldmap_laptop_20261221.srm`, load via
the standard 12× save-load block -> frame 4017 standing on the world map (bgmode 7).
Walk script: hold left 400, down 400, right 400, up 400, left 400, down 400.

- **Composed frames** (`SNESRECOMP_FRAME_BMP_DIR`, 2449 consecutive frames 4124–6572):
  every frame is clean world-map terrain; no vertical-stripe / uniform-column frames;
  consecutive-frame mean abs diff 0–13 (median 5.0); no row-boundary outliers. Clean.
- **Host GL run** (RTX 4060, 960x720, HD Mode 7 on: Mode7Scale 8, Supersample 1,
  ~60 fps, 6591 frames) with `SNESRECOMP_PRESENT_LOG`: 6592 presents, walking section
  luma 46.3–128.5, max frame-to-frame luma delta 0.57 — no luma spikes, no corrupted or
  duplicated presents. (The present log reads the composed buffer, not the GPU
  HD-Mode-7 image, so it does not witness the HD path itself; the previous no-HD test
  showed the glitch even there, and that path is clean above.)
- Practical confirmation still worth doing on a live streamed window (HD on):
  world save installed in `/home/tom/ff6-linux/saves/save.srm` for the Moonlight app.

- **Confirmed 2026-12-25**: Tom watched the live GL run (HD Mode 7 on) — no more
  texture glitching. Issue treated as fixed on current main (953078cc).
