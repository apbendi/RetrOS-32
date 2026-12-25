/*
 * What the icon options are drawn with: the colors, a pixel grid with a few
 * shapes, and the parts several icons share, like a tile, a window and an
 * isometric box. A classic script, not a module, so index.html works opened
 * straight from disk. export.mjs runs the same files in Node.
 */
'use strict';

/* The brand's colors as the OS shows them: each is an entry in lib/palette.c. */
const COLORS = {
  k: { hex: '#101C2D', entry: 249, name: 'Ink' },
  n: { hex: '#102439', entry: 254, name: 'Screen' },
  b: { hex: '#205D9E', entry: 248, name: 'Desktop Blue' },
  s: { hex: '#8EC2EF', entry: 245, name: 'Sky' },
  t: { hex: '#9EAEC6', entry: 243, name: 'Steel' },
  T: { hex: '#798EAA', entry: 244, name: 'Dark Steel' },
  w: { hex: '#FFFFFF', entry: 31, name: 'White' },
  p: { hex: '#F7F3E7', entry: 251, name: 'Paper' },
  c: { hex: '#EFEBDB', entry: 250, name: 'Case Cream' },
  e: { hex: '#E3D7BA', entry: 246, name: 'Cream, a step darker' },
  d: { hex: '#B2A682', entry: 247, name: 'Cream, darker still' },
  o: { hex: '#FF692D', entry: 252, name: 'Sunrise Orange' },
  r: { hex: '#DF452D', entry: 253, name: 'Signal Red' },
};

/* The five directions: one design idea each, carried through every icon. */
const SETS = {
  a: { name: 'Object', note: 'The thing itself, front on: beveled plastic and paper, like the desktop icon.' },
  b: { name: 'Isometric', note: "In the round, lit from the upper left: the guide's Isometric theme." },
  c: { name: 'Tile', note: 'One plain symbol in cream on Desktop Blue, like the app icon.' },
  d: { name: 'Window', note: 'A small OgOs window, showing what the program or file holds.' },
  e: { name: 'Pictogram', note: "Bold Ink strokes and one touch of orange, like the wordmark's letters." },
};

/* A grid of color keys. '.' is transparent. */
class Grid {
  constructor(w, h = w) {
    this.w = w;
    this.h = h;
    this.g = Array.from({ length: h }, () => Array(w).fill('.'));
  }
  set(x, y, k) {
    if (x >= 0 && y >= 0 && x < this.w && y < this.h) this.g[y][x] = k;
    return this;
  }
  get(x, y) {
    return x >= 0 && y >= 0 && x < this.w && y < this.h ? this.g[y][x] : '.';
  }
  rect(x, y, w, h, k) {
    for (let j = y; j < y + h; j++) for (let i = x; i < x + w; i++) this.set(i, j, k);
    return this;
  }
  /* A filled box with a one-pixel line around it. cut leaves its corners out. */
  box(x, y, w, h, line, fill, cut = false) {
    this.rect(x, y, w, h, line);
    if (fill) this.rect(x + 1, y + 1, w - 2, h - 2, fill);
    if (cut) for (const [i, j] of [[x, y], [x + w - 1, y], [x, y + h - 1], [x + w - 1, y + h - 1]]) this.set(i, j, '.');
    return this;
  }
  /* A box that stands out: light along its top and left, shadow along its bottom and right */
  raised(x, y, w, h, face = 'c', hi = 'w', lo = 'd', cut = true) {
    this.box(x, y, w, h, 'k', face, cut);
    return this.rect(x + 1, y + h - 2, w - 2, 1, lo).rect(x + w - 2, y + 1, 1, h - 2, lo).rect(x + 1, y + 1, w - 3, 1, hi).rect(x + 1, y + 1, 1, h - 3, hi);
  }
  line(x0, y0, x1, y1, k, t = 1) {
    const n = Math.max(Math.abs(x1 - x0), Math.abs(y1 - y0)) || 1;
    for (let i = 0; i <= n; i++) this.rect(Math.round(x0 + ((x1 - x0) * i) / n), Math.round(y0 + ((y1 - y0) * i) / n), t, t, k);
    return this;
  }
  path(points, k, t = 1) {
    for (let i = 1; i < points.length; i++) this.line(...points[i - 1], ...points[i], k, t);
    return this;
  }
  /* Every pixel whose center test(dx, dy) accepts, from (cx, cy). Centers can be at .5, for even sizes. */
  where(cx, cy, k, test) {
    for (let j = 0; j < this.h; j++) for (let i = 0; i < this.w; i++) if (test(i + 0.5 - cx, j + 0.5 - cy)) this.set(i, j, typeof k === 'function' ? k(i, j) : k);
    return this;
  }
  disc(cx, cy, r, k) {
    return this.where(cx, cy, k, (x, y) => Math.hypot(x, y) <= r);
  }
  oval(cx, cy, rx, ry, k) {
    return this.where(cx, cy, k, (x, y) => Math.hypot(x / rx, y / ry) <= 1);
  }
  /* Part of a ring, from a0 to a1 degrees clockwise from the top */
  arc(cx, cy, r, t, k, a0 = 0, a1 = 360) {
    return this.where(cx, cy, k, (x, y) => {
      const d = Math.hypot(x, y), a = ((Math.atan2(x, -y) * 180) / Math.PI + 360) % 360;
      return d <= r && d > r - t && (a1 <= 360 ? a >= a0 && a <= a1 : a >= a0 || a <= a1 - 360);
    });
  }
  poly(points, k) {
    for (let j = 0; j < this.h; j++) {
      for (let i = 0; i < this.w; i++) {
        const x = i + 0.5, y = j + 0.5;
        let inside = false;
        for (let a = 0, b = points.length - 1; a < points.length; b = a++) {
          const [xa, ya] = points[a], [xb, yb] = points[b];
          if (ya > y !== yb > y && x < ((xb - xa) * (y - ya)) / (yb - ya) + xa) inside = !inside;
        }
        if (inside) this.set(i, j, k);
      }
    }
    return this;
  }
  /* Draws rows of text: '#' is k, '.' is nothing, and other characters are color keys */
  stamp(rows, x, y, k = 'k') {
    rows.forEach((row, j) => [...row].forEach((c, i) => { if (c !== '.' && c !== ' ') this.set(x + i, y + j, c === '#' ? k : c); }));
    return this;
  }
  /* Draws another grid over this one */
  over(other, x = 0, y = 0) {
    other.g.forEach((row, j) => row.forEach((c, i) => { if (c !== '.') this.set(x + i, y + j, c); }));
    return this;
  }
  /* Every empty pixel beside a filled one becomes k */
  outline(k = 'k') {
    const at = this.g.map((row) => row.map((c) => c !== '.'));
    const near = (i, j) => (at[j] && at[j][i]) || false;
    for (let j = 0; j < this.h; j++) for (let i = 0; i < this.w; i++) if (!at[j][i] && (near(i - 1, j) || near(i + 1, j) || near(i, j - 1) || near(i, j + 1))) this.g[j][i] = k;
    return this;
  }
  /* Copies the left half onto the right */
  mirror() {
    for (const row of this.g) for (let i = 0; i < this.w >> 1; i++) row[this.w - 1 - i] = row[i];
    return this;
  }
  rows() {
    return this.g.map((row) => row.join(''));
  }
}
const grid = (w, h) => new Grid(w, h);

