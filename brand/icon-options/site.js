/* The page: the picks, and the views that show and change them. mock/mock.js draws the desktop. */
'use strict';

const GROUPS = [
  ['apps', 'Start menu programs', '24 × 24, a step up from the 16 × 16 there now, to suit the taller rows.'],
  ['files', 'Files and folders', "16 × 16, in the Editor's and Finder's file trees."],
  ['finder', "Finder's files", '32 × 32, in its main pane. Best picked to match the ones above.'],
  ['editor', "The Editor's buttons", '16 × 16 on the toolbar, and 7 × 7 above the file tree.'],
  ['sysinfo', 'System Information', '32 × 32 pictures on its tabs, and 16 × 16 in its device list.'],
  ['dialogs', 'Message boxes', '32 × 32, built into the kernel.'],
  ['system', 'Pointer and placeholder', 'Built into the kernel too.'],
];
const GROUNDS = { cream: ['Case Cream', '#EFEBDB'], paper: ['Paper', '#F7F3E7'], blue: ['Desktop Blue', '#205D9E'] };
const LETTERS = Object.keys(SETS);
const label = (set) => (set === 'now' ? 'Current' : `${set.toUpperCase()} ${SETS[set].name}`);
const byId = Object.fromEntries(ICONS.map((icon) => [icon.id, icon]));
const $ = (selector) => document.querySelector(selector);

function el(tag, props = {}, ...children) {
  const node = document.createElement(tag);
  for (const [k, v] of Object.entries(props)) if (k in node) node[k] = v; else node.setAttribute(k, v);
  node.append(...children);
  return node;
}

/* ------------------------------------------------------------- the picks: an icon's id to a set's letter, or 'now' */

const STORE = 'ogos-icon-picks';
const picks = Object.fromEntries(ICONS.map((icon) => [icon.id, 'a']));
try {
  for (const [id, set] of Object.entries(JSON.parse(localStorage.getItem(STORE)) || {})) if (byId[id] && (set === 'now' || SETS[set])) picks[id] = set;
} catch { /* Starts from set A when nothing can be read */ }

const watchers = [];
function pick(changes) {
  Object.assign(picks, changes);
  try { localStorage.setItem(STORE, JSON.stringify(picks)); } catch { /* Kept only while the page is open */ }
  watchers.forEach((update) => update());
}
const pickAll = (set, icons = ICONS) => pick(Object.fromEntries(icons.map((icon) => [icon.id, set])));

/* ------------------------------------------------------------- drawing icons */

/* An option as a canvas at its real size, made once */
const made = new Map();
function art(id, set) {
  const key = `${id} ${set}`;
  if (!made.has(key)) {
    const { w, h, options } = byId[id], canvas = el('canvas', { width: w, height: h }), c = canvas.getContext('2d');
    options[set].rows.forEach((row, y) => [...row].forEach((k, x) => {
      if (k === '.') return;
      c.fillStyle = COLORS[k].hex;
      c.fillRect(x, y, 1, 1);
    }));
    made.set(key, canvas);
  }
  return made.get(key);
}
/* The icons there now, from current/. Breakout has none. */
const old = {};
const loading = [];
for (const icon of ICONS) {
  if (!icon.now) continue;
  old[icon.id] = el('img', { src: `current/${icon.now}.png`, alt: '' });
  loading.push(old[icon.id].decode().catch(() => {}));
}

/* A copy to put in the page, scale times its size */
function show(id, set, scale = 1) {
  const icon = byId[id], source = set === 'now' ? old[id] : art(id, set);
  if (!source) return el('span', { textContent: 'None' });
  const w = source.naturalWidth || source.width || icon.w, h = source.naturalHeight || source.height || icon.h;
  const copy = set === 'now' ? el('img', { src: source.src, alt: '', className: 'old' }) : el('canvas', { width: w, height: h });
  if (set !== 'now') copy.getContext('2d').drawImage(source, 0, 0);
  copy.style.width = `${w * scale}px`;
  copy.style.height = `${h * scale}px`;
  copy.setAttribute('aria-hidden', 'true');
  return copy;
}

/* ------------------------------------------------------------- Choose */

function setButtons(parent, icons, withNow) {
  const buttons = [...(withNow ? ['now'] : []), ...LETTERS].map((set) => {
    const button = el('button', { type: 'button', textContent: label(set), onclick: () => pickAll(set, icons) });
    watchers.push(() => button.setAttribute('aria-pressed', icons.every((icon) => picks[icon.id] === set)));
    return button;
  });
  parent.append(...buttons);
}

