<p align="right">
  <a href="godbox-development.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# GODBOX 3.0 · Developer guide

Windmill Bay is an offline civilization simulator for FoloToy AI Passport. The target has an **ESP32-C3, 8 MB of flash, no PSRAM, a 240 × 320 color display and three buttons**. Play requires no account, cloud service or network configuration. See the [player's guide](godbox.md) to get started in the game.

## Build from a source archive

1. Extract the archive into a fresh directory to avoid overwriting a local `sdkconfig`. Run the commands below from the directory containing `CMakeLists.txt`, `main/` and `dependencies.lock`.
2. Follow the [environment guide](engineering/environment-setup.md) to install **ESP-IDF v5.5.3** and its ESP32-C3 toolchain. On Windows, open the ESP-IDF terminal for this installation. On Linux or macOS, source its `export.sh` in the current shell. The initial build typically downloads pinned components. The source package already contains generated fonts and artwork.
3. Check that the first command reports `ESP-IDF v5.5.3`. Set the target in the fresh directory, build, merge and verify the firmware. Resolve any failure before continuing.

~~~bash
idf.py --version
idf.py set-target esp32c3
idf.py build
idf.py merge-bin -o FoloToy-AI-Passport-full.bin
python tools/verify_firmware.py build
~~~

ESP-IDF 5.5.3 resolves the relative output name inside `build/`. The verified merged image is `build/FoloToy-AI-Passport-full.bin`. Alternatively, run `bash tools/validate.sh --firmware` in Bash with ESP-IDF active. It builds in isolation from the [tracked defaults](../../sdkconfig.defaults), verifies the result and archives matching debugging files under `build/firmware/<SHA-256>/`. None of these commands writes to the board.

## Install on hardware and protect saves

**A merged image replaces the installed firmware and can erase settings and game progress.** Save any data you need first. Connect AI Passport using a data-capable USB cable, identify the board with `python -m serial.tools.list_ports -v` and replace both occurrences of `PORT` below with its serial port. Proceed only with a blank device or when a complete refresh is acceptable.

~~~bash
python -m esptool --chip esp32c3 --port PORT --baud 460800 write_flash 0x0 build/FoloToy-AI-Passport-full.bin
python -m esptool --chip esp32c3 --port PORT verify_flash 0x0 build/FoloToy-AI-Passport-full.bin
~~~

- The merged image starts at `0x0`. The application-only `FoloToy-AI-Passport.bin` belongs at `0x10000` in this project. Never write it at `0x0`. A full-chip erase is unnecessary.
- The [partition table](../../partitions.csv) contains NVS at `0x9000`, PHY at `0xF000` and one factory application at `0x10000` of size `0x7F0000`. There are no OTA slots. Merged-image padding overwrites NVS. To retain progress during development, check the partition layout, write ranges and save format for compatibility before considering a segmented `idf.py -p PORT flash`. See [storage and flashing rules](engineering/firmware-layout.md).
- After a local build, use `idf.py -p PORT monitor` to see logs. Opening the monitor can reset the board. Look for `GODBOX: 3.0 ready`, `NVS=ok` and `world=new year=1 pop=8` on first boot. Successful recovery of a save reports `world=restored`.

## Source map

| Module | Responsibility and entry points |
| --- | --- |
| [gb_world.c](../../main/gb_world.c) and [gb_world.h](../../main/gb_world.h) | Portable C simulation. `gb_cast` applies powers, `gb_advance` runs years and `gb_pray` rotates prayers. Stable resident IDs link family members. |
| [gb_session.c](../../main/gb_session.c) and [gb_session.h](../../main/gb_session.h) | Buttons and a millisecond clock drive navigation, destruction confirmation and save requests. `GB_AUTO_MS` sets the automatic year interval, initially 8,000 ms. |
| [gb_draw.c](../../main/gb_draw.c), [gb_motion.c](../../main/gb_motion.c) and [gb_art.h](../../main/gb_art.h) | Layout, text, animation and tile addressing. Every strip in a frame uses the same timestamp. The renderer sends RGB565 pixels directly to the LCD. |
| [main.c](../../main/main.c) and [BSP](../../components/bsp/) | Button callbacks only enqueue events. One FreeRTOS worker owns the simulation, drawing, battery reads and NVS operations. The LCD transfer callback signals the worker through a semaphore. |

**Memory budget.** One RGB565 frame occupies 153,600 bytes. The game splits each frame into eight transfers, reusing one 19,200-byte DMA buffer of 240 × 40 pixels after each transfer completes. The 2,238,724-byte sprite atlas and three font sizes stay in flash. If you change the strip height, make sure it divides the display height and check the SPI transfer limit and available memory.

**Save compatibility.** NVS namespace `godbox` and key `bay` store a version field (`0x47420101`), CRC32 and the binary contents of `gb_save_t`. The world model uses 2,940 bytes, with the automatic time flag stored alongside it. Loading checks the length, version, CRC, flag and `gb_world_valid`. A rejected record starts a fresh world. A subsequent save may overwrite the old record. If NVS cannot initialize, play continues in RAM. Version any changes to structure layout, enum meanings or array capacities. Implement and test a migration to retain older saves. Changing the app version alone does not convert existing records.

## Make a small change

- **Tune a power.** To reduce Wisdom's five-year boost to three years, first inspect `decree`. Judgment, Wisdom and Harvest share it. Pass a distinct duration from the Wisdom branch if only that power should change. Update the hint, help and tests. Adding a power also requires checking enum order, prayer matching ranges, icon mapping and animation.
- **Tune the simulation.** `gb_rate` computes annual knowledge gains. When stalling development, keep the yearly update active so aging, disease, food and family relationships continue to change. Use a fixed seed to check repeatability.
- **Edit text and artwork.** See the [asset instructions](../../assets/README.md#godbox) for commands and licenses. After editing Chinese text, regenerate glyphs with Pillow 12.2 and Source Han Sans CN Medium 2.005. Retain the [OFL](../../assets/fonts/OFL.txt). After editing pixel art, use Node.js, `playwright-core` and Chrome to run `node tools/godbox_art/export.cjs`. Repeat with `--check` to verify the atlas. Check glyphs, clipping and colors on the device.

## Host tests and verification scope

Use Bash, Python 3 and a C11 host compiler to run these tests from the extracted source package without a board. The rendering test loads the actual atlas from the project root.

~~~bash
python3 tools/gb_font.py
cc -std=c11 -Wall -Wextra -Werror -Imain \
  tests/test_gb_world.c main/gb_world.c -o test_gb_world
./test_gb_world
cc -std=c11 -Wall -Wextra -Werror -DGB_ART_HOST \
  -Imain -Iassets/fonts -Icomponents/bsp/src \
  tests/test_gb_session.c main/gb_draw.c main/gb_motion.c main/gb_session.c \
  main/gb_world.c components/bsp/src/bsp_display_rounding.c -o test_gb_session
./test_gb_session
~~~

In a full Git checkout including `.github/`, run `bash tools/validate.sh --static` for repository checks and host tests. The script enumerates files using Git and tries to download actionlint if missing. With ESP-IDF active, run `bash tools/validate.sh` for the [complete gate](engineering/build-and-test.md). A source ZIP lacks Git metadata. Use the separate test and build instructions above in an extracted ZIP.

Version 3.0 passed the full build and host tests, including a thousand-year population simulation, prayer outcomes, destruction and rebirth, save timing, menu pause and rendering bounds. The board passed flash verification and boot checks. During a 12-second startup observation the first 40 frames took 3,954 ms. Use the [device checklist](godbox.md#on-device-checks) for detailed display and button checks, recovery after power loss and extended operation.

The tested merged image is 2,819,536 bytes. The following SHA-256 identifies that specific image. Local rebuilds can differ due to metadata such as build timestamps.

~~~text
063209a1e20d3ada4f4fef5a168944565f03fc799f9954155194a2c4df8bdc7e
~~~
