# Source and ABI comparisons at fixed compiler settings

The Linux ia32 [game study](dice.md) selected setting 1 before evaluating
the two reserved units. The source comparisons below use that setting
throughout. All 67 functions have now been inspected. These results measure
sensitivity to source changes. The independent result remains **5/12** and
the compiler profile remains **measured**.

## Results

The reduced candidate retains every earlier probe match and all the facts
checked by the unit regression test. It gains 16 functions and 2,099 bytes.
The groups have disjoint, non-overlapping original code ranges.

| Unit | Original probes | Baseline exact | Reduced exact | Baseline bytes | Reduced bytes | Original bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Camera | 16 | 10 | 11 | 534 | 580 | 1,776 |
| CollisionMeshTemplate | 16 | 9 | 12 | 1,367 | 1,599 | 3,676 |
| Mat3 | 5 | 0 | 3 | 0 | 486 | 986 |
| ActionBuffer | 7 | 2 | 7 | 106 | 723 | 723 |
| Vote | 11 | 3 | 6 | 128 | 679 | 1,254 |
| BoneManager | 2 | 0 | 1 | 0 | 167 | 276 |
| MemStream | 10 | 5 | 5 | 278 | 278 | 659 |
| **All** | **67** | **29** | **45** | **2,413** | **4,512** | **9,350** |

All seven units remain incomplete. A probe match says what the compiler
emitted for the tested function. No header has been verified in full.
The reduced snapshot changes five source files and four headers. It stays
under the calibration cache. No production source, profile, receipt or
ledger changes as a result of these measurements.

### What changed

- The primary Camera virtual declarations follow the linked table from
  offsets `0x1a0` through `0x208`. The inherited cache ID getter is
  non-const. The call in `disableCachedObject` reaches `resetCameraView`
  at `0x204`. The full table still differs at methods taking `Vec3`.
- In CollisionMeshTemplate, `verify` precedes the two predicates. Its
  early exits and the explicit boolean branches in `isGeomValid` and
  `isLodValid` reproduce all three functions.
- Mat3 retains its flat nine-float representation. Reversing multiplication
  operands and changing the affine zero-store order reproduces `mult`,
  `fullMult` and `rotMult`. The inverse and the product returned by value
  still differ. A separate three-row representation failed all five probes.
- PlayerAction ends in a byte followed by natural padding. Its size remains
  28 bytes. The ActionBuffer candidate uses a shared input reset, insertion
  with `push_back` and an early exit in the removal loop.
- The Vote constructor stores `0x3f2aaa9f` for its initial majority.
  Constructing the inserted pair with `make_pair` and resizing the tally
  to zero before growing it recover `layVote` and `sumVotes`.
  `voteComplete` still differs by two instruction bytes.
- BoneManager uses signed short indices and the string overload of
  `compareIgnoreCase`. This recovers `addBoneName`. The singleton function
  has the correct size and no differing plain bytes, but the guard and
  instance storage are unresolved and the `__dso_handle` relocation differs.

The reduced comparison has 16 differences, four unverified functions and
two unusable comparisons. The unverified functions have identical code;
the judge of that comparison required unit evidence for all uninitialized
storage. Camera uses `playerManager` in `handleMessage` and reads engine
state in `handleExplosion`. Vote uses `g_system` in `voteInProgress` and
`timeRemaining`. The judge now establishes undefined names of such storage
by the name ([function matching](match.md)); this comparison has not been
repeated with that rule, so the counts above are those of the earlier judge.
The two unusable names are the mesh methods `addVertex` and
`getBoundingBoxMinMax`.
The stream destructor and four stream operations still differ. In particular,
the original `endRead` reserves a `0x148`-byte frame whose source is unknown.

### Why the higher score was rejected

An exploratory snapshot matched **47/67** functions and **4,708/9,350**
bytes. It retained all the baseline probe matches and lost **16** previously
verified unit facts. Several lost facts describe different properties
of the same object.

- Moving the actual `Vec3` declaration from `dice::hfe::Math` to
  `dice::hfe` and preserving the nested spelling with a using declaration
  restores both mesh symbols. With the Camera changes, the unit judge
  accepts the 716-byte Camera virtual table. Resolving the mesh names
  exposes a function order mismatch. The first out-of-order definition
  is `setVersionToLoad`. The baseline could pair fewer definitions.
- Explicit vector construction and copying plus the call to
  `LocalBoundingBox::expand` recover `addVertex`. The bounding-box loop
  still differs. The mesh unit loses four facts in total, including the
  order check, a local static guard, the header copy at `33:48825` and
  its code span.
- Implicit destructors in the stream base chain recover the MemStream
  destructor. The shared interface changes also lose 11 Camera facts
  involving `IBase` and one MemStream order fact.

One intermediate build failed because two aggregate initializers still
used braces after adding the vector constructors. Explicit construction
restored the C++98 build. Failed builds receive no score here.

