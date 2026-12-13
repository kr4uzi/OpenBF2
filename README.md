# OpenBF2: matching reconstruction

Source code for Battlefield 2 (1.50) that, built with the original compilers and options, reproduces the
original machine code byte for byte. `PLAN.md` describes the method, the tools and the build order;
`AGENTS.md` holds the rules for work in this tree.

The original programs and the compilers are not part of this repository.
`python3 -m recon extract patch150` extracts the Windows programs supplied by the official patch; see [the engine guide](docs/engine.md#original-programs-from-the-patch-file).

For the Linux ia32 executable, see [DICE discovery and validation](docs/dice.md),
[bounded calibration](docs/calibration.md),
[the TinyXML measurements](docs/tinyxml.md) and [single-function work](docs/loop.md).
An [existing Linux build host](docs/remote.md) can supply the pinned compiler kits.
