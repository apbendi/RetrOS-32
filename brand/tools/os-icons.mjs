/*
 * Writes the OS's icons from the kit's assets, as the 8-bit BMPs in the OS's
 * own palette that it reads, into rootfs/sysutil/icons/ at the repository's
 * root, or images/ for the ones built into the kernel. Build the OS afterwards
 * to put them on its disk.
 *
 *   node tools/os-icons.mjs          # every icon below
 *   node tools/os-icons.mjs logo     # only these
 *
 * To add an icon, add it to ICONS. Each is a catalog asset at a whole-number
 * scale, at most 256 pixels a side. For a small icon, draw an asset at its
 * size: don't scale a bigger one down.
 *
 * It renders each asset with Chrome, then converts it with the OS's own
 * bmptool (tools/bmp.c), built with the machine's C compiler in a temporary
 * folder. bmptool gives each pixel the palette's nearest color, so this
 * prints what each color became, and marks the ones that are well off.
 */
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { CATALOG } from './catalog.mjs';
import { colorName, docSize } from './lib/core.mjs';
import { decodePng } from './lib/png.mjs';
import { openRasterizer } from './lib/raster.mjs';

const REPO = path.resolve(path.dirname(new URL(import.meta.url).pathname), '../..');
const OUT = 'rootfs/sysutil/icons';

const ICONS = [
  { name: 'logo', asset: 'sunrise-screen', scale: 2 }, // the About window's
  { name: 'start_logo', asset: 'start-button', scale: 1, out: 'images' }, // the Start button's, shown with no disk too
];

// How far off a channel may be before it's marked: a step of the hardware's 6 bits is 4.
const CLOSE = 4;

const hex = (rgb) => '#' + [...rgb].map((v) => v.toString(16).padStart(2, '0')).join('').toUpperCase();

// A 32-bit BMP, the kind bmptool imports: rows bottom up, blue, green, red, alpha.
function bmp32({ w, h, rgba }) {
  const head = Buffer.alloc(54);
  head.write('BM', 0, 'latin1');
  head.writeUInt32LE(54 + w * h * 4, 2);
  head.writeUInt32LE(54, 10);
  head.writeUInt32LE(40, 14);
  head.writeInt32LE(w, 18);
  head.writeInt32LE(h, 22);
  head.writeUInt16LE(1, 26);
  head.writeUInt16LE(32, 28);
  head.writeUInt32LE(w * h * 4, 34);
  const px = Buffer.alloc(w * h * 4);
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      const [r, g, b, a] = rgba.subarray((y * w + x) * 4);
      px.set([b, g, r, a], ((h - 1 - y) * w + x) * 4);
    }
  }
  return Buffer.concat([head, px]);
}

// What each of the image's colors became in the 8-bit BMP made from it: Map of hex to hex.
function converted({ w, h, rgba }, bmp) {
  const pixels = bmp.readUInt32LE(10), table = 14 + bmp.readUInt32LE(14), stride = (w + 3) & ~3;
  const out = new Map();
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      const at = (y * w + x) * 4;
      if (rgba[at + 3] < 128) continue;
      const entry = table + 4 * bmp[pixels + (h - 1 - y) * stride + x];
      out.set(hex(rgba.subarray(at, at + 3)), hex([bmp[entry + 2], bmp[entry + 1], bmp[entry]]));
    }
  }
  return out;
}

const names = process.argv.slice(2);
const unknown = names.filter((n) => !ICONS.some((i) => i.name === n));
if (unknown.length) {
  console.error(`unknown icon: ${unknown.join(', ')} (there's ${ICONS.map((i) => i.name).join(', ')})`);
  process.exit(1);
}

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'ogos-icons-'));
let raster;
try {
  const bmptool = path.join(tmp, 'bmptool');
  execFileSync('cc', ['tools/bmp.c', 'lib/bmp.c', 'lib/palette.c', '-idirafter', 'include', '-O1', '-o', bmptool], { cwd: REPO, stdio: 'inherit' });
  raster = await openRasterizer();
  for (const icon of ICONS.filter((i) => !names.length || names.includes(i.name))) {
    const svg = CATALOG.find((e) => e.id === icon.asset).svg();
    const { w, h } = docSize(svg);
    const image = decodePng(await raster.png(svg, w * icon.scale, h * icon.scale));
    const input = path.join(tmp, `${icon.name}.bmp`), file = `${icon.out || OUT}/${icon.name}.bmp`;
    fs.writeFileSync(input, bmp32(image));
    execFileSync(bmptool, ['import', input, path.join(REPO, file)], { stdio: 'inherit' });
    console.log(`${file}: ${icon.asset} at ${icon.scale}x, ${image.w} x ${image.h}`);
    for (const [from, to] of converted(image, fs.readFileSync(path.join(REPO, file)))) {
      const off = Math.max(...[1, 3, 5].map((i) => Math.abs(parseInt(from.slice(i, i + 2), 16) - parseInt(to.slice(i, i + 2), 16))));
      console.log(`  ${from} ${colorName(from) || 'not in the palette'} -> ${to}${off > CLOSE ? `  WELL OFF, by ${off}` : ''}`);
    }
  }
} finally {
  if (raster) await raster.close();
  fs.rmSync(tmp, { recursive: true, force: true });
}
