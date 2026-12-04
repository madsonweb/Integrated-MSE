# What is this repo about?

This is the Loopy MSE copy focusing on external integration. Very little from the original source was altered. I was very hesitant on add this here because the current DEV environment shenanigans. But it is what it is.


# Original READ ME

LoopyMSE
A Casio Loopy emulator. WIP, plays commercial games with sound.

Features:
- Runs all commercial games
- High-level printer emulation
- Sound emulation
- High-level PCM expansion audio emulation
- Keyboard and controller input, customizable bindings
- Aspect ratio correction
- Available on MacOS, Windows, and Linux

Features still TODO:
- GUI for in-app configuration
- Mouse emulation (experimental, off by default: `--mouse` or `mouse=true` in `loopymse.ini`; tried with PC Collection: movement, hover and clicks work)
- Internal "demo" music used by some games
- Improved / low-level printer emulation

## Builds

Check the [Releases page](../../releases) to get LoopyMSE for Linux, Windows, MacOS Intel, MacOS ARM64.

Rolling builds are available for every commit on [Github Actions](../../actions/).

## Host mode
`LoopyMSE --host <name> <rom>` runs a game without opening a window. Every finished frame is copied into a shared-memory block called `<name>`
(raw 256x240 ARGB1555 plus the number of visible lines), and a front-end sends the controls back through the same block: pad, mouse, pause,
reboot, screenshot and quit. Sound, BIOS, saves, controllers and `loopymse.ini` work as usual.

* `LoopyMSE --host-api` only exits with code 43, so a front-end can check that this build has host mode.
* The block layout is in [`src/sdl/loopy_host.h`](src/sdl/loopy_host.h) (plain C, header only).
* If the front-end stops updating its heartbeat for 15 seconds, the game closes itself.
* Without `--host` nothing changes.
* This build is based on upstream 0.5.3. `LoopyMSE --version` prints the build number, and [CHANGES.md](CHANGES.md) lists what was changed.

## Usage
See the [Readme](assets/README.md) (included in builds).

## Credits and Special Thanks
* PSI - original (upstream) [LoopyMSE](https://github.com/PSI-Rockin/LoopyMSE) project
* kasami - reverse engineering, accuracy improvements, bug fixes, sound & printer implementation, BIOS dumping
* partlyhuman - continued development, testing, automated builds, visual and quality-of-life improvements
* UBCH discord server - documentation and archival, translations, moral support
