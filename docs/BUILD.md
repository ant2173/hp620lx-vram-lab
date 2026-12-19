# Build and source layout

`src/game.c` and `game.h` implement original game simulation and rendering. `src/ce.c` implements WinCE startup, input, GDI/direct output, and benchmarks. `src/hp2d.h` defines register addresses and layout validation. `src/gen_imports.py`, `imports.txt`, `ce.ld` and `elf2ce.py` implement an SDK-free executable build. The generator inserts Microsoft SH-3 register home space and forwards stack arguments; the converter constructs PE sections, imports and base relocations from retained ELF relocations. It is specialised to this program's simple ABI, not a general CE compiler/linker.

The tested cross compiler reports GCC 13.3.0. Set PATH to its bin directory; optionally set CC to the absolute cross-compiler path. Use a toolchain with the SH-3 little-endian target and compatible libgcc. Host tests use native GCC; they test game logic and reachability, not the CE graphics path.

The release EXE is a PE32 Hitachi SH3 Windows CE 2.00 executable. It was generated from the source in this archive and is byte-identical to the alpha build tested on the physical HP 620LX. Both benchmark modes completed. See the release notes for test status and checksum.

The original v0.1 source README is preserved for historical context in ORIGINAL-README.txt: its filename, controls and status refer to the input version, not the current release.
