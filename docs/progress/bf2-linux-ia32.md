# bf2 · Linux IA-32

[All binaries](README.md) · [Measurement rules](../progress.md)

![Production progress](bf2-linux-ia32-coverage.svg)

The matcher established this baseline with no production objects or mapped sources.

| Production measure | Exact | Inexact | Library | Remaining | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| Unique function bytes | 0 | 0 | 0 | 8,281,113 | 8,281,113 |
| Function symbols | 0 | 0 | 0 | 48,734 | 48,734 |

**Units** · 0 complete, 0 different, 0 unverified, 0 failed, 786 without source and 0 library.

**Joint check** · Partial with 786 uncovered units.

**Type inventory** · 2,939 distinct table addresses. Whole-program totals for proven layouts, virtual tables and thunks are unavailable.

## Executable map

![Function density and exact byte coverage](bf2-linux-ia32-map.svg)

Each cell covers approximately 1/256 of the unique function bytes in address order. Blue intensity shows the density of symbol starts on a logarithmic scale. The strip at the bottom of each cell shows its share of exact, inexact and verified library bytes.

## History

![Daily exact byte coverage](bf2-linux-ia32-history.svg)

## Experimental results

![Isolated type and compiler measurements](bf2-linux-ia32-study.svg)

**9 translation units** in the [isolated parent study](../types.md#following-camera-dispatch-into-base-classes). The compiler measured `Camera` (816 bytes), `Object` (300 bytes), `RotationalBundle` (432 bytes). The field bar covers independently observed ranges in the child. A matching table or adjustment thunk cannot prove the method it calls.

Of 1,849 supported named tables, 678 had a unique declaration in the 2,431-file reference inventory. Class checks count ledgers with no recorded header failures. Every class here remains outside production.

**Compiler profile** · [Discovery](../dice.md#measurements) considered 14 settings. Only setting 1 went to the independent holdout. It has yet to pass validation. The required probes belong to the discovery set. Overlapping study counts cannot be added together.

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