The reduced snapshot omits those shared vector and destructor changes.
Any future header proposal still needs [review and dependent builds](headers.md).

## Reproduction

Prepare and evaluate the [registered study](dice.md#reproduction-and-scope)
first. Keep its object cache, inputs and selection. Use the same original
and configured compiler kit. The following commands reproduce the reduced
candidate with one option measurement.

```sh
python3 tests/prepare_abi.py
python3 -m recon flagsearch cache/dice-abi-reduced.json --limit 1
python3 tests/report_abi.py
```

To inspect the rejected candidate, run the following commands separately.
The last command prints the comparison and exits 1 because unit facts were
lost.

```sh
python3 tests/prepare_abi.py --exploratory
python3 -m recon flagsearch cache/dice-abi-fixed.json --limit 1
python3 tests/report_abi.py --exploratory
```

The [preparation script](../tests/prepare_abi.py) checks the two input
manifests and their shared header pins. It retains each relative source path,
moves the include root to the new snapshot and fixes the option list.
The [replay](../tests/report_abi.py) checks the existing selection, original,
kit, build and judge identities, source pins, object hashes and saved
results. It reruns the probe comparisons and both full unit checks per
file. A missing probe match or a lost unit fact fails the comparison.
No model requests or new option ranking are involved.

The reduced study digest is
`6087a22dd930898f87321337b1d37cac60fc42e2222979d5b85238495ff7fe12`.
The rejected study digest is
`d2141c8c27652144af03c3cfbd551603093a6f464ea3c9119ece57b840d02b21`.

## Ordered mesh definitions

The ordered candidate starts from the reduced snapshot. It matches
**46/67** functions and **4,665/9,350** unique bytes, retaining all 45
reduced matches. The seven full unit comparisons found zero lost facts.
Only the Camera and CollisionMeshTemplate objects changed. All seven units
remain incomplete. The compiler selection and production tree are unchanged.

The [mesh transformation](../tests/mesh_abi.py) checks a pinned source
digest and moves each line exactly once into the linked definition order.
It restores the `dice::hfe::Vec3` type identity. The vector has explicit
construction, copying and assignment. The debug palette stays an array
of constant triples and converts to a vector at use sites. This avoids
the dynamic array initialization that displaced the index guard.
The unsigned-short vector helper at `33:48825` retains its verified copy
and span. The independent judge accepts the Camera virtual table. See
[interface reconstruction](types.md) for its remaining evidence gaps.

Both missing mesh names now resolve. `addVertex` (`33:34275`) matches
all 153 bytes including the references to `getValidLod`, the vector
insertion helper and `LocalBoundingBox::expand`.
`getBoundingBoxMinMax` (`33:48524`) compares as different at 372 bytes
against the original 374. Overall, 17 functions differ and four remain
unverified. No selected name is unusable.

### Storage and stream limits

The [storage report](../tests/abi_storage.py) groups five direct references
to two four-byte globals in the original uninitialized data section.
It checks caller identities and embedded pointer values before reporting
possible defining records. Each row describes a gap between established file
contributions. Neither object has a certain owner.

| Global | Symbol | Referring functions and byte offsets | Candidate file records |
| --- | --- | --- | --- |
| `playerManager` | `33:15547` | `handleMessage` +99 and +172 | `Module.cpp`, `ModuleIDs.cpp`, `ModuleWorld.cpp` |
| `g_system` | `33:36306` | `handleExplosion` +87, `voteInProgress` +7, `timeRemaining` +7 | `StringUtil.cpp`, `System.cpp` |

To close these checks, the defining contributions must establish ownership
and storage layout. The probe judge currently verifies local spans. It
would also need to bind a verified external definition and joint ownership
evidence to each referring object. The report grants no credit for
candidate ownership.

Removing the five explicit stream interface destructors while keeping
`IBase` intact reproduced the reduced MemStream object byte for byte.
The complete destructor still emits two `IBase` table writes and occupies
62 bytes against 43. Removing the shared base destructor lost existing
type evidence. The ordered snapshot preserves the reduced stream declarations.

The [stream assertion study](stream-frames.md) uses this frozen snapshot
as input. Its isolated class and body proposal raises the stream subset
from five to nine matches among the same ten functions. The
[interface comparison](stream-lifetime.md) reproduces the destructor
and reaches ten matches while retaining the shared type information.

### Reproduce the comparison

After the reduced run above, use the same configured original and compiler.

```sh
python3 tests/prepare_abi.py --ordered
python3 -m recon flagsearch cache/dice-abi-ordered.json --limit 1
python3 tests/report_abi.py --ordered > state/dice-abi-ordered-replay.json
```

The ordered digest is
`239533f779804338e6850cf48754a739ade685ed7b35a6e444bed31c0d8bc011`.
The replay checks both snapshots against the original symbol set and
frozen compiler setting, then compares the ordered result to the reduced
one. The exploratory result remains a separate negative control.
