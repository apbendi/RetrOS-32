# Icon options

Five options for each icon in the OS, to choose from. Nothing here is used by the OS or by the kit's build.

**Open [index.html](index.html)** in a browser. It works straight from disk.
- **Choose:** every icon's five options, enlarged and at real size, beside the icon there now.
- **Desktop:** the picks in the OS's own windows. Click an icon there to change it.
- **Side by side:** the picks, and each set whole, on Case Cream, Paper and Desktop Blue.
- **Copy my picks** gives the picks as text. The browser remembers them.

## The sets

The options are lettered by set, one design idea each, so a whole set matches and any mix shares its colors and outlines. The pointer and the refresh arrow are too small for that: their options are just five drawings.

| Set | Idea |
|---|---|
| A Object | The thing itself, front on: beveled plastic and paper |
| B Isometric | In the round, as the guide's Isometric theme |
| C Tile | One plain symbol in cream on Desktop Blue |
| D Window | A small OgOs window, showing what the program or file holds |
| E Pictogram | Bold Ink strokes and one touch of orange |

## What's here

| Path | What's there |
|---|---|
| `art/` | The drawings, as code: `lib.js` has the colors, shapes and shared parts, and `apps.js`, `files.js` and `system.js` the icons |
| `png/` | Every option at its real size, named `<icon>-<set>.png`. Written by `export.mjs` |
| `current/` | The icons in the OS now, for comparison |
| `mock/` | The desktop: windows captured from the OS in QEMU with their icons taken out (the crash and error boxes are the Shutdown box with other text), where each icon goes, and `mock.js`, which draws it |
| `site.js`, `style.css` | The page |
| `export.mjs` | Checks the drawings and writes `png/`: `node icon-options/export.mjs`. The page doesn't need it |

- **Colors:** only ones with entries in the OS's palette (`lib/palette.c` at the repository's root), at the values the OS shows, so they convert exactly.
- **Sizes:** the ones the OS uses, except the Start menu's, which are 24 × 24 rather than 16 × 16. Using those means changing the icon size in `kernel/kthreads/taskbar.c`.
