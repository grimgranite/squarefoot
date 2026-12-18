# Squarefoot

**A pocket creature that only grows when you explore.**

Squarefoot is a tamagotchi-style GPS game on a tiny e-ink screen. The world is
divided into a grid of squares about 1 km across. Every time you walk into a
square you've never been in, Squarefoot levels up. Every 20 levels it grows
into a bigger form, and at level 500 it's fully grown. Walking the same old
trail does nothing, and driving doesn't count. To make it grow, you have to
go somewhere new.

There are no buttons and no menus, just an on/off switch.

![Squarefoot growth stages](art/preview_all_stages.png)

---

## Contents

- [How it works](#how-it-works)
- [Parts](#parts)
- [Wiring](#wiring)
- [Software setup](#software-setup-arduino-ide)
- [First test: demo mode](#first-test-demo-mode-on-your-desk)
- [Playing](#playing)
- [Tuning the game](#tuning-the-game-configh)
- [Draw your own creature](#draw-your-own-creature)
- [Battery](#battery)
- [Troubleshooting](#troubleshooting)
- [Project files](#project-files)
- [License](#license)

---

## How it works

- The GPS reports your position about once a second.
- Your position falls inside one square of a fixed grid (0.01° of latitude
  and longitude by default, which is about 1.1 km tall and 0.8 km wide at
  mid-northern latitudes).
- When you've been **well inside** a square you've **never visited** for
  **5 seconds in a row**, you get one level.
- Some rules stop it being too easy to farm levels:
  - **No driving.** Anything faster than 10 km/h doesn't count, and after
    you go that fast there are no levels for 2 minutes, so stopping at red
    lights doesn't count either.
  - **No grid-line wobble.** You have to be about 20 m inside a square, so
    GPS jitter while you stand on a corner can't collect the four squares
    around it.
  - **No bad fixes.** Readings with too few satellites or poor accuracy are
    ignored.
- The squares you've visited are saved to the board's flash memory, so turning
  it off doesn't lose your progress.
- The e-ink screen only refreshes when you level up. In between it uses no
  power and keeps showing the image, even when switched off.

There are 500 levels and 25 growth stages, one every 20 levels.

---

## Parts

| Part | Notes |
|---|---|
| **Seeed Studio XIAO SAMD21** *or* **XIAO nRF52840** | Either works. The code picks the right one when you compile. See "Which board?" below. Needs pin headers to plug into the driver board. |
| **Seeed ePaper Driver Board for XIAO** | Has the screen connector, battery connector, charger and power switch. |
| **1.54" monochrome e-paper display, 200×200** (Seeed, 24-pin) | |
| **GPS: GT-U7** *or* **Seeed L76K GNSS Module for XIAO** | Either works with no code changes. The wiring is different (see below). The original build uses a GT-U7. |
| **3.7 V LiPo battery** with a JST-PH 2-pin plug | The original build uses 550 mAh. See [Battery](#battery). |
| **4 short wires** | 26–30 AWG silicone wire is easiest. |

### Which board?

| | XIAO SAMD21 | XIAO nRF52840 |
|---|---|---|
| Progress after a firmware update | **Wiped back to level 0** | Kept |
| Battery life | Slightly shorter | Slightly longer |
| Bluetooth (for future features) | No | Yes |

**SAMD21 heads-up:** uploading new firmware erases your saved squares. Do all
your tinkering (art, settings, demo mode) *before* you start playing for real,
and don't re-upload after that.

---

## Wiring

### 1. Screen and board

Plug the XIAO into the driver board's socket, matching the pin labels. Slide
the screen's ribbon cable into the 24-pin connector, contacts facing the right
way, and close the latch. Plug the LiPo into the **BAT** connector. The slide
switch on the driver board is your on/off switch.

The screen uses these XIAO pins. The driver board connects them for you:

| Screen | XIAO |
|---|---|
| RST | D0 |
| CS | D1 |
| BUSY | D2 |
| DC | D3 |
| SCK | D8 |
| MOSI | D10 |

The GPS goes on **D6 / D7** (the XIAO's hardware serial port). Those pins are
free because the screen doesn't use them.

### 2a. GPS option A: GT-U7 (4 wires)

On this module TX and RX **cross over**:

| GT-U7 pin | → | XIAO pin |
|---|---|---|
| VCC | → | 3V3 |
| GND | → | GND |
| TXD | → | D7 (RX) |
| RXD | → | D6 (TX) |

Leave **PPS** unconnected. Mount the GT-U7 with its patch antenna facing the
sky (the top of the enclosure). At power-on the firmware sends a setup command
meant for the L76K. The GT-U7 just ignores it, and that's fine.

### 2b. GPS option B: Seeed L76K (4 wires)

The L76K is designed to stack on a XIAO, but here the XIAO is already in the
driver board, so wire it up instead. Its pads are labelled to match the XIAO's
pins, so connect **like to like**, with no crossover:

| L76K pad | → | XIAO pin |
|---|---|---|
| 3V3 | → | 3V3 |
| GND | → | GND |
| D6 | → | D6 |
| D7 | → | D7 |

Leave every other pad **unconnected**. In particular, the module's D0 and D2
pads must **not** go to the XIAO, because the screen uses D0 and D2.

Click the antenna onto the module's U.FL connector and mount the ceramic patch
facing the sky.

> **If the L76K's green light stays solid and no position ever arrives:**
> some boards need the module's own D0, D2 and D10 pads held high. Put a 10 kΩ
> resistor from each of those pads to the module's 3V3 pad. This doesn't
> touch the screen's pins.

---

## Software setup (Arduino IDE)

### 1. Board package

1. **File → Preferences → Additional boards manager URLs**, add:
   ```
   https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json
   ```
2. **Tools → Board → Boards Manager**, then install the package for your board:
   - **XIAO SAMD21:** install **Seeed SAMD Boards**, then select
     **Tools → Board → Seeed SAMD Boards → Seeeduino XIAO**.
   - **XIAO nRF52840:** install **Seeed nRF52 Boards** (*not* "Seeed nRF52
     mbed-enabled Boards"), then select **Seeed XIAO nRF52840**.

### 2. Libraries

| Library | Where to get it | Tested version |
|---|---|---|
| **Seeed GFX** | Download the ZIP from <https://github.com/Seeed-Studio/Seeed_GFX>, then **Sketch → Include Library → Add .ZIP Library** | 2.0.3 |
| **Seeed Arduino FS** | Library Manager (search "Seeed Arduino FS") | 2.1.5 |
| **TinyGPSPlus** (by Mikal Hart) | Library Manager | 1.1.0 |
| **FlashStorage** (SAMD21 only) | Library Manager. Use **FlashStorage**, *not* "FlashStorage_SAMD", which is a different library | 1.0.0 |

Notes:
- **Seeed Arduino FS is required** even though Squarefoot doesn't use files.
  The display library pulls it in for this screen. Without it you'll get
  `Seeed_Arduino_FS.h: No such file or directory`.
- If you have the regular **TFT_eSPI** library installed, **remove it**. It
  clashes with Seeed GFX.
- On the nRF52840, the flash storage libraries come with the board package.

### 3. Upload

1. Open `Squarefoot/Squarefoot.ino`. The folder and the `.ino` file must keep
   the same name, or the Arduino IDE won't open it.
2. Plug in the XIAO by USB-C, pick its port under **Tools → Port**, and click
   **Upload**.

> `driver.h` must stay in the sketch folder. It tells the display library
> which screen you have.

---

## First test: demo mode (on your desk)

In `config.h`, set `DEMO_MODE` to `1` and upload. The creature levels up every
4 seconds, so you can check the screen and watch it grow through all 25
stages without going outside. Nothing is saved in demo mode.

When you're done, set `DEMO_MODE` back to `0` and upload again.

---

## Playing

1. Switch it on **outside**, with a view of the sky. The screen shows your
   creature and **"Looking for sky..."** until the GPS gets a fix (about 30
   seconds from cold, a few seconds after that).
2. Your starting square counts as soon as you're about 20 m inside it.
3. Go somewhere new. The screen only changes when you level up.

The screen shows:

```
 +------------------------+
 |        creature        |
 |------------------------|
 |         LV 123         |
 |   [#########-------]   |  progress to the next growth stage
 |   7 squares to grow    |
 +------------------------+
```

To watch what it's doing, plug it into USB and open **Tools → Serial Monitor**
at **115200 baud**. It prints GPS status and level-ups.

---

## Tuning the game (`config.h`)

Every setting you might want to change is in `config.h`.

| Setting | Default | What it does |
|---|---|---|
| `GRID_SIZE_DEG` | `0.01` | Square size in degrees. `0.005` makes levels come about twice as fast, `0.02` makes them a slow burn. Must be 0.005 or larger. |
| `MAX_LEVEL` | `500` | Total levels |
| `LEVELS_PER_STAGE` | `20` | Levels between growth stages |
| `CONFIRM_FIXES` | `5` | Seconds you must be inside a new square before it counts |
| `EDGE_MARGIN_DEG` | `0.0002` | How far inside a square you must be (about 20 m) |
| `MAX_SPEED_KMH` | `10` | Faster than this doesn't count (cars, bikes) |
| `DRIVE_COOLDOWN_SEC` | `120` | No levels for this long after going too fast |
| `MIN_SATELLITES` / `MAX_HDOP` | `4` / `3.0` | GPS quality filters |
| `DEMO_MODE` | `0` | Desk test mode (see above) |
| `RESET_PROGRESS_ON_BOOT` | `0` | Wipes the save. See below. |
| `DEBUG_SERIAL` | `1` | Print info over USB serial |

If you change `GRID_SIZE_DEG` after playing, you start a fresh creature,
because the old squares no longer line up. On the nRF52840 the old save is
kept as a backup file.

**Resetting progress:**
- **SAMD21:** any upload resets it.
- **nRF52840:** set `RESET_PROGRESS_ON_BOOT` to `1`, upload, let it boot
  once, then set it back to `0` and upload again.

---

## Draw your own creature

The creature art is 25 black-and-white images, one per growth stage.

1. Draw 25 images named `stage_00.png` (levels 0–19) through `stage_24.png`
   (levels 480–500).
2. Use black on white at 128×128 px. Other sizes are scaled to fit. Pure
   black and white looks best on e-paper, and greys are rounded to one or
   the other. Leave some space at the top, because the creature sits on the
   bottom edge.
3. Put them in the `art` folder, replacing the existing ones.
4. Install Pillow once (`pip install pillow`), then run this from the project
   folder:
   ```
   python tools/png_to_header.py
   ```
   This rewrites `Squarefoot/creature_art.h`.
5. Upload the sketch again. On the SAMD21 this resets your progress.

`tools/make_placeholder_art.py` regenerates the original placeholder creature
and the preview sheet.

---

## Battery

Nearly all the power goes to the GPS, which is on the whole time the device is
on. The screen draws nothing between updates.

- The original build's **550 mAh** battery lasts **a few hours** of hiking.
- A bigger LiPo lasts proportionally longer, if it fits in your enclosure.
- Switch it off when you're not on the move. The screen keeps showing your
  creature while it's off.
- Charge through the XIAO's USB-C port with the battery plugged in.

⚠️ LiPo batteries can be dangerous if punctured, crushed or shorted. Check
the polarity before plugging in (some JST batteries are wired backwards), and
don't charge one that's swollen or damaged.

---

## Troubleshooting

| Problem | Fix |
|---|---|
| `Seeed_Arduino_FS.h: No such file or directory` | Install **Seeed Arduino FS** from the Library Manager. |
| `Seeed GFX is not set up for ePaper` | `driver.h` is missing from the sketch folder, or the regular TFT_eSPI library is installed. Remove TFT_eSPI. |
| `For the XIAO nRF52840 pick the 'Seeed nRF52 Boards' package` | You selected the mbed-enabled nRF52 board. Switch to the non-mbed one. |
| Stuck on "Looking for sky..." | Go outside with an open view of the sky and wait a minute. Check the TX/RX wiring (crossed for the GT-U7, straight for the L76K). The Serial Monitor shows the satellite count. |
| Walking but not levelling up | You may be in a square you've already visited, near the edge of a square, or moving faster than 10 km/h. Watch the Serial Monitor. |
| Progress lost after uploading | Expected on the SAMD21. See "Which board?" |
| The Arduino IDE won't open the sketch | The folder and the `.ino` must have the same name: `Squarefoot/Squarefoot.ino`. |

---

## Project files

```
Squarefoot/
  Squarefoot/              <- the Arduino sketch (open Squarefoot.ino)
    Squarefoot.ino           main program: screen, GPS, main loop
    config.h                 all the game settings
    game_logic.h             grid and levelling rules (no Arduino code)
    creature_art.h           the 25 creature bitmaps (generated, don't edit)
    driver.h                 tells the display library which screen this is
    storage_samd.h           saving progress on the XIAO SAMD21
    storage_nrf52.h          saving progress on the XIAO nRF52840
  art/                     <- creature drawings, one PNG per growth stage
  tools/
    png_to_header.py         turns art/*.png into creature_art.h
    make_placeholder_art.py  redraws the placeholder creature
  test/
    test_game_logic.cpp      PC tests for the levelling rules
```

### Running the tests

The game rules (`game_logic.h`) are plain C++, so you can test them on a
computer without any hardware:

```
cd test
g++ -std=c++17 -I../Squarefoot test_game_logic.cpp -o test
./test
```

The tests cover walking, retracing your path, GPS jitter on a grid corner,
driving with stops, bad GPS fixes, the level 500 cap, saving and restoring,
and grid edge cases.

---

## Ideas for later

- Battery level icon on the screen
- Put the GPS to sleep when you've been standing still for a while
- Bluetooth (nRF52840): sync a map of explored squares to your phone

Built something cool with it? Open an issue or tag me. I'd love to see your
Squarefoot.

---

## License

MIT. See [LICENSE](LICENSE). You're free to build it, change it and share
it.
