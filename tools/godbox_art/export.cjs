// From the repository root: node tools/godbox_art/export.cjs [--check]
// Requires playwright-core and Chrome. All art is drawn locally, without fonts,
// network assets or scaling. Tile order must match main/gb_art.h.
'use strict';
const { chromium } = require('playwright-core');
const fs = require('node:fs');
const path = require('node:path');

function exportAtlas() {
  const canvas = document.createElement('canvas');
  canvas.width = 248;
  canvas.height = 328;
  g = canvas.getContext('2d', { willReadFrequently: true });
  const bytes = new Uint8Array(2300000);
  let used = 0;
  function tile(w, h, draw) {
    g.clearRect(0, 0, canvas.width, canvas.height);
    g.save();
    g.translate(4, 4);
    draw();
    g.restore();

    const data = g.getImageData(0, 0, w + 8, h + 8).data;
    let ink = 0;
    for (let y = -4; y < h + 4; ++y) {
      for (let x = -4; x < w + 4; ++x) {
        const i = ((y + 4) * (w + 8) + x + 4) * 4;
        const solid = data[i + 3] >= 128;
        if (x < 0 || y < 0 || x >= w || y >= h) {
          if (w !== 240 && solid) throw new Error('Clipped tile at byte ' + used + ', x=' + x + ', y=' + y);
          continue;
        }
        const rgb = ((data[i] & 248) << 8) | ((data[i + 1] & 252) << 3) | (data[i + 2] >>> 3);
        if (solid && rgb === 0xf81f) throw new Error('Sprite color matches the transparent key');
        ink += solid;
        const pixel = solid ? rgb : 0xf81f;
        bytes[used++] = pixel & 255;
        bytes[used++] = pixel >>> 8;
      }
    }
    if (!ink || (w === 240 && ink !== w * h)) throw new Error('Incomplete tile at ' + used);
  }

  for (let stage = -1; stage < 6; ++stage) {
    tile(240, 320, () => {
      seed = 175;
      landscape(stage);
      if (stage >= 0) shrine();
      for (const x of [85, 104, 124, 142]) post(x, 158);
      p(85, 154, 58, 2, darkWood);
      p(85, 154, 58, 1, tan);
    });
  }
  function people(draw) {
    for (let id = 0; id < 12; ++id) {
      for (const age of [1, 9, 28, 68]) draw(id, age);
    }
  }
  people((id, age) => {
    for (const sick of [0, 1]) {
      for (const dir of [-1, 1]) {
        [0, 1.3, -1.3, -1.2, 1.2].forEach((phase, frame) => {
          tile(18, 22, () => lifeWalker({ age, id, sick }, 9, 20, phase, dir, frame >= 3));
        });
      }
    }
  });
  people((id, age) => {
    for (const type of [0, 1, 2]) {
      tile(36, 36, () => lifePortrait({ age, id, sick: type === 1, dead: type === 2 }, 0, 0));
    }
  });
  for (let i = 0; i < 6; ++i) {
    seed = i * 91 + 7;
    tile(19, 25, () => tree(9, 24, 8, 0, true));
  }
  for (const dir of [-1, 1]) {
    for (const phase of [0, 1.3, -1.3]) tile(16, 12, () => drawSheep(g, 8, 10, phase, dir));
  }
  for (let i = 0; i < 14; ++i) tile(28, 28, () => powerIcon(i, 14, 14));

  if (used > bytes.length) throw new Error('Exceeded flash budget');
  let encoded = '';
  for (let i = 0; i < used; i += 32768)
    encoded += String.fromCharCode(...bytes.subarray(i, Math.min(i + 32768, used)));
  return btoa(encoded);
}

async function main() {
  const browser = await chromium.launch({ channel: 'chrome', headless: true, args: ['--disable-gpu'] });
  try {
    const page = await browser.newPage();
    const errors = [];
    page.on('pageerror', (err) => errors.push(err));
    for (const file of ['landscape.js', 'people.js', 'icons.js']) {
      await page.addScriptTag({ path: path.join(__dirname, file) });
    }
    if (errors.length) throw errors[0];
    const image = Buffer.from(await page.evaluate(exportAtlas), 'base64');
    const file = path.resolve(__dirname, '../../assets/images/godbox/gb_art.bin');
    if (process.argv.includes('--check')) {
      if (!image.equals(fs.readFileSync(file))) throw new Error('gb_art.bin needs regeneration');
    } else {
      fs.mkdirSync(path.dirname(file), { recursive: true });
      fs.writeFileSync(file, image);
    }
    console.log('gb_art.bin OK, ' + image.length + ' bytes');
  } finally {
    await browser.close();
  }
}
main().catch((err) => {
  console.error(err);
  process.exitCode = 1;
});
