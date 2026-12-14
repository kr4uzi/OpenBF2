# Duplicate weak functions and shared strings on Linux IA-32

The executable alone cannot establish whether the discarded copy of a
function referred to a string already used elsewhere. The [link study](../tests/linkonce_study.py)
reproduces that ambiguity with small compiler inputs and two metadata objects.

## What the linker keeps

Both `ClientInfo.cpp` and `DemoAvailableInfo.cpp` emit the byte vector
helper `_M_fill_insert` in a weak `.gnu.linkonce.t.*` section. In the
original, all four calls from the two writers reach the same 486-byte
helper, symbol `33:62226`. The matched copy belongs to `ClientInfo.cpp`
(`33:85`). Its reader points to `GLIBCPP_FORCE_NEW` at offset 1544.
One 18-byte string, including its terminator, serves 172 calls to `getenv`.

The retained trial for `DemoAvailableInfo.cpp` (`33:91`) emits a 659-byte
copy. Its only reference to that string is an absolute relocation at
offset 620 of the helper. There is no corresponding field in the surviving
486 bytes.

The kit linker selects the first copy in each isolated two-object link.
Both readers are roots. All four writer calls reach the selected helper
and the output contains one copy of the string in each case.

| First input | Section garbage collection | Helper bytes | Demo string section in the link map |
| --- | --- | ---: | --- |
| Client | Off | 486 | Listed with output, 18 bytes at address zero |
| Client | On | 486 | Discarded |
| Demo | Off | 659 | Live, shared address with the client reader |
| Demo | On | 659 | Live, shared address with the client reader |

## Control for string pooling

The first control object supplies a live string and a weak getter returning
null. The second object supplies another copy of the getter. It returns
null, the same string, or a distinct string of equal length. These deliberately
different definitions test section selection only. All symbols resolve.

With collection off, the duplicate and absent cases produce byte-identical
executables. The unique string survives and changes the output. With collection
on, all three executables are identical. The link map distinguishes discarded
input from pooled input even when both have address zero. The original final
linker version, flags and full input order remain unknown.

## What remains unverified

All nine functions selected for the demo trial match. A comparison with both
objects and the pinned startup object covers the full set of functions
assigned to each file. It credits the surviving helper to the client.

| File | Exact functions | Exact code bytes | Standalone | Joint |
| --- | ---: | ---: | --- | --- |
| `ClientInfo.cpp` | 14/14 | 4,315/4,315 | `complete` | `complete` |
| `DemoAvailableInfo.cpp` | 14/14 | 1,597/1,597 | `incomplete` | `complete` |

The demo [unit check](match.md) still lacks a location for the 18 bytes.
It also leaves 21 global extents unverified. Excluding those distant globals
requires every executable section to have an established span and every
function to agree in size with its linked counterpart. The larger weak copy
fails this condition independently of the string.

The [joint proof](match.md#discarded-weak-functions) locates the live
string through the client reader and verifies the two demo references
to the retained helper. It excludes the unselected input section from
the extent calculation. The remaining executable sections establish all
21 exclusions. These globals still need their own definitions for whole
program coverage. The historical bytes of the discarded body and its
literal reference remain unknown.

## Compiler controls

`python3 -m recon auto templates --limit 1` follows a blocked pooled string
to the original weak function. The search groups full-section definitions
by their unique linked symbol and requires an anchored or bounded provider.
An object must agree with the hash in a measured queue. The report lists
missing objects and covers only the available copies. A missing waiting
consumer defers the group.

The engine rebuilds the baseline before trying any change. At least one
consumer must reproduce the foreign string reference to that provider.
The limit bounds new settings from one to six, each across at most eight
objects. They vary alias analysis, the inlining limit, default inlining,
optimization or the visibility of standard stream declarations. Private
reports in `state/auto-templates/` bind the control to the tool, plans and
comparison receipts. A validated automatic pass can try one new setting.
No model is needed. Controls cannot change the registered options, accept
an owner, or supply a body to production.

The retained string vector insertion helper in ServerInfo has 509 bytes.
The baseline emits 493 bytes there and 676 in BoneManager. The first
difference in the provider is at offset 236. The allocation and
deallocation calls use the same helper names but their final positions
differ. Enabling strict alias analysis reduced the two owners from eight
and five matching selected functions to seven and four. An inlining
limit of 300 produced 402 bytes in both objects and lost verified facts.
Including the standard stream declarations preserved both function counts
but lost evidence in BoneManager. These results leave the 18-byte string
and provider unresolved.

## Reproduce

Run the six controls with the configured IA-32 [build host](remote.md).
For the four additional links, provide the configured original, the installed
client receipt and the retained demo trial. Use the final directory name
from `owners["33:91"]["retained"]` in the promotion report as `$trial`.

```sh
python3 -B tests/linkonce_study.py
python3 -B tests/linkonce_study.py --demo-trial "$trial"
```

The second command includes the controls. It verifies the source hashes,
rebuilds the objects and checks their digests against the receipt and trial.
Only the two-object links allow unresolved dependencies on the rest of the
program. The study reads the resulting files as data and prints JSON. It
leaves the matcher, production sources and ledgers unchanged.
