# HD64461 and the direct framebuffer path

## What is established, and what is specific to this experiment

The NetBSD/hpcsh hardware table identifies the HP 620LX as a 75 MHz SH7709 system with 16 MiB RAM, 640×240 256-color LCD and HD64461 companion chip. Linux HD64461 code provides the I/O base and register offsets; the historical `hitfb.c` driver uses an LCD framebuffer aperture at the I/O base plus 0x02000000. These sources establish the device family and candidate address map, **not** that a Windows CE process can safely access it.

The SH-3's P2 region (0xA0000000–0xBFFFFFFF) is the privileged, uncached direct physical-address alias. Under the assumed mapping, 0xB0001000 corresponds to physical 0x10001000, and 0xB2000000 to 0x12000000. The implementation uses `SetKMode(1)` from COREDLL.dll, restores the returned prior mode after accesses, and relies on this mapping being valid on the target. This privileged CE path is not a documented portable framebuffer API.

## Address map used by this project

The constants below describe **this program's assumptions**. Register reads are volatile 16-bit; all addresses are SH-3 virtual aliases.

| Address | Register | Required state |
|---|---|---|
| 0xB0001000 | LCDCBAR (BAR) | low 14 bits = 0 (display starts at assumed framebuffer base) |
| 0xB0001002 | LCDCLOR (LOR) | low 11 bits = 640 (byte stride) |
| 0xB000101A | LDVNDR (VLINES) | low 10 bits = 239 (240 lines) |
| 0xB000101E | LDR3 | low 4 bits = 4 (8-bit mode) |
| 0xB0001044 | GRCFGR | bit 4 = 0 (accelerator not busy) |
| 0xB2000000 | framebuffer aperture | first visible byte (assumption validated only partially by calibration) |

Expected visible size: 640 × 240 = 153,600 bytes (150 KiB); stride is 640 bytes. Address of pixel (x,y) is base + y × 640 + x, assuming top-left origin and 8-bit indexed color. Linux reports an aperture length of 512 KiB; the application only writes the first 150 KiB, not the entire aperture.

## Enabling direct mode

1. Start in GDI. Create a bottom-up 640×240 indexed DIB.
2. Require foreground full-screen client origin (0,0) and screen depth 8.
3. Enter privileged mode temporarily. Verify layout and poll the accelerator busy bit with a finite loop; restore prior mode.
4. Via GDI draw a 16×16 tile containing indices 0 to 255. Read the corresponding framebuffer bytes; build the logical RGB332 index → hardware palette index table.
5. Repeat with the reversed pattern. Reject inconsistent readings or a completely constant map.
6. On each direct presentation, verify foreground origin, enter privileged mode, recheck layout and busy state, write the frame, restore mode. Fall back to the DIB/GDI route on detected mismatch.

The calibration establishes a consistent sampled palette mapping. It does **not** prove the entire memory aperture is safe, that all 256 colors are distinct, or that all rows are correctly mapped. A bad bus access can hang the system before fallback. There is no driver lock, vblank synchronization, exception recovery, palette restoration or device identification beyond the user confirmation and checks above. Other system drawing, palette changes or display mode changes can interfere. Direct mode is deliberately disabled on loss of focus or when opening benchmark/statistics dialogs.

## Rendering

Both paths use the same 320×120 canvas and 2× nearest-neighbor expansion. A precomputed table duplicates one palette byte into a 16-bit pair; each pair of input pixels expands into one aligned 32-bit word. The same word is stored into two output scanlines. GDI destination rows are reversed because its DIB is bottom-up; direct destination rows are top-down.

Direct mode writes 38,400 32-bit words (153,600 bytes) per presentation. It is CPU-driven software rendering, not use of the HD64461 BitBlt engine, DMA, hardware sprites or double-buffer flipping. At 30 presentations/s the visible payload is 4.608 MB/s (decimal), before other CPU or bus overhead.

## Primary references

- [NetBSD/hpcsh hardware compatibility table](https://www.ludd.ltu.se/~ragge/htdocs/Ports/hpcsh/) (historical NetBSD port documentation).
- [Linux HD64461 register definitions](https://linux.googlesource.com/linux/kernel/git/torvalds/linux/+/refs/heads/master/arch/sh/include/asm/hd64461.h) (I/O base, register offsets and accelerator status bit).
- [Linux v2.6.27 hitfb.c](https://kernel.googlesource.com/pub/scm/linux/kernel/git/torvalds/linux/+/v2.6.27/drivers/video/hitfb.c) (framebuffer aperture offset, line length, mode, line count and palette handling).

The original source header also references NetBSD's hd64461videoreg.h; this exact historical revision has not been recovered in this audit. Do not infer the 620LX's Windows CE register contents from Linux alone: collect actual device readings and results in future revisions.
