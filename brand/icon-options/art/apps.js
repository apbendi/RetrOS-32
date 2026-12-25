/* The Start menu's programs, at 24 x 24. */
'use strict';
{
  const S = 24;
  const app = (id, name, now, where, options) => add(id, { group: 'apps', name, now, where, size: S }, options);
  const win = (g, k) => windowAt(g, 1, 2, 22, 20, k);

  app('terminal', 'Terminal', 'terminal_16', 'Start menu', [
    ['Terminal and keyboard', (g) => {
      g.raised(1, 1, 22, 16).box(3, 3, 14, 11, 'k', 'n');
      chevron(g, 5, 6, 3, 1, 'c').rect(9, 10, 4, 1, 'o');
      for (let i = 0; i < 4; i++) g.rect(18, 4 + 2 * i, 3, 1, 'd');
      g.box(0, 17, 24, 6, 'k', 'c', true).rect(1, 18, 22, 1, 'w');
      for (let i = 0; i < 9; i++) g.rect(3 + 2 * i, 19, 1, 1, 'T').rect(3 + 2 * i, 21, 1, 1, 'T');
      g.rect(7, 21, 9, 1, 'T');
    }],
    ['Terminal, in the round', (g) => {
      const f = grid(14, 12).rect(0, 0, 14, 12, 'c').rect(1, 1, 12, 9, 'n');
      chevron(f, 3, 3, 3, 1, 'c').rect(7, 7, 4, 1, 'o');
      iso(g, 1, 0, 14, 6, 12, { front: f, side: (u, v) => (v % 2 && v > 1 && v < 9 && u > 0 && u < 5 ? 'k' : 'd'), top: 'p' });
    }],
    ['Prompt', () => { const g = tile(S); chevron(g, 5, 6, 5, 3, 'c'); return g.rect(13, 16, 6, 2, 'o'); }],
    ['Session', (g) => {
      const c = win(g, 'n');
      g.rect(c.x + 1, c.y + 1, 7, 1, 's').rect(c.x + 1, c.y + 3, 12, 1, 'T').rect(c.x + 1, c.y + 5, 9, 1, 'T');
      chevron(g, c.x + 1, c.y + 7, 3, 1, 'c').rect(c.x + 6, c.y + 8, 3, 4, 'o');
    }],
    ['Prompt', (g) => { chevron(g, 1, 3, 7, 4, 'k').rect(13, 17, 10, 4, 'o'); }],
  ]);

  app('finder', 'Finder', 'finder_16', 'Start menu', [
    ['Folder and magnifier', (g) => { folder(g, 0, 2, 21, 17); lens(g, 14.5, 12.5, 5.4, 4); }],
    ['Filing cabinet', (g) => {
      const f = grid(11, 12).rect(0, 0, 11, 12, 'c');
      for (let i = 0; i < 2; i++) f.rect(0, 5 + 6 * i, 11, 1, 'k').rect(4, 2 + 6 * i, 4, 2, i ? 'o' : 'b');
      iso(g, 1, 0, 11, 9, 12, { front: f, side: 'd', top: 'p' });
    }],
    ['Tree of files', () => {
      const g = tile(S);
      g.rect(5, 4, 5, 4, 'c').rect(7, 8, 1, 11, 's').rect(8, 12, 4, 1, 's').rect(8, 18, 4, 1, 's');
      return g.rect(12, 10, 6, 4, 'c').rect(12, 16, 6, 4, 'o');
    }],
    ['File browser', (g) => {
      const c = win(g, 'p');
      g.rect(c.x, c.y, 5, c.h, 'e').rect(c.x + 5, c.y, 1, c.h, 'd');
      for (let i = 0; i < 4; i++) g.rect(c.x + 1, c.y + 1 + 3 * i, 3, 1, 'k');
      for (const [x, y] of [[7, 1], [13, 1], [7, 7]]) g.rect(c.x + x, c.y + y, 2, 1, 'b').rect(c.x + x, c.y + y + 1, 4, 3, 'b');
      g.rect(c.x + 13, c.y + 7, 4, 4, 'o');
    }],
    ['Magnifier', (g) => { g.line(14, 14, 19, 19, 'k', 4).line(17, 17, 19, 19, 'o', 4).disc(9.5, 9.5, 8.6, 'k').disc(9.5, 9.5, 5.6, 's').arc(9.5, 9.5, 4.6, 1.3, 'w', 285, 345); }],
  ]);

  app('sysinfo', 'SysInfo', 'desktop_16', 'Start menu', [
    ['Processor', (g) => {
      for (let i = 0; i < 5; i++) {
        g.rect(5 + 3 * i, 1, 2, 22, 'T').rect(5 + 3 * i, 1, 1, 22, 't');
        g.rect(1, 5 + 3 * i, 22, 2, 'T').rect(1, 5 + 3 * i, 22, 1, 't');
      }
      g.raised(3, 3, 18, 18).box(7, 6, 10, 10, 'k', 'n').rect(8, 7, 8, 1, 'b').rect(8, 7, 1, 8, 'b').rect(5, 17, 2, 2, 'o');
    }],
    ['Computer case', (g) => {
      const f = grid(9, 13).rect(0, 0, 9, 13, 'c').rect(1, 2, 7, 2, 'n').rect(1, 5, 7, 1, 'd').rect(5, 7, 3, 1, 'k').rect(1, 10, 2, 2, 'o').rect(5, 10, 3, 1, 'd');
      iso(g, 2, -1, 9, 9, 13, { front: f, side: (u, v) => (u > 3 && u < 8 && v > 3 && v < 10 && v % 2 ? 'k' : 'd'), top: 'p' });
    }],
    ['Heartbeat', () => tile(S).path([[3, 12], [7, 12], [9, 6], [13, 17], [15, 11], [19, 11]], 'c', 2).rect(19, 11, 2, 2, 'o')],
    ['Usage bars', (g) => {
      const c = win(g, 'c');
      [['b', 11], ['o', 6], ['b', 13]].forEach(([k, n], i) => g.rect(c.x + 1, c.y + 1 + 4 * i, 16, 3, 'k').rect(c.x + 2, c.y + 2 + 4 * i, 14, 1, 'n').rect(c.x + 2, c.y + 2 + 4 * i, n, 1, k === 'b' ? 's' : k));
    }],
    ['Gauge', (g) => {
      g.arc(12, 14, 11.2, 3, 'k', 238, 482);
      g.rect(11, 5, 2, 3, 'k').line(12, 13, 17, 8, 'o', 2).disc(12, 14, 2.6, 'k');
    }],
  ]);

  app('editor', 'Editor', 'editor_16', 'Start menu', [
    ['Notepad and pencil', (g) => {
      g.box(1, 2, 17, 21, 'k', 'p').rect(2, 21, 15, 1, 'e');
      for (let i = 0; i < 7; i++) g.rect(3 + 2 * i, 1, 1, 3, 'k');
      g.rect(2, 3, 15, 1, 'b').rect(4, 7, 10, 1, 'T').rect(4, 10, 11, 1, 'T').rect(4, 13, 6, 1, 'T').rect(4, 16, 4, 1, 'T');
      for (let i = 0; i < 7; i++) g.rect(3 + 2 * i, 1, 1, 3, 'k');
      pencil(g, 9, 18, 12);
    }],
    ['Notebook and pencil', (g) => {
      const t = (u, v) => (v > 1 && v < 11 && v % 3 === 0 && u > 1 && u < 9 ? 'T' : 'w');
      iso(g, 0, 6, 11, 11, 4, { front: (u, v) => (v < 3 ? (v % 2 ? 'e' : 'p') : 'b'), side: (u, v) => (v < 3 ? (v % 2 ? 'd' : 'e') : 'n'), top: t });
      pencil(g, 9, 13, 12);
    }],
    ['Pencil', () => {
      const g = tile(S);
      for (let i = 3; i < 13; i++) g.rect(4 + i, 18 - i, 4, 1, 'c').rect(5 + i, 17 - i, 3, 1, 'c');
      g.line(15, 5, 18, 8, 'b').poly([[4, 20], [5, 15], [9, 19]], 'o');
      return g;
    }],
    ['Text and cursor', (g) => {
      const c = win(g, 'p');
      g.rect(c.x, c.y, 3, c.h, 'e');
      [[8, 'b'], [11, 'T'], [6, 'T'], [9, 'b']].forEach(([n, k], i) => g.rect(c.x + 1, c.y + 1 + 3 * i, 1, 1, 'd').rect(c.x + 4, c.y + 1 + 3 * i, n, 1, k));
      g.rect(c.x + 11, c.y + 6, 2, 4, 'o');
    }],
    ['Lines and caret', (g) => {
      g.rect(1, 4, 11, 3, 'k').rect(1, 11, 11, 3, 'k').rect(1, 18, 7, 3, 'o');
      g.rect(17, 3, 3, 19, 'k').rect(14, 1, 4, 3, 'k').rect(19, 1, 4, 3, 'k').rect(14, 21, 4, 2, 'k').rect(19, 21, 4, 2, 'k');
    }],
  ]);

  app('cube', 'Cube', 'bin_16', 'Start menu', [
    ['Puzzle cube', (g) => {
      const P = [['b', 'c', 'b'], ['c', 'b', 'c'], ['o', 'c', 'b']];
      const hi = { b: 's', c: 'w', o: 'o' };
      g.rect(0, 7, 17, 17, 'k');
      P.forEach((row, j) => row.forEach((k, i) => g.rect(1 + 5 * i, 8 + 5 * j, 4, 4, k).rect(1 + 5 * i, 8 + 5 * j, 4, 1, hi[k])));
      /* The top and the side, a row or column of squares for each row of the cube going back */
      for (let back = 1; back <= 7; back++) {
        g.rect(back, 7 - back, 17, 1, 'k').rect(16 + back, 7 - back, 1, 17, 'k');
        if (back % 2 === 0 || back > 6) continue;
        for (let i = 0; i < 3; i++) {
          g.rect(back + 1 + 5 * i, 7 - back, 4, 1, (i + (back >> 1)) % 2 ? 's' : 'w');
          g.rect(16 + back, 8 - back + 5 * i, 1, 4, (i + (back >> 1)) % 2 ? 'b' : 'd');
        }
      }
    }],
    ['Solid cube', (g) => iso(g, 1, 0, 10, 10, 12, { front: 'b', side: 'n', top: 's' })],
    ['Wire cube', () => tile(S).box(4, 8, 12, 12, 'c').rect(5, 9, 10, 10, 'b').path([[8, 7], [8, 4], [19, 4], [19, 15], [16, 15]], 's').path([[4, 8], [8, 4]], 's').path([[15, 8], [19, 4]], 's').path([[15, 19], [19, 15]], 's').rect(4, 18, 2, 2, 'o')],
    ['Turning cube', (g) => {
      const c = win(g, 'n'), y = c.y;
      for (let i = 0; i < 7; i++) {
        for (const x of [11 - i, 12 + i]) g.set(x, y + (i >> 1), 'c').set(x, y + 6 - (i >> 1), 'c').set(x, y + 11 - (i >> 1), 'c');
      }
      g.rect(5, y + 3, 1, 6, 'c').rect(18, y + 3, 1, 6, 'c').rect(11, y + 6, 2, 6, 'c').rect(5, y + 7, 2, 2, 'o');
    }],
    ['Cube', (g) => {
      g.poly([[1, 6], [12, 0], [23, 6], [23, 18], [12, 24], [1, 18]], 'k').poly([[4, 6.5], [12, 2.5], [20, 6.5], [12, 10.5]], 'c');
      g.poly([[3, 9], [11, 13], [11, 21], [3, 17]], 'o').poly([[13, 13], [21, 9], [21, 17], [13, 21]], 'c');
    }],
  ]);

  app('colors', 'Colors', 'bin_16', 'Start menu', [
    ["Painter's palette", (g) => {
      g.oval(12, 12, 11.4, 9.6, 'k').oval(12, 12, 10.4, 8.6, 'e').oval(11.6, 11.4, 10, 8, 'c');
      g.disc(16.5, 16, 2, 'k');
      for (const [x, y, k] of [[6.5, 14, 'o'], [5.5, 9.5, 'r'], [10, 6.5, 'b'], [15, 6.5, 's'], [19, 10.5, 'n']]) g.disc(x, y, 1.9, k);
    }],
    ['Color chart', (g) => {
      const M = ['bsw', 'nte', 'ord'];
      iso(g, 0, 4, 11, 11, 5, { front: 'c', side: 'd', top: (u, v) => (u < 1 || v < 1 || u > 9 || v > 9 ? 'c' : M[Math.floor((v - 1) / 3)][Math.floor((u - 1) / 3)]) });
    }],
    ['Paintbrush', () => {
      const g = tile(S);
      g.line(12, 10, 18, 4, 'c', 2).line(10, 12, 11, 11, 't', 3);
      return g.poly([[8, 11], [13, 16], [10, 19], [4, 20], [5, 14]], 'o');
    }],
    ['Color grid', (g) => {
      const c = win(g, 'k');
      const M = ['nbstw', 'kTsec', 'rodep', 'orbTs'];
      M.forEach((row, j) => [...row].forEach((k, i) => g.rect(c.x + 1 + 3 * i + (i > 2 ? 1 : 0), c.y + 1 + 3 * j, 3, 2, k)));
    }],
    ['Drop of paint', (g) => {
      const drop = (s, r, top, k) => g.where(12, 15, k, (x, y) => Math.hypot(x, y) <= r || (y < 0 && y > top && Math.abs(x) <= r * Math.pow((y - top) / -top, 0.8)));
      drop(g, 8.6, -15, 'k');
      drop(g, 5.8, -10.5, 'c');
      for (let j = 0; j < S; j++) for (let i = 0; i < S; i++) if (g.get(i, j) === 'c' && j > 14) g.set(i, j, i < 12 ? 'o' : 'b');
    }],
  ]);

  app('clock', 'Clock', 'clock_16', 'Start menu', [
    ['Alarm clock', (g) => {
      g.line(4, 19, 2, 22, 'k', 2).line(18, 19, 20, 22, 'k', 2);
      g.disc(5.5, 5.5, 4.2, 'k').disc(18.5, 5.5, 4.2, 'k').disc(5.5, 5.5, 3.2, 't').disc(18.5, 5.5, 3.2, 'T').rect(11, 1, 2, 3, 'k');
      g.disc(12, 13, 10.2, '.').disc(12, 13, 9.4, 'k').disc(12, 13, 8.4, 'c').disc(12, 13, 6.6, 'd').disc(12, 13, 6, 'p');
      g.rect(11, 8, 2, 6, 'k').rect(12, 12, 5, 2, 'k').line(11, 13, 8, 16, 'o');
    }],
    ['Desk clock', (g) => {
      const f = grid(14, 12).rect(0, 0, 14, 12, 'c').disc(7, 6, 5.8, 'b').disc(7, 6, 4.3, 'p').rect(6, 3, 1, 4, 'k').rect(7, 6, 3, 1, 'k').rect(4, 7, 2, 1, 'o');
      iso(g, 1, 0, 14, 6, 12, { front: f, side: 'd', top: 'p' });
    }],
    ['Dial', () => tile(S).disc(12, 12, 8.6, 'c').disc(12, 12, 6.6, 'b').rect(11, 7, 2, 6, 'c').rect(12, 11, 4, 2, 'c').rect(8, 15, 2, 1, 'o').rect(9, 14, 2, 1, 'o').rect(10, 13, 2, 1, 'o')],
    ['Clock window', (g) => {
      const c = win(g, 'c');
      g.disc(12, c.y + 6.5, 6.4, 'k').disc(12, c.y + 6.5, 5.4, 'p').rect(11, c.y + 3, 1, 4, 'k').rect(12, c.y + 6, 3, 1, 'k').line(11, c.y + 7, 9, c.y + 9, 'o');
    }],
    ['Clock face', (g) => { g.disc(12, 12, 11.3, 'k').disc(12, 12, 8, 'p').rect(11, 6, 3, 8, 'k').rect(11, 11, 6, 3, 'o'); }],
  ]);

  app('calc', 'Calc', 'calc_16', 'Start menu', [
    ['Calculator', (g) => {
      digits(g.raised(3, 0, 18, 24).box(5, 2, 14, 8, 'k', 'n'), '42', 11, 4, 'c');
      for (let j = 0; j < 4; j++) for (let i = 0; i < 4; i++) g.rect([5, 9, 13, 17][i], 11 + 3 * j, 2, 2, i === 3 ? 'b' : i + j === 0 ? 'r' : 'T');
    }],
    ['Calculator, standing', (g) => {
      const f = grid(10, 14).rect(0, 0, 10, 14, 'c').rect(1, 1, 8, 3, 'n').rect(6, 2, 2, 1, 's');
      for (let j = 0; j < 3; j++) for (let i = 0; i < 3; i++) f.rect(1 + 3 * i, 5 + 3 * j, 2, 2, i === 2 ? 'b' : i + j === 0 ? 'r' : 'T');
      iso(g, 3, 0, 10, 6, 14, { front: f, side: 'd', top: 'p' });
    }],
    ['Signs', () => {
      const g = tile(S);
      g.rect(4, 7, 6, 2, 'c').rect(6, 5, 2, 6, 'c').rect(14, 7, 6, 2, 'c');
      g.line(4, 14, 8, 18, 'c', 2).line(8, 14, 4, 18, 'c', 2);
      return g.rect(14, 14, 6, 2, 'o').rect(14, 18, 6, 2, 'o');
    }],
    ['Display and keys', (g) => {
      const c = win(g, 'c');
      g.rect(c.x + 1, c.y + 1, 16, 4, 'n').rect(c.x + 11, c.y + 2, 1, 2, 'c').rect(c.x + 13, c.y + 2, 1, 2, 'c').rect(c.x + 15, c.y + 2, 1, 2, 'c');
      for (let j = 0; j < 2; j++) for (let i = 0; i < 4; i++) g.rect(c.x + 1 + 4 * i, c.y + 6 + 4 * j, 3, 3, i === 3 ? 'b' : i === 0 && j === 0 ? 'r' : 'd');
    }],
    ['Abacus', (g) => {
      g.rect(1, 1, 22, 22, 'k').rect(4, 4, 16, 16, '.');
      [[5, 8, 16], [5, 13, 16], [8, 11, 16]].forEach((beads, j) => {
        g.rect(4, 6 + 5 * j, 16, 1, 'k');
        beads.forEach((x, i) => g.rect(x, 5 + 5 * j, 2, 3, j === 2 && i === 0 ? 'o' : 'k'));
      });
    }],
  ]);

  app('wolfenstein', 'Wolfenstein', 'bin_16', 'Start menu (Wolfstein)', [
    ['Castle', (g) => {
      const wall = (x, y, w, h, n) => {
        g.box(x, y, w, h, 'k', 't').rect(x + 1, y + 1, 1, h - 2, 'w').rect(x + w - 2, y + 1, 1, h - 2, 'T');
        for (let i = 0; i < n; i++) g.rect(x + 2 + 3 * i, y, 1, 2, '.').rect(x + 2 + 3 * i, y + 2, 1, 1, 'k');
      };
      wall(6, 10, 12, 13, 0);
      for (let i = 0; i < 3; i++) g.rect(8 + 3 * i, 10, 1, 2, '.').rect(8 + 3 * i, 12, 1, 1, 'k');
      wall(1, 6, 8, 17, 2); wall(15, 6, 8, 17, 2);
      g.disc(12, 18, 2.6, 'k').rect(10, 18, 4, 5, 'k').rect(4, 11, 2, 3, 'k').rect(18, 11, 2, 3, 'k');
      g.rect(4, 0, 1, 6, 'k').rect(5, 0, 5, 3, 'o');
    }],
    ['Stone block', (g) => {
      const brick = (lit, dark, mortar) => (u, v) => (v % 4 === 3 || (u + (Math.floor(v / 4) % 2 ? 3 : 0)) % 6 === 5 ? mortar : v % 4 === 0 ? lit : dark);
      iso(g, 1, 0, 11, 9, 12, { front: brick('s', 'b', 'k'), side: brick('b', 'n', 'k'), top: 't' });
    }],
    ['Crosshair', () => tile(S).arc(12, 12, 7.6, 2, 'c').rect(11, 2, 2, 6, 'c').rect(11, 16, 2, 6, 'c').rect(2, 11, 6, 2, 'c').rect(16, 11, 6, 2, 'c').rect(11, 11, 2, 2, 'o')],
    ['Corridor', (g) => {
      const c = win(g, 'n');
      for (let j = 0; j < c.h; j++) for (let i = 0; i < c.w; i++) {
        const edge = Math.min(i, c.w - 1 - i), depth = Math.min(edge, 5), top = Math.floor(depth * 0.75), bottom = c.h - 1 - top;
        let k = j < top ? 'T' : j > bottom ? 'd' : depth < 5 ? (i < 9 ? 'b' : 'n') : 'e';
        if (depth < 5 && j >= top && j <= bottom && (j === top || (j - 6) === 0)) k = i < 9 ? 's' : 'b';
        g.set(c.x + i, c.y + j, k);
      }
      g.rect(c.x + 7, c.y + 6, 4, 4, 'k').rect(c.x + 8, c.y + 6, 2, 4, 'o');
    }],
    ['Wolf', (g) => {
      g.poly([[2, 0], [4, 0], [9, 6], [12, 6], [12, 24], [10, 24], [7, 20], [5, 16], [1, 13], [1, 6]], 'k');
      g.poly([[3, 3], [6, 7], [3, 9]], 'e').poly([[12, 14], [9.5, 15], [9, 19], [12, 21]], 'c').rect(10, 19, 2, 3, 'k');
      g.rect(5, 11, 3, 1, 'o').rect(6, 12, 3, 1, 'o');
      return g.mirror();
    }],
  ]);

  app('breakout', 'Breakout', null, 'Not in the Start menu yet', [
    ['Bricks, ball and paddle', (g) => {
      [['b', 's'], ['c', 'w'], ['o', 'o']].forEach(([k, hi], j) => {
        [0, 8, 16].forEach((x, i) => { if (j < 2 || i !== 1) g.box(x, 1 + 4 * j, i < 2 ? 9 : 8, 5, 'k', k).rect(x + 1, 2 + 4 * j, i < 2 ? 7 : 6, 1, hi); });
      });
      g.disc(12.5, 15.5, 2.6, 'k').disc(12.5, 15.5, 1.6, 'w').raised(5, 19, 14, 5, 't', 'w', 'T');
    }],
    ['Wall of bricks', (g) => {
      const K = ['b', 'c', 'o'], hi = { b: 's', c: 'w', o: 'o' };
      const f = (u, v) => { const j = Math.floor(v / 4), off = j % 2 ? 4 : 0; return v % 4 === 3 || (u + off) % 8 === 7 ? 'k' : v % 4 === 0 ? hi[K[j]] : K[j]; };
      iso(g, 0, 0, 16, 4, 11, { front: f, side: (u, v) => (v % 4 === 3 ? 'k' : ['n', 'd', 'r'][Math.floor(v / 4)]), top: 's' });
      g.disc(4.5, 20.5, 3.3, 'k').disc(4.5, 20.5, 2.3, 'w').set(5, 21, 't');
    }],
    ['Ball in flight', () => {
      const g = tile(S);
      for (let i = 0; i < 3; i++) g.rect(3 + 6 * i, 4, 5, 3, i === 1 ? 's' : 'c');
      g.rect(6, 15, 1, 1, 's').rect(8, 13, 1, 1, 's').rect(10, 11, 1, 1, 's').rect(12, 8, 3, 3, 'o');
      return g.rect(3, 18, 9, 2, 'c');
    }],
    ['Game', (g) => {
      const c = win(g, 'n');
      ['r', 'o', 's'].forEach((k, j) => { for (let i = 0; i < 4; i++) if (!(j === 2 && i > 1)) g.rect(c.x + 1 + 4 * i, c.y + 1 + 2 * j, 3, 1, k); });
      g.rect(c.x + 11, c.y + 7, 2, 2, 'w').rect(c.x + 6, c.y + 11, 7, 1, 'c');
    }],
    ['Broken brick', (g) => {
      g.rect(1, 2, 22, 10, 'k').path([[13, 1], [10, 5], [14, 8], [11, 12]], '.', 2);
      g.disc(12, 16, 3.1, 'o').rect(4, 20, 16, 3, 'k');
    }],
  ]);

  const QUESTION = ['.####.', '##..##', '##..##', '....##', '...##.', '..##..', '..##..', '......', '..##..', '..##..'];
  const BIGQ = ['..########..', '.##########.', '####....####', '####....####', '........####', '......#####.', '.....#####..', '....####....', '....####....', '....####....'];

  app('help', 'Help', 'desktop_16', 'Start menu (takes over from Readme)', [
    ['Manual', (g) => {
      g.box(3, 1, 18, 22, 'k', 'b', true).rect(4, 2, 2, 17, 'n').rect(6, 2, 14, 1, 's').rect(4, 19, 16, 3, 'p').rect(5, 20, 15, 1, 'd').rect(4, 18, 16, 1, 'k');
      g.stamp(QUESTION, 10, 5, 'c').rect(6, 19, 3, 5, 'o');
    }],
    ['Books', (g) => {
      const pages = (cover) => (u, v) => (v === 0 || v === 4 ? cover : v % 2 ? 'p' : 'e');
      iso(g, 0, 7, 12, 10, 5, { front: 'b', side: pages('n'), top: 's' }, { edge: 's' });
      iso(g, 2, 1, 11, 8, 5, { front: 'c', side: pages('d'), top: (u, v) => (u > 1 && u < 9 && v === 3 ? 'o' : 'w') });
    }],
    ['Lifebuoy', () => {
      const g = tile(S).disc(12, 12, 8.6, 'c').disc(12, 12, 3.6, 'b');
      return g.where(12, 12, 'o', (x, y) => { const d = Math.hypot(x, y); return d <= 8.6 && d > 3.6 && Math.abs(Math.abs(x) - Math.abs(y)) < 2.2; });
    }],
    ['Question and answer', (g) => {
      const c = win(g, 'p');
      g.stamp(QUESTION, c.x + 1, c.y + 2, 'b').rect(c.x + 3, c.y + 10, 2, 2, 'o');
      for (let i = 0; i < 4; i++) g.rect(c.x + 9, c.y + 2 + 3 * i, [8, 6, 8, 4][i], 1, 'T');
    }],
    ['Question mark', (g) => { g.stamp(BIGQ, 6, 1).rect(10, 11, 4, 4, 'k').rect(10, 18, 4, 4, 'o'); }],
  ]);

  app('about', 'About', 'desktop_16', 'Start menu', [
    ['The mark', (g) => monitor(g, 2, 1, 20, 22, { screenH: 10, slot: 6 })],
    ['The mark, in the round', (g) => {
      const f = grid(14, 13).rect(0, 0, 14, 13, 'c').rect(1, 1, 12, 7, 'n').rect(1, 6, 3, 2, 'o').rect(8, 9, 4, 1, 'k').rect(0, 11, 14, 2, 't').rect(0, 11, 14, 1, 'T');
      iso(g, 1, -1, 14, 6, 13, { front: f, side: (u, v) => (v > 10 ? 'T' : 'd'), top: 'p' });
    }],
    ['App icon', () => monitor(tile(S), 5, 4, 14, 16, { inset: 1, screenH: 8, accent: [3, 2], foot: 3 })],
    ['Sunrise', (g) => { const c = win(g, 'n'); sun(g, c.x, c.y, c.w, c.h, 10.5, 5, [1, 3, 6]); }],
    ['The sun', (g) => sun(g, 0, 4, 24, 15, 12, 12, [1, 3, 6])],
  ]);

  /* A round button, for Reboot and Shutdown */
  const button = (g) => g.disc(12, 12, 11.4, 'k').disc(12, 12, 10.4, 'd').disc(11.5, 11.5, 9.8, 'w').disc(12, 12, 9.4, 'c');
  /* A block with a symbol on its front */
  const block = (g, draw) => iso(g, 1, 0, 14, 6, 12, { front: draw(grid(14, 12).rect(0, 0, 14, 12, 'c')), side: 'd', top: 'p' });

  app('reboot', 'Reboot', 'desktop_16', 'Start menu', [
    ['Button', (g) => loop(button(g), 12, 12.5, 6.2, 2, 'b', 'b', 4)],
    ['Switch', (g) => block(g, (f) => loop(f, 7, 6.5, 5, 2, 'b', 'b', 4))],
    ['Turning arrows', () => {
      const g = tile(S);
      g.arc(12, 12, 8, 2.2, 'c', 285, 420).arc(12, 12, 8, 2.2, 'c', 105, 240);
      g.poly([[15, 9], [22, 9], [18.5, 13]], 'c').poly([[2, 15], [9, 15], [5.5, 11]], 'c');
      return g;
    }],
    ['Starting up', (g) => {
      const c = win(g, 'n');
      g.rect(c.x + 1, c.y + 1, 9, 1, 'c').rect(c.x + 1, c.y + 3, 6, 1, 'T').rect(c.x + 1, c.y + 5, 11, 1, 'T').rect(c.x, c.y + c.h - 3, 5, 3, 'o');
    }],
    ['Round again', (g) => loop(g, 12, 13.5, 9.6, 3.2, 'k', 'o', 5)],
  ]);

  app('shutdown', 'Shutdown', 'desktop_16', 'Start menu', [
    ['Button', (g) => power(button(g), 12, 12.5, 5.8, 2, 'r')],
    ['Switch', (g) => block(g, (f) => power(f, 7, 6.5, 5, 2, 'r'))],
    ['Pulled plug', () => {
      const g = tile(S);
      g.rect(8, 4, 2, 5, 't').rect(14, 4, 2, 5, 't').rect(6, 8, 12, 3, 'c').rect(7, 11, 10, 3, 'c').rect(9, 14, 6, 2, 'c');
      return g.rect(11, 16, 2, 3, 'c').rect(5, 18, 8, 2, 'c').rect(3, 18, 2, 2, 'o');
    }],
    ['Screen going off', (g) => {
      const c = win(g, 'k');
      g.rect(c.x + 1, c.y + 6, 16, 1, 'b').rect(c.x + 4, c.y + 6, 10, 1, 's').rect(c.x + 7, c.y + 5, 4, 3, 's').rect(c.x + 8, c.y + 5, 2, 3, 'w');
    }],
    ['Power', (g) => power(g, 12, 13, 9.8, 3.4, 'k', 'o')],
  ]);

  app('program', 'Any other program', 'bin_16', 'Start menu (Users)', [
    ['Window', (g) => {
      g.raised(1, 2, 22, 20).rect(3, 4, 18, 4, 'b').rect(18, 5, 2, 2, 'c').box(3, 9, 18, 11, 'k', 'p').rect(4, 10, 16, 1, 'e').rect(4, 17, 4, 2, 'o');
    }],
    ['Boxed software', (g) => {
      const f = grid(11, 13).rect(0, 0, 11, 13, 'b').rect(2, 2, 7, 1, 'c').rect(2, 4, 4, 1, 's');
      sun(f, 0, 6, 11, 7, 6, 0, []);
      iso(g, 2, -1, 11, 7, 13, { front: f, side: 'n', top: 's' }, { edge: 's' });
    }],
    ['Window', () => tile(S).rect(4, 5, 16, 14, 'c').rect(6, 9, 12, 8, 'b').rect(16, 6, 2, 2, 'b').rect(6, 15, 3, 2, 'o')],
    ['Working parts', (g) => {
      const c = win(g, 'p');
      gear(g, c.x + 6, c.y + 1, 11, 'b', 'p').rect(c.x + 1, c.y + 10, 3, 2, 'o');
    }],
    ['Window', (g) => g.rect(1, 2, 22, 20, 'k').rect(4, 9, 16, 10, '.').rect(4, 5, 3, 2, 'o').rect(9, 5, 11, 2, 'c')],
  ]);
}
