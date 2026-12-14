# OpenBF2: matching reconstruction

Source code for Battlefield 2 (1.50) that, built with the original compilers and options, reproduces the
original machine code byte for byte. `PLAN.md` describes the method, the tools and the build order;
`AGENTS.md` holds the rules for work in this tree.

<!-- progress:start -->
## Reconstruction progress

As of 2026-12-14, the matcher has verified **0.03%** of the executable bytes across **23 binaries** (13,276 of 39,588,246). Source matches account for 13,276 bytes and verified libraries for 0 bytes.

Function measurements cover **1 of 23 binaries**. The remaining 30,977,642 executable bytes are unmeasured. The percentage is a lower bound. Each target counts separately, including shared code.

[![Verified rebuild and source coverage](docs/progress/progress.svg)](docs/progress/README.md)

The matcher has confirmed **6 of 1,269 known file scopes** as complete. The project-wide translation unit total is unknown.

[![Translation unit verdicts and unknown counts](docs/progress/progress_units.svg)](docs/progress/README.md#translation-units)

![Exact source and source compared over time](docs/progress/progress_chart.svg)

[![Executable coverage by binary and address](docs/progress/progress_map.svg)](docs/progress/README.md)

![Linked image comparisons by platform](docs/progress/progress_image.svg)

[All 23 binary reports](docs/progress/README.md) · [Measurement rules](docs/progress.md) · [Public counts](docs/progress/data.json)
<!-- progress:end -->

The original programs and the compilers are not part of this repository.
`python3 -m recon extract patch150` extracts the Windows programs supplied by the official patch; see [the engine guide](docs/engine.md#original-programs-from-the-patch-file).

For the Linux ia32 executable, see [DICE discovery and validation](docs/dice.md),
[bounded calibration](docs/calibration.md),
[the TinyXML measurements](docs/tinyxml.md), [single-function work](docs/loop.md) and
[the automatic reconstruction queue](docs/automatic.md).
An [existing Linux build host](docs/remote.md) can supply the pinned compiler kits.
