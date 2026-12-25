# Notes for agents working on RetrOS-32

RetrOS-32 is a 32-bit x86 hobby OS: kernel, window server, drivers, networking, a FAT file system on FatFs, C/C++ userspace apps, and TinyCC, a C compiler that runs on RetrOS, with a standard C library built from musl. This file covers how to build, run, check and debug it, and the parts of the codebase that have been easy to get wrong.

This repo is a fork, `apbendi/RetrOS-32`, of `joexbayer/RetrOS-32`. Work happens on the `development` branch, and issues are tracked on the fork (`gh issue list --repo apbendi/RetrOS-32`).

`.claude/skills/` has step-by-step procedures for recurring tasks:
- `debug-kernel-panic`: working out a crash from the serial log.
- `check-change`: checking a change without booting. Its `check.sh` runs the clang check described below.
- `file-issue`: this fork's issue format and the `gh` steps.
- `run-in-qemu`: booting RetrOS-32 in QEMU without a display and driving it, once the human says you may: shell commands, clicks, screenshots, the serial log and lldb. Its `qctl.py` does the work.
- `test-filesystem`: checking the file system code against mtools and `fsck.fat` on disk images, without booting.
- `test-c`: running C programs on RetrOS in QEMU and comparing their output with the same programs on Linux, for the C library, TinyCC and the kernel under them. It runs TinyCC's own test suite too.

## Layout