/*
 * An isometric box, outlined, W across its front, D deep and H high, with
 * its top left corner at (x, y). It takes W + D + 2 by (W + D) / 2 + H + 2
 * pixels. The front faces lower left, as isoMonitor()'s does in the kit.
 * Each face is a color key, or rows or a grid drawn on it: the front's from its top
 * left, the top's with its first row at the back.
 */
function iso(g, x, y, W, D, H, faces, opts = {}) {
  const s = new Grid(W + D + 2, Math.ceil((W + D) / 2) + H + 2);
  const at = (face, u, v) => {
    if (typeof face === 'string') return face;
    if (typeof face === 'function') return face(u, v);
    return (face.g || face)[v]?.[u] || '.';
  };
  const half = D / 2;
  for (let j = 0; j < s.h - 2; j++) {
    for (let i = 0; i < W + D; i++) {
      let k = '.';
      const front = Math.floor(half + i / 2), side = Math.floor(half + W / 2 - (i - W + 1) / 2);
      if (i < W && j >= front && j < front + H) k = at(faces.front, i, j - front);
      else if (i >= W && j >= side && j < side + H) k = at(faces.side, i - W, j - side);
      else if (i < W ? j < front : j < side) {
        const across = i + 0.5, down = 2 * (j + 0.5 - half), u = (across + down) / 2, v = (across - down) / 2;
        if (u >= 0 && v <= D && u <= W) k = at(faces.top, Math.min(W - 1, Math.floor(u)), Math.max(0, Math.min(D - 1, D - 1 - Math.floor(v))));
      }
      if (k !== '.') s.set(i + 1, j + 1, k);
    }
  }
  /* The top's front edge catches the light */
  if (opts.edge !== null) for (let i = 0; i < W; i++) s.set(i + 1, Math.floor(half + i / 2) + 1, opts.edge || 'w');
  if (opts.line !== null) s.outline(opts.line || 'k');
  return g.over(s, x, y);
}

