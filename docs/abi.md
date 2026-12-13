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
two unusable comparisons. The unverified functions have identical code
but still require unit evidence for uninitialized storage. Camera uses
`playerManager` in `handleMessage` and reads engine state in `handleExplosion`.
Vote uses `g_system` in `voteInProgress` and `timeRemaining`. The two
unusable names are the mesh methods `addVertex` and `getBoundingBoxMinMax`.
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