function buildChoose() {
  setButtons($('#all'), ICONS);
  for (const [key, [name, color]] of Object.entries(GROUNDS)) {
    const button = el('button', { type: 'button', textContent: name });
    button.onclick = () => {
      document.documentElement.style.setProperty('--ground', color);
      for (const other of $('#ground').querySelectorAll('button')) other.setAttribute('aria-pressed', other === button);
    };
    button.setAttribute('aria-pressed', key === 'cream');
    $('#ground').append(button);
  }
  for (const [set, { note }] of Object.entries(SETS)) $('#legend').append(el('div', {}, el('dt', { textContent: label(set) }), el('dd', { textContent: note })));

  for (const [group, name, note] of GROUPS) {
    const icons = ICONS.filter((icon) => icon.group === group), buttons = el('div', { className: 'group' }, el('span', { textContent: 'Use for all of these' }));
    setButtons(buttons, icons);
    $('#icons').append(el('div', { className: 'section' }, el('h2', { textContent: name }), buttons, el('p', { textContent: note })));
    for (const icon of icons) $('#icons').append(row(icon));
  }
}

function row(icon) {
  const zoom = Math.floor(98 / Math.max(icon.w, icon.h)), wasZoom = icon.now ? 2 : 1;
  const now = el('div', { className: 'now' }, show(icon.id, 'now', wasZoom), icon.now ? 'Now, doubled' : 'now');
  const set = el('fieldset', {}, el('legend', {}, el('h3', { textContent: icon.name }), el('small', { textContent: icon.where }), now));
  for (const letter of LETTERS) {
    const input = el('input', { type: 'radio', name: icon.id, value: letter, onchange: () => pick({ [icon.id]: letter }) });
    watchers.push(() => { input.checked = picks[icon.id] === letter; });
    set.append(el('label', { className: 'option' }, input,
      el('span', { className: 'well' }, show(icon.id, letter, zoom), show(icon.id, letter)),
      el('span', { className: 'caption' }, el('b', { textContent: letter.toUpperCase() }), icon.options[letter].name)));
  }
  return set;
}

/* ------------------------------------------------------------- Side by side */

function buildPanels() {
  const panel = (title, note, setOf) => {
    const grounds = el('div', { className: 'grounds' });
    for (const [, color] of Object.values(GROUNDS)) {
      const sheet = el('div', { className: 'sheet' });
      sheet.style.background = color;
      sheet.append(...ICONS.map((icon) => show(icon.id, setOf(icon))), el('div', { className: 'double' }, ...ICONS.map((icon) => show(icon.id, setOf(icon), 2))));
      grounds.append(sheet);
    }
    return el('div', { className: 'panel' }, el('h2', { textContent: title }, el('small', { textContent: note })), grounds);
  };
  $('#panels').replaceChildren(
    panel('My picks', '', (icon) => (picks[icon.id] === 'now' && !icon.now ? 'a' : picks[icon.id])),
    ...LETTERS.map((set) => panel(label(set), SETS[set].note, () => set)),
  );
}

/* ------------------------------------------------------------- the picks as text */

function picksText() {
  const lines = ['OgOs icon picks', ''];
  for (const [group, name] of GROUPS) {
    lines.push(name);
    for (const icon of ICONS.filter((i) => i.group === group)) {
      const set = picks[icon.id];
      lines.push(`  ${icon.id}: ${set === 'now' ? 'keep the current one' : `${set.toUpperCase()} (${icon.options[set].name})`}`);
    }
  }
  return lines.join('\n');
}
$('#copy').onclick = async () => {
  const text = $('#picks textarea');
  text.value = picksText();
  $('#picks').showModal();
  text.select();
  let done = false;
  try { await navigator.clipboard.writeText(text.value); done = true; } catch { done = document.execCommand('copy'); }
  $('#copied').textContent = done ? 'Copied. Paste it into your next message.' : 'Copy this, and paste it into your next message.';
};

/* ------------------------------------------------------------- the views */

const VIEWS = ['choose', 'desktop', 'sets'];
function go() {
  const view = VIEWS.includes(location.hash.slice(1)) ? location.hash.slice(1) : 'choose';
  for (const id of VIEWS) document.getElementById(`view-${id}`).hidden = id !== view;
  for (const link of document.querySelectorAll('nav a')) {
    if (link.hash === `#${view}`) link.setAttribute('aria-current', 'page'); else link.removeAttribute('aria-current');
  }
  if (view === 'sets') buildPanels();
  scrollTo(0, 0);
}
addEventListener('hashchange', go);

Promise.all(loading).then(() => {
  buildChoose();
  watchers.forEach((update) => update());
  go();
});
