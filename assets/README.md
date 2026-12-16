<p align="right">
  <a href="README.zh_CN.md">简体中文</a> · <strong>English</strong>
</p>

# Assets

This directory stores reusable fonts, images, music, and sound effects, organized by asset type.

Keep each asset in the matching subdirectory and document its destination, naming, integration method, and source/license. Do not mix binary assets with Markdown documentation.

## Fonts

Store reusable font files and generated font sources in `fonts/`.

- Use descriptive names that include the family, weight, size, and format when relevant.
- Document the source, license, character range, conversion command, and expected destination.
- Check Flash and internal-RAM impact before adding a font; the ESP32-C3 has no PSRAM.
- Do not commit fonts whose license does not permit redistribution.

## Images

Store reusable source images and generated display assets in `images/`.

| File | Dimensions and format | Use and source |
| --- | --- | --- |
| [`images/home.jpg`](images/home.jpg) | 3840 × 2160, JPEG | Product hero image embedded in both project README files to foreground AI Passport and its open, maker-oriented identity. |
| [`images/readme-hardware-specs.png`](images/readme-hardware-specs.png) | 2172 × 724, PNG RGBA | Optional technical infographic retained as a reference asset; it is no longer used as the homepage hero. Generated for this repository with the built-in image generation tool on 2026-09-17; the six labels and values were checked against the documented hardware contract. |
| [`images/logo-wordmark.png`](images/logo-wordmark.png) | 1648 × 336, PNG RGBA | Transparent black wordmark extracted from the repository's original `images/logo.png`; embedded in both project README files for light backgrounds. |
| [`images/logo-wordmark-dark.png`](images/logo-wordmark-dark.png) | 1648 × 336, PNG RGBA | White version of the extracted wordmark, used by the README `<picture>` element when GitHub is in dark mode. |

- Use descriptive names and document dimensions, pixel format, conversion steps, and destination.
- Prefer formats suitable for the 240 × 320 RGB565 display and account for Flash and internal RAM.
- Preserve editable sources where licensing permits, and record the source and license.
- Never commit device QR secrets, credentials, or personal data in images.

## GODBOX

[Windmill Bay](../docs/development/godbox.md) builds from the generated assets below. Run the commands from the repository root when changing text or artwork.

**Font.** The game uses a bitmap subset of Adobe [Source Han Sans CN Medium](https://github.com/adobe-fonts/source-han-sans), version 2.005. Keep [SIL OFL 1.1](fonts/OFL.txt) with the subset. With Pillow 12.2 installed, pass the original `SourceHanSansCN-Medium.otf` to [the generator](../tools/gb_font.py). It checks the source SHA-256 and rasterizes printable ASCII and non-ASCII characters from string literals in `main/gb_*.[ch]` at 12, 14 and 18 px with 4-bit coverage.

```bash
python3 tools/gb_font.py --font /path/to/SourceHanSansCN-Medium.otf
python3 tools/gb_font.py
```

The second command checks [the character list](fonts/gb_font.chars) and [the bitmap tables](fonts/gb_font.inc) used by [the renderer](../main/gb_draw.c) without requiring the source font.

**Pixel art.** [Original drawings](../tools/godbox_art/) follow the repository's [MIT license](../LICENSE). With Node.js, `playwright-core` and Chrome available, export the seven 240 × 320 scenes, character sprites, portraits, trees, sheep and icons. The game embeds [the atlas](images/godbox/gb_art.bin) in Flash as little-endian RGB565 tiles in [the declared order](../main/gb_art.h). The second command redraws the tiles locally and checks the bytes against the atlas.

```bash
node tools/godbox_art/export.cjs
node tools/godbox_art/export.cjs --check
```

## Music and sound effects

Store reusable music and sound-effect sources in `music/`.

- Document the source, license, sample rate, bit depth, channels, conversion command, and destination.
- Prefer 16 kHz, 16-bit mono PCM when it matches the current BSP audio path.
- Check Flash and internal-RAM cost before embedding audio; stream or chunk long recordings.
- Do not commit media without redistribution permission.