| Path | What's there |
|---|---|
| `kernel/` | Kernel core: scheduler, PCBs, memory (`kmem.c`, `vmem.c`, `memory.c`), interrupts (`arch/`, `irs_entry.s`), syscalls, symbols (`ksyms.c`), the terminal (`terminal.c`), the clipboard (`clipboard.c`) |
| `kernel/kthreads/` | Kernel threads with windows: `shell`, `taskbar` (Start menu), `kclock`, `sysinf`, `about`, … |
| `graphics/` | Window server (`windowserver.c`), window manager (`windowmanager.c`), windows (`window.c`), drawing (`gfxlib.c`), the gfx syscall (`api.c`) |
| `drivers/` | VBE, keyboard, mouse, ATA, e1000, … |
| `fs/` | The file system: `fs.c` (paths, file descriptors, current directories), `fatfs_iface.c` (FAT on FatFs), `fatfs_port.c` (FatFs's hooks), and `fatfs/`, FatFs itself. See "File system" below |
| `lib/` | Userspace libraries linked into apps (`graphics.c`, `libc.c` with the sin/cos tables, …) |
| `apps/` | Userspace apps. Each has a `Makefile` that includes `apps/app.mk`. `apps/utils/Graphics.hpp` is the C++ `Window` class |
| `include/` | Headers for everything above |
| `rootfs/` | Files copied into the disk image. `rootfs/sysutil/startup.sh` is run at boot. `rootfs/bin/` (installed apps), `rootfs/usr/` (the C library), `rootfs/lib/tcc/` (TinyCC's headers and runtime) and `rootfs/sysutil/symbols.map` are generated |
| `tests/` | `tests/fs/`: the file system harness (the `test-filesystem` skill). `tests/c/`: the C harness (the `test-c` skill). `tests/editor/`: the Editor's host tests, trace and benchmark. `tests/images/`: the BMP reader's. The rest is host-side tests (`make test`), not exercised recently; the CI workflow has them commented out |
| `apps/tcc` | TinyCC (TCC), the C compiler, installed as `/bin/tcc.o`. `tinycc/` is upstream's whole tree, with a few patches; `README.md` lists them. See "C programs" below |
| `libc/` | The standard C library for C programs: `musl/`, a whole musl release, built in part, with RetrOS's own startup, system calls and `malloc` in `src/`. See "C programs" below |

## Architecture

- **Kernel threads do most of the work.** The window server (`wind`), networking (`netd`, `dhcpd`, `tcpd`), the work queue (`workd`) and the windowed tools in `kernel/kthreads/` are all kernel threads. They run in ring 0 in the kernel's address space, allocate from the kernel heap and call kernel functions directly. The tools draw with `w->draw->*`.
  - **Idling** (#197): the threads that run all the time wait when they have nothing to do, so the CPU halts while RetrOS is idle. In QEMU, an idle desktop takes about 4% of a host core.
    - `workd` blocks while its queue is empty. `work_queue_add` wakes it, including when the scheduler hands it a thread to clean up.
    - `netd` waits for packets to send or receive, and `wind` for something to draw, each for up to 10 ms (see "Where data comes in" and "Between frames").
    - **`pcb_await`,** the shell waiting for a program, blocks until the thread is a zombie. `pcb_zombie`, which every exit and kill goes through, wakes the threads awaiting it.
    - **In text mode,** the shell, and a program reading a line, wait for a key in `kb_get_char`. The keyboard interrupt wakes the waiting thread (`kb_add_char`), as it wakes `wind` in graphics mode. A second thread waiting at once takes the first's place, so each also looks every 100 ms.
    - `idled` never waits. Its loop, `kernel_idle`, looks with interrupts off for another thread that can run: one running, new or a zombie, or one whose sleep or `kernel_wait` has run out. If there's none, it halts the CPU until the next interrupt (`sti; hlt`, which no interrupt can come between); if there's one, it yields.
    - **Waking from a halt:** an interrupt that wakes a thread, like a key waking `wind`, ends the halt, and `idled` yields to the thread. A sleep or `kernel_wait` that runs out during a halt ends at the next timer interrupt, so up to 4 ms late.
    - **A thread that waits by yielding in a loop** stays runnable, so the CPU can't halt while it waits. The VGA Textmode window (`screeny`), a text shell in a window in graphics mode, still polls its screen that way.
    - **`ps`'s USAGE column** leaves `idled` out, so on an idle system it's the share of the few ticks something else had, and a thread that wakes every 50 ms to check the time, like the Clock, can show most of them.
- **Apps are processes.** `pcb_create_process` loads a flat binary at `0x1000000` into its own page directory and runs it in ring 3. Apps reach the kernel only through `int $48` (`lib/syscall.c`), drawing included.
- **Any thread can be preempted.** The timer interrupt runs at 250 Hz (`TIMER_HZ`) and calls `kernel_yield()` on every tick, so a busy thread runs for up to 4 ms at a time. There's one CPU, so `ENTER_CRITICAL()`, which turns interrupts off, is what keeps other threads out.
- **Boot:** `boot/bootloader.s` → `kernel/kcrt0.s` → `kernel()` in `kernel/kernel.c`.
  - **Interrupts stay off** from the bootloader until `kernel()` has loaded its interrupt table (`init_interrupts()`). An interrupt taken before then triple-faults (#41).
  - `kernel()` initializes each subsystem, starts `idled`, `workd`, `wind` and, if `default.cfg` enables it, `netd`, then starts the timer.
  - `wind` starts `login`, which runs `rootfs/sysutil/startup.sh`.
  - **The kernel image** is a flat binary loaded at `0x10000`, and `.bss` is the last part of it (`kernel/linker.ld`). The bootloader reads exactly the image's sectors, a count `tools/build.c` stores in the boot sector (#32), and `kcrt0` clears `.bss` before calling `kernel()`.
  - **Video modes:** before its resolution menu, the bootloader lists the video BIOS's modes into a table at `0x9400`, below the kernel (`list_vbe_modes`; `struct vbe_mode_table` in `include/vbe.h`). The shell's `vbemodes` prints it: each mode's number, size, bits per pixel, memory model and bytes per row. `vbemodes 8` lists only 8-bit modes, the only ones RetrOS can use. The menu finds each resolution in that table, rather than asking for a fixed mode number, since each BIOS numbers its modes its own way: the first 8-bit, packed mode of that size with a linear framebuffer (`find_vbe_mode`). If there's none, or setting it fails, the menu says "Not available" and asks again.
  - **The screen's own resolution:** entry 4 (`set_native`) is the size the screen's EDID prefers, read through VBE function 4F15h before the menu (`read_screen_size`) and shown in it, as `4. 1366x768 (screen's own)`. It takes a mode of exactly that size, or else one up to 8 pixels narrower, since some BIOSes offer 1360×768 for a 1366-pixel panel. Without an EDID the entry says `not found`. In QEMU, the standard card's EDID reports 1280×800, which has no 8-bit mode, unless it's started with `-vga none -device VGA,edid=on,xres=1152,yres=864`.
  - **Room:** the bootloader is four sectors, and its code ends about 150 bytes before the boot signature at their end. The menu's rows are drawn by `print_row`, which pads each to the box's border, so they're stored without padding. The mode description the kernel gets, `vbe_info_structure`, comes after the code, and 4F01h writes 256 bytes there at run time, past the four sectors into free memory.
- **Files register themselves.** The macros below add a constructor to the `.kctor_table` section, and `init_kctors()` runs them all at boot. There's no central list; grep for a macro to find everything it registers.
  - `EXPORT_KTHREAD(fn)`: a kernel thread, launched by `start("fn", …)` or the shell's `exec fn`.
  - `EXPORT_SYSCALL(index, fn)`: a syscall. The core syscalls are added by hand in `kernel()`.
  - `EXPORT_KSYMBOL(fn)`: a shell command.
- **Shell commands:** `exec_cmd` (`kernel/kutils.c`) splits a line into `argc`/`argv`, looks up the first word with `ksyms_resolve_symbol`, and calls the result on the caller's thread. `sh` scripts and the `system` syscall go through it too.
  - **Splitting:** spaces, tabs and newlines separate words, except between double quotes, which are dropped: `cd "my projects"` passes one argument, and `""` an empty one. There's no limit on the number of words or their length (#51). `argv` ends with NULL.
  - **Errors:** `exec_cmd` prints its own, "Unknown command: <name>" or "Missing closing quote.". A blank line does nothing.
  - **Finished:** it logs `exec_cmd(): Finished <command>` when the command returns. For `exec` without `-d`, that's when the program has exited, which is how the `test-c` harness waits for one.
  - The lookup tries `EXPORT_KSYMBOL` names first, then every function in `symbols.map`. So any kernel function's name runs as a command, with `(argc, argv)` as its arguments (#27), e.g. `exec_cmd` itself.
  - **Passing arguments on:** a kernel thread gets copies of its arguments. A process gets `argv` and its strings copied into its memory, which have to fit in one 4 KB page, or it fails with "Arguments too long.".
- **Where data comes in:**
  - **Input:** the keyboard and mouse interrupts fill buffers and wake `wind`, which reads everything in them each frame.
  - **Network:** the e1000 interrupt queues each packet for `netd`, which hands it to `workd` to run up the stack in `net/`. Apps use the socket syscalls in `net/api.c`.
    - **`netd` waits** in `kernel_wait` while its queues are empty (#198). Queuing a packet to send or one received wakes it, and it wakes every 10 ms anyway (`NETD_WAIT_MS`), for TCP's timers: retries, `TIME_WAIT` and stale pending connections.
  - **Files:** `fs/fs.c` is the file layer, and FAT through FatFs is the only file system behind it. `kernel()` mounts the disk at boot. See "File system" below.
    - **With no disk,** as on a machine booted from USB, where the IDE driver doesn't see the boot disk, `login` offers to create a 1 MB virtual disk in the kernel heap (`drivers/virtualdisk.c`), formats it and mounts it. Nothing else formats a disk.
- **Globals** (`include/kernel.h`, `include/pcb.h`):
  - `$kernel` holds the graphics context and window server.
  - `$services` holds the scheduler, networking, user manager and event log.
  - `$process->current` is the running PCB.

## Build

Build inside the Docker image (Debian 12 with `gcc-multilib`):

```
docker compose up
```

- **What it runs:** `make img` in a container, with the repo mounted at `/RetrOS-32`. It compiles the kernel, libraries and apps, generates `rootfs/sysutil/symbols.map`, builds `RetrOS-32-debug.img` with `tools/build.c`, and copies `rootfs/` into it through a Linux `vfat` mount, long names included.
  - **The C library and TinyCC:** `make img` builds `libc/` first, then `apps/`, which builds `apps/tcc`: TinyCC's cross compiler, which runs in the container, and `/bin/tcc.o`, both linked against the C library.
- **Incremental builds are reliable:**
  - Objects track header dependencies (`-MMD -MP`), and the kernel always relinks.
  - `fs/` and `net/` have their own Makefiles. The top-level Makefile runs them on every build, through the phony targets `fs_objects` and `net_objects`, so their header tracking works too. A rule for a subdirectory's objects without a prerequisite like that only ever builds them once. That's how `list` crashed after #33 changed `struct terminal`: `fs/` still had the old layout compiled in.
  - The app static libraries (`apps/lib*.a`) are re-archived on every build, so every app relinks too. That matters when you change a struct shared between `lib/` and the kernel.
  - You don't need `make clean`, except after changing compile flags, which make doesn't track: run `docker compose run --rm builder clean`, then `docker compose up`.
- **Toolchain:** the host (macOS) has no i386 cross toolchain. Use the container for real builds, and clang for quick checks (below).
- **A first build is slow:** the host is arm64 and the container `linux/amd64`, so gcc runs emulated, one file at a time. The C library alone is ~550 files and takes a few minutes. Once they're built, later builds skip them.
- **`bin/build` and `bin/bmptool` must be the container's:** they're host tools (`HOST_CC`), and the repo is shared with the container, so a `make tools`, `make img` or `make create_fs` run on the Mac leaves macOS binaries there. The container's make sees they're newer than their sources, tries to run them, and fails with `Error 127`. `rm bin/build bin/bmptool`, then `docker compose up` again. To run a host tool on the Mac, build it somewhere else, as `tests/images/run.sh` does.
- **GCC catches more than clang:** the build uses GCC with `-Wall -Wextra -Wpedantic`, and GCC warns about things clang doesn't. One example from this repo: a `?:` mixing an enum value with a non-enum operand.

## Run

Run on the host. This needs `qemu-system-i386`.

```
make qemu                      # boots RetrOS-32-debug.img
HOSTFWD_PORT=8081 make qemu    # if port 8080 is taken (the default forward to the guest's port 80)
```

- **The serial log** goes to the terminal (`-serial stdio`). Every `dbgprintf`/`warningf` line appears there as `function(): message`. It's the main debugging tool.
  - Terminal output appears there too, one line at a time, as `term[<writer>]: <text>`. That covers the shell's echo of each command, the commands' output and apps' `printf`.
- **`make qemu` is interactive** and opens a window. The maintainer usually runs it and pastes the serial log. Ask before booting it yourself. When asked whether a build worked, check the build output and artifacts; don't boot it.
- **The window on a Mac:** since QEMU 11.0, the Cocoa display draws one guest pixel per screen pixel, so on a Retina display the window is half the width and height it used to be. Zoom-to-fit enlarges it, but stretches the strips QEMU redraws when only part of the screen changes, such as the rows around the cursor.
  - **The fix:** `brew install apbendi/tap/qemu-hidpi` installs a patched QEMU with both fixed: `-display cocoa,scale=N`, and redraws that match a full redraw. It's keg-only, so Homebrew's own `qemu` stays the default everywhere else. The source is the `v11.1.2-hidpi` tag of github.com/apbendi/qemu. QEMU doesn't accept AI-written code, so the patches can't go upstream.
  - **What `make qemu` does:** on macOS, it runs that QEMU when it's installed, with `scale=1`, the window size from before 11.0. On stock QEMU 11 or later, it prints a note suggesting the install. Elsewhere it runs `qemu-system-i386` as before. Stock QEMU rejects `scale` ("Parameter 'scale' is unexpected"), so the Makefile passes it only to a QEMU whose `-h` lists it.
  - **Overrides:** `QEMU=<path>` picks the binary. `QEMU_DISPLAY="-display cocoa,zoom-to-fit=on"` gives a window you can resize, and `QEMU_DISPLAY=` gives QEMU's default.
- **Without a display:** when the human says you may boot it, `.claude/skills/run-in-qemu/qctl.py` boots a copy of the image in a headless QEMU and drives it. It picks the resolution, types into the shell, clicks, saves screenshots you can look at, and reads the serial log. See the `run-in-qemu` skill.
- **Starting apps:** from the shell, `exec -d /bin/<app>.o` starts an app without waiting for it; without `-d`, the shell waits until it exits. Kernel threads start by name, e.g. `exec kclock`. The Start menu entries are defined in `kernel/kthreads/taskbar.c`.
  - A program starts in the shell's current directory, so relative paths work: `cd "/my projects"`, then `exec -d /bin/edit.o main.c`, `exec /bin/tcc.o main.c -o main` and `exec main`, or `exec /bin/tcc.o -run main.c`.
- **Resolution varies:** the screen has been 640×480, 800×600, 1024×768, and on a Dell Inspiron 11 3147, its own 1366×768. Don't hard-code a resolution; use `vbe_info->width`/`height`.
  - **Rows can be longer than the screen is wide:** `vbe_info->pitch` is the bytes per row, and a BIOS may pad rows past the width. Intel's pads them to 64 bytes, so on a Dell Inspiron 11 3147, 800×600's rows are 832 bytes (#217). Stride screen-sized buffers by the pitch, and size them with `VBE_SIZE()`, which is `pitch × height`.

## 86Box

86Box emulates real chipsets with their original BIOSes. QEMU's SeaBIOS covers for things those don't: three boot bugs that QEMU never showed were found this way (a722ed5). The README's "86Box" section has the VM's `86box.cfg` and how to install it.

**Why the VM is set up as it is:**
- **The board, an ASUS KN97 (440FX):** the disk driver attaches only to the IDE controllers in `registered_drivers` (`kernel/pci.c`): the PIIX3's, `8086:7010`, and Bay Trail's in IDE mode (see "Dell Inspiron 11 3147"). So the board needs a 430HX, 430VX or 440FX chipset, or RetrOS finds no disk.
- **The CPU, a Pentium II:** the build targets i686, Debian's default for `gcc -m32`, so the kernel uses `cmov`. A Pentium or Pentium MMX faults at the first `memset`, during the first log line. Running on one would take `-march=i586` throughout, the C library and TinyCC included.
- **The disk's geometry, 63 sectors × 16 heads × 66 cylinders:** with 32 sectors per track, the KN97's BIOS lost the cylinder number in int 13h AH=42h reads. Every read starting at sector 512 or later returned the data 512 sectors earlier, so the kernel's `.data` arrived wrong and it jumped to a garbage address. With 63 sectors, cylinder 0 holds 1,008 sectors, and the kernel loads entirely from it: sectors 4 to 835 at a722ed5. Whether the BIOS gets later cylinders right with 63 sectors is untested, so this may come back once the kernel passes sector 1,007, about 500 KB.
- **The graphics card, a Matrox Millennium II:**
  - **Not the Bochs SVGA,** which matches QEMU's: in 86Box 6.0 its framebuffer is never mapped when the BIOS assigns its address before enabling memory decoding, which is the usual order (`bochs_vbe_pci_write` in `src/video/vid_bochs_vbe.c`). The mode is set, but every draw is lost.
  - **The S3 Trio64V2/DX and ViRGE/GX also work,** but put the framebuffer at `0xE0000000`, which is `VMEM_HEAP`. Kernel threads still see it, but a process's own heap table replaces that mapping in its page directory.
  - **The Voodoo3, ViRGE/DX, Mach64VT2 and GD5446 don't:** with them the kernel got no mode information for 1024×768, mode 0x105.
- **No network:** 86Box has no e1000. `netd` runs with loopback only.

**Running it:**
- **Ask the human first:** there's no headless mode, so `/Applications/86Box.app/Contents/MacOS/86Box -P <VM folder> -N` opens a window on their screen. It ignores SIGTERM, so stop it with SIGKILL. A copy left running rewrites the VM's `86box.cfg` when you're not looking.
- **No input:** you can't type into it, and screenshots of its window need Screen Recording permission. To boot unattended, use a copy of the image with the boot menu's key wait replaced: the bytes `b4 00 cd 16` (`mov $0, %ah; int $0x16`) in the first 2 KB become `b4 00 b0 33` (`mov $'3', %al`), which picks 1024×768.
- **A fresh CMOS:** some boards, the Gigabyte GA-686NX among them, stop at "Press F1 to continue" until their NVR is saved. Copying a VM's `nvr/` folder along with its config avoids it.
- **The serial log:** the VM's COM1 runs a `cat` from a pseudoterminal into `serial.log` (`[Virtual Console (COM) #1]`). Its "File" device buffers its writes, and loses them when 86Box crashes.
- **When 86Box itself crashes:** exit code 11, with a report in `~/Library/Logs/DiagnosticReports/86Box-*.ips`. A crash in `fastreadl_fetch` meant the guest had jumped to a wild address: look at the guest first.

## Dell Inspiron 11 3147

A 2015 laptop RetrOS runs on: a Celeron N2840 (Bay Trail-M), 4 GB of RAM, an 11.6" 1366×768 panel, and a 500 GB SATA hard drive. It found bugs that QEMU and 86Box never showed (#216, #217).

**BIOS settings** (F2 at power-on for setup, F12 for the boot menu):
- **Boot List Option: Legacy.** RetrOS boots through the BIOS. Windows, installed in UEFI mode, needs UEFI.
- **SATA Operation: ATA.** This puts the SATA controller in IDE mode, `8086:0f21`, class `01.01.8a`: both channels at the legacy ports, which the IDE driver uses (#216). With the default, AHCI (`0f22` or `0f23`), RetrOS has no driver and finds no disk. Windows was installed in AHCI mode and won't boot in ATA mode, so switch both settings back for it.

**How it behaves:**
- **Booting from a USB card:** write the image to the card with `dd`, and pick it from F12's legacy entries. The BIOS loads the kernel from the card, but the kernel can't read it, having no USB driver.
  - **With nothing the driver finds,** RetrOS offers a virtual disk, as on any machine without one.
  - **With a drive it finds but can't mount,** like the internal drive while it holds Windows, RetrOS runs with no file system and offers no virtual disk. FatFs looks only for a FAT volume at sector 0 or in an MBR's partitions (`FF_LBA64` is 0), so it never finds Windows' EFI partition through the GPT, and it writes nothing to the drive.
- **Installing on the internal drive,** which RetrOS boots from and reads its files from: `tools/install-drive/` builds a USB drive that boots SystemRescue, a Linux system, from a FAT32 partition, with a script that writes the RetrOS image onto the internal drive. A new build goes onto the drive as a file. Its `README.md` has the steps, and `test.py` there checks a drive in QEMU.
- **The screen:** entry 4 in the boot menu, `4. 1366x768 (screen's own)`, from the panel's EDID (#217). Intel pads rows to 64 bytes: 1366×768's are 1408 bytes, and 800×600's 832.
- **Input:** the keyboard and touchpad work with RetrOS's PS/2 drivers.
- **No serial port:** `dbgprintf`'s output goes nowhere. To debug on it, photograph the screen: the boot messages at the top left, the panic screen, and the output of shell commands like `lspci -v` and `vbemodes 8`.
- **No network:** its Wi-Fi card has no driver, and it has no Ethernet port.

## Checking a change without a full build

These were fast and caught real problems. `.claude/skills/check-change/check.sh` automates the first two: the clang check, compared with HEAD, and the runtime-library check for apps.

For the C library, TinyCC, and the kernel code programs depend on (loading, memory, files, the terminal), the `test-c` skill's harness runs C programs on RetrOS in QEMU and compares them with Linux. It found most of the bugs in that code so far.

**Syntax-check kernel C with clang**, using the kernel's flags:

```
clang --target=i386-elf -m32 -ffreestanding -nostdinc -fno-builtin -fno-omit-frame-pointer \
  -std=gnu11 -O1 -D__KERNEL -I include \
  -Wall -Wextra -Wpedantic -Wno-pointer-arith -Wno-unused-parameter \
  -fsyntax-only graphics/window.c
```

- **Userspace C** (`lib/`, C apps): drop `-D__KERNEL`.
- **C++ apps:** use `clang++` and add `-fno-exceptions -fno-rtti -O2 -I include -I apps -I apps/<app>`.
- **Compare against the code before your change:** the tree has existing warnings. Filter to the file's own warnings, strip line numbers, then compare with the result after `git stash`, and `git stash pop` again.
- **Watch out in zsh:** it doesn't word-split `$FLAGS`, so `clang $FLAGS` passes one big argument. Use `${=FLAGS}` or write the flags inline.

**Check apps for runtime-library calls.** Apps are freestanding and don't link libgcc. Compile the app to an object and run `nm -u` on it. It should only list `gfx_*`, libc and syscall symbols. Watch for helpers like `__udivdi3` or `__moddi3`, which 64-bit division and modulo generate. Floating point is fine; it compiles to inline x87.

**Unit-test the real code on the host.** Most kernel code is hard to compile on the host, but individual functions are easy to test:

- **Kernel C:** use a short Python script to cut the function's source text out of the real file and paste it into a C harness with stub types and a stub `putpixel`. Surround the buffer with guard bytes to catch overflows. Running the same harness against `git show HEAD:<file>` shows the bug before the fix.
- **C++ apps:** put a stub `utils/Graphics.hpp` in a scratch directory that records draw calls into a vector. Include the app's `.cpp` after `#define private public`, with `main` renamed. Then test geometry and event handling.
- **The Editor** has this set up in `tests/editor/` (#213). `run.sh` builds the real `apps/editor/edit.cpp` with the host's compiler around stubs in `tests/editor/stubs`: drawing is recorded, events are scripted so `EditorLoop` runs, files are kept in memory, and `exit()` throws, so `Quit` returns to the test.
  - **`run.sh tests`:** tests of Ctrl+G and Ctrl+F, and where the cursor and view land, under AddressSanitizer and UBSan. Then `treeview.cpp`'s, of the real `apps/utils/TreeView.hpp`, which the Editor's tests stub, over folders in the in-memory file system, counting what's left allocated.
  - **`run.sh trace [REF]`:** the same scripted sessions through REF's Editor (default `HEAD`) and the working tree's, a line per event with the cursor, selection, view and a hash of the text and of what was drawn. A change that should do nothing different must give identical traces; at the first difference, it prints both versions' draw calls for that event. `--ignore-char-colors` leaves the characters' colors out, for a change to coloring alone.
  - **`run.sh bench [REF]`:** time, characters laid out, newline comparisons and characters lexed for C's colors per key, at 16 KB to 1 MB of text opened as a C file, with the counters added to a copy.
  - **Text goes in through `Open`,** and keys through `putChar` or `EditorLoop`, as a user's would, so the harness keeps working as the Editor's insides change.

**Things these checks can't tell you:** how it looks, timing, and anything involving real hardware or QEMU. Say so when handing work back, and give the human a short test script. With the human's OK, the `run-in-qemu` skill covers behaviour in QEMU, but not how it feels in use.

## Debugging crashes

- **Read the whole serial log,** not just the panic. The lines before it usually show what was happening, e.g. a resize or a window close.
- **CPU exceptions** (since #5) print `[exception] N <name> (<thread>)`. The output also includes `eip`, the error code, `cs`, `eflags`, and the general registers. The backtrace's first line is the faulting function, then its callers.
- **Page faults** (exception 14) print the same, then `Page Fault Address:` with CR2, the address the instruction touched, and whether the page was present, whether it was a write, and whether it came from user mode. The page table entries for the address follow. Before #8 they took a separate path that printed no `eip`.
- **Mapping addresses to code:**
  - `bin/kernelout`, the flat image that boots, is copied out of the ELF `bin/symbols` with `objcopy -O binary`. So every address in `bin/symbols` and `symbols.map` is the booted kernel's, data included.
  - **Source lines and types:** the kernel's C is compiled with `-g` (`KERNEL_DEBUG_CFLAGS` in `make/common.mk`), so `bin/symbols` has debug info.
    - `objcopy` leaves the debug info out of `kernelout`, so the kernel that boots is the same either way.
    - lldb reads it without booting: `lldb --batch -o "target create --arch i386 bin/symbols" -o "image lookup -a 0x1b036"` prints `list + 255 at cmds.c:130:3`.
    - **For a return address,** which is every backtrace entry except an exception's first, look up the address minus 1, which is inside the call.
    - `image lookup -t 'struct terminal'` lists a struct's fields with their types.
  - Disassemble with the host's `objdump`, e.g. `objdump -d -l --no-show-raw-insn --start-address=0x2fcf0 --stop-address=0x2fd30 bin/symbols`, where `-l` marks the source lines. Data symbols are listed by `nm -n -S bin/symbols`.
- **The PCB dump isn't the crash location.** `entry point` is the thread's entry, and `esp`/`ebp` are from its last context switch.
- **Memory corruption usually shows up somewhere else.** An overflow in one subsystem crashes another.
  - The kernel heap is first fit, in boot order. At boot, netd's stack sits right before the window manager's screen buffer, so drawing above the top of the screen used to crash *netd*.
  - When you find a corrupted pointer, read its bytes as data. `20 1c 04 1c` turned out to look like text pixels in the terminal's color `0x1c`, which pointed at a drawing overflow.
  - A global that's already wrong before its thread first runs can come from the disk image, not the heap. `netd` crashed at boot on an interface pointer of `0xffff00a3`: two FAT entries, which the bootloader had loaded over the end of `.bss` (fixed in 2f52aa1, and the bootloader now reads only the kernel's sectors, #32).
- **Temporary logging in `kernel/vmem.c`:** it turns `dbgprintf` off at the top, so use `warningf` there.
- **To test crash output,** temporarily add a fault to a kernel thread that only starts on demand, e.g. the first line of `about()` in `kernel/kthreads/about.c`, which runs when you open About. Remove it afterwards.
  - Invalid opcode: `asm volatile("ud2");`
  - An exception with an error code: `asm volatile("movw $0x1234, %%ax\n\tmovw %%ax, %%ds" ::: "eax");`, which raises #GP with error code `0x1234`.
  - A page fault: `*(volatile int*)0x1c041c20 = 0;`, a write to an address that isn't mapped.

## Graphics system

**Window geometry** (`include/gfx/window.h`, `graphics/window.c`):
- **Frame:** a window's `x`, `y`, `width` and `height` are the rectangle it's drawn in, frame included: the title bar, `GFX_WINDOW_TITLE_HEIGHT` rows, then borders of `GFX_WINDOW_BORDER` at the sides and below. A window without a title bar (`GFX_HIDE_HEADER`) has no frame.
- **Content:** `inner_width`×`inner_height`, starting `gfx_window_inner_left` and `gfx_window_inner_top` from the window's `x` and `y`. `gfx_window_frame_width` and `gfx_window_frame_height` are how much bigger the window is. Use those four functions for any sum with the frame, rather than numbers. A window's buffer is `inner`, with stride `pitch`, which equals `inner_width`, except in fullscreen, where it's the screen's pitch.
- **Size limits:** no window's content is smaller than `GFX_WINDOW_MIN_INNER_WIDTH`×`GFX_WINDOW_MIN_INNER_HEIGHT` (112×32), so its title bar has room for its buttons.
  - **Resizing:** `gfx_window_clamp_size` enforces the minimum and keeps the window on screen. The resize outline and `gfx_window_resize` both use it, so they agree. When there isn't enough memory, `gfx_window_resize` keeps the old size.
  - **Creating:** `gfx_new_window`, which is also apps' system call, refuses a size that isn't positive, and keeps the rest between the minimum and the screen. A window that didn't get the size it asked for gets a `GFX_EVENT_RESOLUTION` with the size it did get, and a warning goes to the log. The cap also keeps `width*height` from overflowing into a buffer smaller than the window.
- **Creating:** `gfx_new_window` returns NULL when there isn't enough memory for the buffer. Kernel threads check for it and return. For apps, `gfx_create_window` in `lib/syscall.c` prints a message and exits, since an app without a window can't be seen or closed.
- **The title bar's buttons,** from left to right, are minimize, maximize and close (`title_bar_buttons`). A window that can't be resized has no maximize button, and leaves no space for it. They're squares as tall as the title bar less `GFX_WINDOW_BUTTON_INSET` on each side, and drawn and clicked where `gfx_window_button_rect` puts them. Their symbols are 8×8 bitmaps in `window.c`: the minimize button's line is at the top, and at the bottom while the window is minimized. Changing `GFX_WINDOW_TITLE_HEIGHT` moves and resizes everything in the title bar with it.
- **Titles:** a title is centered in the window, moved left if it would run into the buttons, and cut off if it doesn't fit before them. A window's title and header hold 19 characters (`GFX_MAX_WINDOW_NAME_SIZE`, less the terminating 0). `gfx_set_title` refuses a longer one and leaves the old title up, so shorten it first, as the Editor does with a file's name.
- **The grip:** a window that can be resized has one in its bottom right corner: the border there, `GFX_WINDOW_GRIP_SIZE` along each side, darker and set off by a line at each end. It takes the presses on it (`gfx_window_has_grip`, `gfx_window_over_grip`), and covers none of the content. A maximized or fullscreen window has none.
- **Resizing:** dragging the grip only moves an outline, drawn from `pending_size`. The window keeps its size and buffer until the release, when `gfx_default_mouse_up` calls `gfx_window_resize` once (#10). Maximize and restore resize right away.
- **Maximizing:** a maximized window fills the screen from the top down to the taskbar, which is along the bottom (`GFX_TASKBAR_HEIGHT` in `include/gfx/composition.h`), frame included. Its bottom line is the taskbar's top one. Until its button restores it, it can't be moved or resized (#237).
- **Minimizing:** a minimized window (`GFX_IS_HIDDEN`) is only its title bar, on the desktop where the window was. `gfx_window_shown_height` is how tall that is, for drawing, the mouse and dragging. It can be dragged anywhere the bar fits, so `gfx_window_unminimize` moves a window that no longer fits back onto the screen. Its maximize button opens it maximized.
- **The taskbar's window** (`kernel/kthreads/taskbar.c`) holds the bar, in its last rows, and above it room for the open Start menu, transparent while the menu is closed. The menu is as tall as its items (`taskbar_items`), and drawing, clicks and erasing find everything through the same functions, like `taskbar_menu_y`. The Start button (`taskbar_draw_start`) shows the brand's sun and name, one image, `start_logo`, and is drawn pressed in while the menu is open. The date and time (`taskbar_draw_clock`) are in a sunken field as wide as their text, whose right side stays put.
  - **The workspaces' numbers** (`taskbar_draw_workspaces`) are beside the Start button: the current one on a box in the desktop's color, the others dark if they have windows and quiet if they're empty. The taskbar asks what to show with `gfx_get_desktop` each time around its loop, every 50 ms.
- **Switching workspace** happens only on the window server's thread (`__ws_switch_workspace`), since it walks the window lists without the lock. Alt+1 to Alt+4 are handled there. Any other thread, like the taskbar for a click, asks with `gfx_set_workspace`, and the next frame switches. While a window is fullscreen, neither does anything.
- **Fullscreen (F10):** the window's `inner` becomes the window server's composition buffer, at screen size, and the window server stops compositing.
  - **What's recorded:** the window server remembers which window it is (`ws->_fullscreen`) and the fields it changed (`ws->_saved`). F10 restores exactly those on that window, even if another window has come to the front since.
  - **No resizing:** while `is_fullscreen` is set, `gfx_window_resize` refuses, since it would free the composition buffer.
  - **Closing it:** `ws_remove` leaves fullscreen before the window's buffer is freed.
  - **The taskbar** (`GFX_IS_IMMUATABLE`) doesn't go fullscreen.
  - **Copying it:** since the window draws into the composition buffer itself, the window server copies that buffer to the framebuffer only once a frame is complete, by the same rule as outside fullscreen (see "Whole frames" under "Redraws"), and clears the window's `changed` first. Copying mid-draw would put half-drawn frames on screen, so a full redraw or a selection drag would flicker.
    - **The cursor** goes over the copy, never into the window's buffer, so it can't flash (#165; see "Copying to the screen").
    - **Interrupts are off** for the copy, so a thread that has finished its frame can't start the next one partway through it.
  - **Input:** while fullscreen, mouse events go straight to the fullscreen window at screen coordinates, without hit-testing other windows or its title-bar buttons. Keys go to it too. Alt+Tab and Alt+1 to Alt+4 are ignored, and Alt+F4 closes the fullscreen window. A press in progress is dropped when entering or leaving, with a `GFX_EVENT_MOUSE_UP` sent to a drag it interrupted.
- **Moving:** `is_moving.x`/`y` hold where the title bar was grabbed, relative to the window's position. `gfx_default_hover` keeps that point under the cursor, clamping each axis to the screen on its own, so a window pushed against an edge slides along it. The whole window stays on screen. Drawing is clipped (#4), so that's for usability, not safety. #18 covers letting windows hang off the edge.

**Drawing:**
- **The `vesa_*` helpers are clipped** (`include/vbe.h`, `drivers/vbe.c`; #4). They draw only into screen-sized buffers: the composition buffer and the framebuffer. Whatever falls outside the clip rectangle is skipped.
  - **The clip rectangle** is the screen, unless the window server is redrawing part of it (`vesa_set_clip`, `vesa_reset_clip`; #180). Only the window server thread narrows it, and the panic and shutdown screens reset it first.
  - **Lines and filled rectangles** clamp their range before looping. **Characters, icons and single pixels** check each pixel with `vesa_on_screen`.
  - **`gfx_draw_window`** copies only the part of a window's content inside the clip rectangle, and skips a window outside it. `gfx_window_extent` gives the rectangle a window can draw into, which is never smaller than what it draws.
  - **`putpixel` isn't clipped,** because it also draws into windows' own buffers. Use it only with a size check of your own, as the `kernel_gfx_*` functions do.
- **The window drawing functions** in `gfxlib.c` (`kernel_gfx_*`) check against the window's content size. Lines and circles clip every pixel.
  - **Rectangles** are filled a row at a time with `memset`, so their check compares `width` with `inner_width - x` rather than adding `x + width`: an app's huge width would wrap around, pass, and be written.
- **Images:** `kernel_gfx_draw_image` (`w->draw->image`) draws a `struct image` into a window, clipped to its content, leaving it as it is where the image is `COLOR_TRANSPARENT`.
  - **Apps** draw one in a single system call, `gfx_draw_image` (`Window::drawImage`).
  - **The kernel checks first** that the arguments and every pixel are in the app's memory (`user_memory_validate`), and refuses sides over `GFX_IMAGE_MAX_SIDE`, 1,024.

**Coordinates:**
- `kernel_gfx_draw_line` treats `x` as the **row** and `y` as the column. Kernel callers pass `(row, column)`.
- The userspace `gfx_draw_line` in `lib/graphics.c` swaps the coordinates first, so apps pass normal `(x, y)`. Don't swap them again in an app.

**Colors** are indexes into the screen's 256-color palette, in every drawing call, the kernel's and apps', and in images. `colors.h` names some: `COLOR_VGA_*`, `COLOR_BLACK` and `COLOR_WHITE`. The interface's text and outlines are `COLOR_INK`, not black.
- **The palette** is the standard VGA palette with the brand's seven core colors added, `vga_palette` in `lib/palette.c`. The kernel loads it in graphics modes (`vga_load_palette` in `drivers/vbe.c`, called from `gfx_init_framebuffer`, and from `kernel_panic`, which may run before it), so colors don't depend on the video BIOS or GRUB. Text mode keeps the BIOS's. Host tools compile `lib/palette.c` too.
  - **0–15:** the 16 EGA colors.
  - **16–31:** a gray ramp.
  - **32–247:** 24 hues at three saturations (+0, +24, +48) and three brightnesses (+0, +72, +144). Red is 40, then 112 and 184 darker.
  - **243 to 247:** `COLOR_STEEL` and `COLOR_STEEL_DARK`, for the foot of the brand's monitor in images, `COLOR_SKY`, behind selected text and files (`COLOR_SELECTION`), and two darker creams from the brand's ramp, in place of five dark colors nothing used.
  - **248–254:** the brand's core colors, black in the standard palette: `COLOR_DESKTOP_BLUE`, the desktop's default color, `COLOR_INK`, `COLOR_CASE_CREAM`, `COLOR_PAPER`, `COLOR_SUNRISE_ORANGE`, `COLOR_SIGNAL_RED` and `COLOR_SCREEN`. Each is within 2 of `brand/GUIDE.md`'s hex a channel, as close as the DAC's 6 bits get, except Paper, whose red is 3 over: the nearest values look green.
  - **255:** transparent, black where it's drawn.
  - **The interface's colors:** window frames, the taskbar, menus, buttons and scroll bars use `COLOR_FACE` (Case Cream), `COLOR_FACE_LIGHT` (white), `COLOR_FACE_TRACK` (246) and `COLOR_FACE_SHADOW` (247), with `COLOR_FACE_TEXT_QUIET` for inactive titles, so use those rather than grays. The Terminal's colors, Case Cream on Screen, are in `default.cfg`.
  - **Changing an entry** means rewriting the color table of every BMP in `images/` and `rootfs/sysutil/icons/` to match, or they're read as other colors and remapped, and `tests/images/run.sh` fails.
- **Transparent:** 255, `COLOR_TRANSPARENT`. It isn't drawn in icons, or in the content of a window made with `GFX_IS_TRANSPARENT`, like the taskbar.
- **Paper:** what a window shows, like the Editor's text and Finder's files, is on `COLOR_PAPER`, not white.
- **Images in memory** are their pixels' palette indexes, row by row from the top left, with no header. `struct image` (`include/image.h`) holds one with its size.
- **Images built into the kernel** are `images/*.bmp`: only what has to work with no disk, or when the disk is the problem.
  - **What's there:** the mouse cursor, the message boxes' icons (`info_32`, `warning_32`, `error_32`), login's `computer_icon`, since login runs before any file system when there's no disk, the Start button's `start_logo`, so the button has its name without one, and `missing_image`, the placeholder for an image that can't be loaded.
  - **How they're built:** the build turns them into C arrays, `bin/gen/images.c`, never committed. `images.h` declares each as `const struct image NAME`, named after its file, with `IMAGE_NAME_WIDTH` and `IMAGE_NAME_HEIGHT`.
  - **To change one,** edit its BMP and rebuild. **To add one,** add a BMP whose name is a C identifier, and include `<images.h>`. Only add one there if it's needed without a disk.
- **Images loaded at run time** are `rootfs/sysutil/icons/*.bmp`, `/sysutil/icons/` on the disk (`ICONS_DIR`), shared by the kernel and apps: the menus' and SysInfo's icons, the About logo, the file trees' and Finder's icons, and the Editor's buttons.
  - **In the kernel:** `icon_get("NAME")` (`include/gfx/icons.h`, `graphics/icons.c`) reads `NAME.bmp` the first time it's asked for, and keeps it.
  - **When one can't be read:** a missing or bad file gives `missing_image`, with a warning in the log, and that's kept too, so it's read, and warned about, once.
  - **To change one,** edit its BMP; `make img` copies it onto the disk, with no kernel rebuild.
  - **In apps:** `gfx_load_icon("NAME", &image)` (`libgraphic`) reads it into `malloc`'d pixels, and `gfx_free_icon` frees them. One that can't be read gives a 16×16 placeholder the library draws itself, the same box as `missing_image`, so an app needs no image of its own to fail with.
- **Image files** (#177) are 8-bit, uncompressed BMPs, at most 256 pixels a side, whose color table is the VGA palette (`palette_file_color` in `include/palette.h`).
  - **Transparency:** entry 255 is listed as magenta, `(255, 0, 255)`, so an image editor shows where it's transparent. The palette's own full magenta, entry 36, is listed as `(254, 0, 254)`, so only exact magenta means transparent.
  - **Reading them:** `bmp_parse` and `bmp_decode` in `lib/bmp.c` (`include/bmp.h`), built into the kernel and `libgraphic`. They never read outside the data they're given, since the kernel reads files from the disk with them, and refuse anything else with `-ERROR_BAD_IMAGE`.
  - **Other colors:** a file whose table lists the palette that way is used as it is. One an image editor saved with other colors, or in another order, is remapped: exact magenta becomes transparent, and every other color the palette's nearest.
  - **`bin/bmptool`** (`tools/bmp.c`) converts palette indexes to a BMP and back (`raw2bmp`, `bmp2raw`), writes C arrays from BMPs (`bmp2c`), and checks whether RetrOS can read a file, and whether its colors are remapped (`check`). It reads files with `lib/bmp.c`.
  - **New art:** `bmptool import IN.bmp OUT.bmp` converts the 24- or 32-bit BMP any image editor exports, or an editor's 8-bit one, to the format. Each pixel becomes the palette's nearest color (`palette_nearest`), and a pixel whose alpha is below half, or that's exact magenta, becomes transparent. A PNG goes through an editor's BMP export first.
  - **From the brand kit:** `node brand/tools/os-icons.mjs` writes the icons drawn from the kit's assets, like the About logo, into `rootfs/sysutil/icons/`, or into `images/` for the ones built into the kernel, like the Start button's. Change those in the kit, not the BMP. It needs Node 22 and Chrome, and runs on the Mac.
  - **Tests:** `tests/images/run.sh` tests the reader and the tool on the Mac, under AddressSanitizer, with every layout, damaged and truncated files, and every BMP in `images/`.

**Events:**
- **Reading:** `gfx_get_event(&e, GFX_EVENT_NONBLOCKING)` returns 0 if it got an event and -1 if there was none. On -1 it leaves `e` untouched.
  - **It ends a frame:** what the app drew since its last read is shown before the read returns (see "Whole frames" under "Redraws").
- **Blocking:** `GFX_EVENT_BLOCKING` blocks the thread until an event arrives, so nothing else in its loop runs meanwhile. A thread with timed work, like the taskbar's clock, reads with `GFX_EVENT_NONBLOCKING` and calls `kernel_sleep(ms)`. Events don't wake a sleeping thread, so the sleep is also the longest it takes to respond.
- **The queue holds 10 events.** When it's full, the oldest is dropped.
- **Drain all events every frame.** An app that reads one event per frame falls behind its input, and once the queue is full, events get dropped.
- **On a resize,** apply only the latest size, and redraw everything. A window gets one `GFX_EVENT_RESOLUTION` per resize: when a corner drag is released (#10), or on maximize or restore. The kernel keeps the old content that still fits (#14), and the rest is black.
- **Key codes** (`include/keyboard.h`): a `GFX_EVENT_KEYBOARD`'s `data` is the key's character, or for Ctrl+key, 128 plus the key's character without Shift, e.g. `CTRLC`, 227.
  - **Keys without a character** have codes no Ctrl+key can be: the arrows (251–254), F1–F10 (193–202), `KEY_HOME`, `KEY_END`, `KEY_PAGE_UP`, `KEY_PAGE_DOWN` and `KEY_DELETE` (203–207), and F12 (134).
  - **Apps** use the `KEY_*` names in `include/gfx/events.h`. Line editors ignore codes above 126.
  - **Modifiers:** the event's `flags` has the modifier keys held when the key was pressed, `KEY_MOD_SHIFT`, `KEY_MOD_CTRL` and `KEY_MOD_ALT`. So Shift+Left is `KEY_LEFT` with `KEY_MOD_SHIFT`, and Ctrl+Shift+C is `CTRLC` with both. The driver queues each key with them (`struct kb_key`), and `kb_get_modifiers()` gives the ones held now.
  - **Fake Shifts:** a real keyboard sends Shift presses and releases prefixed with `0xE0` around the gray arrows, Home, End and the like. The driver ignores them. QEMU doesn't send them.

**Redraws:** the window server redraws only the parts of the screen that changed (#180), and nothing when nothing did. Moving the mouse alone redraws nothing (#163).
- **What changed,** collected at the start of each frame outside fullscreen, with interrupts off:
  - **a window marked changed:** where it was drawn last (`w->drawn`) and its extent now (`gfx_window_extent`), so a moved or shrunk window leaves nothing behind. `changed` is cleared here, before drawing, and `drawn` set to the extent read here;
  - **a closed window:** `ws_remove` adds its `drawn` to `ws->_damage`;
  - **the whole screen,** when something sets `ws->window_changes`: leaving fullscreen, a workspace switch, `bg` and `th` (`gfx_composition_redraw`).
- **The list** (`__ws_damage`) holds up to `WS_DAMAGE_MAX`, 8, rectangles. Ones that overlap or touch are merged, and a full list is merged into one. Each is composited separately (`__ws_composite`): the desktop's color, the label, then every window that overlaps it, clipped to it.
- **The rule this relies on:** anything that changes how a window looks must mark it changed, or ask for a whole redraw. Otherwise the change shows only when something else redraws that part of the screen, and `screencheck` reports it.
  - **Apps:** every gfx drawing syscall marks the app's window changed, and so do setting a window's title or header and moving it (`kernel_gfx_set_position`). What an app draws is shown when its frame ends (see "Whole frames").
  - **Kernel threads** that draw with `w->draw->*` must call `gfx_commit()` themselves.
  - **The window manager** marks a window whose focus or position in the stack changes, including the one that loses focus.
- **Whole frames:** the window server shows a window only once nothing is partway through drawing a frame into it (`__ws_ready`), in and out of fullscreen. Before, the Editor's redraws, of 200 to 870 draw calls each, were composited partway through, two or three times a frame on a slow CPU, which showed as flashing and gray bands.
  - **The mark:** `w->drawing`, with when it began in `drawing_since`. `gfx_frame_begin` sets it and `gfx_frame_end` clears it, marks the window changed and wakes the window server.
  - **Apps** (`gfx_syscall_hook`): each draw call begins a frame and marks the window changed, without waking the window server. Reading an event ends the frame, and the app waits until the window server has shown it, up to `GFX_PRESENT_WAIT_MS`, 50 ms (`gfx_present`). Without the wait, an app with an event already queued, as during a drag, would start its next frame before the window server ran, and its window would stay off screen. An app's `sleep` ends its frame without waiting (`sys_sleep`).
    - **Ending a frame without reading an event:** `gfx_end_frame` (`Window::endFrame`) ends it and waits as a read does (`GFX_END_FRAME_OPT`). For drawing that should show before the app reads its first event, as while it loads (#210). Without it, such drawing shows only once the frame has gone on for `WS_FRAME_MAX_MS`.
  - **Letting apps go** (`__ws_release_presenters`): once the frame's windows are composited, or in fullscreen copied, since an app let go draws its next frame into its window. Windows that aren't on screen, on other workspaces or behind a fullscreen window, are let go at once; they're redrawn when they're on screen again.
  - **Terminals:** a commit is a frame (`__terminal_commit_graphics`), whichever thread draws it, like a program writing to its shell's terminal while the shell waits for it. It also clears `changed` while it draws, so even a long one is never shown half done.
  - **Kernel threads** that draw with `w->draw->*` don't mark frames: their windows are only marked changed by `gfx_commit`, at the end of a frame.
  - **A frame longer than `WS_FRAME_MAX_MS`,** 100 ms, is shown anyway, and again every 100 ms while it lasts, for an app that draws without reading events or sleeping.
  - **What it doesn't cover:** a window partway through a frame is still drawn as it is when something else redraws where it is, like a window in front of it changing, or the whole screen being redrawn.
- **Between frames** (#199): at the end of a frame, with interrupts off, `__ws_pending` checks whether the next one has anything to do: input, a cursor that isn't where it's drawn, or a window to redraw. A window partway through a frame isn't one until the frame ends or passes `WS_FRAME_MAX_MS`. In fullscreen, only the fullscreen window counts.
  - **If not,** the window server waits in `kernel_wait` until `gfx_composition_wake` wakes it, or `WS_WAIT_MS`, 10 ms, passes.
  - **What wakes it:** the keyboard and mouse interrupts, `gfx_commit`, the end of a frame (`gfx_frame_end`: an app's, or a terminal's commit), and `gfx_composition_redraw`. Anything else that marks a window changed, like a move or the window manager, is drawn within 10 ms. A new kind of drawing that has to show at once should call `gfx_composition_wake`.

**Copying to the screen** (#163): the window server never reads the framebuffer, since reading video memory is slow on a real card, and in 86Box.
- **The screen copy,** `ws->_screen`, a second screen-sized buffer, holds what the framebuffer shows. `__ws_copy_rect` compares the composition buffer with it a word at a time, and writes each word that differs to both.
- **The cursor** is never drawn into a buffer. For each of the cursor's rows, the copy takes the words it touches from the composition buffer, draws that row of the cursor over them (`__ws_cursor_rows`, `vesa_put_cursor_row`), and compares those instead. It records where it put the cursor (`_screen_cursor_x`/`_y`).
- **What's copied** (`__ws_copy_damage`): each redrawn rectangle, with its columns widened to whole 4-byte words; the whole screen in fullscreen; and when the cursor moved, the rectangle it left and the one it's on. A Clock tick compares 160 rows of 32 words, and a mouse move two cursor-sized rectangles.
- **Interrupts:** outside fullscreen the copy runs with them on, since only the window server thread writes the composition buffer then. In fullscreen they're off (see "Fullscreen").
- **Nothing else may write the framebuffer** once `ws_init` has cleared it and the copy, or the two disagree. Only the panic and shutdown screens do, and they halt.
- **Checking it:** the shell's `screencheck` (`ws_check_screen`, #180) has the window server composite the whole screen from scratch into a spare buffer, with the cursor, and compare that with the screen copy. It prints "Screen matches." or the rectangle that differs.
  - **When it runs:** at the end of a frame that left nothing to redraw, with interrupts off.
  - **What it can't do:** it refuses in fullscreen. A kernel thread that has drawn but not yet committed shows up as a difference, so close the Clock first.
  - **Testing it:** to see it catch a difference, change a byte of `ws->_screen` with lldb from a breakpoint inside `__ws_check_screen`, after it has decided to run. A byte changed any earlier can be copied over by the next redraw first.

**Concurrency:** the window server thread replaces a window's buffer on a resize, maximize, restore or F10 fullscreen, while the window's owner may be drawing into it on its own thread. `w->buffer_lock` keeps the two apart (#9):
- **Drawing:** code that writes a window's pixels holds the lock from its bounds check through its last pixel, as the `kernel_gfx_*` functions in `gfxlib.c` do. Code that replaces `inner` holds it for the swap.
- **No nesting:** the lock isn't reentrant, so don't call a function that takes it while holding it.
- **Interrupts:** `spin_lock` waits by yielding to other threads (`WAIT` → `kernel_yield`), so don't take it inside `ENTER_CRITICAL`.
- **Compositing** reads buffers without the lock. That's safe only because every swap also runs on the window server thread. Moving a swap to another thread would mean the compositor has to take the lock too.
  - So it could copy a window halfway through a redraw, which would then show on screen until the next composite. Frames keep that from happening (see "Whole frames" under "Redraws"), except where nothing marks them, or something else redraws over a window mid-frame. The window server clears `changed` as it collects what changed, before it draws, not after, so a commit made during the copy still gets the finished frame composited.
- **The event queue** has its own lock, `w->spinlock`.

**Window lifetime:** when a thread or process with a window exits, the cleanup worker calls `gfx_destroy_window`. The window server may be in the middle of a frame that uses that window, so the window isn't freed right away (#16).
- **Removing it:** `ws_remove` sets `w->removed`, adds where it was drawn to what the next frame redraws, and takes the window out of the lists, the active one or another workspace's.
  - **Not drawn meanwhile:** the window manager doesn't draw a window with `removed` set. A frame between the first step and the last, which logging "Removing window" to a slow serial port made likely on 86Box, used to draw it again, using up the redraw, and leave it on screen.
- **Freeing it:** the window server frees the window and its buffer at the start of its next frame (`__ws_free_windows`), when it holds no window pointers.
- **Rules for window manager and window server code:**
  - Don't keep a window pointer from one frame to the next. Anything that does, like `pressed_window` or `ws->_fullscreen`, has to be cleared in `ws_remove`.
  - Don't put a window with `removed` set back into a list, or store it anywhere. `add`, `push_front` and `push_back` check it under `wm->spinlock`.
  - **Every change to the window lists holds `wm->spinlock`:** `add`, `remove`, `push_front`, `push_back` and the workspace switch.
  - The walks in `wm_default_draw`, `wm_default_mouse_event` and `ws_draw`'s collection of what changed don't take the lock. That's safe for two reasons:
    - a removed window keeps its `next` pointer until it's freed;
    - a window's `next` is set before it's published at the front, with `COMPILER_BARRIER()` between the two stores.

Syscalls run with interrupts enabled, so they can be preempted.

**Keyboard focus** (#22): keys, and F10, Alt+F4 and Alt+Tab, go to the focused window, `wm_focused_window`: the frontmost on the workspace without `GFX_NO_FOCUS`. The front window isn't always it: the taskbar has that flag, so a click on it brings it to the front and leaves the keyboard where it was.
- **`in_focus`,** which the title bar shows, is set only by `__wm_update_focus`, which every change to the window lists ends with, still holding the lock.
- **In fullscreen,** the keys go to the fullscreen window instead.
- **No focused window,** as on an empty workspace: keys are dropped.

**Mouse:** the window manager remembers which window got the press (`pressed_window`). A release always goes to that window, but it only counts as a click if the cursor is still over it. Clicks are handled at the cursor's arrow tip (`VESA_CURSOR_HOTSPOT_X`/`_Y`).
- **A press on the desktop** belongs to no window until it's released, so dragging it into a window doesn't press or click there (#221).
- **Reading it:** the driver queues each change of the buttons, folding the moves in between into the newest state, and `ws_draw` handles every queued state each frame (`mouse_get_event`). So a press and release within one long frame still make a click.
- **Clicks:** `GFX_EVENT_MOUSE` is a click, at `data`, `data2` in the window's content. It's sent on the release, if the press was on the content too, not on the title bar or the grip.
- **Title bar buttons** (close, minimize, maximize) act only on a release over the button the press was on (`pressed_button`, set in `gfx_default_mouse_down`, checked in `gfx_default_click`). So a drag from the content, or from another button, that ends on one does nothing; before, a selection or scroll bar drag released on the close button closed the window.
- **Dragging:** a press on a window's content, not one that grabs its title bar or resize corner, starts a drag (`wm->dragging`). The window gets:
  - `GFX_EVENT_MOUSE_DOWN` where the press was;
  - `GFX_EVENT_MOUSE_MOVE` each frame the mouse has moved while the button is held, wherever the mouse is;
  - `GFX_EVENT_MOUSE_UP` where the button comes up, then the click if that's over the window.
- **Presses elsewhere:** a window made with `GFX_NOTIFY_OUTSIDE_PRESS` gets a `GFX_EVENT_PRESS_OUTSIDE` when the button goes down on another window, the desktop or a transparent part of its own. The taskbar closes its menu on it (#21).
- **Coordinates** are relative to the content, so a move or release outside the window is negative or past its size: read `data` and `data2` as `int16_t`.
- **Modifiers:** `flags` has the modifier keys held, as on a key, so Shift+click is a press with `KEY_MOD_SHIFT`.
- **Double and triple clicks:** a press on the same window within `WM_MULTI_CLICK_MS`, 500 ms, and `WM_MULTI_CLICK_DISTANCE`, 4 pixels, of the last one counts one more, up to 3, then starts again. `GFX_EVENT_CLICKS(flags)` gives a press's count. The window manager keeps the last press's window (`click_window`), which `ws_remove` clears.
- **The queue:** a move replaces a move at the end of the window's queue (`gfx_push_event`), so a drag can't push other events out.
- **Destroyed windows:** `ws_remove` clears `pressed_window` and the drag, so nothing more is sent to a window that's going.

**Listing windows:** F12 logs the current workspace's windows to the serial log, front to back, with each one's rectangle, owner and flags (`wm_log_windows`). The shell's `windows` command prints the same list. Both copy the list under `wm->spinlock` with `wm_get_windows`, then print after releasing it.

## Terminal

**The pieces** (`kernel/terminal.c`, `include/terminal.h`, `kernel/kthreads/shell.c`):
- **A terminal,** `struct terminal`, keeps the text written to it in `textbuffer` and draws it into its window, `screen`.
  - **Writing:** kernel code writes with `twritef`, and programs with `SYSCALL_TERM_WRITE` (`terminal_write`).
  - **The log:** each line written is also copied to the serial log, as `term[<writer>]: <text>`.
- **The input line** is the line being edited after the text: the shell's prompt and command, or what a program reading a line has typed.
  - **Showing it:** `terminal_set_input` shows it, with the cursor's position, continuing the text's last line, and `terminal_hide_input` takes it away.
  - **Not part of the text:** it's never logged, and text written meanwhile goes before it.
  - **Editing it** (#148): the shell's line and a program's read are each a `struct terminal_line`, a buffer with its length and a cursor, edited by `terminal_line_key`.
    - **Keys:** Left and Right move the cursor a character, and Home and End to the start and end. Backspace deletes the character before the cursor, and Delete the one after it. Typing inserts at the cursor.
    - **The caller's keys:** Enter, Up, Down, Ctrl+C and Ctrl+D. Enter takes the whole line, wherever the cursor is.
  - **The cursor** is a block that doesn't blink: the character under it with its colors swapped, or at the end of the line, a cell past it.
    - **That cell is kept wherever the cursor is** (`__terminal_input_cells`), so moving the cursor never changes the layout. A line that fills its last row exactly takes another row for it.
- **The GUI shell** is a kernel thread per Terminal window, `shell()`.
  - **Its state:** a kalloc'd `struct shell`. Its PCB's `local` points to it, so commands running on its thread, like `reset` and `exit`, find it. `local_free` frees it however the thread exits.
  - **A command line:** the prompt, `:<directory>> `, and what's typed are the input line. Enter hides it, writes the same text into the output, runs the command with `exec_cmd`, and shows a new prompt after the output.
  - **An unfinished last line,** a program's or `cat`'s, gets a newline before the prompt (`terminal_end_line`).
  - **Keys:** the editing keys above; Up and Down through the last 32 commands (`SHELL_HISTORY_MAX`), each brought back with the cursor at its end; Tab, below; and Ctrl+C, which leaves the line in the output with `^C` after it, unless text is selected, which it copies instead (see "Selection and the clipboard"). A line holds `SHELL_LINE_MAX`, 1,088 bytes.
  - **Tab completion** (#149, `__shell_complete`) completes the word that ends at the cursor, split as `exec_cmd` splits it. Text after the cursor stays as it is, and an empty line completes nothing.
    - **The first word** completes from the commands `EXPORT_KSYMBOL` exported (`ksyms_command`), case and all, as `exec_cmd` matches them. Not every kernel function `exec_cmd` would also run.
    - **Any other word** is a path. It completes from the directory named before its last `/`, or the current one, in any case, as the file system matches names.
    - **One match** completes the word, with a space after it, or after a directory's `/`, nothing, so Tab goes on into it.
    - **Several** complete as far as they agree, and a second Tab in a row lists them below the line: the prompt and line as they were, the names sorted in columns as wide as the window (`terminal_columns`), down each column first, then the prompt and line again.
    - **Quotes:** a word with a space, or typed with a quote, gets a `"` before it, and one after once it's complete, as `cd "my projects/"`.
- **Text mode** (`textshell`) uses a terminal with the `terminal_ops_textmode` ops. It edits its line on its frame's bottom row, and shows no input line. It also ends an unfinished last line before a command's echo.

**Layout:** a graphics terminal lays out its text and input line at the window's size when it draws. It wraps lines at the window's width, and shows as much of the end as fits.
- **Spacing:** the same as the Editor's text: 5 pixels between the text and the window's edges (`TERMINAL_PADDING`), and rows 10 pixels apart, each character 1 pixel down its row (`TERMINAL_ROW_HEIGHT`, `TERMINAL_CHAR_Y`). A change to one should go to the other, which has `TEXT_PADDING`, `TEXT_ROW_HEIGHT` and `TEXT_CHAR_Y` in `apps/editor/edit.hpp`.
- **The scroll bar's width** is kept at the right whether the bar is shown or not, as the Editor keeps it, so the text doesn't move as the bar comes and goes (`__terminal_columns`).
- **What's kept:** the last 1,000 lines (`TERMINAL_MAX_LINES`), and at most 64 KB of text, newlines included (`TERMINAL_MAX_CHARS`), so the text buffer grows to 64 KB at most. A line too long to keep whole is cut in half (`__terminal_trim`).

**Scrolling back** (#147):
- **The view:** `view_top` is where in the text buffer the top row shown starts, or -1 while the view follows the end; `view_row` is that row's number.
  - **Moving it:** Shift+Page Up and Shift+Page Down (`terminal_key`) and the scroll bar move it a window's rows less one at a time, as the bar's track does. Page Up and Page Down without Shift go to the line.
  - **Following again:** a view moved as far as the last view follows the end again (`__terminal_update_view`). So does any key that goes to the line, Enter included, and a paste (`__terminal_follow`).
  - **New output** doesn't move a view scrolled back, which shows the same text until something moves it.
  - **A resize** keeps the view on the row that holds the character it started with.
  - **Dropping old text** moves the view with its text (`__terminal_view_dropped`), or to the text's new start when its top row goes.
  - **Where a view can't start:** on a row the input line starts, after a full row of text. Text written next would start that row, or a newline end the line before it, so `__terminal_row_index` gives -1 there, and the view follows instead.
- **The rows** are counted ahead, so printing costs only what's printed. `rows_lines` is the rows the finished lines before `rows_done` take, at `rows_columns` columns. `__terminal_count_rows` counts the lines finished since, or everything again at a new width.
- **The scroll bar** is libgraphic's (`lib/scrollbar.c`), drawn at the window's right edge, the window's height, while the text doesn't all fit and the window is tall enough for it.
  - **Built into the kernel too:** the kernel draws it with `scrollbar_paint`, filling the window itself (`__terminal_fill`).
  - **Drawn every commit while it's shown,** since scrolling the window's pixels moves it too, and cleared once it isn't: after `clear`, or once a resize or a shorter input line lets the text fit (`__terminal_draw_bar`).
  - **The mouse:** `terminal_mouse` gives it presses, and the moves and release after one, before anything counts clicks, so a quick second press on an arrow scrolls again.

**Drawing only what changed** (#118): the terminal remembers what's on screen, in its `drawn_*` fields.
- **A commit** clears the input line, draws the text added since, scrolling the window's pixels up when it reaches the bottom, and draws the input line after it. So a key typed, or the cursor moved, redraws only the input line's rows.
- **A view scrolled back** never scrolls the window's pixels. A full draw stops at the window's bottom. After that, a commit draws only the scroll bar, unless the view's rows reach text added since it was drawn (`__terminal_rows_down`).
- **Full redraws:**
  - the first draw, a resize and a color change;
  - text taken away: `clear`, `reset`, or an overlong line cut short;
  - an input line that ends higher than it did, once the text has scrolled;
  - the view moving, and a view scrolled back whose rows reach new text.
  - **After each command,** the shell asks for one with `terminal_invalidate`, since a command may draw into the window itself.
- **Who draws:** whichever thread commits.
  - **Other threads:** a thread writing to a terminal whose window isn't its own, like a program, draws at each newline it writes, or after each `terminal_write`.
  - **The window's own thread,** like the shell, draws when it commits.

**Threads:**
- **Sharing:** threads, programs and kernel threads started from a shell share its terminal.
  - **References:** each holds one, taken when its PCB is created (`terminal_get`) and released in `pcb_cleanup_routine` (`terminal_put`). The last frees the terminal.
  - **Outliving the shell:** a program started with `exec -d` can. Cleanup first takes the closing window away from the terminal (`terminal_release_window`), so the program's text goes only to the log.
- **The lock:** `terminal_lock` is held while the text or the input line changes, or the terminal draws.
  - **Taking it again:** the thread holding it can, since the ops call each other.
  - **Order:** take it before a window's `buffer_lock`, never after, and never inside `ENTER_CRITICAL`.

**Reading** (#113): `SYSCALL_TERM_READ` (`terminal_read`) reads a line typed at the caller's terminal. The C library's `stdin` uses it.
- **Who may read:** only the program its shell is waiting for. `exec` without `-d` makes it the terminal's `reader` before it can run. Any other caller gets end of input at once, since the shell is taking the keys.
- **Editing:** the line is edited on the input line, after what the program printed, with the shell's editing keys (`terminal_line_key`), typed in the shell's window. Enter adds the whole line to the text, so it's shown and logged as the program's.
- **End of input:** Ctrl+D on an empty line; Ctrl+C, which throws the line away, since RetrOS has no signals; or the window closing.
- **The kernel's own `scan`,** which `tcp` and the text shell's login use, reads the same way.

## Selection and the clipboard

**The clipboard** (`kernel/clipboard.c`, `include/clipboard.h`) is one text, of up to `CLIPBOARD_MAX`, 256 KB, as much as the Editor holds, without a terminating 0. Every program and kernel thread shares it.
- **Setting it:** `clipboard_set(data, size)` copies the text in, replacing the old one, and returns `size`. Too much, or no memory for the copy, returns a negative error code and leaves the old text.
- **Reading it:** `clipboard_get(data, size)` copies out as much as fits, and returns the whole text's size. So a size of 0 asks how big it is.
- **Who calls them:** kernel code directly; apps through `SYSCALL_CLIPBOARD_SET` and `SYSCALL_CLIPBOARD_GET`, with wrappers of the same names in `lib/syscall.c`.
- **The shell's `clip`** prints the clipboard as it is, or with arguments sets it to them, joined by single spaces as `echo` joins them, without a newline. It's a quick way to check what an app copied, from the serial log.

**In the Editor** (`apps/editor/edit.cpp`), the selection runs from `m_selAnchor`, -1 for none, to the cursor.
- **Keys:** Shift with an arrow, Home, End, Page Up or Page Down selects; Ctrl+A selects all; Esc clears. Ctrl+C, Ctrl+X and Ctrl+V copy, cut and paste through the clipboard. Typing, Enter, Tab, Backspace and Delete replace or delete the selection.
- **The mouse** (`handleMouse`): a press in the text puts the cursor at the nearest boundary between characters (`indexAtPoint`) and starts a selection; dragging moves its end; Shift+click selects from the cursor to there. A double click selects the word under the mouse, letters, digits and `_` or else a run of one character, and a triple click its line (`selectAround`). Neither starts a drag. Held above or below the text, a drag scrolls a row every `EDITOR_DRAG_SCROLL_MS`, so the loop waits for events without blocking meanwhile. The file tree still works on clicks, `GFX_EVENT_MOUSE`.
- **Collapsing the tree:** the toggle at the tree's top left, or Ctrl+B, collapses the tree to a bar at the window's left, and the toggle, or a click anywhere on the bar, opens it again at the width it had (`setTreeCollapsed`). The toggle is in the same place either way, so a second click undoes the first.
  - **While it's collapsed,** `m_treeWidth` is the bar's width, so everything right of the tree moves left without other changes.
  - **The tree's own scroll bar** stays placed where it was last drawn, over the text, so the event loop gives it no mouse events then.
  - **Ctrl+B does nothing while the mouse button is held** (`m_mouseHeld`), so a drag on the tree's border or scroll bar can't be cut off halfway.
  - **The tree's box:** to make room for the toggle, the Editor moves the tree's white box 4 pixels left and 6 down, and leaves out its "Tree View" title (`TreeView::setBox`). TreeView lays out its rows, clicks and scroll bar from the box's corner. A change there has to keep doing so: Finder's tree uses the defaults, so it would still look right while the Editor's rows and clicks stopped lining up.
- **Refreshing the tree** (#141): the button at the tree's top right, or Ctrl+R, reads the tree again, keeping open the folders that are (`refreshTree`, `TreeView::refresh`). Opening a folder reads it again too.
  - **The button** is the toggle's mirror image, as big and as far down, with its right side at the white box's right, 8 pixels in from the tree's edge (`EDITOR_TREE_REFRESH_RIGHT`). That leaves it clear of the border's drag, which starts at the next pixel. It's hidden while the tree is collapsed, but Ctrl+R still works then.
  - **Its icon** is `refresh_7.bmp`, 7 by 7, centered on the button's 9 by 7 face: a round arrow, with a solid head at its top right pointing round to its tail. Its first version, 8 by 7, looked squashed. A missing icon's 16 by 16 placeholder doesn't fit, so it's left off.
  - **Ctrl+R does nothing while the mouse button is held,** as Ctrl+B doesn't.
- **Pasting** inserts the text exactly as it is, without the `}` typing a `{` adds. What doesn't fit in the 262,143 characters the Editor holds is left out, and the status line says so. The room is made first, so a paste without the memory leaves the selection as it was.
- **The text** is one array, `m_textBuffer`: `m_bufferHead` characters, at most 262,143, then a 0 (#213). Everything reads it as it is.
  - **Its buffer** starts at `EDITOR_BUFFER_MIN`, 16 KB, or as much as the file opened needs, and doubles as edits need, up to `EDITOR_BUFFER_SIZE`, 256 KB (`reserveText`). A new text shrinks it back (`shrinkText`). So a pointer into the text is no good after an insert.
  - **A bigger file,** or one the memory can't hold, opens read-only, showing what fits (#133).
  - **Changing it:** only through `bufferInsertChar`, `bufferInsertText`, `bufferDeleteChar` and `bufferDeleteRange`, which move the rest of the text with `memmove`. Each refuses, changing nothing, what doesn't fit.
  - **Before #213** the text was also kept as a rope, a list of 256-byte chunks, each a `malloc`, which every edit then copied back into the array. Nothing else read it, so it only cost time and memory.
- **Drawing:** `drawSelection` draws the selection's background before the text, laying rows out as `reDraw` does.
- **Laying out text** (#135): everything that works out where text is on screen places its characters with `TextLayout`: drawing, the cursor, the selection, clicks, wrapping and scrolling. So a change to how text is laid out goes there, or they stop agreeing and clicks and the cursor land on the wrong character.
  - **Tabs** are blank space to the next multiple of `EDITOR_TAB_WIDTH`, 4 columns, counted from the row's start. A tab that doesn't fit at a row's end starts the next row. The Tab key still inserts 4 spaces.
  - **The status line's `Col`, and Up and Down,** count columns along the whole line, as a desktop editor does (`lineColumn`). Up and Down land on the nearer side of a tab.
  - Other bytes outside 32 to 126, like a Windows line end's `\r`, are drawn as `?`.
- **Coloring C** (#143): only a `.c` or `.h` file's text, in any case (`isCPath`, set as `reDraw` starts). The colors are the `EDITOR_COLOR_*` constants in `edit.hpp`, one per kind of token, to change in one place.
  - **Keywords:** C99's 37 (`editor_keywords`), as types, storage classes and qualifiers, or control flow and `sizeof`. A keyword at the start of a longer name, like `int32_t`, isn't one (#142).
  - **The lexer,** `CLexer`, colors each character from what's before it on its line, and the state the line starts in: in a block comment, in a preprocessor line continued onto it, or both (`EDITOR_LEX_COMMENT`, `EDITOR_LEX_PREPROC`).
    - **Comments:** `//` to the line's end, and `/*` to the next `*/`, across lines.
    - **Strings and character constants** run to the next quote not escaped with a backslash, or else to the line's end.
    - **Numbers:** a word starting with a digit, or with `.` and a digit, through the letters, digits, `_` and dots after it, so `0x1F`, `10UL` and `1.5e3`.
    - **Preprocessor lines:** a line whose first token is `#`, after nothing but blanks and comments, is one color but for its comments, strings included. A `\` at its end, or a comment still open, carries it onto the next line. A `//` comment or a string ending in `\` doesn't go on, unlike C.
  - **Where it starts:** `reDraw` lexes from the start of the view's line, in the state `lexStateAt` gives. That's lexed from the nearest line before it whose state is kept: a checkpoint, kept at every 256th line's start (`EDITOR_LEX_LINES`) and worked out as drawing needs them, or the anchor, the view's line when it was last drawn.
    - **Edits:** the `buffer*` functions drop the checkpoints and anchor after the change (`lexEdited`), since a line's state depends only on the text before it. `resetLines` drops them all.
    - **The cursor's character,** drawn again over its block, takes its color from the same pass.
  - **Tests:** `run.sh tests` compares every character drawn with a reference lexer in the test, which scans a token at a time from the text's start, over random texts, views and widths, and checks the states kept after random edits, undos and redos.
- **Not passing over the whole text** (#213): what a key does shouldn't take passes from the text's start, or it grows with the file. `tests/editor/run.sh bench` counts the characters each key lays out and compares with a newline.
  - **Lines:** `lineNumberAtIndex` and `indexFromLine` count from the line anchor (`m_anchorLine` at `m_anchorIndex`), a line whose start is known, and move it to where they end up, so they cost the distance from the last lookup, usually a screenful. `countLines` is `m_lineCount`. The `buffer*` functions keep both right as they change the text, and `resetLines` sets them when it's replaced.
  - **Rows:** rows never cross a newline, and `TextLayout` starts each line afresh, so the rows around a place are found from its line's start (`prevVisualRowStart`, `setScrollFromIndex`).
  - **Following the cursor:** `ensureCursorVisible` moves the view a row at a time, each costing its line. Below the view, it lays out the cursor's row once, then counts it down a row for each row the view moves.
  - **The scroll bar's rows,** and the rows below the view that paging and drag-scrolling need, come from counts kept for the current width: `m_totalRows`, and a row anchor, a line start with the rows above it (`rowsBeforeLine`, `rowsAbove`, `rowsBelow`, `textRows`). A new width counts them again (`countRows`); the `buffer*` functions adjust them by the rows the edited lines gain or lose. `rowsFrom` still counts in full, and the tests check the kept counts against it.
  - **C's colors:** the lexer starts from the anchor, the view's line when it was last drawn, so a key lexes the view's lines. A jump far down lexes the distance once, leaving a checkpoint every 256 lines; one far up lexes from the checkpoint before it. `run.sh bench` counts the characters lexed.
  - **What's left that grows with the text:** opening and saving, Find's count, and jumps far away (Ctrl+G, Find, Ctrl+A, a far undo), which cost a few passes over the distance. `tests/editor/run.sh bench` shows each.
- **Undo** (#161): Ctrl+Z undoes, and Ctrl+Y or Ctrl+Shift+Z redoes.
  - **Recording:** the four functions that edit the text, `bufferInsertChar`, `bufferInsertText`, `bufferDeleteChar` and `bufferDeleteRange`, record each change, next to #119's brace tracking. So the `}` that `{` adds, paste and cut are covered too. Undo and redo go through the same functions, with `m_undoing` set so they aren't recorded.
  - **Steps:** `putChar` groups a key's changes into a step. Characters typed one after another join one step, as does a run of Backspaces or of Deletes; Enter, Tab, paste and cut are a step each. A step is at most one delete and one insert at the same place, and keeps the cursor and selection from before it, which undo puts back.
  - **Applying a step:** undo and redo take the old text out, then put the new text in (`undoApply`). They check first that the result fits, so a failure changes nothing. It always fits, since it's the text from before or after the step.
  - **Memory:** one block, allocated at the first edit, from 16 KB doubling to 1 MB (`EDITOR_UNDO_MAX`, four times the text's limit, so a full paste over a full text fits as one step), then dropping the oldest steps. A step bigger than that would turn undo off for the rest of the text. Without the memory, editing goes on unrecorded. `clearHistory` frees it, so opening a file starts afresh.
  - **Unsaved changes:** `hasUnsavedChanges` compares the history's position with the last save's, so undoing back to it clears the `*`. Without a history, it's `m_dirty`, as before.
- **Go to line and Find** (#137): Ctrl+G and Ctrl+F open a prompt on the status line. Esc, or the key that opened it, closes it, and Enter with nothing typed does too.
  - **Go to line:** `Go to line (1-N): `, or `Line: ` when the window is too narrow. Enter moves the cursor to the start of the line typed, clamped to the lines there are, clears the selection and closes the prompt (`goToLine`).
  - **Find:** `Find: `, filled in with the selection if it's on one line and fits, or else the last search. Filled-in text is highlighted, and the first key typed replaces it. Enter selects the next match after the cursor, or after the selection's start, and Shift+Enter the one before, going round the end (`findNext`). The prompt stays open and shows `3 of 12` or, in red, `Not found`. Esc leaves the match selected.
    - **Matches** are exact, case included, and every place the text has one counts, overlapping ones too, so the steps and the count agree: `aa` is in `aaaa` 3 times.
    - **Searching on Enter, not as you type,** because each search redraws the whole text, and the Editor draws a character per system call (#208).
  - **The prompt** (`m_prompt`, `promptKey`) takes every key while it's open: `putChar` hands them over before anything else, so no key can edit the text behind it. A line number takes up to 6 digits (`EDITOR_LINE_DIGITS`), and Find up to 64 characters from 32 to 126. A mouse press anywhere closes it first, then does what it does.
  - **Drawing:** the status line goes through `drawStatus`, which draws the prompt while one is open, so a redraw or a resize keeps it. Find's text, when it doesn't fit, shows its end after `...`; the count goes first, unless that leaves less than 4 characters of the text.
  - **Where it lands** (`revealRange`): a line or match already in view doesn't scroll. Otherwise the view puts its start in the middle, or lower when that would show rows past the text's end.

**In a Terminal** (`kernel/terminal.c`), the selection is the text between `sel_anchor`, -1 for none, and `sel_end`, as indexes into the text buffer. The input line, the prompt and what's being typed, isn't selectable.
- **The mouse:** `terminal_mouse` handles presses, drags and releases. A press starts a selection, a drag moves its end, and a release without a drag clears it. Shift+press moves the end of the selection there is. A double click selects a word and a triple click a line, as in the Editor (`__terminal_select_around`). `__terminal_index_at` maps a point to a character with the layout `__terminal_draw_all` uses, a point above or below the rows shown to the first or last of them.
  - **Dragging past the rows shown:** held above or below them, a drag scrolls a row every `TERMINAL_DRAG_SCROLL_MS`, 50 ms, selecting to the row that comes into view, as the Editor's does (`terminal_drag_tick`). The shell's loop waits for events only that long while `terminal_drag_scrolling` says so, and a program's read ticks between its polls.
- **The keyboard:** `terminal_key` takes the selection's keys before the shell or a reader sees them. Shift with an arrow moves the selection's end a character, or a row on screen, starting a selection at the end of the output if there's none. Ctrl+Shift+A selects all the text kept, and Esc clears. Up and Down without Shift still go through the shell's history.
- **Copying:** Ctrl+Shift+C copies the selection, and so does Ctrl+C when something is selected, which also clears it. With nothing selected, Ctrl+C cancels the line, or ends a program's read, as before.
- **Pasting:** Ctrl+V and Ctrl+Shift+V add the clipboard's text to the terminal's pending input (`pending`), with tabs made spaces and other control characters but newlines left out.
  - **Taking it:** the shell types it into its line at the cursor, running the line at each newline, as Enter would (`__shell_type_pending`). `__terminal_scan_graphics` takes it before new keys, so a program reading lines gets the pasted lines in turn, and the shell types what's left after it exits.
  - **Ctrl+C** in a program's read throws away what's pending. Closing the window frees it with the terminal.
- **Who calls them:** whoever is reading the window's events: the shell's loop, or `__terminal_scan_graphics` while a program reads a line. While a program runs without reading, the events wait in the window's queue (#131).
- **Drawing:** selected characters are drawn with the text and background colors swapped, and a selected newline as a cell. A change to the selection redraws the window in full. New output is never selected, so the drawing that adds only new text is unchanged, and scrolling the window's pixels moves the highlight with its text.
- **Following the text:** dropping text from the buffer's start moves the selection, which shrinks or goes with what's dropped (`__terminal_selection_dropped`). `clear` and `reset` clear it.

## File system

**Layers** (`fs/`):
- **`fs.c`** is what the kernel's commands and the file syscalls call: `fs_open`, `fs_read`, `fs_write`, `fs_seek`, `fs_stat`, `fs_readdir`, `fs_mkdir`, `fs_unlink`, `fs_rmdir`, `fs_rename`, `fs_touch`, `fs_chdir` and `fs_getcwd`.
  - **Paths:** it normalizes every path before the file system sees it (`fs_path_normalize`): absolute, without empty, `.` or `..` parts, and without a trailing slash. A relative path starts from the current process's directory. A path is at most `FS_PATH_MAX`, 512 bytes.
  - **Errors:** everything returns a negative code from `include/errors.h`, never a bare -1: e.g. `ERROR_FILE_NOT_FOUND`, `ERROR_PATH_NOT_FOUND` (a directory in the path), `ERROR_IS_DIRECTORY`, `ERROR_NO_SPACE`. `error_get_string` gives the message.
- **`fatfs_iface.c`** implements `struct filesystem_ops` on FatFs, and **`fatfs_port.c`** gives FatFs its disk, clock, memory and lock hooks.
- **The disk:** `fatfs_port.c` reads and writes it a sector at a time, through `kernel/diskdev.c`, with the IDE driver, `drivers/ata.c`. The driver polls the drive, and keeps other threads off it with a mutex, not by turning interrupts off, so a transfer can be preempted (#196). `acquire` can block, so nothing may call the driver with interrupts off, or from an interrupt handler.
  - **Writes go into the drive's cache,** and reach the disk itself when FatFs ends a sync with `CTRL_SYNC`, which flushes it (`disk_flush`, `ata_flush`). That's once per `fs_write`, `fs_unlink` and the like. The virtual disk has no flush.
    - **On the Dell's 5400 rpm drive** (#219), `iobench 256` wrote at 16 KB/s while the driver flushed after every sector (16,329 ms). Flushing once per sync, it writes at 58 KB/s (4,401 ms), about 69 ms per 4 KB write, and files saved survive a power cut. Reads didn't change: about 2 ms a sector (#200).
    - **Not measured:** how much of those 69 ms is the flush. If it's most of it, the cost is per write more than per sector, so a program making many small writes, like stdio's 1 KB ones, gains least, and only syncing less often than every write would speed it up.
- **`fatfs/`** is FatFs R0.16, vendored with its two official patches. `ffconf.h` turns on long names (with a heap buffer), code page 437, `f_mkfs`, labels, `f_utime` and reentrancy (one mutex per volume). `FF_FS_RPATH` is 0, since `fs.c` resolves relative paths itself.
  - **`FF_FS_LOCK` is 0,** so nothing stops one process deleting, renaming or writing a file another has open, which can corrupt the disk (#109).
- **Mounting:** any FAT12, FAT16 or FAT32 volume, at sector 0 or in the partition table's first entry.

**Files and directories:**
- **Descriptors** are per process: 32 each, from 3, kept in `fs.c` by PID because `struct pcb` is packed. A process's threads share its table. Exiting closes what's left open (`fs_close_files_of`). Files opened before any process runs use `fs_boot_files`.
- **Reads and writes** go to the file's position, which they advance and `fs_seek` moves (from the start, the current position or the end). `fs_read` returns 0 at the end.
  - `FS_FILE_FLAG_TRUNCATE` empties a file as it's opened, and `FS_FILE_FLAG_APPEND` writes at its end.
  - A write can't start past the end of the file. Each write is synced to the disk as it's made, and the drive's cache flushed, before it returns. A short write means the disk is full.
  - **Creating or truncating a file** is synced the same way, by `fs_open`. A close reports no errors, so before #219, a failure creating an empty file, as `touch` does, went unreported.
- **Directories** are opened read-only and listed with `fs_readdir`, which gives each entry's long name, size, attributes and last write time (`struct fs_dirent`), and leaves out `.` and `..`. Reading a directory like a file fails with `ERROR_IS_DIRECTORY`, and opening one for writing is refused (#86).
- **Names** are case-insensitive, and keep the case they were made with. A long name has an 8.3 alias that FatFs makes up; `fs_stat` and `fs_readdir` report the long name as stored. `fs_same_entry` tells whether two paths are one file or directory, however each spells it, by where it is on the disk.
- **Moving:** `fs_rename` also moves between directories. It refuses an existing destination, and a directory moved inside itself, which FatFs would do, losing the directory. Renaming to the same name in another case works, which is how `mv docs Docs` changes only the case.
- **The current directory** is per process, kept in `fs.c` by PID. A new process or kernel thread starts in its creator's, and a thread shares its process's. Each shell window is a kernel thread with its own.

**In the shell:** `ls`, `cd`, `pwd`, `mkdir`, `rm`, `rmdir`, `mv`, `cp`, `find`, `touch`, `cat` and `xxd`, in `kernel/cmds.c`. `touch` dates a file or directory now, and creates an empty file where there's nothing. `cat` prints files exactly as they are, one after another, and `xxd` prints a file's bytes in hex. `mv` and `cp` put the source inside a destination that's a directory, as on Unix; `cp` copies files, not directories. Quote names with spaces. The prompt shows the current directory, `:/my projects> `. It follows the output, and each command stays on screen after it, as in the log.

**In apps:** `open`, `read`, `write`, `seek`, `fclose`, `stat`, `readdir`, `mkdir`, `unlink`, `rmdir`, `rename`, `chdir` and `getcwd` in `lib/syscall.c`. Finder and the tree view (`apps/utils/TreeView.hpp`) list with `readdir`. The tree view reads `/` when it's made, and any other directory only when it's expanded, or a file in it is revealed (#212), so the Editor starts without reading the whole disk.
  - **Reading again** (#141): a directory is read each time it's expanded, so it shows what's there now. `refresh` reads the tree again, keeping expanded the directories that were and still are, read again too, and the scroll position. Both read into fresh nodes first (`reloadDirectory`), so a directory that can't be read stays as it was.
  - **Icons:** a file's row shows an icon by how its name ends, in any case (`tree_icon_endings`): `.c` `cfile_16` and `.h` `hfile_16`, a page with the letter on it; `.txt` `text_16`, Finder's notepad; `.htm` and `.html` `html_16`, a page with lines of text and a globe over its corner; `.cfg` `cfg_16`, a page with a gear over its corner; and `.bmp` `image_16`, a blank page with an apple in the gear's place. Anything else, `.sh`, `.o` and `.out` included, shows `file_16`. To add one, add its BMP, a `TREE_ICON_*`, its name in `tree_icon_names`, and its endings. `tests/editor/run.sh tests` checks which icon each row draws.

**The disk image** (`tools/build.c`): `mkfs.fat` makes a 32 MB FAT16 volume whose reserved sectors hold the bootloader and the kernel.
- **Sectors 0–3** are the bootloader, around the boot sector's FAT fields, with a partition entry covering the disk.
- **The kernel** starts at sector 4. The reserved sector count (boot sector offset 14) is the kernel's sectors plus 4, which is how the bootloader knows how much to read.
- **`make img`'s `sync`** then copies `rootfs/` onto the volume.

**The virtual disk:** `login` formats it with `fs_format`, which runs `f_mkfs`. At 1 MB that's FAT12.

**Testing:** the `test-filesystem` skill. `tests/fs/run.sh` runs the real `fs.o` and `fatfs.o` on disk images through `tests/fs/fstool`, and compares the result with mtools and `fsck.fat`, in the Docker builder, without booting. Then check syscalls, the shell and apps in QEMU.

## C programs

A program in standard C is built on RetrOS's C library (`libc/`), with TinyCC on RetrOS or in the builder, or with the builder's gcc. RetrOS's own apps (`apps/`, "Writing an app") use `libcore` and `libgraphic` instead, which aren't standard C.

**The C library** (`libc/`, its `README.md`):
- **What it is:** musl, a whole release vendored in `libc/musl/` with its three security patches, of which `libc/Makefile` builds a part: strings, stdio, the stdlib, math, time, the environment, `setjmp`. RetrOS's own code in `libc/src/` does the startup, the POSIX calls on RetrOS's system calls, `errno` and `malloc`.
- **How it fits RetrOS:**
  - `libc/arch/` replaces two of musl's i386 headers by coming first in the include path, so musl's files stay unmodified:
    - **The current thread:** musl finds it through `%gs`, which RetrOS doesn't set up, so it's one static structure, shared by a program's threads.
    - **Linux system calls:** the ones musl's own code makes, like stdio's `writev`, go to `libc/src/linux.c`, which does them with the library's functions; the rest return `ENOSYS`.
  - **The kernel's numbers:** system call numbers, error codes and file flags come from the kernel's own headers, which the library includes next to standard ones: `syscall_helper.h`, `errors.h` with `ERRORS_CODES_ONLY`, and `fs/fs_types.h`.
- **Where it's installed:** headers in `/usr/include`, and `libc.a` and `crt1.o` in `/usr/lib`, with empty `libm.a` and friends as musl has them. In the repo, `rootfs/usr/`.
- **How programs behave:**
  - descriptors 0 to 2 are the terminal. `stdout` is line-buffered. `stdin` reads lines typed at the terminal, if the program is the one its shell is waiting for; otherwise it's at its end;
  - RetrOS's errors become `errno` values;
  - `rename` replaces an existing file;
  - the clock has whole seconds of local time. `CLOCK_MONOTONIC` has milliseconds since boot, for timing;
  - at most 4 MB of heap and 64 KB of stack.
- **Not yet:** thread safety, `dup`, `exec`, signals, exit codes and windows (#117).

**Building a program:**
- **TinyCC on RetrOS:** `exec /bin/tcc.o main.c -o main`, then `exec main`, or `exec /bin/tcc.o -run main.c`.
- **TinyCC in the builder:** `apps/tcc/bin/i386-retros-tcc main.c -o main`, with the same defaults, finding the library under `rootfs/`.
- **gcc in the builder:** include `libc/program.mk` and link with its `STDC_*` variables (`libc/retros.ld`).
- **Either way, a program** is a flat binary at `0x1000000`. RetrOS starts it at its first byte, so `crt1.o`'s `_start` comes first, and `.bss` is written into the file as zeros, because RetrOS maps only what's in the file.

**TinyCC** (`apps/tcc`, its `README.md`):
- **Patches:** upstream's tree in `tinycc/`, with a few, each marked `RetrOS` in the code:
  - a RetrOS target, which predefines `__retros__`, not `__linux__`;
  - code sorted first;
  - `.bss` in flat binaries;
  - `-run` using TCC's own C library through a generated symbol table, since the program would have no set-up library of its own.
- **Settings:** `apps/tcc/config.h`, in place of what TCC's configure script writes.
- **Its own files** are in `/lib/tcc`: headers, `libtcc1.a` (64-bit arithmetic and the like) and `runmain.o` (for `-run`).

**Benchmarks:** `apps/bench` builds two with gcc, `/bin/cpubench.o [ROUNDS]`, a prime sieve, and `/bin/iobench.o [KB]`, which writes, reads back and deletes a file in the current directory. Each does the same work every run and prints its time in milliseconds, from `CLOCK_MONOTONIC`.

**Testing:** the `test-c` skill's harness (`tests/c/run.py`) runs C programs and TinyCC's own tests on RetrOS, compiled with gcc and the cross compiler, and with `--native`, with `/bin/tcc.o` on RetrOS.

## Kernel facts that have mattered

- **How memory is divided:** `memory_map_init` (`kernel/memory.c`) divides the memory between 1 MB and 16 MB. With `-m 32m` that's 15 MB:
  - **1–11 MB, the kernel heap (`kalloc`):** whatever the other regions leave, 10 MB (#11).
  - **11–12 MB, permanent memory (`palloc`, never freed):** a fixed 1 MB. It holds the network card's buffers and the heap's bitmap, 69 KB, so most of it is unused.
  - **12–16 MB, pages:** a quarter of the memory. The first 256 KB is the page-table pool for the kernel's own tables (`vmem_manager`, 6 pages used); the rest is pages for processes (`vmem_default`: page tables, code, stacks, `malloc`).
  - **The memory above 16 MB isn't used.** The kernel's 1:1 mapping ends at 16 MB, where process code is mapped (`VMEM_DATA`). #56 covers moving it and using all of memory.
  - The sizes are in `include/memory.h`. The shell's `meminfo` shows each region's use.
- **Pages come from `vmem_alloc` as their last user left them.** Clear any page used as a page table or directory, as `vmem_init_process` does: one that isn't cleared maps whatever its page held.
- **A process's `malloc` system call** (`vmem_stack_alloc`) allocates from regions of pages in its heap, one page table at `VMEM_HEAP`, so 4 MB at most (`VMEM_HEAP_SIZE`).
  - **New regions** go in the first gap between regions that fits, or after the last.
  - **Freeing a region** unmaps its pages, and `vmem_unmap` flushes each from the TLB.
  - **The C library** asks for blocks of 128 KB or more and divides them itself (`libc/src/malloc.c`); `libcore` apps make a system call per allocation.
- **Programs** are up to `PROGRAM_MAX_SIZE`, 2 MB, mapped at `VMEM_DATA` through one page table.
- **`kalloc` panics when the heap is full.**
  - The heap is first fit, in 256-byte blocks.
  - **Finding room** (#209): a search starts at `__kmemory_first_free`, below which every block is in use, and takes a byte of the bitmap at once when its 8 blocks are all in use, or all free. It finds the same blocks a search testing every block from block 0 would, so allocations land where they always have. Searches move the hint up past blocks in use, and `kfree` moves it down to the blocks it frees. Before, every search tested each block from block 0, and the Editor spent 92% of its startup searching.
  - `kalloc` panics with "Out of memory!" rather than returning NULL.
  - Use `kalloc_try` for large allocations that are allowed to fail.
  - Starting a program or thread uses `kalloc_try` for the load buffer, the kernel stack and the window buffer. Running out returns `-ERROR_ALLOC`, which `exec` and the Start menu report. Smaller allocations along the way still use `kalloc`. Keeping a reserve, so a launch can't take the last free memory, is #31.
  - Every window's buffer comes from this heap, apps' included. At 1024×768 a maximized window's buffer is ~715 KB, and the window server's composition buffer and screen copy are 768 KB each. At 1366×768 on the 3147, whose rows are 1408 bytes, they're 1,056 KB each, and a maximized window's buffer ~960 KB.
- **The time of day:** `get_current_time` (`drivers/rtc.c`) returns exactly what the CMOS real-time clock holds; the OS has no time zones. The Makefile starts QEMU with `-rtc base=localtime`, so the clock shows the host's local time (#19). #20 covers keeping the RTC in UTC with an offset setting.
  - It reads the RTC with interrupts off. Selecting a register (port `0x70`) and reading it (`0x71`) are separate accesses, and a thread switch between them lets another thread change which register gets read.
  - `struct time`'s `year` has two digits. `get_current_time` sets `centuary` to 20, so the full year is `centuary * 100 + year`.
- **Showing a time or date:** use `time_format_time` and `time_format_date` (`include/timefmt.h`), not your own format string. The taskbar, the Clock window and `ls` all use them.
  - **Settings:** they follow the `[time]` section of `rootfs/sysutil/default.cfg`:
    - `clock=12h` or `24h`;
    - `date=mdy`, `dmy` or `ymd`.
    The defaults are 12h and mdy.
  - **Changing them:** the settings are read on every call, so `conf load sysutil/default.cfg` applies them right away. The taskbar redraws its clock once a minute.
  - **Screen space:** size buffers and screen space with the `TIME_FORMAT_*_MAX` lengths, which cover every setting. The kernel's printf has no `%02d`, so the formatters pad the numbers themselves.
- **File dates:** FAT keeps the time of each file's last write. FatFs sets it from `get_fattime` (`fs/fatfs_port.c`), which reads the RTC, as does `fs_touch`, which the shell's `touch` uses. `fs_stat` and `fs_readdir` report it as a `struct time` in `struct fs_dirent`'s `written`, with a `centuary` of 0 for none.
  - Files `make img` copies in get the build container's clock, which is UTC. So they look a few hours off from files created in RetrOS, which use the host's local time.
- **Timers and sleeping:** the timer interrupts 250 times a second (`TIMER_HZ`, in `include/timer.h`), chosen in #193: 1000 Hz cost about 2% of a busy program's time in QEMU, and 100 Hz let input wait up to 21 ms while one ran, against 10 ms at 250 Hz. `sleep(ms)`, timeouts and `CLOCK_MONOTONIC` read the kernel's clock, `timer_get_ms()`, milliseconds since boot; `timer_get_interrupts()` counts the timer's interrupts. PCB sleep deadlines are `uint32_t`; a 16-bit field used to overflow after ~65 s.
  - **Waiting for something, with a timeout:** `kernel_wait(ms)` blocks the thread until `pcb_wake` wakes it or `ms` have passed (#198). The scheduler checks the deadline as it does a sleeping thread's, so while the CPU is halted, both end at the next timer interrupt after it (see "Idling"). To not miss a wake, check for what you're waiting for with interrupts off, and call `kernel_wait` before turning them on, as `netd` does: a wake then can't come in between.
  - **The clock reads the CPU's time stamp counter (TSC),** not the interrupt count, since interrupts can be lost: about 21% of them in QEMU at 1000 Hz (#193), and, until the disk driver stopped turning interrupts off, some during disk transfers (#196). At boot, `init_pit` measures the TSC's rate against PIT channel 2's counter, not its interrupts, and logs it (`[TIMER] TSC: 1000.081 MHz`). Without a TSC, or if the measurement fails, the clock counts interrupts and logs why. In QEMU it keeps within 0.1% of the host's clock.
  - **A CPU whose speed changes** (power management, mostly 2000–2008 laptops) also changes its TSC's rate, so the clock would drift there (#195).
  - **Checking the clock:** the shell's `uptime` prints the clock, the timer interrupts handled and the TSC, and `qctl.py clock` compares them with the host's clock (the `run-in-qemu` skill). `qctl.py start --qemu-args "-cpu qemu32,-tsc"` boots a CPU without a TSC.
- **The scheduler's queues:** the scheduler runs from the timer interrupt, with interrupts off, and uses the PCB queues. So each queue operation runs with interrupts off (`QUEUE_CRITICAL` in `kernel/pcb_queue.c`), not under a spinlock. Don't guard anything the scheduler uses with `spin_lock`: if the timer preempts a thread holding the lock, the scheduler waits for it on that thread's stack, yielding into itself until the kernel stack overflows.
- **The critical-section count and switches:** `__cli_cnt` is one count for all threads, so `sched_default`, `sched_block` and `sched_exit` switch at a depth of 1, and a thread gets its own depth back when it's switched in again.
  - A thread that switched deeper used to leave the count above 0 for the others until it ran again, with interrupts off whenever threads yielded on their own. A thread blocking on a mutex did that: `acquire` blocks inside its own `ENTER_CRITICAL`.
  - The hardware interrupt stub doesn't touch the count, so `LEAVE_CRITICAL` in an interrupt handler can turn interrupts on before the handler ends. Code that handlers call, like `pcb_wake`, saves and restores EFLAGS instead.
- **Killing threads:** `pcb_kill`, the shell's `kill`, stops a thread or program. One marked ZOMBIE is never run again; the scheduler hands it to `workd` to clean up.
  - **A program in user mode,** or one of its threads, is marked ZOMBIE at once. It holds no kernel locks.
  - **A program in a system call** (`in_kernel`) may hold kernel locks, like the window's `buffer_lock` that a write to its terminal takes. It gets `kill_pending` instead, and `system_call` exits it when the call returns (#132).
    - **Waits stop:** `pcb_kill` wakes a sleeping or blocked program, and the waits that may not end on their own check `kill_pending` and return: a line typed (`__terminal_scan_graphics`, and in text mode `__terminal_scan_textmode` and `kb_get_char`), a window event (`gfx_event_loop`), `pcb_await`, and a socket's data or connection. A new wait like them should check it too.
    - **A mutex waiter** isn't in the scheduler's queue until `release` gives it the lock, so waking it changes nothing: it gets the lock, finishes the call, and exits.
  - **A kernel thread** is always in the kernel, with no safe point to stop at, so it's marked ZOMBIE wherever it is, and locks it held stay held. Cleanup releases only its terminal's lock (`terminal_release_window`).
  - **A program's threads,** when it exits or is killed, are still marked ZOMBIE wherever they are, in a system call too (#160).
  - **What it refuses:** a pid with no thread; the threads the kernel starts at boot, whose user is `system` (`idled`, `workd`, `wind`, `netd`); and the caller, which can exit instead.
  - **Waking a thread** that blocked itself, waiting for something, is `pcb_wake`'s job, never `state = RUNNING`: that brings back a thread killed while it waited. `release` hands a mutex only to a waiter that wasn't killed.
- **Printing from programs:** `SYSCALL_TERM_WRITE` (`terminal_write`) writes a buffer to the program's terminal in one call, and the terminal draws only what it adds ("Terminal"). A program's unfinished last line goes to the log when it exits.
- **Fixed offsets:** `struct pcb` fields above the "DO NOT CHANGE ABOVE" marker are read by assembly at fixed offsets. The ISR stubs in `kernel/irs_entry.s` build exactly the frame described by `struct registers`.
- **User stacks:** a process's stack, and each of its threads', is `VMEM_STACK_PAGES` pages below `VMEM_STACK`, 64 KB, all mapped when it starts. Exiting frees them. Growing on demand instead is #115.
  - **A double free:** `[VMEM] Double free or invalid free for page N` in the log means something freed a page twice. Every exit logged it until #12 was fixed, so now it points to a new bug.
  - **Checking for a leak:** in lldb, compare `p vmem_default->used_pages`, the pages in use, before and after, e.g. stopping on `meminfo` both times. Opening and closing an app should leave it unchanged.

## Writing an app

1. **Create the app:** add `apps/<name>/<name>.cpp` and a `Makefile` (`APP_NAME`, `APP_OUTPUT := <name>.o`, `APP_LIBS := -lcore -lgraphic`, `include ../app.mk`). Then add the name to `APPS` in `apps/Makefile`.
   - **Any name works:** RetrOS reads long names, so `mandelbrot.o` is opened by that name. (Before the FatFs move, names had to fit 8.3.)
2. **Write the window:** subclass `Window` from `apps/utils/Graphics.hpp`. A frame loop should:
   - drain events;
   - handle `GFX_EVENT_EXIT` and `GFX_EVENT_RESOLUTION`;
   - draw;
   - `sleep(ms)`.
   `apps/breakout`, `apps/calc` and `apps/cube` follow this pattern.
3. **Math:** `libcore` has no libm. `sin_60`/`cos_60` in `lib/libc.c` are 6° tables, offset by 90°: `cos_60[i]` is sin(6i°), and `sin_60[i]` is −cos(6i°). Avoid 64-bit integer division.
4. **Files:** the file syscalls are in `lib/syscall.c` and `include/lib/syscall.h`; see "File system" for how they behave. They return negative codes from `include/errors.h`, and `error_get_string` (in `libcore`) gives a code's message.
5. **Icons and pictures:** draw one in any image editor, export a 24- or 32-bit BMP, convert it with `bin/bmptool import` into `rootfs/sysutil/icons/` ("Colors", under "Graphics system", has the format), load it with `gfx_load_icon`, and draw it with `drawImage`. Build `bmptool` on the Mac somewhere other than `bin/`, as `tests/images/run.sh` does. Don't compile image data into an app.
6. **Input beyond clicks:** for dragging, handle `GFX_EVENT_MOUSE_DOWN`, `GFX_EVENT_MOUSE_MOVE` and `GFX_EVENT_MOUSE_UP`, and read the modifier keys and click counts from `flags` (see "Mouse" and "Key codes" under "Graphics system"). For copy and paste, `clipboard_set` and `clipboard_get` are in `lib/syscall.c` (see "Selection and the clipboard"). The Editor uses all of them.
   - **Scroll bars:** `libgraphic` has a vertical one, in C (`include/lib/scrollbar.h`), wrapped for C++ in `apps/utils/ScrollBar.hpp`. The app owns its struct, passes it presses, moves and releases, and redraws its view when it scrolls; the header says how. The Editor's tree (`TreeView::setScrollable`) and text (`m_textBar`) use it, and so does the kernel's Terminal (#147). Raised parts are drawn with `gfx_draw_bevel` and the `COLOR_BAR_*` colors, which the Editor's toolbar shares.
     - **Shared with the kernel:** `lib/scrollbar.c` and `lib/bevel.c` (`include/lib/bevel.h`) draw only through a fill function they're given (`scrollbar_paint`, `bevel_paint`), and are built into the kernel as well as `libgraphic`. The kernel fills a window itself. The versions that make system calls, `scrollbar_draw` and `gfx_draw_bevel`, are in `lib/graphics.c`, which only apps link.
7. **Build and launch:** `docker compose up` installs the app into `rootfs/bin`. Launch it with `exec -d /bin/<name>.o`.

These apps use RetrOS's own libraries, `libcore` and `libgraphic`, which aren't standard C. A program in standard C uses the C library instead: see "C programs".

## Workflow conventions

- **Commit only when asked.** Show a draft commit message first.
- **Commit messages:**
  - an imperative subject line;
  - a body that explains the problem and why the fix works, wrapped at ~72 columns;
  - `Fixes #N.` at the end when it closes an issue. Pushing to `development`, the fork's default branch, closes the issue.
- **Issues** follow this outline: Summary, Where, Proposed fix, How to verify.
  - **Where** has line links pinned to a pushed commit SHA.
  - Say what's confirmed and what's only from reading the code.
  - When issues reference each other, create them first, then fill in the numbers with `gh issue edit --body-file`.
- **Report results plainly.** Say what you checked, how, and what you didn't check, e.g. "syntax-checked with clang, host-tested; not built with GCC or booted".
