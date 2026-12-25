# OgOs brand guide

This guide is how OgOs looks, and why. It covers the idea, what it draws on and the principles behind it, the base identity, the color, the type and the voice, the motifs, and the themes built on them. It ends with how to make something new, a checklist for judging it, and what the kit leaves out.

It's written for anyone making something for OgOs, people and agents alike. [README.md](README.md) explains how to use the kit's files and tools, and how to change this guide. Where a rule's reason isn't obvious, it's given beside the rule.

![The horizontal lockup on Desktop Blue](assets/lockup/horizontal-on-blue.svg)

## The idea

OgOs is a 32-bit operating system for x86 PCs, real and virtual: an old PC brought back to life, or a virtual machine on a new one. Its identity is **the computer it runs on**: a cream monitor, sitting on the blue of a 90s desktop, with **the light coming up in the bottom-left corner**.

That light starts as the accent, a small block of orange in the screen's corner. Given room, it grows into a striped sun rising from the corner, so a computer coming on reads as a sunrise. The identity is warm, made by hand, and a little nostalgic, for an OS that's made to be used, not only looked at. It's never a parody of an old OS, and never a copy of one.

## What it draws on

- **RetrOS:** its monitor logo is the identity's initial inspiration.
- **90s desktops:** the blue a fresh desktop shows; 32 × 32 beveled icons; BeOS's bright isometric pixel icons.
- **Mission patches:** embroidered, flat colored, set in wide geometric capitals.
- **The early web:** 88 × 31 buttons, linked from page footers.
- **80s computer livery:** stripes that break into squares as they trail off.
- **The OS itself:** OgOs System, one of the faces, is the kernel's own 8 × 8 font (`lib/font8.c`).

## Principles

These run through everything below. They matter most where the rules run out: a new theme, a one-off, a piece nobody has made before.

- **Riff, don't reproduce.** Take from 90s computing, then change something that matters. Anything close to an existing logo, like Windows 95's, is out.
- **Every shape has a reason.** A geometric element is the computer, comes from it, or is the light. An abstract shape with no tie to the idea, like a decorative ring, doesn't belong.
- **Retro needs an idea.** A period look on its own, like a retro typeface or a row of colored squares, reads as generic. A piece should carry the identity's idea: the computer, and its light coming up.
- **Clean and well made.** Simple drawings, carefully finished, with a little detail that rewards a closer look, like the pixel shading and the sunrise on the desktop icon. Not busy, and never childish.
- **The mark stands on its own.** No interface chrome around it, no tiles or boxes behind it or its name, and no platform under it.

## The base

The base identity is **the mark on Desktop Blue**. Everything else is a variation on it. When there's no reason to do something else, use the base.

![The app icon](assets/mark/app-icon-128.png)

### The mark

The mark is the monitor, front on, drawn as pixel art.

