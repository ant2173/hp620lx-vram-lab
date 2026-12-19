# Draft forum announcement (English)

**HP 620LX VRAM Lab — experimenting with direct framebuffer access under Windows CE 2.0**

I've been exploring how much native graphics performance can be extracted from the HP 620LX, a 75 MHz SH-3 handheld with a 640×240 indexed-color display.

The first standalone project is an experimental graphics implementation, with **Aqueduct**, an original three-stage platform game, as a playable test workload. The program can switch between ordinary GDI presentation and a device-specific direct VRAM path, with runtime layout checks and a palette calibration step. An uncapped benchmark measures the time to submit 120 full-screen presentations in either mode.

The HD64461 memory map is based on historical Linux/NetBSD documentation. This isn't a claim to have invented direct framebuffer access, and the project does not use or link GameX. The contribution is a small standalone native implementation and documentation for the CE handheld.

This is a human-directed, AI-assisted project: I direct the hardware research and testing, and ChatGPT (OpenAI) has generated and revised the code, build tools and initial documentation.

The source and SH-3 executable are ready as the experimental v0.2.0 release. On my physical HP 620LX, the benchmark completed 120 presentations in 36,128 ms via GDI and 3,787 ms via direct VRAM — 3.32 versus 31.69 presentations per second, a 9.54× improvement in this single paired run. These figures measure presentation throughput rather than LCD refresh or full-game FPS. Direct VRAM is opt-in and potentially unsafe on mismatched hardware. If you have an HP 620LX, I'm interested in reproducible benchmark results and any historical documentation or prior work on its display controller.

Repository: [insert public GitHub URL after publication]
