/*
 * Writes every icon option as a PNG at its real size, into png/, and checks them: every pixel's color is one the OS has,
 * and no two options are the same. The site doesn't need these: it draws the icons itself, from art/*.js.
 *
 *   node brand/icon-options/export.mjs              # write png/
 *   node brand/icon-options/export.mjs sheet FILE K # one big picture of them, K times size, to look at
 */
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import zlib from 'node:zlib';

const HERE = path.dirname(new URL(import.meta.url).pathname);
const FILES = ['lib', 'apps', 'files', 'system'].map((f) => path.join(HERE, 'art', `${f}.js`)).filter((f) => fs.existsSync(f));
const context = vm.createContext({});
const { ICONS, COLORS } = vm.runInContext(`${FILES.map((f) => fs.readFileSync(f, 'utf8').replace("'use strict';", '')).join('\n')}\n;({ ICONS, COLORS })`, context);

const crcTable = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
function chunk(type, data) {
  const body = Buffer.concat([Buffer.from(type, 'latin1'), data]), out = Buffer.alloc(body.length + 8);
  let crc = 0xffffffff;
  for (const b of body) crc = crcTable[(crc ^ b) & 255] ^ (crc >>> 8);
  out.writeUInt32BE(data.length, 0);
  body.copy(out, 4);
  out.writeUInt32BE((crc ^ 0xffffffff) >>> 0, body.length + 4);
  return out;
}
function png(w, h, rgba) {
  const head = Buffer.alloc(13);
  head.writeUInt32BE(w, 0); head.writeUInt32BE(h, 4); head.set([8, 6], 8);
  const raw = Buffer.alloc(h * (w * 4 + 1));
  for (let y = 0; y < h; y++) rgba.copy(raw, y * (w * 4 + 1) + 1, y * w * 4, (y + 1) * w * 4);
  return Buffer.concat([Buffer.from('\x89PNG\r\n\x1a\n', 'latin1'), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]);
}
const rgb = (hex) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16));

function picture(w, h, background) {
  const px = Buffer.alloc(w * h * 4);
  if (background) for (let i = 0; i < w * h; i++) px.set([...rgb(background), 255], i * 4);
  return {
    draw(rows, x, y, k) {
      rows.forEach((row, j) => [...row].forEach((c, i) => {
        if (c === '.') return;
        for (let b = 0; b < k; b++) for (let a = 0; a < k; a++) px.set([...rgb(COLORS[c].hex), 255], ((y + j * k + b) * w + x + i * k + a) * 4);
      }));
    },
    save: (file) => fs.writeFileSync(file, png(w, h, px)),
  };
}

let bad = 0;
const seen = new Map();
for (const icon of ICONS) {
  for (const [set, { name, rows }] of Object.entries(icon.options)) {
    const label = `${icon.id} ${set} (${name})`, keys = new Set(rows.join(''));
    keys.delete('.');
    for (const k of keys) if (!COLORS[k]) { console.error(`${label}: no color '${k}'`); bad++; }
    if (rows.length !== icon.h || rows.some((r) => r.length !== icon.w)) { console.error(`${label}: not ${icon.w} x ${icon.h}`); bad++; }
    const same = seen.get(rows.join('\n'));
    if (same) { console.error(`${label}: the same as ${same}`); bad++; }
    seen.set(rows.join('\n'), label);
  }
}
console.log(`${ICONS.length} icons, ${seen.size} different options, ${bad} problems`);
if (bad) process.exit(1);

if (process.argv[2] === 'sheet') {
  const [, , , file, k = '4', group] = process.argv;
  const some = ICONS.filter((i) => !group || group.split(',').some((g) => g === i.group || g === i.id)), K = +k, columns = some.length > 6 ? 2 : 1;
  const cell = Math.max(...some.map((i) => Math.max(i.w, i.h))) + 4, wide = (cell * K) * 5 + cell * 5 + 12;
  const perColumn = Math.ceil(some.length / columns), sheet = picture(wide * columns, perColumn * cell * K, COLORS.c.hex);
  some.forEach((icon, n) => Object.values(icon.options).forEach(({ rows }, i) => {
    const x = Math.floor(n / perColumn) * wide, y = (n % perColumn) * cell * K;
    sheet.draw(rows, x + (i * cell + 2) * K, y + 2 * K, K);
    sheet.draw(rows, x + cell * K * 5 + i * cell, y + 4, 1);
  }));
  sheet.save(file);
} else {
  const out = path.join(HERE, 'png');
  fs.rmSync(out, { recursive: true, force: true });
  fs.mkdirSync(out);
  for (const icon of ICONS) for (const [set, { rows }] of Object.entries(icon.options)) {
    const p = picture(icon.w, icon.h);
    p.draw(rows, 0, 0, 1);
    p.save(path.join(out, `${icon.id}-${set}.png`));
  }
}
