HPC_HAREM 0.1 — Aqueduct (original native platformer demo)
Target: HP 620LX, SH-3 little endian, Windows CE 2.0
Standalone executable: HPC_HAREM.EXE. No game ROM, original-game assets,
external DLLs, or installation required (standard COREDLL.dll only).

Start in GDI full-screen 640x240. The game uses a 320x120 logical canvas
scaled 2x in each direction, 8-bit RGB332, a cached static background,
integer physics and a 30 Hz fixed-step game clock.
Collect all three power cells and reach the gate on the far right.
There are three original levels. Falling resets the current level.
Controls: Left/Right = move; Space or Up = jump; R = restart;
P = pause; F = measured presentation FPS (returns to GDI);
Esc = quit. D = experimental direct 620LX VRAM toggle.
D asks for confirmation before touching raw registers. Use on the target
device only, with backup and no unsaved work. Palette mapping is sampled
twice, controller layout and focus are checked; a failed check falls back
to GDI. A wrong hardware mapping can still freeze a device; do not use
direct mode on other CE devices or unidentified emulators.

Build on Linux with sh-elf-gcc 13.3 and binutils-sh-elf installed:
  bash build.sh
Tests:
  gcc -O2 -DHOST_TEST game.c test.c -o hosttest && ./hosttest
  gcc -O2 path_test.c -o path_test && ./path_test
Both passed in the build environment. The second test searches reachable
states with actual game physics, verifies all three stages completed
without falling. No CE runtime, device, timing or direct-mode test yet.
Reused CE linker, ELF-to-PE converter, import ABI bridge and register
definitions from HPGBA. The game itself is original. GPL-2.0 license text
included for reused code.
