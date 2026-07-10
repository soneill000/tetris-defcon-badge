# Tetris for the 2024 DEF CON Badge

Game Boy-inspired Tetris for the [Retia 2024 DEF CON badge](https://github.com/RetiaLLC/DefconBadge2026) (ESP32-S3). Native landscape display, Korobeiniki melody on the piezo, and a stylized St. Basil's Cathedral title screen — all in the classic DMG four-shade green palette.

> Runs on the Retia badge specifically. Any ESP32-S3 board with an ILI9341, a piezo, and matching button wiring could be re-targeted by editing `src/hw.h`.

## Features

- Classic 10×20 well, all 7 tetrominoes with 4 rotations each
- Game Boy DMG "pea soup" 4-shade green palette
- **Korobeiniki** (Russian folk tune, 1861, public domain) played through the piezo — ~32 s loop, monophonic, articulated via LEDC PWM
- Procedurally-drawn St. Basil's Cathedral silhouette on the title screen (five onion-domed towers + central tent spire)
- 20-level NES-style gravity progression (800 ms/row at L0 down to 33 ms/row at L20+)
- Persistent mute toggle
- Simple wall-kick rotation (helps I-piece against walls)
- Score / lines / level HUD with beveled block rendering
- Pause overlay, game over screen with final score

## Controls

| Button | In-game | On title / game-over |
|---|---|---|
| ← / → | Move left / right (DAS: 180 ms delay, 60 ms auto-repeat) | — |
| ↓ | Soft drop (+1 pt per row) | — |
| ↑ | Rotate clockwise | — |
| A | Rotate clockwise | Start / restart |
| B | Hard drop (+2 pts per row) | Toggle music mute |
| BOOT (silkscreen `GPIO_0`) | Pause / resume | Start / restart |

## Build & flash

Requires [PlatformIO](https://platformio.org/). ESP-IDF and the toolchain download automatically on first build (~5–10 minutes); subsequent builds are ~30 seconds.

```bash
git clone https://github.com/soneill000/tetris-defcon-badge.git
cd tetris-defcon-badge
pio run                                         # build only
pio run -t upload --upload-port COM3            # flash (Windows)
pio run -t upload --upload-port /dev/ttyACM0    # flash (Linux)
pio run -t upload --upload-port /dev/cu.usbmodem* # flash (macOS)
```

### Finding the port

Windows PowerShell:
```powershell
Get-PnpDevice -Class Ports -PresentOnly | Format-Table Name, DeviceID
```

macOS / Linux: `ls /dev/tty.usbmodem* /dev/ttyACM*`

### If upload fails ("Failed to connect")

The ESP32-S3's native USB has a download-mode trap. Manual recovery:

1. Hold **BOOT** (the `GPIO_0` button)
2. Tap **RESET**
3. Release **BOOT** — badge is now in ROM bootloader
4. Wait ~2 seconds for USB to re-enumerate (**the COM port may change!**)
5. Re-run the upload command with the new port

Full details in the [badge flashing guide](https://github.com/RetiaLLC/DefconBadge2026/blob/main/docs/flashing.md).

### Console output

```bash
pio device monitor -p COM3 -b 115200
```

Close the monitor before flashing — one client per port.

## Architecture

Pure ESP-IDF C on top of the PlatformIO template used by the badge's [`hello-badge`](https://github.com/RetiaLLC/DefconBadge2026/tree/main/examples/hello-badge) example. Board definition (`boards/defcon-badge.json`) is copied verbatim from the badge repo.

```
platformio.ini              PlatformIO project (framework = espidf)
CMakeLists.txt              Top-level ESP-IDF entry point
sdkconfig.defaults          8 MB flash, PSRAM enabled, 1 kHz FreeRTOS
boards/defcon-badge.json    Retia badge board (from upstream)
src/
├── CMakeLists.txt          ESP-IDF component registration
├── main.c                  State machine: TITLE ⇄ PLAY ⇄ PAUSED → GAME_OVER
├── hw.h                    Pin map + screen geometry — all hardware assumptions
├── palette.h               DMG 4-shade greens in RGB565 + semantic aliases
├── font5x7.h               Compact 5×7 pixel font (uppercase + digits + . : - / !)
├── pieces.h                7 tetrominoes × 4 rotations as 16-bit 4×4 bitmaps
├── melody.h                Korobeiniki as {freq_hz, duration_ms}[] pairs
├── display.h / .c          ILI9341 SPI driver + primitives (fill, rect, circle,
│                             triangle, blit) + scaled text rendering. Parks the
│                             other CS pins high on init so they don't corrupt
│                             the shared bus.
├── input.h / .c            7-button reader with 1-scan debounce, edge detection,
│                             hold-duration tracking
├── audio.h / .c            LEDC PWM piezo driver + background melody task +
│                             persistent mute toggle. Music task shares the LEDC
│                             channel with SFX via mutex.
├── game.h / .c             Playfield state: board, active piece, gravity,
│                             collision, DAS, line clears, scoring, beveled
│                             block rendering, NEXT/SCORE/LINES/LEVEL HUD
└── title.h / .c            Title screen (procedural cathedral), pause overlay,
                              game-over screen
```

## Tweaking

| To change... | Edit |
|---|---|
| Block colors | `src/palette.h` — 4 RGB565 constants |
| Tetromino shapes | `src/pieces.h` — 16-bit bitmaps, row-major |
| Music tempo | `src/melody.h` — `TET_Q` (quarter-note ms, default `400` = 150 BPM) |
| Music entirely | `src/melody.h` — replace `KOROBEINIKI[]` with new `{hz, ms}` pairs |
| Play field size | `src/hw.h` — `CELL_PX`, `PLAY_X/Y` |
| UI layout | `src/game.c` — `draw_ui_full()`, y-coordinates for each panel |
| Cathedral | `src/title.c` — `draw_cathedral()` and the `towers[]` array |
| Fall speed curve | `src/game.c` — `level_ms()` lookup table |
| DAS timing | `src/game.c` — `DAS_DELAY` / `DAS_REPEAT` |
| Scoring values | `src/game.c` — `SCORES[]` in `clear_lines()` |

## Display orientation

If the picture comes out mirrored, rotated, or upside down, edit the MADCTL byte in `src/display.c` (search for `0x36` in `ili9341_init_sequence`):

| MADCTL | Orientation |
|---|---|
| `0x28` | Landscape (default) |
| `0xE8` | Landscape, 180° flipped |
| `0x68` | Landscape, mirrored |
| `0x48` | Portrait (panel-native, but layout won't fit) |

## Credits & license

- **Melody:** Korobeiniki — Russian folk song from 1861 (public domain). This is a fresh transcription of the folk tune, not the copyrighted Hirokazu Tanaka arrangement used in the NES/GB releases.
- **Cathedral art:** original stylized silhouette, drawn procedurally in code. Not a copy of any Nintendo asset.
- **Palette:** standard published DMG LCD color values.
- **Board pinout, board definition, and PlatformIO template:** [Retia LLC](https://retia.io/), from the [DefconBadge2026 repo](https://github.com/RetiaLLC/DefconBadge2026) (see `hello-badge` example and `docs/pinout.md`).

Released under the [MIT License](LICENSE).
