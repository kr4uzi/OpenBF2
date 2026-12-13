# Why the stream methods reserve large stack frames

The [isolated Linux ia32 proposal](../targets/bf2-linux-ia32/memstream-checks.json)
matches all seven investigated methods in `MemStream.cpp` across
**482 unique bytes, including ten relocation fields**. It uses the existing
[refined class](types.md#memstream-refinements), disabled diagnostic
expressions and two small changes to the transfer logic. The compiler
settings are unchanged.

## Evidence from the editor

The [diagnostic reader](../tests/stream_debug_sites.py) verifies the
installer and executable digests, then examines the editor image in
memory. Seven relocated references to a path ending in
`IO\File\MemStream.cpp` lead to conditional diagnostics. Each builds
two strings, passes a source line and kind 3, invokes the same pair of
functions on one local object and destroys both strings. The pinned
`Core/Debug.h` maps kind 3 to an assertion. The reference reconstruction
uses a different directory, `IO/Stream/`.

The reader checks the primary interface identifiers, the secondary
receiver adjustment, the guard paths and both asynchronous copy directions.
Both synchronous methods return zero before the assertion when the count
is zero. The growth helper is called by both `write` and `setSize`.
The two completion methods have identical editor checks and return paths.
Their individual names follow the Linux secondary table order.

| Method | Editor line | Editor condition | Linux symbol | Original frame | Code bytes |
| --- | ---: | --- | --- | ---: | ---: |
| read | 33 | `mData && buffer != 0` | `33:13234` | 376 | 90 |
| write | 50 | `mData && buffer != 0` | `33:32759` | 376 | 149 |
| setMaxSize | 152 | `!mData` | `33:35232` | 360 | 45 |
| beginRead | 175 | `mData && buffer != 0` | `33:55296` | 360 | 80 |
| endRead | 186 | `result != 0` | `33:59636` | 328 | 19 |
| beginWrite | 193 | `mData && buffer != 0` | `33:49311` | 360 | 80 |
| endWrite | 204 | `result != 0` | `33:46362` | 328 | 19 |

## Linux experiment

The [source transformation](../recon/stream_checks.py) translates the
predicates into the local member and parameter names. A constant false
release switch guards real `Debug` expressions. With the pinned compiler,
these expressions leave space for temporaries in the stack frame even
though the resulting object has no `Debug` symbols. The completion methods
illustrate this especially clearly. They reserve 328 bytes and return the
stored value without a call. The proposal introduces no padding arrays,
unused local buffers or compiler directives.

The second change expresses the unsigned short-read count as a conditional
and makes the two growth branches call `setMaxSize` separately. Both
branches retain the original arithmetic. Matching the generated code
supports this combination. The historical macro definition, original
predicate spelling on Linux and exact compiler command remain unknown.

The [comparison](../tests/stream_frames.py) holds the class, dependencies,
source paths and compiler settings fixed across four builds, except for
the added diagnostic include when testing assertions. It runs the
independent function and unit checks on the original objects. A frame
size alone never earns a match. The other six units must keep the same
inputs. Across rebuilds the compiler can vary a six-character anonymous
namespace suffix in string tables. The control audit checks every other
byte, records this variation and passes the unmodified objects to the
judge. No relocation or instruction differences are ignored.

| Changes to the refined class implementation | Correct frame sizes | Exact methods | Exact bytes | Exact probes across seven units |
| --- | ---: | ---: | ---: | ---: |
| None | 0/7 | 0/7 | 0/482 | 46/67 |
| Read count and growth branches | 0/7 | 0/7 | 0/482 | 46/67 |
| Disabled assertions | 7/7 | 5/7 | 243/482 | 48/67 |
| Both changes | 7/7 | 7/7 | 482/482 | 50/67 |

With the assertions alone, `read` scores 95.56% and `write` scores 43.62%.
The other five methods already match exactly. Changing the count and
growth expressions then resolves both remaining differences. The combined
build reproduces the same stream object digest as the independent type
check. Across the six control units, only the namespace suffix in
`CollisionMeshTemplate.cpp` varied, at 33 string table locations.

## What counts

Four of these methods belong to the fixed 67-probe set. `read`, `write`,
`beginRead` and `endRead` add **338 bytes** to that set. The stream
subset reaches **9/10 functions and 616/659 bytes**. Across all seven
units the result moves from 46/67 to **50/67 functions** and from
4,665/9,350 to **5,003/9,350 unique bytes**, with zero prior facts lost.
The other three methods have separate evidence and do not change the
probe denominator.

The virtual table has **24/26 supported method targets** and **15/15
supported adjustment thunks**. The complete and deleting destructors
remain open. The candidate restores two additional base table pointers.
The complete destructor occupies 62 bytes against 43, and the deleting
destructor occupies 74 against 58. The factory also has conflicting
binding. The unit is incomplete. This post-evaluation study leaves the
compiler selection, production source and progress totals unchanged.

The [shared interface and registration study](stream-lifetime.md)
retains these bodies, tests the destructors and checks the weak factory
in a separate consumer.

## Reproduce

Use the [ordered snapshot](abi.md#reproduce-the-comparison), its pinned
compiler kit, the configured original and the Linux disassembly index.
The Linux comparison can run without the editor installer.

```sh
python3 -m recon types check targets/bf2-linux-ia32/memstream-checks.json
```

For the cross-version checks set `EDITOR_INSTALLER` to the local pinned
installer. The first command only reads the two programs. The second
also recompiles the four source variants.

```sh
python3 -B tests/stream_debug_sites.py --installer "$EDITOR_INSTALLER"
python3 -B tests/stream_frames.py --installer "$EDITOR_INSTALLER"
```

The proposal directory printed by `types check` contains the generated
header, implementation and comparison reports. The four-way report is
`frame-study/report.json` in that directory. Each variant records its
inputs, object identities, judge output and comparison against the refined
source. The commands make no model requests or production publications.
