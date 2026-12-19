#!/bin/bash
set -eu
cd "$(dirname "$0")"
CC=${CC:-sh-elf-gcc}
mkdir -p build
python3 gen_imports.py imports.txt build/imports.S
F='-m3 -ml -O2 -std=gnu99 -ffreestanding -fno-builtin -fno-strict-aliasing -fshort-wchar -ffunction-sections -fdata-sections'
$CC $F -c game.c -o build/game.o
$CC $F -c ce.c -o build/ce.o
$CC -m3 -ml -c build/imports.S -o build/imports.o
$CC -m3 -ml -nostdlib -Wl,--gc-sections,--emit-relocs,-T,ce.ld -o build/hpc_harem.elf build/game.o build/ce.o build/imports.o -lgcc
python3 elf2ce.py build/hpc_harem.elf AQUEDUCT.EXE
