/*
 * The desktop: the OS's own windows, with the picked icons drawn where the OS draws them. The Start menu is drawn as
 * taskbar.c draws it, with 24 x 24 icons, and with Breakout and Help, which aren't in it yet.
 */
'use strict';
{
  const canvas = $('#mock'), c = canvas.getContext('2d'), W = canvas.width, H = canvas.height, BAR = 32;
  const K = Object.fromEntries(Object.entries(COLORS).map(([k, { hex }]) => [k, hex]));

  const MENU = [
    ['Terminal', 'terminal'], ['Finder', 'finder'], ['SysInfo', 'sysinfo'], ['Editor', 'editor'], ['Cube', 'cube'], ['Colors', 'colors'], ['Clock', 'clock'], ['Calc', 'calc'],
    ['Users', 'program'], ['Wolfstein', 'wolfenstein'], ['Breakout', 'breakout'], ['Help', 'help', true], ['About', 'about'], ['Reboot', 'reboot', true], ['Shutdown', 'shutdown'],
  ];
  const SCENES = {
    Everyday: [['info', 548, 12], ['warning', 756, 124], ['error', 548, 236], ['finder', 172, 12], ['editor', 260, 376]],
    'System Information': [['memory', 172, 24], ['net', 492, 24], ['devices', 172, 334], ['display', 492, 334]],
    'Just the menu': [],
  };
  const picture = (name) => { const image = new Image(); image.src = `mock/${name}.png`; image.onload = () => draw(); return image; };
  const pictures = Object.fromEntries([...Object.keys(WINDOWS), 'taskbar'].map((name) => [name, picture(name)]));

  let windows = [], menuOpen = true, mouse = null, drag = null, zoom = 1, row = 24;

  const rect = (x, y, w, h, k) => { c.fillStyle = K[k]; c.fillRect(x, y, w, h); };
  function text(x, y, string, k) {
    c.fillStyle = K[k];
    [...string].forEach((char, n) => {
      const glyph = FONT[char.charCodeAt(0) - 32];
      for (let j = 0; j < 8; j++) for (let i = 0; i < 8; i++) if ((parseInt(glyph.slice(2 * j, 2 * j + 2), 16) >> i) & 1) c.fillRect(x + 8 * n + i, y + j, 1, 1);
    });
  }

  /* Where the menu's items are, with taskbar.c's dividers. Its rows are 24 high; row can be more, to see the icons with space around them. */
  function menuSlots() {
    const height = 8 + row * MENU.length + 6 * MENU.filter((item) => item[2]).length, top = H - BAR - height;
    let y = top + 4;
    const items = MENU.map(([name, id, divided]) => { if (divided) y += 6; y += row; return { name, id, divided, y: y - row }; });
    return { top, height, items };
  }

  /* Every icon on screen, front to back: { id, x, y, w, h } */
  function slots() {
    const out = [];
    if (menuOpen) for (const { id, y } of menuSlots().items) out.push({ id, x: 8, y: y + (row - 24) / 2, w: 24, h: 24, owner: 'menu' });
    for (const win of [...windows].reverse()) for (const [id, x, y, w, h] of WINDOWS[win.name].slots) out.push({ id, x: win.x + x, y: win.y + y, w, h, owner: win });
    return out;
  }
  const windowAtPoint = (x, y) => [...windows].reverse().find((win) => { const [w, h] = WINDOWS[win.name].size; return x >= win.x && y >= win.y && x < win.x + w && y < win.y + h; });
  const inMenu = (x, y) => menuOpen && x >= 4 && x < 156 && y >= menuSlots().top && y < H - BAR;
  function slotAt(x, y) {
    const owner = inMenu(x, y) ? 'menu' : windowAtPoint(x, y);
    return owner && slots().find((s) => s.owner === owner && x >= s.x && y >= s.y && x < s.x + s.w && y < s.y + s.h);
  }

  function icon(id, x, y, w, h) {
    const set = picks[id], image = set === 'now' ? old[id] : art(id, set);
    if (!image) return;
    const iw = image.naturalWidth || image.width, ih = image.naturalHeight || image.height;
    c.drawImage(image, x + ((w - iw) >> 1), y + ((h - ih) >> 1));
  }

  function draw() {
    rect(0, 0, W, H, 'b');
    for (const win of windows) {
      c.drawImage(pictures[win.name], win.x, win.y);
      for (const [id, x, y, w, h] of WINDOWS[win.name].slots) icon(id, win.x + x, win.y + y, w, h);
    }
    c.drawImage(pictures.taskbar, 0, H - BAR);
    if (menuOpen) {
      const { top, height, items } = menuSlots();
      rect(4, top, 152, height, 'c'); rect(4, top + 1, 152, 1, 'w'); rect(154, top + 1, 1, height - 1, 'd');
      rect(4, top, 1, height, 'k'); rect(155, top, 1, height, 'k'); rect(4, top, 152, 1, 'k');
      for (const { name, id, divided, y } of items) {
        if (divided) { rect(8, y - 4, 144, 1, 'd'); rect(8, y - 3, 144, 1, 'w'); }
        rect(8, y, 144, 1, 'w'); rect(8, y, 1, row, 'w'); rect(8, y + row - 1, 144, 1, 'd'); rect(151, y, 1, row, 'd');
        icon(id, 8, y + (row - 24) / 2, 24, 24);
        text(36, y + (row - 8) / 2, name, 'k');
      }
    }
    if (mouse) {
      const over = !drag && slotAt(mouse.x, mouse.y);
      if (over) { c.strokeStyle = K.o; c.lineWidth = 2; c.strokeRect(over.x - 1, over.y - 1, over.w + 2, over.h + 2); }
      /* The tip is a pixel in and two down (vbe.h) */
      icon('cursor', mouse.x - 1, mouse.y - 2, 16, 21);
    }
  }

  /* ----------------------------------------------------------- the mouse */

  const at = (event) => { const box = canvas.getBoundingClientRect(); return { x: Math.floor(((event.clientX - box.left) * W) / box.width), y: Math.floor(((event.clientY - box.top) * H) / box.height) }; };
  canvas.onpointermove = (event) => {
    mouse = at(event);
    if (drag) {
      const [w, h] = WINDOWS[drag.win.name].size;
      drag.win.x = Math.max(0, Math.min(W - w, mouse.x - drag.x));
      drag.win.y = Math.max(0, Math.min(H - BAR - h, mouse.y - drag.y));
    }
    draw();
  };
  canvas.onpointerleave = () => { mouse = null; draw(); };
  canvas.onpointerdown = (event) => {
    mouse = at(event);
    const { x, y } = mouse, slot = slotAt(x, y);
    closePicker();
    if (slot) return openPicker(slot);
    if (y >= H - BAR) {
      if (x < 92) menuOpen = !menuOpen;
    } else if (!inMenu(x, y)) {
      const win = windowAtPoint(x, y);
      if (win) {
        windows = [...windows.filter((other) => other !== win), win];
        if (y < win.y + 20) { drag = { win, x: x - win.x, y: y - win.y }; canvas.setPointerCapture(event.pointerId); }
      }
    }
    draw();
  };
  canvas.onpointerup = canvas.onpointercancel = () => { drag = null; draw(); };

  /* ----------------------------------------------------------- the picker */

  const picker = $('#picker');
  function closePicker() { picker.hidden = true; }
  function openPicker({ id, x, y, w }) {
    const { name, options } = byId[id];
    const choices = LETTERS.concat(old[id] ? 'now' : []).map((set) => {
      const button = el('button', { type: 'button', title: set === 'now' ? 'The icon there now' : options[set].name, onclick: () => { pick({ [id]: set }); openPicker({ id, x, y, w }); } });
      button.append(show(id, set, byId[id].w <= 8 ? 5 : byId[id].w > 24 ? 1 : 2), label(set));
      button.setAttribute('aria-pressed', picks[id] === set);
      return button;
    });
    picker.replaceChildren(el('h3', { textContent: name }), el('div', { className: 'choices' }, ...choices));
    picker.hidden = false;
    const width = canvas.clientWidth, height = canvas.clientHeight, scale = width / W;
    let left = (x + w + 10) * scale;
    if (left + picker.offsetWidth > width) left = x * scale - picker.offsetWidth - 10;
    picker.style.left = `${Math.max(0, left)}px`;
    picker.style.top = `${Math.max(0, Math.min(height - picker.offsetHeight - 4, y * scale - 30))}px`;
  }
  addEventListener('keydown', (event) => { if (event.key === 'Escape') closePicker(); });

  /* ----------------------------------------------------------- the bar above it */

  function choice(parent, names, start, use) {
    for (const name of names) {
      const button = el('button', { type: 'button', textContent: name });
      button.onclick = () => {
        for (const other of parent.querySelectorAll('button')) other.setAttribute('aria-pressed', other === button);
        closePicker();
        use(name);
        draw();
      };
      button.setAttribute('aria-pressed', name === start);
      parent.append(button);
    }
    use(start);
  }
  choice($('#scenes'), Object.keys(SCENES), 'Everyday', (name) => { windows = SCENES[name].map(([win, x, y]) => ({ name: win, x, y })); });
  choice($('#rows'), ['24 px', '28 px'], '24 px', (name) => { row = parseInt(name, 10); });
  choice($('#zoom'), ['1×', '2×'], '1×', (name) => {
    zoom = parseInt(name, 10);
    /* The border is outside the picture, so its pixels stay whole */
    Object.assign($('#screen').style, { width: `${W * zoom + 2}px`, height: `${H * zoom + 2}px` });
  });
  /* Puts the picture on a whole pixel of the page, so each of its own shows as one */
  function settle() {
    const screen = $('#screen');
    screen.style.margin = '0';
    const box = screen.getBoundingClientRect(), up = (n) => Math.ceil(n) - n;
    screen.style.margin = `${up(box.top + scrollY)}px 0 0 ${up(box.left + scrollX)}px`;
  }
  addEventListener('resize', settle);
  addEventListener('hashchange', settle);
  setButtons($('#desktop-all'), ICONS, true);
  watchers.push(draw);
  Promise.all(loading).then(() => { settle(); draw(); });
}
