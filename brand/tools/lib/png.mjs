/*
 * Reads PNGs, for the tools that look at pixels: check.mjs and os-icons.mjs.
 */
import zlib from 'node:zlib';

// Decodes an 8-bit, non-interlaced PNG: { w, h, rgba }, 4 bytes a pixel.
export function decodePng(buf) {
  if (buf.readUInt32BE(0) !== 0x89504e47) throw new Error('not a PNG');
  let pos = 8, ihdr, palette, trns;
  const idat = [];
  while (pos < buf.length) {
    const len = buf.readUInt32BE(pos), type = buf.toString('latin1', pos + 4, pos + 8), data = buf.subarray(pos + 8, pos + 8 + len);
    if (type === 'IHDR') ihdr = { w: data.readUInt32BE(0), h: data.readUInt32BE(4), depth: data[8], type: data[9], interlace: data[12] };
    else if (type === 'PLTE') palette = data;
    else if (type === 'tRNS') trns = data;
    else if (type === 'IDAT') idat.push(data);
    pos += 12 + len;
  }
  if (ihdr.depth !== 8 || ihdr.interlace) throw new Error(`only 8-bit, non-interlaced PNGs (this is ${ihdr.depth}-bit${ihdr.interlace ? ', interlaced' : ''})`);
  const ch = { 0: 1, 2: 3, 3: 1, 4: 2, 6: 4 }[ihdr.type];
  const raw = zlib.inflateSync(Buffer.concat(idat));
  const stride = ihdr.w * ch, px = Buffer.alloc(ihdr.h * stride);
  for (let y = 0; y < ihdr.h; y++) {
    const f = raw[y * (stride + 1)], line = raw.subarray(y * (stride + 1) + 1, (y + 1) * (stride + 1));
    for (let x = 0; x < stride; x++) {
      const a = x >= ch ? px[y * stride + x - ch] : 0, b = y ? px[(y - 1) * stride + x] : 0, c = x >= ch && y ? px[(y - 1) * stride + x - ch] : 0;
      let v = line[x];
      if (f === 1) v += a;
      else if (f === 2) v += b;
      else if (f === 3) v += (a + b) >> 1;
      else if (f === 4) {
        const p = a + b - c, pa = Math.abs(p - a), pb = Math.abs(p - b), pc = Math.abs(p - c);
        v += pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
      }
      px[y * stride + x] = v & 255;
    }
  }
  const rgba = Buffer.alloc(ihdr.w * ihdr.h * 4);
  for (let i = 0; i < ihdr.w * ihdr.h; i++) {
    const s = px.subarray(i * ch, i * ch + ch);
    let r, g, b, a = 255;
    if (ihdr.type === 0) [r, g, b] = [s[0], s[0], s[0]];
    else if (ihdr.type === 4) [r, g, b, a] = [s[0], s[0], s[0], s[1]];
    else if (ihdr.type === 2) [r, g, b] = s;
    else if (ihdr.type === 6) [r, g, b, a] = s;
    else {
      [r, g, b] = palette.subarray(s[0] * 3, s[0] * 3 + 3);
      a = trns && s[0] < trns.length ? trns[s[0]] : 255;
    }
    rgba.set([r, g, b, a], i * 4);
  }
  return { w: ihdr.w, h: ihdr.h, rgba };
}
