# OgOs brand kit: to do

What the kit still needs before it can carry the whole rebrand, inside the OS as well as outside it. The outside is covered: the app icon, favicon, README banner, social card, badges, wallpaper and boot splash are done. Most of what's left is inside the OS.

- **Order:** most important first.
- **Each item** says what's wrong, where, what to do, and when it's done.
- **Decisions** are marked: those need the operator before anyone acts.
- **When an item is done,** its result goes into the guide, the tools or the assets, and the item comes out of this list.
- **What's not here:** the guide's "Outside the kit" lists what the kit leaves open on purpose, with defaults. Those items aren't repeated here.
- **Paths:** kit paths are relative to `brand/`; OS paths are from the repository's root.

## Inside the OS

### 1. The guide's OS colors are wrong

**Problem:** GUIDE.md's "In the OS itself" table rounds the palette to RGB332 as if each channel ran its full range. The OS's palette doesn't work that way. `vga_set_palette` (`drivers/vbe.c`) loads index `RRRGGGBB` with:
- red and green in steps of 32, up to 224;
- blue in steps of 64, up to 192;
- index 255 as white.

What the brand colors show as, at their nearest index:

| Color | Hex | Index | Shows as | The guide says |
|---|---|---|---|---|
| Desktop Blue | `#1F5F9E` | `0x2E` | `#206080`, a dull teal | `#246DAA` |
| Ink | `#0F1B2D` | `0x05` | `#002040` | `#002455` |
| Case Cream | `#EFEADB` | `0xFF` | `#FCFCFC` | `#FFDBFF`, at `0xFB` |
| Paper | `#F4F1E8` | `0xFF` | `#FCFCFC` | `#FFFFFF` |
| Sunrise Orange | `#FF6B2C` | `0xED` | `#E06040` | `#FF6D55` |
| Signal Red | `#E0452B` | `0xE9` | `#E04040` | `#DB4955` |
| Sky | `#8EC3EE` | `0x9B` | `#80C0C0` | — |

Orange and red come out nearly the same, so the sun's bands merge, and Desktop Blue turns teal. These values are computed from the code, not seen on screen.

**Proposed fix:** the OS writes its own palette, so it can show the brand colors exactly, to the 6 bits a channel the VGA DAC takes.
- **The entries:** overwrite each brand color's nearest `RRRGGGBB` entry with the exact color. Anything that asks for that RGB332 value gets a color within a step of it anyway.
- **Ink and Screen** share entry `0x05`: give one of them another entry, or let Screen draw as Ink.
- **Other apps:** check the apps that draw with nearby RGB332 values, like Finder, the Editor and the taskbar.
- **The guide:** rewrite "In the OS itself" as the list of entries, and update the "OS's own colors" item in "Outside the kit".

**Done when:** a QEMU screenshot (the `run-in-qemu` skill) shows each brand color within a DAC step of its hex, and the guide's table matches it.

### 2. The kit makes nothing the OS can load

**Problem:** the kit renders SVG and PNG. The OS reads 8-bit palette images in formats of its own, and neither wallpaper format suits pixel art at every resolution. This is from reading the code, not from trying it.
- **`.img` wallpapers** (`rootfs/imgs/`): loaded by `ws_set_background_file` (`graphics/windowserver.c`). They're 320 × 240, run-length encoded (`decode_run_length`), and stretched to the screen. That's a whole 2× at 640 × 480, but 3.2× at 1024 × 768, which breaks the pixel grid.
- **Raw `.bin` wallpapers:** loaded by `ws_raw_wallpaper`. They're exactly 640 × 480 bytes, whatever the screen's size.
- **Icons** (`rootfs/ico/*.ico`, which Finder loads) are a third format.

**To do:**
- **Settle the formats with the OS:** for example, a wallpaper loader that scales by whole numbers and centers the image, or one that takes an image per resolution.
- **Add an export to `tools/`** that writes them, mapping colors to item 1's palette entries.
- **Add catalog entries** for:
  - the wallpaper at 640 × 480 and 1024 × 768;
  - the boot splash;
  - the icons.

**Done when:** `npm run build` writes them, and the wallpaper shows in QEMU at both resolutions, matching its PNG.

### 3. There's no text-mode mark

