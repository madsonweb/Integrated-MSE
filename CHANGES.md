# Changes on top of upstream LoopyMSE 0.5.3

Build number: `PROJECT_VERSION_BUILD` in `CMakeLists.txt`, and again in `src/sdl/windows.rc` (keep both the same). `--version`, the window title
and the exe's Details tab show it.

## 1.2.4
- linux: libstdc++ and libgcc linked in, libpng/libjpeg linked in, libm calls bound to old symbol versions, memfd_create via a direct syscall: the binary now needs glibc 2.17 or newer only (was whatever the build machine had). Build it on an old distro (Ubuntu 20.04) to keep it that way
- static SDL on Windows/Linux, no more dll/so next to the exe (mac keeps them in the .app)
- linux install copies the assets too
- workflow builds windows, linux and mac (arm64 only for now)
- windows exe: the winpthread version resource ("POSIX WinThreads for Windows") no longer hides ours in Task Manager / Details tab

## 1.2.3
- host header renamed to `loopy_host.h`, with neutral names, magic "LOOP" and `--host-api` exiting 43. A front-end has to be built with the same header.

## 1.2.2
- "build X.Y.Z" instead of the fork name in the title, `--version`, log and exe properties
- changelog renamed to `CHANGES.md`

## 1.2.1
- comment cleanup

## 1.2.0
- build number added

## 1.1.1
- missing `loopymse.ini` no longer stops the program: if it can't be copied from resources, a built-in copy is written. Keep `DEFAULT_INI_TEXT` in `main.cpp` equal to `assets/loopymse.ini`.

## 1.1.0
- `--mouse` / `mouse=true` in the ini plugs in the Loopy Mouse instead of the pad (off by default)

## 1.0.0
- host mode: `--host <name>` runs with no window and talks to a front-end through shared memory (`src/sdl/rupiiko_host.h` at the time)
- `--host-api` exits with 42 so a front-end can detect it
- links `rt` on Linux for `shm_open`
