# Benchmark and physical-device validation

## Why B was added

The original F readout is game-loop presentation rate over a recent window. The game loop uses a 33 ms step (approximately 30 Hz), and rendering depends on gameplay, so F is not suitable for determining maximum transfer rate. It can count failed/fallback presentation attempts and include dialog time; use it only as a rough playability indicator.

B is a new presentation-only test. It warms up the selected path, then times exactly 120 presentations with GetTickCount. The same game canvas is reused with one pixel alternated; no game simulation or scene redraw occurs inside the timed interval. Both paths perform the same software scale and full-frame output. Timing includes message pumping, checks, the scale/write loop and GDI calls or privileged VRAM access. A focus loss, failed blit or direct-to-GDI fallback aborts the test, and the result is marked invalid. The dialog returns to GDI. Frames/s displayed is integer-truncated; use elapsed milliseconds for ratios. The benchmark measures accepted calls/stores, not panel refresh or completion timing of a possibly asynchronous driver.

## Test procedure — HP 620LX only

1. Back up the device. Close other apps and start Aqueduct from the release EXE. Test movement, jumping, pause, restart and all three stages in ordinary GDI.
2. Press R to return to the initial scene; press P to pause. Confirm the game window fills the LCD and colors look correct.
3. Press B. Record **GDI – COMPLETE**, 120 frames, elapsed ms, calls/s. Repeat three times from the same paused scene. Do not compare aborted results.
4. Only if the target is positively identified and backed up, press D and confirm the warning. Check visually for unchanged colors, no shifted rows, no corruption. If calibration fails, stop direct tests and report the failure.
5. Press B to test direct VRAM. Record **VRAM – COMPLETE** with 120 frames and elapsed ms. B returns to GDI, so re-enable D before each repeat. Repeat three times only if stable.
6. Test D on/off during normal gameplay; test switching focus, colors and screen repaint. If the device hangs, stop and use the device's normal recovery procedure. Do not claim compatibility with other models from these tests.

## First physical-device result — 19 December 2026

Hardware: HP 620LX, Windows CE 2.0; reported by the project maintainer. OS build, power source, repeat runs and visual-artifact checks were not recorded. The release executable is unchanged from the tested alpha build.

| Path | Frames | Elapsed (ms) | Displayed calls/s | Calculated calls/s | ms/presentation |
|---|---:|---:|---:|---:|---:|
| GDI | 120 | 36,128 | 3 | 3.32 | 301.07 |
| Direct VRAM | 120 | 3,787 | 31 | 31.69 | 31.56 |

Ratio of elapsed times: 9.54×; elapsed time reduction: 89.52%.
Payload rate: 0.510 MB/s (GDI) and 4.867 MB/s (VRAM), using decimal MB and 153,600 bytes per presentation.

This is one completed paired measurement, not a statistical average. It measures the application presentation path, not display scanout, raw hardware bus bandwidth or complete game-loop performance.

## Reporting template

Device: HP 620LX / OS build: ______ / battery or AC: ______ / release SHA-256: ______

| Run | GDI 120 frames (ms) | Direct VRAM 120 frames (ms) | Notes |
|---|---:|---:|---|
| 1 | — | — | |
| 2 | — | — | |
| 3 | — | — | |
| Median | — | — | |

Speedup = median GDI time / median direct time for equal frame counts.

Effective visible-payload presentation rate = 120 × 153,600 / elapsed seconds (bytes/s). This is a pipeline metric, not raw bus bandwidth or LCD refresh. Do not publish a numerical speedup before recording valid device results.

## Status of this release

- SH-3 cross-build: passed.
- Host unit test: passed.
- Host reachability search: zones 1, 2, 3 reachable (143, 146, 155 game ticks respectively).
- Physical HP 620LX: both presentation-mode benchmark runs completed, as reported by the maintainer.
- Repeated trials, focus/repaint behaviour and extended gameplay validation: not yet documented.