/* The app icon's tile: Desktop Blue with an ink edge, light on the top and left, dark on the bottom and right */
function tile(size) {
  const g = grid(size);
  if (size < 20) return g.rect(0, 0, size, size, 'b');
  g.box(0, 0, size, size, 'k', 'b');
  return g.rect(1, 1, size - 2, 1, 's').rect(1, 1, 1, size - 2, 's').rect(2, size - 2, size - 3, 1, 'n').rect(size - 2, 2, 1, size - 3, 'n');
}

/* A small OgOs window at (x, y): the title bar with its lines and close button, then its content, in color k. Returns the content's x, y, w, h. */
function windowAt(g, x, y, w, h, k = 'p', bar = 3) {
  g.box(x, y, w, h, 'k', 'c');
  g.rect(x + 1, y + 1, w - 2, 1, 'w').rect(x + 1, y + 1, 1, h - 2, 'w');
  for (let j = 2; j <= bar; j += 2) g.rect(x + 2, y + j, w - 7, 1, 'd');
  g.rect(x + w - 4, y + 2, 2, 2, 'k');
  const c = { x: x + 2, y: y + bar + 2, w: w - 4, h: h - bar - 4 };
  g.rect(c.x, c.y - 1, c.w, 1, 'k').rect(c.x, c.y, c.w, c.h, k);
  return c;
}

/* A page at (x, y), with its top right corner folded */
function page(g, x, y, w, h, o = {}) {
  const { face = 'p', line = 'k', fold = 4, flap = 'e', lo = null } = o;
  g.box(x, y, w, h, line, face);
  if (lo) g.rect(x + 1, y + h - 2, w - 2, 1, lo).rect(x + w - 2, y + 1, 1, h - 2, lo);
  for (let j = 0; j < fold; j++) for (let i = 0; i < fold - j; i++) g.set(x + w - 1 - i, y + j, '.');
  for (let i = 0; i <= fold; i++) {
    g.rect(x + w - 1 - fold, y + i, i + 1, 1, flap);
    g.set(x + w - 1 - fold + i, y + i, line);
  }
  return g.rect(x + w - 1 - fold, y, 1, fold + 1, line).rect(x + w - 1 - fold, y + fold, fold + 1, 1, line);
}

/* A folder at (x, y), with its tab at the top left */
function folder(g, x, y, w, h, o = {}) {
  const { face = 'b', hi = 's', lo = 'n', line = 'k', tab = Math.round(w * 0.4), up = Math.max(2, Math.round(h / 7)) } = o;
  g.box(x, y, tab, up + 3, line, face, true).box(x, y + up, w, h - up, line, face);
  g.rect(x + 1, y + 1, tab - 2, up, face);
  if (hi) g.rect(x + 1, y + 1, tab - 2, 1, hi).rect(x + 1, y + 1, 1, h - 2, hi).rect(x + tab - 1, y + up + 1, w - tab, 1, hi);
  if (lo) g.rect(x + 1, y + h - 2, w - 2, 1, lo).rect(x + w - 2, y + up + 2, 1, h - up - 3, lo);
  g.set(x + w - 1, y + up, '.');
  return g;
}

/* A magnifier, its handle down and to the right */
function lens(g, cx, cy, r, len, handle = 'o', t = 1) {
  const s = grid(g.w, g.h), a = Math.round(cx + r * 0.7), b = Math.round(cy + r * 0.7);
  s.line(a, b, a + len, b + len, handle, 2).outline();
  g.over(s);
  g.disc(cx, cy, r + (t > 1 ? 0.3 : 0), 'k').disc(cx, cy, r - t, 's');
  return g.arc(cx, cy, r - t - 0.6, 1.2, 'w', 285, 345);
}

/* A pencil with its point at (x, y), leaning up and to the right */
function pencil(g, x, y, len, body = 'o') {
  const s = grid(g.w, g.h);
  for (let i = 1; i < len; i++) {
    const k = i < 3 ? 'e' : i >= len - 2 ? 'r' : i === len - 3 ? 't' : body;
    s.set(x + i, y - i, k).set(x + i + 1, y - i, k).set(x + i, y - i - 1, k);
  }
  s.outline().set(x, y, 'k').set(x + 1, y - 1, 'k');
  return g.over(s);
}

/* > with strokes t wide and arms n rows high */
function chevron(g, x, y, n, t, k, dir = 1) {
  for (let i = 0; i < 2 * n - 1; i++) {
    const off = i < n ? i : 2 * n - 2 - i;
    g.rect(dir > 0 ? x + off : x + n - 1 - off, y + i, t, 1, k);
  }
  return g;
}

/* An arrow bent round into a circle, its head at the top right */
function loop(g, cx, cy, r, t, k, head = k, size = 4) {
  g.arc(cx, cy, r, t, k, 95, 390);
  const x = Math.round(cx + r * 0.42), y = Math.round(cy - r + t / 2);
  for (let i = 0; i < size; i++) g.rect(x + i, y - size + 1 + i, 1, 2 * (size - i) - 1, head);
  return g;
}

