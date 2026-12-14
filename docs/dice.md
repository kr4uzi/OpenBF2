# DICE compiler discovery and independent validation

The [component lifetime study](#component-lifetime-validation) supplies
the validated Linux ia32 C++ profile for fourteen discovery file records.
The other studies have their own immutable settings and results.

The Linux ia32 C++ study measures one executable. The [preparation script](../tests/prepare_dice.py)
freezes both groups, the twelve required game probes and the option order
before any comparison. The discovery manifest SHA-256 is
`5164ab3de72d777f3aa61ae507f5d88f77ab4317ba60e4b7b865abeceb713e93`.
The holdout manifest SHA-256 is
`6b29139db405fe8bea61e95379aa337f832d88d011620de74b4e043146860ee1`.

- Discovery uses 55 functions and 8,415 bytes from Camera, CollisionMeshTemplate,
  ActionBuffer, Vote and Mat3. This includes the twelve previously studied
  functions and five known matrix mismatches.
- Selection compares the count of exact discovery addresses, then their
  unique code bytes. Include every completed build with all units. Retain
  failures. Use declaration order to break ties and report all tied settings.
- Validation uses the selected flags once on 12 previously unused functions
  and 935 bytes in BoneManager and MemStream. Both complete units come from
  the pinned reconstruction without edits. Their selection uses original
  symbol ownership and source signatures. No held-out score participates in
  selection, including tie breaking.
- The selected setting must match all twelve required probes with the
  original diversity and relocation checks, and every held-out function.
  Discovery beyond the twelve ranks options. Its mismatches remain visible.
  A validated profile applies only to the measured game file records.
  Library studies have separate evidence and cannot validate a game profile.

## Reproduction and scope

Use the checked [target plan](../targets/bf2-linux-ia32/dice.json) and a
configured ia32 executable with the pinned `gcc336-i386` kit. The local
build host configuration applies to both groups. No models are called.

```sh
python3 tests/prepare_dice.py
python3 -m recon flagsearch targets/bf2-linux-ia32/dice.json --limit 14
python3 -m recon flagsearch targets/bf2-linux-ia32/dice.json --limit 1
```

A clean run spends the first 14 measurements on discovery. A single call
with limit 15 also covers the independent evaluation. The limit counts new
measurements, including compilation failures. A repeated command resumes
from completed evidence. The reported discovery measurements were made
with `python3 -m recon flagsearch cache/dice-discovery.json --limit 14`
after both manifests were frozen. The registered plan reused that exact
study for selection and the separate validation call.

The [profile selector](../recon/profiles.py) accepts a version 2 plan
matching `targets/<program>/dice.json`. It checks both version 1 component
digests. Each component has its own source snapshot. They share the
executable, toolchain, language, macros, base options and include roots.
A shared header must have the same digest in both snapshots. Disjoint
source files can have common header dependencies.

A plan needs at least 50 discovery functions across three units, and at
least 12 held-out functions from two other units with at least three
categories and a function longer than 16 bytes. All must have unambiguous
owners, strong or local definitions and disjoint, positive-sized extents.
The twelve required probes are a subset of discovery. The declaration
lists for the [additional game units](../tests/dice_discovery.py) and
[holdout](../tests/dice_holdout.py) explain the exclusions made before
scoring. No candidate was dropped on the basis of a comparison.

At least two distinct declared settings must build every discovery unit.
After the full search, `selection.json` binds the winner, ties and all
discovery result digests before the first holdout build. The original
twelve checks have to reproduce on identical discovery objects.
`validation.json` records the independent measurements. Both files live
under the reported `evidence` folder. A failed evaluation leaves the
setting measured or blocked. There is no fallback to testing the runner-up.
Further work using these revealed results should reserve new units for
independent validation.

For a worker or a [reviewed header](headers.md), select the registered plan
and the winning experiment number. Production rechecks the decision,
scoped record, hashes, objects, required probes and independent results.
The live checkout uses the registered `src` and `include` search paths.
Calibration inputs stay in the disposable snapshots. A successful profile
does not grant credit for a whole translation unit or a header.

## Measurements

The best setting is **measured**. It matched 24 of 55 discovery functions
and 5 of 12 held-out functions. The twelve original required probes account
for 1,600 of the 2,135 matching discovery bytes. The other 43 functions
account for 535 of 6,815 bytes. The accuracy on the original twelve reflects
earlier source work on those same functions.

The baseline uses GCC 3.3.6 and the following arguments.

```text
-fno-pic -fno-omit-frame-pointer -fno-strict-aliasing -march=i686 -fno-exceptions -O2 -DDEDICATED=1
```

Each other row changes one factor while keeping the source pins fixed.
The probe column counts the twelve required functions within discovery.

| Number | Change from baseline | Probes / 12 | Exact / 55 | Exact bytes / 8,415 |
| ---: | --- | ---: | ---: | ---: |
| 1 | Baseline | 12 | 24 | 2,135 |
| 2 | Replace `-O2` with `-O3` | 1 | 2 | 87 |
| 3 | Remove `-fno-exceptions` | 11 | 22 | 1,444 |
| 4 | Remove `-march=i686` | 11 | 22 | 1,885 |
| 5 | Remove `-fno-strict-aliasing` | 7 | 18 | 965 |
| 6 | Omit the frame pointer | 0 | 0 | 0 |
| 7 | Add `-finline-functions` | 12 | 23 | 2,075 |
| 8 | Add `-fno-inline` | 6 | 11 | 637 |
| 9 | Add `-ffast-math` | 10 | 21 | 1,781 |
| 10 | Add `-fmerge-all-constants` | 12 | 24 | 2,135 |
| 11 | Add `-ffunction-sections` | 12 | 24 | 2,135 |
| 12 | Add `-fstack-check` | 6 | 12 | 544 |
| 13 | Add `-falign-functions=1` | 8 | 18 | 1,102 |
| 14 | Add `-fpack-struct` | Blocked | Blocked | Blocked |

The packed-struct build failed the 60-byte `LocalBoundingBox` constraint
in Camera and CollisionMeshTemplate. The partial result from the other
units had two matches covering 106 bytes. It was ineligible for ranking.
Settings 1, 10 and 11 matched precisely the same functions. None of the
other settings gained a match outside that set. These controls show which
individual changes matter for this corpus. Combinations of changes and
the unique historical command line remain unresolved.

| Unit at setting 1 | Record | Exact functions | Exact bytes |
| --- | --- | ---: | ---: |
| Camera | `33:1738` | 10/16 | 534/1,776 |
| CollisionMeshTemplate | `33:3739` | 9/16 | 1,367/3,676 |
| Mat3 | `33:3809` | 0/5 | 0/986 |
| ActionBuffer | `33:571` | 2/7 | 106/723 |
| Vote | `33:992` | 3/11 | 128/1,254 |
| **Discovery** | | **24/55** | **2,135/8,415** |
| BoneManager | `33:3176` | 0/2 | 0/276 |
| MemStream | `33:4677` | 5/10 | 278/659 |
| **Holdout** | | **5/12** | **278/935** |

There were 25 ordinary discovery differences, four unverified references
to uninitialized storage and two unusable symbol comparisons. The latter
are `addVertex` and `getBoundingBoxMinMax`. The executable encodes
`dice::hfe::Vec3` in their parameter types and the candidate encodes
`dice::hfe::Math::Vec3`. Changing the flags did not resolve those names.

Both withheld units compiled with the selected arguments. The constructor,
`getAvailableBytes`, `seek`, `setSize` and `skip` in MemStream matched.
Its destructor, `read`, `write`, `beginRead` and `endRead` differed.
Both BoneManager functions differed. Some differences can arise from
reconstructed declarations or expressions. These data do not identify a
compiler option responsible for each discrepancy.

The [separate TinyXML comparison](tinyxml.md#fixed-game-setting) matched
113 of 205 eligible addresses with these arguments. It supplies supporting
evidence only. The failed independent game evaluation prevents production
selection even if library evidence later improves.

The discovery digest is
`65966536671d42505596443cd5a1d4ad39bbd6237585d4e98b16b5ac1edd08e6`.
The selection and validation digest is
`d3c9d1d7c0a721588a4d61222d989dea94c31c8a1714827a25dd043b5bd04efb`.

[Source and ABI comparisons](abi.md) hold setting 1 fixed and replay all
seven units after inspecting the results. The original selection and
independent validation above stay frozen.

## Fresh comparison of the tied settings

[Fourteen controls](../tests/prepare_controls.py) cover two additional
complete translation units, disjoint from the seven game study units.
The source pins, method list and choices were frozen before compiling
the controls. The comparison uses dedicated executable branches and omits
the reference port's modern FileManager layout assertions. It retains
the declaration. Three methods with known const-signature conflicts in
ConsoleObjects were excluded before measurement. The control manifest
digest is `cf659cfcc5d4dd9b380dc1bc683762a1f9f5dbf5154a0ce8ced982790606a46c`.

Each setting matched **the same five of fourteen addresses** and
**1,663 of 6,220 bytes**. Nine methods differed. All six objects built.
The measurements do not distinguish the settings on the selected matches.

| Discovery setting | Control number | DemoConfig | ConsoleObjects | Exact bytes |
| --- | ---: | ---: | ---: | ---: |
| 1, baseline | 1 | 4/9 | 1/5 | 1,663 |
| 10, add `-fmerge-all-constants` | 2 | 4/9 | 1/5 | 1,663 |
| 11, add `-ffunction-sections` | 3 | 4/9 | 1/5 | 1,663 |

The matching DemoConfig functions are the complete constructor, complete
destructor, `getFOV` and stream output. The last accounts for 1,289 matching
bytes. The ConsoleObjects match is `getConsoleObjects`. The controls compare
three settings on the same material, so they cannot serve as a new blind
validation of one selected winner. The independent score above remains
5/12. A historical command line is still unresolved.

After completing the registered game study, run the following commands.

```sh
python3 tests/prepare_controls.py
python3 -m recon flagsearch cache/dice-controls.json --limit 3
python3 tests/report_controls.py
```

The [replay](../tests/report_controls.py) verifies the locked tie and
each setting against the discovery evidence. It checks for reused file
records, symbols and overlapping code ranges, then replays the independent
judge against the original and cached objects. The control study digest
is `7b17025b23ad81f59f43bf76b093a9b74de4b43d7a53d509024520fc8bd68daa`.

## Type evidence and the tied options

The [Camera refinement](types.md#camera-and-multiple-inheritance) supplies
a fixed discovery input with nine additional supported virtual targets.
The following commands use the existing study, original kit and saved
discovery objects.

```sh
python3 -m recon flagsearch targets/bf2-linux-ia32/dice.json --limit 1
python3 tests/type_calibration.py > state/type-control-comparison.json
python3 tests/report_type_sections.py > state/types-sections-replay.json
```

The [Camera diagnostic](../tests/type_calibration.py) checks the pinned
selection, applies only the three tied option sets to the same Camera
source, and verifies that the saved selection and independent evaluation
digests stay unchanged. It keeps all 16 Camera probes. This diagnostic
does not run alternative options on the held-out units.

| Setting | Selected matches | Matched bytes | Supported virtual targets | Supported thunks |
| --- | ---: | ---: | ---: | ---: |
| 1 | 11/16 | 580/1,776 | 9/133 | 28/38 |
| 10 | 11/16 | 580/1,776 | 9/133 | 28/38 |
| 11 | 11/16 | 580/1,776 | 9/133 | 28/38 |

All three builds match the complete Camera table. Settings 1 and 10
produce identical Camera objects. With function sections, the unit judge
also accepts the 31-byte static initializer at `33:1776` and its span.
The object with function sections has a relocation at +23 in the initializer.
The other objects resolve that reference within the text section.

The [whole-unit replay](../tests/report_type_sections.py) separately
checks the five **original discovery** units. It reuses their pinned
objects and runs the original probe comparisons and the independent unit
judge. Relative to setting 1, setting 10 changes no verified facts. With
setting 11 the judge can verify 20 additional contribution spans and one
additional initializer, `33:3773` in CollisionMeshTemplate. No prior fact
is lost. These spans can include code already counted as function matches.
Separating functions changes what can be verified in an incomplete unit.

These additional checks are outside the registered ranking. They show a
difference in object structure and comparison coverage. The selected probe
identities remain tied. Setting 1 stays measured with 12/12 required and
5/12 independent functions. A production selection still requires the
independent game gate to pass.

## Stream compiler profile

The [additional plan](../targets/bf2-linux-ia32/stream-profile.json) is
**measured** on Linux ia32. Its worker scope is limited to MemStream
(`33:4677`) and StreamUtil (`33:4509`). The component lifetime study now covers both files.
The earlier plan and the scores above remain separate.

The [preparation script](../tests/prepare_stream_profile.py) uses the
[ordered snapshot](abi.md#reproduce-the-comparison), the stream interface
proposal, the disassembly index and the pinned reference commit.
It carries all 55 discovery and 12 previously revealed validation identities
into discovery, then adds `calcSeek` at `33:28427`. The 68 definitions
span eight units. Both snapshots use the same headers, including the
hypothesis that `IPersistant` has an implicit nonvirtual destructor.

The four settings cover the baseline, the optimization level control
and both earlier ties. Selection ranks by exact functions, then distinct
bytes, then declaration order. Only the selected setting sees the holdout.

| Setting | Change | Anchors / 12 | Exact / 68 | Exact bytes / 9,464 |
| ---: | --- | ---: | ---: | ---: |
| 1 | Baseline above | 12 | 52 | 5,160 |
| 2 | Replace `-O2` with `-O3` | 1 | 7 | 597 |
| 3 | Add `-fmerge-all-constants` | 12 | 52 | 5,160 |
| 4 | Add `-ffunction-sections` | 12 | 52 | 5,160 |

Setting 1 reproduces all 1,600 required bytes. Twelve other discovery
functions differ and four remain unverified. The tie leaves the historical
command line unresolved.

The independent inputs are the complete, unchanged reference implementations
of `IObjectTemplate.cpp` (`33:2990`) and `IPlayer.cpp` (`33:2996`). The
holdout takes every unambiguously attributed strong method in these files.
Each contributes two constructor variants, three destructor variants and
`getWeakPtr`. These twelve addresses represent closely related operations.
Some discovery units already include the interface headers.

Only the four constructors match, covering **84/612 bytes**. All twelve
would have to match for production. To reproduce the evaluation after
preparing the ordered inputs, run the following commands.

```sh
python3 -B tests/prepare_stream_profile.py
python3 -B -m recon flagsearch targets/bf2-linux-ia32/stream-profile.json --limit 5
python3 -B tests/stream_weak_review.py
```

The last command runs a [source review](../tests/stream_weak_review.py)
on the revealed files under the locked setting. Its two builds preserve
every dependency except the two implementation files. Clearing the
target through the owner member and reading the control block from that
member afterwards matches all six destructor variants. The reference
post-decrement stays unchanged. With the four constructors this accounts
for **10/12 functions and 464/612 bytes**.

Initializing the control block before storing it on the owner makes both
getters 69 bytes. The originals are 74 bytes. The first difference is
the conditional jump displacement at offset 24. The originals include
five alignment bytes at offsets 43 through 47 before allocation. This
also shifts the call relocation and backward jump. Both functions remain
different. The review stores the source pairs and reports under
`state/stream-weak-review/`. No review can change the frozen 4/12 result
or serve as another independent evaluation.

## Independent property checks

The [automatic queue study](../targets/bf2-linux-ia32/auto-profile.json)
includes all 80 revealed probes from the stream study in discovery.
The 12 mandatory anchors, four settings and selection rule remain fixed.
The independent population covers 20 property methods across MapInfo
and DemoAvailableInfo. It includes string assignments and lazy vector
reads. Constructors, bulk deserialization and serialization have separate
responsibilities and are outside this property set.

With the pinned stream inputs available, reproduce the declaration and
run the four discovery builds and one validation.

```sh
python3 -B tests/prepare_auto_profile.py
python3 -B -m recon flagsearch targets/bf2-linux-ia32/auto-profile.json --limit 5
```

Settings 1, 3 and 4 tie at 56/80 and 5,244/10,076 bytes. The first
setting matches all 12 anchors, then 17/20 independent methods and
400/502 independent bytes. Both vector data getters contain an extra
empty check, and the Boolean setter differs in instruction order.
The profile remains measured. Even a successful validation would cover
only the ten discovery units. A change to the policy module invalidates
prior validation receipts. Replay a study before selecting its profile.

## Additional wrapper validation

The [extended study](../targets/bf2-linux-ia32/extended.json) combines
100 revealed discovery probes from twelve files. It compares the existing
integer and x87 settings with two variants enabling SSE and SSE2 while
keeping x87 arithmetic. Exact function count, unique exact bytes and
declaration order determine the winner. Every mandatory anchor and
every independent validation probe must match for production use.
Run `python3 -B -m recon auto profiles --profile targets/bf2-linux-ia32/extended.json --limit 4` with the pinned
reference and earlier study inputs available.

LocalConsole and NetServerThread contribute twelve independent probes
from seventeen attributed functions. The declaration records all five
exclusions for loops and owning local objects. Both complete files
compile. Constructor and destructor variants retain their own identities.
The selection is frozen before the single evaluation on these files.
The function queue excludes both files.

Settings 1 and 2 tie at 73/100 discovery matches and setting 3 has 71.
Setting 1 matches all twelve mandatory anchors, then eight of twelve
independent functions and 202 of 352 independent bytes. The three
LocalConsole destructor variants emit an extra base virtual table pointer
write. The call in `executeLine` has the expected size and target but
the argument setup differs. The study remains measured. The misses
alone cannot distinguish a declaration difference from a compiler
setting. Any new selection needs independent validation inputs.

## Component lifetime validation

The [registered study](../targets/bf2-linux-ia32/ownership.json) uses the
pinned reference, the original ia32 executable and its indexed listing,
and the earlier study inputs. Run the following command to prepare the
source snapshots and complete up to four measurements.

```sh
python3 -B -m recon auto profiles --limit 4
```

### What moved into discovery

All 100 earlier discovery functions and all twelve revealed wrappers are
in discovery. The original twelve mandatory anchors stay fixed. Every
revealed wrapper must now match as a control. A miss in either group
stops the study before the independent comparison. Neither the original
8/12 result nor any other historical receipt changes.

The ownership reader checks the direct public RTTI base, primary address
point, distinct destructor variants and the complete and deleting slots.
For LocalConsole those slots follow the nine ordinary interface methods.
The derived table alone cannot identify which class introduced them.
Both InteractiveConsole constructors store a typed Console pointer at
offset `0x1bc`. All three destruction paths free that member directly.
The linked binary has no separate backend Console destructor or table.
Together these observations support an implicit nonvirtual base destructor
and an explicitly virtual LocalConsole destructor. On the original setting
this change alone raised the diagnostic wrapper score to 11/12.

In the two-argument `executeLine` overload, binding the embedded parser to
a local reference before calling it reproduces the 47-byte function,
including argument order and the target of the relocation at offset 39.
This is a matching C++98 spelling. The binary cannot establish the original
local variable name or whether the historical source used a reference.

### Independent comparison

Both new component files were reserved before compilation. The validation
set contains every attributed strong constructor and destructor and every
direct component field store or payload address getter in AbilityGLComp
and StrategicObjectComp. It includes four constructor entries, six destructor
entries and four field operations. Delegation, shared state and the separate
holder class are listed as exclusions. Each entire file compiles.
The primary tables contain the derived destructor pairs at slots 15 and 16
and slots 29 and 30 respectively. The concrete classes declare virtual
destructors. The abstract bases have no separate table or destructor symbol.
These are scoped declaration hypotheses.

| Setting | Exact discovery functions | Exact discovery bytes |
| --- | ---: | ---: |
| Existing x87 setting | 85 / 112 | 5,996 / 10,930 |
| SSE enabled with x87 arithmetic | 85 / 112 | 5,996 / 10,930 |
| SSE2 enabled with x87 arithmetic | 83 / 112 | 5,743 / 10,930 |

Declaration order breaks the tie before the independent comparison.
Setting 1 matches all twelve anchors (1,600 bytes), all twelve wrapper
controls (352 bytes) and **14/14 independent functions (304 bytes)**.
The selected options are `-fno-pic -fno-omit-frame-pointer -fno-strict-aliasing
-march=i686 -fno-exceptions -O2 -DDEDICATED=1`.

The verified profile covers the fourteen Linux ia32 discovery file records.
The two validation files stay outside its publication scope. The tie leaves
the original SSE setting unresolved. Every production owner still needs
an independent comparison with its own headers, runtime and build mapping.
