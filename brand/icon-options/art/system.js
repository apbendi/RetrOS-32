/* System Information's pictures, the message boxes' and the kernel's own. */
'use strict';
{
  const pic = (group, id, name, now, where, size, options) => add(id, { group, name, now, where, size }, options);

  /* ------------------------------------------------------------- System Information, 32 x 32 */

  pic('sysinfo', 'computer', 'Computer', 'computer_icon', 'Memory tab, and the login window', 32, [
    ["The kit's desktop icon", (g) => {
      /* computer('accent') in brand/tools/lib/mark.mjs */
      g.rect(2, 1, 28, 29, 'k').rect(3, 2, 26, 27, 'c').rect(3, 2, 25, 1, 'w').rect(3, 2, 1, 26, 'w').rect(28, 3, 1, 26, 'd').rect(4, 28, 25, 1, 'd');
      g.rect(5, 4, 22, 15, 'k').rect(6, 5, 21, 14, 'n').rect(6, 5, 21, 1, 'k').rect(6, 5, 1, 14, 'k').rect(7, 17, 4, 2, 'o').rect(5, 19, 22, 1, 'w');
      return g.rect(18, 22, 8, 1, 'k').rect(18, 23, 8, 1, 'w').rect(3, 25, 25, 3, 't').rect(3, 25, 25, 1, 'T').rect(28, 25, 1, 4, 'T');
    }],
    ['Desk set', (g) => {
      const base = grid(18, 5).rect(0, 0, 18, 5, 'c').rect(1, 2, 2, 2, 'o').rect(9, 1, 7, 1, 'k');
      iso(g, 0, 10, 18, 12, 5, { front: base, side: 'd', top: 'p' });
      const f = grid(13, 12).rect(0, 0, 13, 12, 'c').rect(1, 1, 11, 8, 'n').rect(1, 7, 3, 2, 'o');
      iso(g, 5, -1, 13, 7, 12, { front: f, side: 'd', top: 'p' });
    }],
    ['App icon', () => monitor(tile(32), 6, 5, 20, 22, { screenH: 10, slot: 6 })],
    ['Sunrise', (g) => { const c = windowAt(g, 1, 2, 30, 28, 'n'); sun(g, c.x, c.y, c.w, c.h, 15.5, 7, [1, 3, 6, 10]); }],
    ['Monitor', (g) => g.rect(2, 2, 28, 21, 'k').rect(5, 5, 22, 15, 'c').rect(5, 16, 7, 4, 'o').rect(12, 23, 8, 4, 'k').rect(7, 26, 18, 4, 'k')],
  ]);

  pic('sysinfo', 'network_32', 'Network', 'wlan_32', 'Network tab', 32, [
    ['Two computers', (g) => {
      g.path([[6, 18], [6, 28], [17, 28]], 'k', 2);
      monitor(g, 0, 1, 17, 18, { screenH: 8, foot: 3, accent: [3, 2] });
      monitor(g, 15, 13, 17, 18, { screenH: 8, foot: 3, accent: [3, 2] });
    }],
    ['Two computers, in the round', (g) => {
      const f = () => grid(10, 9).rect(0, 0, 10, 9, 'c').rect(1, 1, 8, 5, 'n').rect(1, 5, 2, 1, 'o');
      g.path([[5, 12], [5, 23], [16, 23]], 'k', 2);
      iso(g, 0, -1, 10, 5, 9, { front: f(), side: 'd', top: 'p' });
      iso(g, 15, 12, 10, 5, 9, { front: f(), side: 'd', top: 'p' });
    }],
    ['Linked points', () => tile(32).line(15, 9, 8, 22, 's', 2).line(15, 9, 22, 22, 's', 2).line(9, 22, 22, 22, 's', 2).disc(16, 9.5, 4.2, 'c').disc(23, 22.5, 4.2, 'c').disc(9, 22.5, 4.2, 'o')],
    ['Traffic', (g) => {
      const c = windowAt(g, 1, 2, 30, 28, 'p'), y = c.y + 3;
      g.poly([[c.x + 3, y + 6], [c.x + 8, y], [c.x + 13, y + 6]], 'b').rect(c.x + 6, y + 6, 4, 9, 'b');
      g.poly([[c.x + 14, y + 9], [c.x + 19, y + 15], [c.x + 24, y + 9]], 'o').rect(c.x + 17, y, 4, 9, 'o');
    }],
    ['Network plug', (g) => {
      g.rect(6, 2, 20, 15, 'k').rect(9, 17, 14, 4, 'k').rect(13, 21, 6, 9, 'k').rect(8, 4, 16, 7, 'c');
      for (let i = 0; i < 4; i++) g.rect(9 + 4 * i, 4, 2, 6, 'o');
    }],
  ]);

  pic('sysinfo', 'screen_32', 'Display', 'screen_32', 'Display tab', 32, [
    ['Test picture', (g) => {
      g.raised(1, 1, 30, 23).box(4, 4, 24, 16, 'k', 'n');
      ['w', 's', 't', 'b', 'T', 'n', 'e', 'd', 'e', 'c', 'w'].forEach((k, i) => g.rect(5 + 2 * i, 5, 2, 10, k));
      g.rect(5, 15, 22, 4, 'n').rect(5, 16, 5, 3, 'o').rect(12, 24, 8, 3, 'k').rect(13, 23, 6, 4, 't').rect(7, 27, 18, 4, 'k').rect(8, 28, 16, 2, 'c').rect(8, 28, 16, 1, 'w');
    }],
    ['Monitor, in the round', (g) => {
      const f = grid(18, 17).rect(0, 0, 18, 17, 'c').rect(2, 2, 14, 9, 'n').rect(2, 9, 4, 2, 'o').rect(10, 12, 6, 1, 'k').rect(0, 14, 18, 3, 't').rect(0, 14, 18, 1, 'T');
      iso(g, 2, 0, 18, 8, 17, { front: f, side: (u, v) => (v > 13 ? 'T' : u > 2 && u < 7 && v > 3 && v < 11 && v % 2 ? 'k' : 'd'), top: 'p' });
    }],
    ['Screen size', () => {
      const g = tile(32).rect(4, 6, 24, 17, 'c').rect(6, 8, 20, 13, 'b').rect(13, 23, 6, 2, 'c').rect(9, 25, 14, 2, 'c');
      return g.line(11, 17, 19, 10, 'c', 2).rect(16, 10, 5, 2, 'c').rect(19, 10, 2, 5, 'c').rect(10, 14, 2, 5, 'o').rect(10, 17, 5, 2, 'o');
    }],
    ['Colors on screen', (g) => {
      const c = windowAt(g, 1, 2, 30, 28, 'k'), M = ['kwptTs', 'bnkcde', 'oorrbs', 'tTwpce'];
      M.forEach((row, j) => [...row].forEach((k, i) => g.rect(c.x + 1 + 4 * i, c.y + 1 + 5 * j, 4, 4, k)));
    }],
    ['Wide monitor', (g) => {
      g.rect(1, 4, 30, 19, 'k').rect(4, 7, 24, 13, 'c').rect(8, 26, 16, 3, 'k').rect(14, 23, 4, 3, 'k');
      for (const [x, y, k] of [[6, 9, 'k'], [22, 9, 'k'], [6, 14, 'o'], [22, 14, 'k']]) g.rect(x, y + (y > 9 ? 2 : 0), 4, 2, k).rect(x + (x > 9 ? 2 : 0), y, 2, 4, k);
    }],
  ]);

  /* ------------------------------------------------------------- System Information's device list, 16 x 16 */

  const inWindow = (k, draw) => (g) => { const c = windowAt(g, 0, 1, 16, 14, k, 2); draw(g, c); };

  pic('sysinfo', 'bridge', 'Bridge', 'menu_16', 'Device list', 16, [
    ['Chip on a bus', (g) => {
      for (let i = 0; i < 3; i++) g.rect(0, 5 + 3 * i, 16, 1, 'T');
      return g.box(3, 2, 10, 12, 'k', 'n').rect(4, 3, 8, 1, 'b').rect(5, 11, 2, 1, 'o');
    }],
    ['Two blocks', (g) => {
      iso(g, 0, 0, 4, 4, 5, { front: 'b', side: 'n', top: 's' }, { edge: 's' });
      g.line(5, 9, 9, 11, 'o', 2);
      iso(g, 6, 5, 4, 4, 5, { front: 'c', side: 'd', top: 'w' });
    }],
    ['Joined squares', () => tile(16).rect(2, 2, 5, 5, 'c').rect(9, 9, 5, 5, 'c').rect(4, 7, 2, 5, 's').rect(4, 10, 5, 2, 's')],
    ['Diagram', inWindow('p', (g, c) => g.rect(c.x + 1, c.y + 1, 3, 3, 'b').rect(c.x + 8, c.y + 1, 3, 3, 'b').rect(c.x + 4, c.y + 2, 4, 1, 'k').rect(c.x + 5, c.y + 3, 1, 2, 'k').rect(c.x + 4, c.y + 5, 3, 3, 'o'))],
    ['Bridge', (g) => g.rect(0, 5, 16, 9, 'k').rect(0, 3, 16, 1, 'o').disc(4.5, 14, 3.2, '.').disc(11.5, 14, 3.2, '.').rect(1, 14, 7, 1, '.')],
  ]);

  pic('sysinfo', 'network', 'Network card', 'wlan_16', 'Device list', 16, [
    ['Network socket', (g) => {
      g.raised(1, 1, 14, 14).rect(4, 4, 8, 6, 'k').rect(6, 10, 4, 2, 'k');
      for (let i = 0; i < 4; i++) g.rect(4 + 2 * i + (i > 1 ? 1 : 0), 4, 1, 3, 'd');
      return g.rect(3, 12, 2, 1, 'o');
    }],
    ['Network socket, in the round', (g) => iso(g, 1, 0, 9, 3, 8, { front: grid(9, 8).rect(0, 0, 9, 8, 'c').rect(1, 1, 7, 4, 'k').rect(3, 5, 3, 1, 'k').rect(1, 6, 2, 1, 'o'), side: 'd', top: 'p' })],
    ['Linked points', () => tile(16).line(7, 4, 3, 11, 's').line(8, 4, 12, 11, 's').line(4, 11, 11, 11, 's').rect(6, 2, 4, 4, 'c').rect(11, 10, 4, 4, 'c').rect(1, 10, 4, 4, 'o')],
    ['Traffic', inWindow('p', (g, c) => g.stamp(['..b...ooo.', '.bbb..ooo.', 'bbbbb.ooo.', '.bbb.ooooo', '.bbb..ooo.', '.bbb...o..'], c.x + 1, c.y + 1))],
    ['Both ways', (g) => g.poly([[0, 5], [6, 0], [6, 10]], 'k').rect(6, 3, 9, 4, 'k').poly([[16, 11], [10, 6], [10, 16]], 'o').rect(1, 9, 9, 4, 'o').rect(6, 7, 4, 2, '.').rect(4, 8, 6, 1, '.')],
  ]);

  pic('sysinfo', 'device', 'Any other device', 'desktop_16', 'Device list', 16, [
    ['Expansion card', (g) => g.box(2, 3, 14, 9, 'k', 'b').rect(3, 4, 12, 1, 's').rect(1, 1, 2, 14, 'k').rect(1, 2, 1, 12, 't').rect(5, 6, 4, 4, 'k').rect(10, 6, 4, 1, 't').rect(10, 8, 4, 1, 't').rect(5, 12, 9, 2, 'd').rect(9, 12, 1, 2, '.')],
    ['Chip', (g) => {
      for (let i = 0; i < 3; i++) g.rect(2 + 2 * i, 10 + i, 1, 4, 't').rect(9 + 2 * i, 12 - i, 1, 4, 't');
      iso(g, 0, 2, 7, 7, 3, { front: 'n', side: 'k', top: (u, v) => (u === 1 && v === 5 ? 'o' : 'T') }, { edge: 't' });
    }],
    ['Chip', () => {
      const g = tile(16);
      for (let i = 0; i < 3; i++) g.rect(4 + 3 * i, 1, 2, 14, 's').rect(1, 4 + 3 * i, 14, 2, 's');
      return g.rect(3, 3, 10, 10, 'c').rect(5, 5, 6, 6, 'b').rect(5, 9, 2, 2, 'o');
    }],
    ['Working parts', inWindow('p', (g, c) => gear(g, c.x + 3, c.y, 7, 'b', 'p').rect(c.x, c.y + 6, 2, 2, 'o'))],
    ['Chip', (g) => {
      for (let i = 0; i < 3; i++) g.rect(3 + 4 * i, 0, 2, 16, 'k').rect(0, 3 + 4 * i, 16, 2, 'k');
      return g.rect(2, 2, 12, 12, 'k').rect(5, 8, 3, 3, 'o');
    }],
  ]);

  /* ------------------------------------------------------------- the message boxes, 32 x 32 */

  /* An i, 6 wide and 16 high, or an exclamation mark, 4 wide and 16 high */
  const letterI = (g, x, y, k, dot = k) => g.rect(x + 1, y, 4, 4, dot).rect(x, y + 6, 5, 2, k).rect(x + 1, y + 6, 4, 9, k).rect(x, y + 14, 6, 2, k);
  const bang = (g, x, y, k, dot = k, h = 9) => g.rect(x, y, 4, h - 2, k).rect(x + 1, y + h - 2, 2, 2, k).rect(x, y + h + 2, 4, 3, dot);
  const triangle = (g, top, bottom, half, k) => {
    for (let y = top; y <= bottom; y++) { const w = Math.round(1 + ((half - 1) * (y - top)) / (bottom - top)); g.rect(16 - w, y, 2 * w, 1, k); }
    return g;
  };
  const cross = (g, x, y, n, t, k) => { for (let i = 0; i <= n - t; i++) g.rect(x + i, y + i, t, t, k).rect(x + n - t - i, y + i, t, t, k); return g; };

  pic('dialogs', 'info', 'Information', 'info_32', 'Message boxes: Reboot, Shutdown', 32, [
    ['Speech bubble', (g) => {
      const s = grid(32).oval(16, 13, 14.4, 11.6, 'p').poly([[8, 21], [7, 30], [17, 23]], 'p');
      s.where(16, 13, 'e', (x, y) => Math.hypot(x / 14.4, y / 11.6) <= 1 && Math.hypot((x + 1.5) / 14, (y + 1.6) / 11.2) > 1);
      return letterI(g.over(s.outline()), 13, 5, 'b');
    }],
    ['Sign', (g) => iso(g, 3, 0, 16, 6, 19, { front: letterI(grid(16, 19).rect(0, 0, 16, 19, 'p'), 5, 2, 'b', 'o'), side: 'd', top: 'w' })],
    ['Bright idea', () => {
      const g = tile(32).disc(16, 13, 8.4, 'c').rect(12, 19, 8, 4, 'c').rect(12, 23, 8, 1, 'b').rect(12, 24, 8, 2, 't').rect(14, 26, 4, 2, 't');
      return g.path([[13, 13], [15, 15], [17, 13], [19, 15]], 'o', 1).path([[13, 14], [15, 16], [17, 14], [19, 16]], 'o', 1).rect(13, 16, 1, 5, 'o').rect(19, 16, 1, 5, 'o');
    }],
    ['Note', (g) => { const c = windowAt(g, 1, 2, 30, 28, 'p'); letterI(g, c.x + 2, c.y + 2, 'b', 'o'); lines(g, c.x + 11, c.y + 4, [13, 10, 13, 7], 'T', 4); }],
    ['Information', (g) => letterI(g.disc(16, 16, 15.4, 'k').disc(16, 16, 12, 'p'), 13, 8, 'k', 'o')],
  ]);

  pic('dialogs', 'warning', 'Warning', 'warning_32', 'Message boxes: a crash, no disk', 32, [
    ['Road sign', (g) => {
      triangle(g, 1, 29, 16, 'k'); triangle(g, 4, 28, 14, 'o'); triangle(g, 9, 26, 10, 'c');
      return bang(g, 14, 12, 'k', 'k', 8);
    }],
    ['Traffic cone', (g) => {
      iso(g, 1, 12, 14, 14, 3, { front: 'b', side: 'n', top: 's' }, { edge: 's' });
      const s = grid(32);
      for (let y = 2; y < 24; y++) { const w = 1.5 + (y - 2) * 0.31; for (let x = Math.ceil(16 - w); x < 16 + w; x++) s.set(x, y + Math.round(1.4 * (1 - ((x + 0.5 - 16) / w) ** 2) * (w / 8)), (y > 8 && y < 13) || (y > 17 && y < 21) ? (x > 16 + w * 0.3 ? 'e' : 'w') : x > 16 + w * 0.3 ? 'r' : 'o'); }
      g.over(s.outline());
    }],
    ['Warning sign', () => { const g = triangle(tile(32), 5, 26, 12, 'c'); return bang(g, 14, 11, 'b', 'o', 9); }],
    ['Something to see', (g) => { const c = windowAt(g, 1, 2, 30, 28, 'p'); g.rect(c.x, c.y, 9, c.h, 'o'); bang(g, c.x + 2, c.y + 3, 'k', 'k', 11); lines(g, c.x + 12, c.y + 4, [12, 9, 12, 6], 'T', 4); }],
    ['Warning', (g) => { triangle(g, 1, 30, 16, 'k'); triangle(g, 8, 26, 10, 'p'); return bang(g, 14, 12, 'o', 'o', 8); }],
  ]);

  pic('dialogs', 'error', 'Error', 'error_32', "Message boxes: a program that can't start", 32, [
    ['Red button', (g) => cross(g.disc(16, 16, 15.4, 'k').disc(16, 16, 14.4, 'r').where(16, 16, 'o', (x, y) => Math.hypot(x, y) <= 14.4 && Math.hypot(x - 1.4, y - 1.4) > 13.8), 9, 9, 14, 4, 'c')],
    ['Stop block', (g) => iso(g, 3, 0, 16, 6, 19, { front: cross(grid(16, 19).rect(0, 0, 16, 19, 'c').rect(1, 2, 14, 15, 'r'), 3, 4, 10, 3, 'c'), side: 'd', top: 'p' })],
    ['No entry', () => tile(32).disc(16, 16, 11.4, 'c').rect(9, 14, 14, 4, 'b')],
    ['Broken window', (g) => {
      const c = windowAt(g, 1, 2, 30, 28, 'p');
      cross(g, c.x + 7, c.y + 4, 12, 3, 'r');
      const crack = [[23, 1], [20, 8], [25, 14], [21, 21], [24, 30]];
      const cut = grid(32).path(crack.map(([x, y]) => [x - 1, y]), 'k', 1).path(crack.map(([x, y]) => [x + 2, y]), 'k', 1);
      g.over(cut).path(crack, '.', 1).path(crack.map(([x, y]) => [x + 1, y]), '.', 1).rect(18, 0, 10, 2, '.').rect(18, 30, 10, 2, '.');
    }],
    ['Cross', (g) => cross(g, 3, 3, 26, 7, 'r')],
  ]);

  /* ------------------------------------------------------------- the kernel's own */

  /* The pointer's shape: '#' its edge, 'w' its inside. Its tip is at (1, 2), VESA_CURSOR_HOTSPOT_X and _Y. */
  const ARROW = [
    '................',
    '................',
    '.#..............',
    '.##.............',
    '.#w#............',
    '.#ww#...........',
    '.#www#..........',
    '.#wwww#.........',
    '.#wwwww#........',
    '.#wwwwww#.......',
    '.#wwwwwww#......',
    '.#wwwwwwww#.....',
    '.#wwwwwwwww#....',
    '.#wwwwww#####...',
    '.#www#ww#.......',
    '.#ww##ww#.......',
    '.#w#..#ww#......',
    '.##...#ww#......',
    '.#.....#ww#.....',
    '.......#ww#.....',
    '........##......',
  ];
  const arrow = (g, edge, fill) => g.stamp(ARROW.map((row) => row.replace(/#/g, edge).replace(/w/g, fill)), 0, 0);

  pic('system', 'cursor', 'Pointer', 'cursor', 'The mouse', [16, 21], [
    ['White arrow', (g) => { arrow(g, 'k', 'w'); for (let y = 2; y < 21; y++) { let last = -1; for (let x = 0; x < 16; x++) if (g.get(x, y) === 'w') last = x; if (last > 2) g.set(last, y, 'd'); } }],
    ['Raised arrow', (g) => { arrow(g, 'k', 'c'); const s = grid(16, 21).over(g); for (let y = 0; y < 21; y++) for (let x = 0; x < 16; x++) if (g.get(x, y) === '.' && (s.get(x - 1, y - 1) !== '.')) g.set(x, y, 'n'); g.rect(2, 5, 1, 10, 'w'); }],
    ['Blue arrow', (g) => arrow(g, 'k', 'b').rect(2, 5, 1, 10, 's')],
    ['Arrow with a light', (g) => { arrow(g, 'k', 'w'); for (let y = 13; y < 21; y++) for (let x = 0; x < 16; x++) if (g.get(x, y) === 'w' && (x > 5 || y > 15)) g.set(x, y, 'o'); }],
    ['Ink arrow', (g) => arrow(g, 'w', 'k')],
  ]);

  pic('system', 'missing', 'Missing picture', 'missing_image', "In place of an icon that can't be read", 16, [
    ['Torn page', (g) => {
      page(g, 2, 0, 12, 16, { lo: null });
      [0, 1, 2, 1, 0, 1, 2, 3, 2, 1, 0, 1].forEach((d, i) => g.rect(2 + i, 9 + d, 1, 7, '.').set(2 + i, 8 + d, 'k'));
    }],
    ['Empty box', (g) => iso(g, 0, 1, 7, 7, 6, { front: 'c', side: 'd', top: (u, v) => (u < 1 || v < 1 || u > 5 || v > 5 ? 'p' : 'k') })],
    ['Empty place', () => { const g = tile(16); for (let i = 0; i < 4; i++) g.rect(2 + 3 * i + (i > 1 ? 1 : 0), 2, 2, 1, 'c').rect(2 + 3 * i + (i > 1 ? 1 : 0), 13, 2, 1, 'c').rect(2, 2 + 3 * i + (i > 1 ? 1 : 0), 1, 2, 'c').rect(13, 2 + 3 * i + (i > 1 ? 1 : 0), 1, 2, 'c'); return g.rect(7, 7, 2, 2, 'o'); }],
    ['Window with a cross', inWindow('p', (g, c) => cross(g, c.x + 3, c.y + 1, 6, 2, 'r'))],
    ['Frame with a cross', (g) => cross(g.rect(0, 0, 16, 16, 'k').rect(2, 2, 12, 12, 'c'), 4, 4, 8, 2, 'o')],
  ]);
}