/* The power symbol */
function power(g, cx, cy, r, t, k, bar = k) {
  g.arc(cx, cy, r, t, k, 38, 322);
  let w = Math.round(t);
  if (w % 2 !== (cx * 2) % 2) w++;
  return g.rect(cx - w / 2, Math.round(cy - r - 1), w, Math.round(r + 1), bar);
}

/* A gear n pixels across, 7, 9, 11 or 17, with a hole in color hole */
const GEARS = {
  7: ['...#...', '.#.#.#.', '..###..', '###o###', '..###..', '.#.#.#.', '...#...'],
  9: ['...###...', '.#.###.#.', '..#####..', '###ooo###', '###ooo###', '###ooo###', '..#####..', '.#.###.#.', '...###...'],
  11: ['....###....', '.##.###.##.', '.#########.', '..#######..', '####ooo####', '####ooo####', '####ooo####', '..#######..', '.#########.', '.##.###.##.', '....###....'],
};
function gear(g, x, y, n, k, hole = '.') {
  if (GEARS[n]) return g.stamp(GEARS[n].map((row) => row.replace(/o/g, hole)), x, y, k);
  const m = (n - 3) / 2, c = n / 2, far = n - 4;
  g.rect(x + m - 1, y, 5, n, k).rect(x, y + m - 1, n, 5, k).disc(x + c, y + c, n * 0.4, k);
  for (const [i, j] of [[1, 1], [far, 1], [1, far], [far, far]]) g.rect(x + i, y + j, 3, 3, k);
  return g.disc(x + c, y + c, n * 0.17, hole);
}

/* Lines of text: how long each is, step rows apart */
function lines(g, x, y, lengths, k = 'T', step = 2, t = 1) {
  lengths.forEach((n, i) => g.rect(x, y + i * step, n, t, k));
  return g;
}

/* The brand's sun, rising from the bottom edge of the rectangle, as sunRows() in the kit draws it. cx is from its left. */
function sun(g, x, y, w, h, r, cx = 0, gaps = [1, 3]) {
  for (let j = 0; j < h; j++) {
    const up = h - 1 - j;
    if (gaps.includes(up)) continue;
    for (let i = 0; i < w; i++) if (Math.hypot(i + 0.5 - cx, up + 0.5) <= r) g.set(x + i, y + j, up + 0.5 >= r / 2 ? 'o' : 'r');
  }
  return g;
}

/* The kit's monitor, front on: monitorPixels() in brand/tools/lib/mark.mjs */
function monitor(g, x, y, w, h, o = {}) {
  const { screenH = Math.round(h * 0.45), accent = [4, 2], slot = 0, foot = 4, inset = 2 } = o;
  g.box(x, y, w, h, 'k', 'c');
  const sx = x + 1 + inset, sy = y + 1 + inset, sw = w - 2 - 2 * inset;
  g.rect(sx, sy, sw, screenH, 'n');
  if (accent) g.rect(sx, sy + screenH - accent[1], accent[0], accent[1], 'o');
  if (foot) g.rect(x + 1, y + h - 1 - foot, w - 2, foot, 't').rect(x + 1, y + h - 1 - foot, w - 2, 1, 'T');
  if (slot) g.rect(x + w - 1 - inset - slot, y + h - 1 - foot - 2, slot, 1, 'k');
  return g;
}

/* Digits and signs, 3 by 5 */
const DIGITS = {
  0: ['###', '#.#', '#.#', '#.#', '###'], 1: ['.#.', '##.', '.#.', '.#.', '###'], 2: ['###', '..#', '###', '#..', '###'],
  4: ['#.#', '#.#', '###', '..#', '..#'], 9: ['###', '#.#', '###', '..#', '###'], ':': ['.', '#', '.', '#', '.'],
};
function digits(g, text, x, y, k) {
  for (const c of text) {
    g.stamp(DIGITS[c], x, y, k);
    x += DIGITS[c][0].length + 1;
  }
  return g;
}

/*
 * Every icon, in the order the site lists them. add() takes the icon's id, what it's for, and its five options, in the
 * sets' order: a name and a function that draws it.
 */
const ICONS = [];
function add(id, info, options) {
  const [w, h = w] = [].concat(info.size);
  if (options.length !== 5) throw new Error(`${id} has ${options.length} options`);
  const made = {};
  options.forEach(([name, draw], i) => {
    const g = grid(w, h), out = draw(g) || g;
    if (out.w !== w || out.h !== h) throw new Error(`${id} ${name}: ${out.w} x ${out.h}, not ${w} x ${h}`);
    made['abcde'[i]] = { name, rows: out.rows() };
  });
  ICONS.push({ id, ...info, w, h, options: made });
}
