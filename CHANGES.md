# Changes on top of upstream LoopyMSE 0.5.3

The build number is `PROJECT_VERSION_BUILD` in `CMakeLists.txt`. `LoopyMSE --version` prints it, the window title shows it, and the Windows
`.exe` has it under Properties > Details (set in `src/sdl/windows.rc`, keep the two the same).

## 1.2.3
- The host mode header is now `src/sdl/loopy_host.h` with neutral `LOOPY_HOST_*` / `loopy_host_*` names, so any front-end can use it.
- The shared block's magic number is now "LOOP", and `--host-api` exits with 43 instead of 42. A front-end and a LoopyMSE built from
  different versions of the header no longer pair up: the front-end sees a different exit code and falls back to its normal mode.
  Use front-end and emulator builds that carry the same header.
- Build number shown as "build 1.2.3".

## 1.2.2
- The build number is shown as "build 1.2.2" in the window title, `--version`, the log and the exe properties.
- Changelog renamed to `CHANGES.md` and shortened. No change in behavior.

## 1.2.1
- Comment cleanup only.

## 1.2.0
- Added the build number (window title, `--version`, exe properties).

## 1.1.1
- A missing `loopymse.ini` no longer stops the program. If the default can't be copied from the resources folder (portable setup where
  resources and preferences are the same folder), a built-in copy is written instead. Keep `DEFAULT_INI_TEXT` in `main.cpp` equal to
  `assets/loopymse.ini`.

## 1.1.0
- Loopy Mouse option: `--mouse` or `mouse=true` in `loopymse.ini` plugs in the mouse instead of the pad (default off).

## 1.0.0
- Host mode: `--host <name>` runs with no window and talks to a front-end through shared memory (`src/sdl/loopy_host.h`).
- `--host-api` exits with code 42 so a front-end can detect host mode.
- Links `rt` on Linux for `shm_open` on older systems.
