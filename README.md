# OpenBF2: matching reconstruction

Source code for Battlefield 2 (1.50) that, built with the original compilers and options, reproduces the
original machine code byte for byte. `PLAN.md` describes the method, the tools and the build order;
`AGENTS.md` holds the rules for work in this tree.

<!-- progress:start -->
## Reconstruction progress

[![bf2 on Linux IA-32 · 0 / 8,281,113 unique function bytes exact](docs/progress/bf2-linux-ia32-coverage.svg)](docs/progress/bf2-linux-ia32.md)

[All 23 binaries](docs/progress/README.md) · [History](docs/progress/bf2-linux-ia32.md#history) · [Executable map](docs/progress/bf2-linux-ia32.md#executable-map) · [Measurement rules](docs/progress.md)

This baseline has no production objects. Only the independent matcher can credit exact bytes.

[![Isolated type and compiler measurements](docs/progress/bf2-linux-ia32-study.svg)](docs/progress/bf2-linux-ia32.md#experimental-results)

<details>
<summary>History and executable map</summary>

![Daily exact byte coverage](docs/progress/bf2-linux-ia32-history.svg)

![Symbol density and coverage in address order](docs/progress/bf2-linux-ia32-map.svg)

</details>
<!-- progress:end -->

The original programs and the compilers are not part of this repository.
`python3 -m recon extract patch150` extracts the Windows programs supplied by the official patch; see [the engine guide](docs/engine.md#original-programs-from-the-patch-file).

For the Linux ia32 executable, see [DICE discovery and validation](docs/dice.md),
[bounded calibration](docs/calibration.md),
[the TinyXML measurements](docs/tinyxml.md) and [single-function work](docs/loop.md).
An [existing Linux build host](docs/remote.md) can supply the pinned compiler kits.
