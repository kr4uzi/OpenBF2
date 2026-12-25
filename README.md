# OpenBF2: matching reconstruction

Source code for Battlefield 2 (1.50) that, built with the original compilers and options, reproduces the
original machine code byte for byte. `PLAN.md` describes the method, the tools and the build order;
`AGENTS.md` holds the rules for work in this tree.

<!-- progress:start -->
## Reconstruction progress

As of 2026-12-25, the matcher has verified **2.17%** of the executable bytes across **43 binaries** (1,593,494 of 73,524,203). Source matches account for 1,593,494 bytes and verified libraries for 0 bytes.

Function measurements cover **1 of 43 binaries**. **18,840 of 48,734 measured function symbols** match exactly. The remaining 64,913,599 executable bytes are unmeasured. The percentage is a lower bound. Each target counts separately, including shared code.

| Target set | Binaries measured | Verified bytes | Executable bytes | Verified share | Windows object estimate |
| --- | ---: | ---: | ---: | ---: | ---: |
| Retail | 1 / 23 | 1,593,494 | 39,588,246 | 4.03% | 3,607 |
| Editor and plugins | 0 / 20 | 0 | 33,935,957 | 0.00% | 4,050 |

The `_r` reference builds contribute no targets, bytes or objects to these totals.

[![Verified rebuild and source coverage](docs/progress/progress.svg)](docs/progress/README.md)

**Complete translation units** · 5 of 1,269 known file scopes. The project-wide translation unit total is unknown.

**Measured partial units** · 494. A partial unit has at least one exact function from mapped production source. Partial units receive no completion credit.

[![Translation unit verdicts and unknown counts](docs/progress/progress_units.svg)](docs/progress/README.md#translation-units)

![Exact source and source compared over time](docs/progress/progress_chart.svg)

[![Executable coverage by binary and address](docs/progress/progress_map.svg)](docs/progress/README.md)

![Linked image comparisons by platform](docs/progress/progress_image.svg)

[All 43 binary reports](docs/progress/README.md) · [Measurement rules](docs/progress.md) · [Public counts](docs/progress/data.json)
<!-- progress:end -->

Follow the [original program setup guide](docs/engine.md#setting-up-original-programs)
to configure local media, then run `python3 -m recon setup --only originals`.
Verify the files with `python3 -m recon setup --only originals --check`.
Original programs and [compiler kits](docs/toolchains.md) stay outside version control.

For the Linux ia32 executable, see [DICE discovery and validation](docs/dice.md),
[bounded calibration](docs/calibration.md),
[the TinyXML measurements](docs/tinyxml.md), [single-function work](docs/loop.md) and
[the automatic reconstruction queue](docs/automatic.md).
An [existing Linux build host](docs/remote.md) can supply the pinned compiler kits.