![The mark's anatomy](assets/reference/anatomy.svg)

- **The accent is always at the bottom left of the screen,** the corner the sun rises from. It's part of the screen, a small block of Sunrise Orange in its corner, not a light on the case.
- **The screen is dark and empty.** It never spells the name, or part of it. The only things that appear on it are the accent, the sunrise, and in themes a scene (a sky, a planet).
- **It's drawn, not scaled down:** each size has a pixel master, made for that size.

| Master | Size | Use |
|---|---|---|
| `tile(32)`, [app-icon](assets/mark/app-icon.svg) | 32 × 32 | The app icon: the monitor on a beveled blue tile with an ink edge. Scale it by whole numbers: 64, 128 ... 1024. |
| `tile(16)`, [app-icon-small](assets/mark/app-icon-small.svg) | 16 × 16 | Favicons and 16-pixel spots. No edge or bevels, so the monitor stays big. |
| `lockupMonitor()`, [monitor](assets/mark/monitor.svg) | 20 × 22 | The monitor alone, for lockups and layouts. |
| `computer()`, [computer-sun](assets/mark/computer-sun.svg), [computer-accent](assets/mark/computer-accent.svg) | 32 × 32 | The desktop icon: beveled plastic, pixel shading, and the sunrise or the accent on the screen. |
| The badge's monitor | 19 × 21 | Inside the 88 × 31 badge. |

### The wordmark

The name is **OgOs**, set in OgOs Display: two-pixel strokes, with the corners cut by one pixel.

![The wordmark](assets/wordmark/wordmark-ink@8x.png)

- **Capitalization:** OgOs, a capital O at each end and a small g and s. Wherever the name is set in a pixel face, write it that way. The Mission Patch theme uses OGOS, in Jost capitals. OgOs Micro has only capitals, so its small print says OGOS too.
- **Color:** cream on Desktop Blue or ink; ink on paper and cream. For busy grounds, use cream with a one-pixel ink shadow: `wordmark-shadow`.

### Lockups

The mark and the name together. Each lockup sits on one pixel grid: the monitor, the name and the space between them are whole numbers of one pixel size.

| Lockup | Use |
|---|---|
| **Horizontal**, the primary ([on blue](assets/lockup/horizontal-on-blue.svg), [cream](assets/lockup/horizontal-cream.svg), [ink](assets/lockup/horizontal-ink.svg)) | Headers, title slides, the top of a page. The name is at twice the monitor's pixel size, so its capitals stand exactly as tall as the monitor. |
| **Stacked** ([cream](assets/lockup/stacked-cream.svg), [ink](assets/lockup/stacked-ink.svg)) | Square and tall spaces. |
| **Sunrise screen** ([svg](assets/lockup/sunrise-screen.svg)) | The hero lockup: a tall monitor whose whole screen is the sunrise, with the name once on the chin in OgOs Label. Splash screens, covers, stickers. |
| **Widescreen** ([svg](assets/lockup/widescreen.svg)) | Wide, short spaces like banners. The monitor stretches so the name fits on the screen. This is the one place the screen carries the name, and then nothing else says it. |
| **Desktop icon** ([svg](assets/lockup/desktop-icon.svg)) | The computer labeled as a desktop labels it, in OgOs System. Only on Desktop Blue, and with no pointer or selection box. |
| **Start button** ([svg](assets/lockup/start-button.svg)) | The sun beside the wordmark, one pixel to a pixel: the face of the OS's Start button. The one lockup without the monitor, because the screen it's on is the monitor. See "In the OS itself". |

**The name appears once.** No lockup puts it on the screen and below it as well.

**Clear space:** keep at least a quarter of the monitor's height clear on every side.

**Minimum sizes:**
- The horizontal lockup at 1 output pixel per pixel, 103 × 28.
- The app icon at 32 px; use `app-icon-small` at 16 to 31.
- The wordmark 14 px tall.
- The round patch 200 px across; below that, use `round-patch-icon`.

## Color

![The palette](assets/reference/palette.svg)

**The core colors:**

| Color | Hex | Role |
|---|---|---|
| Desktop Blue | `#1F5F9E` | The ground. Most of any piece. |
| Ink | `#0F1B2D` | Outlines; text on light grounds. |
| Case Cream | `#EFEADB` | The machine; text on blue. |
| Paper | `#F4F1E8` | The light ground. |
| Sunrise Orange | `#FF6B2C` | The accent; the sun's upper bands. |
| Signal Red | `#E0452B` | The sun's lower bands; small print on cream. |
| Screen | `#12243A` | A screen that's off. |

**Support colors:** Deep Blue and Light Blue (bevels and shadows on blue), Sky (secondary text on blue, a stripe), Steel and Dark Steel (the foot, quiet captions), White, Peach (a glint on the accent), Space (a patch's sky) and Charcoal (a ground to show objects like patches on). **Shading ramps** extend these for bevels and isometric faces in pixel art, and nothing else.

**Proportions:**
- Desktop Blue (or Paper, on light pieces) covers most of the area.
- Cream and ink carry the machine and the type.
- Orange and red are the light. They cover a small share of a piece, they sit where the light is (the accent, the sun, a planet at the lower left, a badge's stripes), and they're never a ground.

**Contrast, for text:**

| Text on ground | Ratio | Use |
|---|---|---|
| Cream on Desktop Blue | 5.5:1 | Any size. |
| White on Desktop Blue | 6.5:1 | Any size. |
| Sky on Desktop Blue | 3.5:1 | Large text only. |
| Ink on Paper or Cream | 15:1 | Any size. |
| Signal Red on Cream | 3.5:1 | Bold small print, like a badge's line. |
| Dark Steel on Paper | 2.9:1 | Captions that can be missed. |
| Orange on Desktop Blue | 2.3:1 | Never text. |
| Red on Desktop Blue | 1.6:1 | Never text. |

`tools/check.mjs` flags any color that isn't in the palette or a ramp.

## Type

![The typefaces](assets/reference/type.svg)

| Face | Grid | For |
|---|---|---|
| **OgOs Display** | 14 rows, caps 11 | The wordmark, headlines. |
| **OgOs Label** | 11 rows, caps 9 | Taglines, subheads, the badge's name, the sunrise screen's chin. |
| **OgOs Micro** | 3 × 5, capitals | Small print: a badge's line. |
| **OgOs System** | 8 × 8 | Labels, captions, interface text, the desktop icon's name: the OS's own voice. |
| **Jost** Bold and Medium | outlines | The Mission Patch theme, and nothing else. |

- **Pixel faces are the default.** Set them at whole pixel sizes. They're in `tools/lib/faces/`, and `pixelText()` sets them as SVG paths.
- **Jost** is for patches: capitals, Bold for the name, Medium for the mission line, tracked about 0.2 em (0.33 for the small line). The kit sets it as outlines (`jostText`, `jostArc`), so files don't depend on installed fonts. Its files and license are in `fonts/jost/`.
- **No other typefaces:** in particular, no squared techno faces like Saira, and no heavy grotesques or italics like Archivo Black Italic. A typeface joins the kit only with the operator's sign-off.
- **Long text,** like documentation or a website's body copy, is set in the reader's system UI font (see "Outside the kit").

## Voice

OgOs looks nostalgic and speaks plainly. The pictures carry the 90s, so the words say what pictures can't: OgOs is a real operating system, made to be used, on an old PC or in a virtual machine.

- **The tagline: The OG Operating System.** It spells out the name, since OgOs reads as OG OS. "OG" means the original, the real thing, a claim a new OS makes with a wink. Set it under or beside the wordmark, where the name is read and then explained. It's a reading of the name, not a second copy of it, so it doesn't break "the name appears once".
- **The descriptor: A 32-bit OS for real and virtual PCs.** What OgOs is, in plain words. Use it wherever a piece has to explain OgOs: link previews, the repository's README, listings. Under the tagline, shorten it to "32-bit, for real and virtual PCs", so "OS" isn't said twice.
- **A playful line: The Operating System for OGs.** For stickers, badges and merch, as a nod to people who grew up with 90s computers. It isn't the tagline, because it speaks only to them.
- **Capitals:** the tagline in title case, so OG and OS stand out. OG is always two capitals, and its plural is OGs.
- **Tone:** warm, plain and a little playful. Say what OgOs does, and let the work show it's real. Copy rarely needs "retro" or "nostalgic": the pictures already say it.
- **Words to avoid:** "hobby", "toy", "experimental" and "clone", and anything else that makes OgOs sound like a side project or a copy of another OS.

## The pixel grid

Most of OgOs is pixel art, and pixel art only looks right on its grid.

- **Scale pixel art by whole numbers.** 2x, 3x, 4x, never 1.5x. At sizes between, use a different master or leave space around the art.
- **No smoothing:** SVGs of pixel art set `shape-rendering="crispEdges"`, and PNGs are rendered at whole multiples.
- **One grid per composition.** Within a piece, every pixel size is a whole multiple of one base pixel: a monitor at 4 and a name at 8 can sit together, a monitor at 4 and a name at 5 can't.
- **Pixel art and vector art can share a page,** but not an object. Patches are vector; everything else is pixels.
- **The Racing Stripes theme is the exception:** it leans whole pixel drawings with a vector skew, at one fixed angle.

`tools/check.mjs` warns about pixel art at a scale that isn't whole.

## The sun

The accent, given room, becomes the sun. It's the identity's one big gesture.

![The sun](assets/sun/sun-dome@8x.png)

- **Construction:** a half-disc standing on a horizon, orange above and red below. Blank bands cut across it, closer together toward the horizon. Counted up from the horizon, the bands are rows 1, 2, 4, 7, 11, 16, the gap growing by one each time (`sunGaps`).
- **Placement:** it always rises from the bottom edge, at the left: the bottom-left corner of a screen, of a layout, or of a patch's sky. Its center can sit on the corner or a little in.
- **One per piece.** It's the focal point. Two would compete.
- **On patches** it becomes a planet or sun at the lower left, drawn smooth: a planet with an orange rim (the monitor patch), or an orange sun over a planet's limb (the round patch).

The sun appears on the sunrise screen, the desktop icon, the desk set, both patches, the wallpaper, the social card and the OS's Start button. `sun()` draws it in any box.

## Playing with the shape

The monitor can change shape and still be the mark, as long as its parts stay recognizable: the outline, the cream case, the dark screen, the light at the bottom left, the foot.

- **Stretch** the frame wider or taller, keeping its parts' sizes: the widescreen and sunrise screen lockups. Never scale it unevenly; build it at the new proportions with `frame()`.
- **Tilt** it forward, at the theme's one angle of −12°: Racing Stripes.
- **Turn** it three-quarters, in the round: Isometric.
- **Borrow its outline** for something that isn't a computer: the monitor patch is cut to the frame's shape.
- **Put it somewhere:** on a tile (the app icon), in a badge's well, on a patch, on a desktop.

## Themes

The base, and four themes on it. The major themes are fully worked out and can carry a whole piece; the minor ones are smaller gestures. None of them is a fence: "Making a new theme" says how to add more.

### Major: Isometric

The monitor, and the whole desk set, in the round: 2:1 pixel isometric like a 90s icon, cream plastic lit from the upper left.

![The desk set](assets/isometric/desk-set-on-blue@4x.png)

- **Pieces:**
  - `isoMonitorRows()`, `deskSetRows()` and `drawIso()`.
  - Assets in [`assets/isometric/`](assets/isometric/).
  - `isoScene()` and `box()` for drawing new objects in the same style.
- **Grounds:** Desktop Blue or Paper, with a flat floor shadow in Deep Blue (on blue) or the cream ramp (on paper). No platforms or tiles under objects.
- **Type:** the pixel faces. On blue, the name is cream with its ink shadow.
- **The light:** the sunrise or the accent on the screen. The desk set's computer case also has a power light at its bottom left.
- **Example:** [`examples/iso-hero.mjs`](examples/iso-hero.mjs).

### Major: Mission Patch

Embroidered patches: the brand as something a crew would wear.

![The patches](examples/sticker-sheet.png)

- **Pieces:** `monitorPatch()`, `roundPatch()` and `roundPatchIcon()`; assets in [`assets/patch/`](assets/patch/).
- **Construction:**
  - A cream merrowed edge, a Desktop Blue field and a Space sky.
  - One light at the lower left: a planet or the sun.
  - A few cream stars, one orbit at most.
  - Flat thread colors and one line weight.
- **Type:** Jost, in capitals: the name in Bold, tracked wide; a mission line in Medium. MISSION 32 is the canonical line, and a release or event can have its own ([`examples/release-patch.mjs`](examples/release-patch.mjs)).
- **Grounds:** the masters are flat, for printing and embroidery. To show a patch as an object, put it on Charcoal or Paper with a soft shadow (`shadow: true`).
- **Avoid:** cartoon stars, twill textures, orbits through the screen, more than one light.

### Minor: Web Badge

The 88 × 31 button of the early web.

![Badges](examples/badge-wall@2x.png)

- **Pieces:** `badgeRows()` and `badge()`, or `node tools/make.mjs badge ...`; assets in [`assets/badge/`](assets/badge/).
- **Construction:** the monitor on a beveled blue well, a red and an orange stripe, and a cream panel with the name in OgOs Label and a line in OgOs Micro, in red. The line goes above or below the name.
- **Size:** use badges at 1x, where they're crisp, or at whole multiples. Text that doesn't fit the panel is refused.

### Minor: Racing Stripes

The monitor leaning into speed, trailing four stripes in cream, orange, red and sky that break into squares.

![Racing](assets/stripes/racing.svg)

- **Pieces:** `racing()`, `stripes()` and `leanAbout()`; assets in [`assets/stripes/`](assets/stripes/).
- **Rules:**
  - One angle, −12°.
  - The name in OgOs Display, cream with its ink shadow, leaning with the monitor.
  - Every stripe ends in the same run of squares. The gaps widen evenly, and none are missing.
  - On Desktop Blue.

### Making a new theme

The themes above are examples of what the identity can do, not a list of what it may. A new theme, or a one-off riff, is on brand if it keeps **the anchors**:

1. **The monitor,** or a shape that's clearly a homage to it, as the monitor patch is.
2. **The palette,** with Desktop Blue present, or a reason it isn't (patches are shown on Charcoal).
3. **The light at the bottom left:** the accent, the sun, or a planet.
4. **The kit's type:** the pixel faces, or Jost capitals for anything patch-like.

Everything else can move: the material (pixels, thread, enamel, print), the projection (front, tilted, isometric), the context (a badge, a patch, a desktop, a boot screen, a box), the scale and the density.

To add one:
1. Make two or three options as compositions (see README, "Making something new").
2. Check them against the anchors and the checklist below.
3. Show them to the operator.
4. Work what they decide into this guide. The `ogos-brand-update` skill does this.
5. If it's a keeper, add it here as a minor theme, with its pieces in `tools/lib/` and its assets in `tools/catalog.mjs`.

Some starting points: a floppy-disk label, an enamel pin, a BIOS-style boot screen, a blueprint of the monitor, cross-stitch.

## Do and don't

![Do and don't](assets/reference/donts.svg)

**Don't:**
- **Move the light** anywhere but the bottom left.
- **Spell the name on the screen** and again below it. The name appears once.
- **Put letters on colored tiles.**
- **Add a pointer, a dotted focus ring or a selection box,** or frame the name in a bordered box. The icon stands on its own.
- **Leave gaps in a pattern that should repeat,** like a trail with squares missing. Irregular gaps read as mistakes.
- **Stretch or squash** the mark. Rebuild it at the new proportions instead.
- **Scale pixel art by fractions.**
- **Use typefaces outside the kit,** like Saira or Archivo.
- **Put the monitor on a platform** in isometric scenes.
- **Put a single letter on the screen,** like an O in the middle of the monitor, as an icon.
- **Make patches childish:** cartoon stars, twill, bright outlines.
- **Copy an existing logo,** even loosely, like Windows 95's.

## Checklist

Use this to judge any piece, your own or someone else's. The `ogos-brand-review` skill walks through it.

1. **The mark:** is the monitor there, intact, or clearly homaged? Is it drawn from a master or with `frame()`, not stretched?
2. **The light:** is it at the bottom left, and is there only one sun?
3. **The name:** does it appear once, spelled OgOs (or OGOS in a patch, or in Micro)?
4. **Color:** is every color in the palette (`tools/check.mjs`)? Is Desktop Blue, or the theme's ground, the main ground? Are orange and red only light?
5. **Type:** is it from the kit, and is the text outlined, not live? Is Jost used only in patches?
6. **The grid:** is the pixel art at whole-number scales, on one base pixel?
7. **The theme:** is it one theme, or the base, with no theme's details mixed into another's?
8. **The don'ts:** is the piece clear of everything on the list above?
9. **Legibility:** does everything read at the size it'll be used? Is the small master used below the minimum sizes?
10. **Clear space:** is there room around the lockup, with nothing crowding the mark?
11. **The principles:** is it a riff rather than a copy? Does every shape have a reason? Is it clean, not busy?
12. **The words:** are the tagline and descriptor as "Voice" gives them, and is the copy clear of the words to avoid?

## In the OS itself

The OS draws in 256 colors, each an entry in a palette it loads itself. The brand's colors have entries of their own, so they show as they should: each channel is within 2 of its hex, as close as the hardware's 6 bits a channel get. Paper is the exception: its red is 3 over, because the nearest values look green.

| Color | Hex | Entry | Shows as | Name in the code | Used for |
|---|---|---|---|---|---|
| Desktop Blue | `#1F5F9E` | 248 | `#205D9E` | `COLOR_DESKTOP_BLUE` | The desktop, the panic screen, Graph's line |
| Ink | `#0F1B2D` | 249 | `#101C2D` | `COLOR_INK` | Text and outlines, the shutdown screen |
| Case Cream | `#EFEADB` | 250 | `#EFEBDB` | `COLOR_CASE_CREAM`, `COLOR_FACE` | Window frames, the taskbar, menus, buttons; the Terminal's text |
| Paper | `#F4F1E8` | 251 | `#F7F3E7` | `COLOR_PAPER` | What a window shows: the Editor's text, Finder's files, the Clock's face |
| Sunrise Orange | `#FF6B2C` | 252 | `#FF692D` | `COLOR_SUNRISE_ORANGE` | The shutdown screen's text; the sun, in images |
| Signal Red | `#E0452B` | 253 | `#DF452D` | `COLOR_SIGNAL_RED` | One small thing at a time: the Clock's second hand, a calculator's C, the panic screen's heading; the sun, in images |
| Screen | `#12243A` | 254 | `#102439` | `COLOR_SCREEN` | The Terminal's background |
| Sky | `#8EC3EE` | 245 | `#8EC2EF` | `COLOR_SKY`, `COLOR_SELECTION` | Behind selected text and files |
| Steel | `#9DB0C6` | 243 | `#9EAEC6` | `COLOR_STEEL` | The monitor's foot, in images |
| Dark Steel | `#7A8FA8` | 244 | `#798EAA` | `COLOR_STEEL_DARK` | The line above the foot, in images |
| Cream, a step darker | `#E2D7BC` | 246 | `#E3D7BA` | `COLOR_FACE_TRACK` | A scroll bar's track, a calculator's operator keys |
| Cream, darker still | `#B3A482` | 247 | `#B2A682` | `COLOR_FACE_SHADOW` | Shadows and quiet lines on cream |

- **The Start button** is a raised Case Cream button with the `start-button` lockup on its face. The sun rises from the face's bottom left corner, against its edges, and is nearly as tall as the face. The name is in ink. While the menu is open the button is pressed in, and the lockup moves a pixel down and right with the face. The button itself stays cream: the orange and red are the sun's. It's a working button, so "Do and don't"'s rule against framing the name in a box doesn't apply to it.
- **Quiet text on cream,** like an inactive window's title, is entry 163, `COLOR_FACE_TEXT_QUIET`. It's a warm gray from the standard palette, `#716951`, not one of the brand's.
- **Signal Red on Desktop Blue** is as hard to read here as anywhere. The panic screen's heading sits on a Case Cream band for that reason.
- **Exceptions, on purpose:** the Editor's code colors and error messages, and System Information's green usage bars, use the standard palette.
- **The other support colors,** like Deep Blue and Light Blue, have no entry. An image that uses one gets the palette's nearest color, which can be well off, so draw the OS's images in the colors above or check them on screen.
- **Where it's defined:** the entries are in `lib/palette.c` and the names in `include/colors.h`, from the repository's root. "Colors" in the root `AGENTS.md` says what else has to change with an entry.

## Outside the kit

The kit doesn't settle these. Where a piece needs one, use the default given here, and raise it with the operator when it matters.

- **A face for long text,** like documentation or a website's body copy: use the reader's system UI font.
- **The OS's icons:** draw them in the colors in "In the OS itself", and check them on screen.
- **Embroidery:** the patches are drawn in the palette, with no thread colors. Match threads to the palette with whoever makes them.
