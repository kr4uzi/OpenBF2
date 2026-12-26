# bf2 · Linux IA-32

[All binaries](README.md) · [Measurement rules](../progress.md)

![Production progress](bf2-linux-ia32-coverage.svg)

| Production measure | Exact | Inexact | Library | Remaining | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| Unique function bytes | 2,018,937 | 2,812,978 | 0 | 3,449,198 | 8,281,113 |
| Function symbols | 20,803 | 6,214 | 2 | 21,715 | 48,734 |

**Joint check** · Partial with 230 uncovered units.

**Type inventory** · 2,939 distinct table addresses. Whole-program totals for proven layouts, virtual tables and thunks are unavailable.

## Executable map

![Function density and exact byte coverage](bf2-linux-ia32-map.svg)

Each cell covers approximately 1/256 of the unique function bytes in address order. Blue intensity shows the density of symbol starts on a logarithmic scale. The strip at the bottom of each cell shows its share of exact, inexact and verified library bytes.

## History

![Daily exact byte coverage](bf2-linux-ia32-history.svg)

## Compiler calibration

![Compiler probe results](bf2-linux-ia32-compiler.svg)

[Discovery](../dice.md) considered 3 settings. Only setting 1 went to the independent holdout. It passed validation. The required probes belong to the discovery set. These results are excluded from production coverage.

## Translation units

The original contains **786 ELF file records**. Each record defines one file scope.

**Unit verdicts** · 5 complete, 541 different, 10 unverified, 0 failed, 229 without source and 1 library.

**Partial units** · 540. This subset of different and unverified units contains at least one exact function per unit from mapped production source. They remain outside the complete count.

## Linked image

No rebuilt linked image has been compared with this original.

## Original inventory

| Measure | Value |
| --- | ---: |
| File format | 32-bit ELF program |
| File bytes | 16,042,193 |
| Executable sections | 4 |
| Executable section bytes | 8,610,604 |
| Function symbols | 48,734 |
| Unique sized function starts | 48,726 |
| Unique function bytes | 8,281,113 |

Original SHA-256 `375142257fd35ccef948701755ec133015251664eb8bdf8b5c1ef0b95379d675`
