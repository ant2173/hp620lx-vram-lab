# Changelog

## v0.2.0 (hardware-tested experimental release)

- Same executable and code as v0.2.0-alpha.1; no changes to game or renderer.
- First physical HP 620LX benchmark: GDI 36,128 ms and Direct VRAM 3,787 ms, 120 presentations each (9.54×).
- Updated English documentation, provenance and release notes.
- Repeat trials and extended stability checks remain pending.

## v0.2.0-alpha.1 (experimental)

- Public-facing project name HP 620LX VRAM Lab; original game Aqueduct.
- New B key: uncapped 120-presentation measurement for GDI or direct VRAM, invalidated on fallback or focus loss.
- Runtime title and executable named Aqueduct.
- Documented hardware assumptions, prior art, GameX independence, AI contribution, build and test methodology.
- Game mechanics, artwork and levels unchanged from v0.1.
- Host tests and cross-build passed; CE runtime and physical benchmark pending.
