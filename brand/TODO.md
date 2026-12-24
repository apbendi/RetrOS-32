# OgOs brand kit: to do

What the kit still needs before it can carry the whole rebrand, inside the OS as well as outside it. The outside is covered: the app icon, favicon, README banner, social card, badges, wallpaper and boot splash are done. Most of what's left is inside the OS.

- **Order:** most important first.
- **Each item** says what's wrong, where, what to do, and when it's done.
- **Decisions** are marked: those need the operator before anyone acts.
- **When an item is done,** its result goes into the guide, the tools or the assets, and the item comes out of this list.
- **What's not here:** the guide's "Outside the kit" lists what the kit leaves open on purpose, with defaults. Those items aren't repeated here.
- **Paths:** kit paths are relative to `brand/`; OS paths are from the repository's root.

## Inside the OS

### 1. The OS's icons and logo aren't the brand's

**Problem:** the icons and the About window's logo are still RetrOS's, and the kit has nothing to replace them with. It makes one desktop icon, as SVG and PNG, and the OS reads only 8-bit BMPs in its own palette.
- **On the disk:** `rootfs/sysutil/icons/`, with the menus', Finder's and the Editor's icons, and `logo.bmp`, the About window's.
- **In the kernel:** `images/`, with the message boxes' icons, the computer on the login window and the mouse cursor.

**To do:**
- **Draw them** in the colors in the guide's "In the OS itself", at the sizes the OS uses: mostly 16 × 16 and 32 × 32, with the logo at 85 × 95.
- **Convert them:** `bin/bmptool import IN.bmp OUT.bmp` takes a 24- or 32-bit BMP, up to 256 pixels a side, and picks the palette's nearest colors.
- **Consider an export in `tools/`,** so `npm run build` writes the BMPs from the kit's masters.

**Done when:** a QEMU screenshot (the `run-in-qemu` skill) shows them in the menus, Finder, the Editor, About and the message boxes.

### 2. There's no text-mode mark

**Problem:** several places draw in VGA text, with 16 colors and code page 437, and the kit has nothing for them:
- **The bootloader's menu:** `boot/bootloader.s`. It has only about 150 bytes free, so any art there has to be tiny.
- **The text-mode shell's banner:** `kernel/kthreads/shell.c`.
- **The text-mode greeting:** in `kernel()`, `kernel/kernel.c`.
- **The shell's `about` command:** `kernel/cmds.c`, `RETROS_ASCII_ART_INFO`. It's an ASCII computer with the name on its screen, which the guide rules out.

**To do:**
- Draw the mark in code page 437: the monitor, the accent at the screen's bottom left, the screen otherwise empty.
- Draw the wordmark the same way.
- Map the palette to the 16 text colors.
- Add a "Text mode" section to the guide, and put the art in `assets/` as text files the OS can include.

**Done when:** the guide has the section, the art is in the kit, and it shows correctly in QEMU's text mode.

### 3. How much of the interface the kit covers

**Problem:** the OS's window frames, taskbar, menus and buttons use the brand's colors, and the guide lists which goes where. It says nothing else about the interface: shapes, spacing, icons or a mark for the Start button.

**Decision:** whether the kit covers the interface, or a separate design system does. Either way, say so in the guide's "Outside the kit".

**To do, at the least:** give the Start button's mark in the guide.

### 4. The OS has no wallpaper

**Problem:** the kit has a wallpaper, but the OS can't show one. The desktop is a plain color, Desktop Blue, and the old wallpaper code is gone.

**Decision:** whether OgOs should have a wallpaper, or plain Desktop Blue is the look.

**To do, if it should:** add a loader to the OS that keeps pixel art on its grid at any resolution, by scaling by whole numbers and centering, and export the wallpaper in the format it reads. The OS's BMP reader stops at 256 pixels a side.

### 5. Where the name lands in the OS

**Not a kit change:** this is the map for the fork. These are the places users see the name or the logo:

| Where | What |
|---|---|
| `include/kernel.h` | `KERNEL_NAME` |
| `kernel/kthreads/login.c` | The welcome window's title and text, and the virtual disk's label |
| `kernel/kthreads/about.c` | The About window, and the readme's text |
| `kernel/kthreads/shell.c` | `about_text`, and the text-mode banner |
| `kernel/kthreads/taskbar.c` | The RetrOS menu's name |
| `kernel/cmds.c` | The `about` command's ASCII art |
| `kernel/kernel.c` | The text-mode greeting |
| `boot/bootloader.s` | The bootloader's banners |
| `rootfs/sysutil/icons/logo.bmp` | The About window's logo |
| `rootfs/web/` | The pages the OS's web server serves |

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