**Problem:** several places draw in VGA text, with 16 colors and code page 437, and the kit has nothing for them:
- **The bootloader's menu:** `boot/bootloader.s`.
- **The text-mode shell's banner:** `kernel/kthreads/shell.c`.
- **The text-mode greeting:** in `kernel()`, `kernel/kernel.c`.
- **The shell's `about` command:** `kernel/cmds.c`, `RETROS_ASCII_ART_INFO`. It's an ASCII computer with the name on its screen, which the guide rules out.

**To do:**
- Draw the mark in code page 437: the monitor, the accent at the screen's bottom left, the screen otherwise empty.
- Draw the wordmark the same way.
- Map the palette to the 16 text colors.
- Add a "Text mode" section to the guide, and put the art in `assets/` as text files the OS can include.

**Done when:** the guide has the section, the art is in the kit, and it shows correctly in QEMU's text mode.

### 4. The OS's interface isn't covered

**Problem:** the kit doesn't cover the OS's own interface:
- window frames and title bars;
- the taskbar and the Start button;
- icons.

It makes one desktop icon; the file icons Finder shows (`rootfs/ico/`) and the apps have none. The desktop's default color is black (`background=0x0` in `rootfs/sysutil/default.cfg`), not Desktop Blue.

**Decision:** whether the kit covers the interface, or a separate design system does. Either way, say so in the guide's "Outside the kit".

**To do, at the least:** give the desktop's default color and the Start button's mark in the guide.

### 5. Where the brand lands in the OS

**Not a kit change:** this is the map for the fork. These are the places users see the name or the look:

| Where | What |
|---|---|
| `include/kernel.h` | `KERNEL_NAME` |
| `kernel/kthreads/login.c` | The welcome window's title and text |
| `kernel/kthreads/about.c` | The About window |
| `kernel/kthreads/shell.c` | `about_text`, and the text-mode banner |
| `kernel/kthreads/taskbar.c` | The Start menu's name, and the wallpapers it loads |
| `kernel/cmds.c` | The `about` command's ASCII art |
| `kernel/kernel.c` | The text-mode greeting |
| `boot/bootloader.s` | The bootloader's banners |
| `rootfs/imgs/` | The wallpapers, none of them the brand's |
| `rootfs/ico/` | The file icons |
| `rootfs/web/` | The pages the OS's web server serves |
| `rootfs/sysutil/default.cfg` | The desktop's color |

**Code names** are the fork's business, not the brand's: TinyCC's `TARGETOS_RetrOS`, `__RetrOS32MOCK`, and source comments.

## In the guide

### 6. The name in plain text

**Problem:** the guide spells the name in the pixel faces, in Jost and in OgOs Micro. It doesn't cover prose, code or URLs, or say how to pronounce the name.

**To do:** add rules to "The wordmark" or "Voice":
- **In running text:** OgOs.
- **In paths, URLs, package and file names, and identifiers:** `ogos`.
- **OGOS** only where the guide already allows it: patches and OgOs Micro.
- **Never as the name:** Ogos, OgOS, OG OS, or OGOS in prose.

**Decision:** the pronunciation. The name reads as OG OS, so the options are "oh-gee-oh-ess", "oh-gee-oss" or "og-oss".

### 7. Terms for using the marks

**Problem:** the "Powered by OgOs" badge invites other people to put the mark on their pages, but the kit says neither what anyone may do with its marks nor what license its assets are under.

**Decision:**
- a license for the kit's assets, which may or may not be the code's;
- what others may do with the marks: for example, use the badges as they are, but don't alter the mark or imply endorsement.

**To do:** state it in the README, in a "Licenses" section that takes in "Fonts and licenses".

## Housekeeping

### 8. One asset doesn't match the build

**Problem:** `assets/patch/round-patch.svg` is an optimized copy, not what `npm run build` writes. Every build rewrites it, so the README's "rebuilds are deterministic" doesn't hold.

**To do:** run `npm run build` and commit the rewritten file.

**Done when:** a build on a clean checkout leaves `git status` clean.

## Before going public

### 9. Check that the name is free

**Problem:** whether OgOs is free hasn't been checked: domains, a GitHub organization, package names, other projects and trademarks.

**To do:** search before the fork is announced. If the name isn't free, everything above waits on a new one.
