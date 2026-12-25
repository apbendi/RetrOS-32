/* The files' and folders' icons, at 16 x 16 in the file trees and 32 x 32 in Finder, and the Editor's buttons. */
'use strict';
{
  const file = (id, name, now, where, options, size = 16) => add(id, { group: size === 32 ? 'finder' : 'files', name, now, where, size }, options);

  /* What tells the files apart. Rows are '#' in the color asked for. */
  const C = ['.####.', '##..##', '##....', '##....', '##....', '##..##', '.####.'];
  const H = ['##....', '##....', '#####.', '##..##', '##..##', '##..##', '##..##'];
  const BRACES = ['..##.##..', '.##...##.', '.##...##.', '##.....##', '.##...##.', '.##...##.', '..##.##..'];
  const ANGLES = ['...#.#...', '..##.##..', '.##...##.', '##.....##', '.##...##.', '..##.##..', '...#.#...'];
  const GLOBE = ['..#####..', '.#..#..#.', '#..#.#..#', '#########', '#..#.#..#', '#########', '#..#.#..#', '.#..#..#.', '..#####..'];
  const globe = (g, x, y, k, fill) => { if (fill) g.disc(x + 4.5, y + 4.5, 4.4, fill); return g.stamp(GLOBE, x, y, k); };
  /* A picture: the sun coming up at the left, and a hill */
  const scene = (g, x, y, w, h, r) => {
    g.rect(x, y, w, h, 's');
    sun(g, x, y, w, h - 1, r, 1, []);
    for (let i = 0; i < w; i++) {
      const up = Math.min(h - 2, Math.max(1, Math.round(h * 0.62 - Math.abs(i - w * 0.7))));
      g.rect(x + i, y + h - up, 1, up, 'b');
    }
    return g;
  };

  /* The five pages: each takes what to draw on it */
  const object = (draw) => (g) => draw(page(g, 2, 0, 12, 16, { lo: 'e' }));
  const round = (draw) => (g) => iso(g, 2, 0, 8, 2, 9, { front: draw(grid(8, 9).rect(0, 0, 8, 9, 'p')), side: 'd', top: 'w' });
  const blue = (draw) => (g) => draw(page(g, 2, 0, 12, 16, { face: 'b', flap: 's', lo: 'n' }));
  const inWindow = (k, draw) => (g) => { const c = windowAt(g, 0, 1, 16, 14, k, 2); draw(g, c); };

  file('folder', 'Folder', 'folder_16', 'File trees in the Editor and Finder', [
    ['Blue folder', (g) => folder(g, 0, 1, 16, 14, { tab: 7 })],
    ['Folder, standing', (g) => iso(g, 1, 0, 9, 3, 8, { front: (u, v) => (v > 4 && v < 7 && u > 0 && u < 4 ? 'o' : 'c'), side: 'd', top: (u, v) => (v === 1 ? 'k' : 'w') })],
    ['Folder on a tile', () => tile(16).rect(2, 3, 5, 3, 'c').rect(2, 5, 12, 8, 'c').rect(2, 6, 12, 1, 'e')],
    ['Open folder', inWindow('p', (g, c) => { for (const [i, j, k] of [[1, 1, 'b'], [5, 1, 'b'], [9, 1, 'b'], [1, 5, 'o'], [5, 5, 'b']]) g.rect(c.x + i, c.y + j, 2, 2, k); })],
    ['Folder outline', (g) => g.rect(0, 2, 7, 3, 'k').rect(0, 4, 16, 10, 'k').rect(2, 6, 12, 6, '.').rect(2, 10, 4, 2, 'o')],
  ]);

  file('file', 'Any other file', 'file_16', 'File trees: .sh, .o and the rest', [
    ['Blank page', object((g) => g)],
    ['Blank page', round((f) => f)],
    ['Blank page', blue((g) => g)],
    ['Empty window', inWindow('p', () => {})],
    ['Page outline', (g) => {
      g.rect(2, 0, 9, 16, 'k').rect(2, 3, 12, 13, 'k').rect(11, 1, 1, 3, 'k').rect(12, 2, 1, 2, 'k');
      return g.rect(4, 2, 4, 12, '.').rect(4, 7, 8, 7, '.').rect(4, 12, 2, 2, 'o');
    }],
  ]);

  file('cfile', 'C source', 'cfile_16', 'File trees: .c', [
    ['Page with a C', object((g) => g.stamp(C, 5, 6, 'b'))],
    ['Page with a C', round((f) => f.stamp(C, 1, 1, 'b'))],
    ['Braces', blue((g) => g.stamp(BRACES, 3, 6, 'c'))],
    ['Lines of code', inWindow('n', (g, c) => lines(g, c.x + 1, c.y + 1, [4], 's').rect(c.x + 3, c.y + 3, 7, 1, 'c').rect(c.x + 3, c.y + 5, 5, 1, 'o').rect(c.x + 1, c.y + 7, 1, 1, 's'))],
    ['C', (g) => g.arc(8, 8, 7.6, 3.2, 'k', 128, 412)],
  ]);

  file('hfile', 'C header', 'hfile_16', 'File trees: .h', [
    ['Page with an h', object((g) => g.stamp(H, 5, 6, 'k'))],
    ['Page with an h', round((f) => f.stamp(H, 1, 1, 'k'))],
    ['Angle brackets', blue((g) => g.stamp(ANGLES, 3, 6, 'c'))],
    ['Declarations', inWindow('n', (g, c) => { for (let i = 0; i < 3; i++) g.rect(c.x + 1, c.y + 1 + 2 * i + (i > 1 ? 1 : 0), 2, 1, 'o').rect(c.x + 4, c.y + 1 + 2 * i + (i > 1 ? 1 : 0), [6, 4, 7][i], 1, 't'); })],
    ['h', (g) => g.rect(2, 1, 3, 14, 'k').arc(8.5, 10.5, 4.6, 3, 'k', 270, 450).rect(10, 10, 3, 5, 'k')],
  ]);

  file('text', 'Text', 'text_16', 'File trees: .txt', [
    ['Page of text', object((g) => lines(g, 4, 6, [8, 6, 8, 4]))],
    ['Page of text', round((f) => lines(f, 1, 1, [6, 4, 6], 'T', 3))],
    ['Lines', blue((g) => lines(g, 4, 6, [8, 6, 8, 5], 'c'))],
    ['Text window', inWindow('p', (g, c) => lines(g, c.x + 1, c.y + 1, [9, 7, 10, 5], 'k'))],
    ['Lines', (g) => lines(g, 1, 1, [14, 10, 14], 'k', 4, 2).rect(1, 13, 7, 2, 'o')],
  ]);

  file('html', 'Web page', 'html_16', 'File trees: .htm and .html', [
    ['Page with a globe', object((g) => globe(g, 3, 5, 'b', 's'))],
    ['Page with a globe', round((f) => f.disc(4, 4.5, 3.2, 'b').rect(2, 3, 2, 2, 's').rect(5, 5, 1, 2, 's'))],
    ['Globe', blue((g) => globe(g, 3, 5, 'c'))],
    ['Web page', inWindow('p', (g, c) => { g.rect(c.x, c.y, c.w, 3, 's').rect(c.x + 1, c.y + 1, 5, 1, 'b'); lines(g, c.x + 1, c.y + 4, [5, 4], 'T').rect(c.x + 8, c.y + 4, 3, 3, 'o'); })],
    ['Globe', (g) => {
      g.disc(8, 8, 7.8, 'k').disc(8, 8, 5.9, 's');
      return g.where(8, 8, 'k', (x, y) => Math.hypot(x, y) < 6 && (Math.abs(y) < 1 || Math.abs(Math.hypot(x / 3.2, y / 6.4) - 1) < 0.24));
    }],
  ]);

  file('cfg', 'Settings', 'cfg_16', 'File trees: .cfg', [
    ['Page with a gear', object((g) => gear(g, 3, 5, 9, 'T', 'p'))],
    ['Page with a gear', round((f) => gear(f, 0, 1, 7, 'T', 'p'))],
    ['Gear', blue((g) => gear(g, 3, 5, 9, 'c', 'b'))],
    ['Sliders', inWindow('c', (g, c) => { [[3, 'b'], [8, 'b'], [2, 'o']].forEach(([x, k], i) => g.rect(c.x + 1, c.y + 1 + 3 * i, 10, 1, 'd').rect(c.x + x, c.y + 3 * i, 2, i > 1 ? 2 : 3, k)); })],
    ['Gear', (g) => { g.rect(6, 0, 4, 16, 'k').rect(0, 6, 16, 4, 'k').disc(8, 8, 6, 'k'); for (const [x, y] of [[2, 2], [11, 2], [2, 11], [11, 11]]) g.rect(x, y, 3, 3, 'k'); return g.disc(8, 8, 2.4, 'o'); }],
  ]);

  file('image', 'Picture', 'image_16', 'File trees: .bmp', [
    ['Page with a picture', object((g) => scene(g, 4, 6, 8, 7, 3.4))],
    ['Page with a picture', round((f) => scene(f, 1, 1, 6, 7, 3))],
    ['Hills', blue((g) => g.poly([[3, 14], [7, 8], [9, 11], [10.5, 9.5], [13, 14]], 'c').rect(4, 5, 2, 2, 'o'))],
    ['Picture window', inWindow('s', (g, c) => scene(g, c.x, c.y, c.w, c.h, 5))],
    ['Framed picture', (g) => { g.rect(0, 1, 16, 14, 'k').rect(2, 3, 12, 10, 'c').poly([[5, 13], [10, 6], [14, 11], [14, 13]], 'k').disc(5, 6, 1.6, 'o'); }],
  ]);

  /* ------------------------------------------------------------- Finder's, at 32 x 32 */

  const object32 = (draw) => (g) => draw(page(g, 4, 1, 24, 30, { fold: 7, lo: 'e' }));
  const round32 = (draw) => (g) => iso(g, 6, 0, 16, 3, 20, { front: draw(grid(16, 20).rect(0, 0, 16, 20, 'p')), side: (u) => (u % 2 ? 'e' : 'd'), top: 'w' });
  const blue32 = (draw) => (g) => { page(g, 4, 1, 24, 30, { face: 'b', flap: 's', lo: 'n', fold: 7 }); g.rect(5, 2, 15, 1, 's').rect(5, 2, 1, 28, 's'); draw(g); };
  const BRACES_BIG = ['...###..###...', '..###....###..', '..##......##..', '..##......##..', '..##......##..', '.###......###.', '##..........##', '.###......###.', '..##......##..', '..##......##..', '..##......##..', '..###....###..', '...###..###...'];

  file('folder_32', 'Folder', 'folder_32', 'Finder', [
    ['Blue folder', (g) => folder(g, 1, 4, 30, 25, { tab: 13, up: 4 })],
    ['Folder, standing', (g) => {
      const f = grid(19, 17).rect(0, 0, 19, 17, 'c').rect(2, 10, 8, 4, 'k').rect(3, 11, 6, 2, 'o');
      iso(g, 2, 0, 19, 7, 17, { front: f, side: 'd', top: (u, v) => (v < 1 || v > 5 ? 'e' : v % 2 ? 'w' : 'd') });
    }],
    ['Folder on a tile', () => tile(32).rect(6, 8, 9, 4, 'c').rect(6, 11, 20, 14, 'c').rect(6, 13, 20, 1, 'e').rect(6, 24, 20, 1, 'd')],
    ['Open folder', (g) => {
      const c = windowAt(g, 1, 2, 30, 28, 'p');
      for (let j = 0; j < 2; j++) for (let i = 0; i < 3; i++) if (i + j < 3) {
        const x = c.x + 2 + 8 * i, y = c.y + 2 + 9 * j, k = j && !i ? 'o' : 'b';
        g.rect(x, y, 3, 1, k).rect(x, y + 1, 6, 5, k);
      }
    }],
    ['Folder outline', (g) => g.rect(1, 4, 14, 6, 'k').rect(1, 8, 30, 20, 'k').rect(4, 7, 8, 1, '.').rect(4, 11, 24, 14, '.').rect(4, 20, 8, 5, 'o')],
  ], 32);

  file('text_32', 'Text', 'text_32', 'Finder: .txt', [
    ['Page of text', object32((g) => lines(g, 8, 6, [8], 'b').rect(8, 7, 8, 1, 'b') && lines(g, 8, 12, [16, 13, 16, 15, 10], 'T', 3))],
    ['Page of text', round32((f) => lines(f, 2, 2, [7], 'b', 3, 2) && lines(f, 2, 6, [12, 10, 12, 7], 'T', 3))],
    ['Lines', blue32((g) => lines(g, 9, 11, [14, 11, 14, 8], 'c', 4, 2))],
    ['Text window', (g) => { const c = windowAt(g, 1, 2, 30, 28, 'p'); lines(g, c.x + 2, c.y + 2, [10], 'b'); lines(g, c.x + 2, c.y + 5, [21, 18, 22, 20, 12], 'k', 3); g.rect(c.x + 15, c.y + 16, 2, 4, 'o'); }],
    ['Lines', (g) => lines(g, 3, 4, [26, 19, 26], 'k', 7, 4).rect(3, 25, 13, 4, 'o')],
  ], 32);

  file('cfile_32', 'C source', 'cfile_32', 'Finder: .c and .h', [
    ['Page with a C', object32((g) => g.arc(16, 18.5, 7.4, 3.4, 'b', 130, 410))],
    ['Page with a C', round32((f) => f.arc(8, 10, 6.4, 3, 'b', 130, 410))],
    ['Braces', blue32((g) => g.stamp(BRACES_BIG, 9, 12, 'c'))],
    ['Lines of code', (g) => {
      const c = windowAt(g, 1, 2, 30, 28, 'n');
      g.rect(c.x + 2, c.y + 2, 11, 1, 's').rect(c.x + 2, c.y + 5, 8, 1, 'c').rect(c.x + 11, c.y + 5, 6, 1, 's').rect(c.x + 5, c.y + 8, 12, 1, 'c').rect(c.x + 5, c.y + 11, 6, 1, 'o').rect(c.x + 12, c.y + 11, 8, 1, 'c').rect(c.x + 5, c.y + 14, 10, 1, 'c').rect(c.x + 2, c.y + 17, 1, 1, 's');
    }],
    ['C', (g) => g.arc(16, 16, 13.6, 5.4, 'k', 128, 412)],
  ], 32);

  file('bin_32', 'Any other file', 'bin_32', 'Finder: programs and the rest', [
    ['Window', (g) => { g.raised(1, 3, 30, 26).rect(3, 5, 26, 5, 'b').rect(3, 5, 26, 1, 's').rect(25, 6, 3, 3, 'c').box(3, 11, 26, 16, 'k', 'p').rect(4, 12, 24, 1, 'e').rect(4, 23, 6, 3, 'o'); }],
    ['Crate', (g) => {
      const slats = (face, gap) => (u, v) => (v % 6 === 5 ? gap : face);
      const f = (u, v) => (u < 2 || u > 12 ? 'e' : slats('c', 'k')(u, v));
      iso(g, 0, 0, 15, 15, 15, { front: f, side: (u, v) => (u < 2 || u > 12 ? 'T' : slats('d', 'k')(u, v)), top: (u, v) => (v % 5 === 4 ? 'k' : 'p') });
    }],
    ['Window', () => tile(32).rect(6, 7, 20, 18, 'c').rect(8, 12, 16, 11, 'b').rect(21, 9, 3, 2, 'b').rect(8, 20, 4, 3, 'o')],
    ['Working parts', (g) => { const c = windowAt(g, 1, 2, 30, 28, 'p'); gear(g, c.x + 5, c.y + 2, 17, 'b', 'p').rect(c.x + 1, c.y + 17, 4, 3, 'o'); }],
    ['Window', (g) => g.rect(1, 3, 30, 26, 'k').rect(4, 11, 24, 15, '.').rect(4, 6, 4, 2, 'o').rect(10, 6, 18, 2, 'c')],
  ], 32);

  /* ------------------------------------------------------------- the Editor's buttons */

  const button = (id, name, now, options, size = 16, where = "The Editor's toolbar") => add(id, { group: 'editor', name, now, where, size }, options);
  const plus = (g, x, y, n, t, k) => g.rect(x, y + (n - t) / 2, n, t, k).rect(x + (n - t) / 2, y, t, n, k);
  const Q = ['.####.', '##..##', '....##', '...##.', '..##..', '......', '..##..'];
  const QBIG = ['..######..', '.########.', '###....###', '.......###', '.....####.', '....####..', '....###...', '....###...'];

  button('new', 'New file', 'new_16', [
    ['Page and plus', (g) => { page(g, 3, 0, 12, 15, { lo: 'e' }); const s = plus(grid(16), 1, 7, 8, 2, 'o'); g.over(s.outline()); }],
    ['Page and plus', (g) => round((f) => plus(f, 1, 2, 5, 1, 'o').rect(1, 4, 5, 1, 'o'))(g)],
    ['Plus', blue((g) => plus(g, 4, 6, 8, 2, 'c'))],
    ['New window', inWindow('p', (g, c) => plus(g, c.x + 2, c.y, 8, 2, 'o'))],
    ['Outline and plus', (g) => { ICONS.find((i) => i.id === 'file').options.e.rows.forEach((row, y) => [...row].forEach((k, x) => g.set(x, y, k === 'o' ? '.' : k))); plus(g, 5, 8, 6, 2, 'o'); }],
  ]);

  button('save', 'Save', 'save_16', [
    ['Floppy disk', (g) => g.box(1, 1, 14, 14, 'k', 'b').set(14, 1, '.').rect(2, 2, 1, 12, 's').rect(4, 2, 8, 4, 't').rect(9, 2, 2, 3, 'n').rect(4, 8, 8, 6, 'p').rect(5, 10, 6, 1, 'T').rect(5, 12, 4, 1, 'o')],
    ['Floppy disk, standing', (g) => {
      const f = grid(9, 8).rect(0, 0, 9, 8, 'b').rect(2, 0, 5, 3, 't').rect(5, 0, 1, 2, 'n').rect(1, 4, 7, 4, 'p').rect(2, 6, 3, 1, 'o');
      iso(g, 1, 0, 9, 2, 8, { front: f, side: 'n', top: 's' }, { edge: 's' });
    }],
    ['Into the tray', () => tile(16).rect(7, 2, 2, 5, 'c').poly([[4, 6], [12, 6], [8, 10.5]], 'c').rect(2, 9, 2, 5, 'c').rect(12, 9, 2, 5, 'c').rect(2, 12, 12, 2, 'c')],
    ['Down to disk', inWindow('p', (g, c) => g.rect(c.x + 5, c.y, 2, 3, 'b').rect(c.x + 3, c.y + 3, 6, 1, 'b').rect(c.x + 4, c.y + 4, 4, 1, 'b').rect(c.x + 5, c.y + 5, 2, 1, 'b').rect(c.x + 1, c.y + 7, 10, 1, 'o'))],
    ['Floppy disk', (g) => g.rect(1, 1, 14, 14, 'k').set(14, 1, '.').rect(5, 1, 6, 4, '.').rect(8, 1, 2, 3, 'k').rect(4, 8, 8, 5, 'c').rect(4, 11, 8, 2, 'o')],
  ]);

  button('help_16', 'Help', 'help_16', [
    ['Manual', (g) => { g.box(2, 0, 12, 16, 'k', 'b', true).rect(3, 1, 1, 11, 's').rect(3, 12, 10, 1, 'k').rect(3, 13, 10, 2, 'p'); g.stamp(Q, 5, 3, 'c').rect(4, 13, 2, 3, 'o'); }],
    ['Book', (g) => round((f) => f.rect(0, 0, 8, 9, 'b').stamp(Q, 1, 1, 'c'))(g)],
    ['Lifebuoy', () => tile(16).disc(8, 8, 6.6, 'c').disc(8, 8, 2.8, 'b').where(8, 8, 'o', (x, y) => { const d = Math.hypot(x, y); return d <= 6.6 && d > 2.8 && Math.abs(Math.abs(x) - Math.abs(y)) < 1.5; })],
    ['Question and answer', inWindow('p', (g, c) => g.stamp(Q, c.x, c.y, 'b').rect(c.x + 7, c.y + 1, 4, 1, 'T').rect(c.x + 7, c.y + 3, 3, 1, 'T').rect(c.x + 7, c.y + 5, 4, 1, 'T'))],
    ['Question mark', (g) => g.stamp(QBIG, 3, 1).rect(7, 9, 3, 2, 'k').rect(7, 12, 3, 3, 'o')],
  ]);

  button('refresh', 'Refresh', 'refresh_7', [
    ['Round arrow', (g) => g.stamp(['..###.#', '.#...##', '#...###', '#......', '#.....#', '.#...#.', '..###..'], 0, 0)],
    ['Round arrow, orange head', (g) => g.stamp(['..bbb.o', '.b...oo', 'b...ooo', 'b......', 'b.....b', '.b...b.', '..bbb..'], 0, 0)],
    ['Two arrows', (g) => g.stamp(['..###.#', '.#...##', '....###', '.......', '###....', '##...#.', '#.###..'], 0, 0)],
    ['Square turn', (g) => g.stamp(['..#....', '.######', '..#...#', '#.....#', '#.....#', '#.....#', '#######'], 0, 0)],
    ['Bold arrow', (g) => g.stamp(['.###.#.', '##..##.', '##.###.', '##.....', '##...##', '.##.##.', '..###..'], 0, 0)],
  ], 7, "The Editor's file tree");
}
