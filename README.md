<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# GODBOX 3.0 · Windmill Bay

In year one, Taotao is ill and Musheng is waiting for rain. Five of the village's eight residents have prayed. Grant a harvest now, or skip ahead ten years to see what became of their families.

[Player's guide and all 13 miracles](docs/development/godbox.md) · [Development, builds and flashing](docs/development/godbox-development.md) · [Sprites and fonts](assets/README.md#godbox)

<p align="center">
  <img src="assets/images/godbox/screens/01-windmill.png" alt="The first year in Windmill Bay" width="31%">
  <img src="assets/images/godbox/screens/02-residents.png" alt="Taotao's health and family" width="31%">
  <img src="assets/images/godbox/screens/05-stars.png" alt="A meteor shower over the space age" width="31%">
</p>

These screens were rendered on a computer with the firmware's drawing code. The game runs offline on FoloToy AI Passport. The interface is in Simplified Chinese.

## First game

Use Up and Down to select a miracle. Tap OK to cast, double-click to advance a year, or hold to open the civilization menu. To heal Taotao first, press Down twice and tap OK. Enable automatic time in the menu to advance one year every eight seconds.

- Invoke Judgment once at least half the residents have prayed to triple annual knowledge for five years. Below the threshold, knowledge stalls for five years while residents still grow older, fall ill and die.
- Follow families in the roster and changes of era in the chronicle. The first game starts in a farming village. A new creation starts in the tribal era.
- Use Save Now before powering off. Confirming destruction permanently clears this civilization. Only summaries of the seven most recent lost worlds remain.

## Build and reproduce

The target is an ESP32-C3 with 8 MB flash, no PSRAM and a 240 by 320 color display. Use ESP-IDF **v5.5.3**. After extracting the source, run these commands here in an activated ESP-IDF environment.

```sh
idf.py set-target esp32c3
idf.py build
idf.py merge-bin -o FoloToy-AI-Passport-full.bin
python tools/verify_firmware.py build
```

**Writing the merged image at 0x0 replaces the firmware and overwrites settings and progress in NVS.** Never write an application-only image at 0x0. The first build needs to download dependencies. The [developer guide](docs/development/godbox-development.md) covers host tests, the tested image digest, partitions and save compatibility.

Start with [main/main.c](main/main.c), [world rules](main/gb_world.c) and [input and timing](main/gb_session.c). This source tree retains the template drivers, documentation and regression tests. [main/CMakeLists.txt](main/CMakeLists.txt) lists the game files compiled into the firmware.

## Credits and licenses

Built on the FoloToy AI Passport template. The code and original pixel art use the [MIT license](LICENSE). The Source Han Sans bitmap subset uses the [SIL OFL 1.1](assets/fonts/OFL.txt). ESP-IDF and Espressif's button component use [Apache 2.0](licenses/Apache-2.0.txt). Dependency copyright notices and licenses remain applicable.

