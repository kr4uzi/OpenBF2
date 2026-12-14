# Reviewed header changes

Workers can ask for a declaration. Only the integration owner can apply a
reviewed edit, one header at a time, under the same coordinator lock as body
integration. No worker response invokes this command.

Put a complete UTF-8 header of at most 1 MiB in `state/proposal.h`. Write the
request in `state/header.json`. This example shows a new header for a checkout
with one mapped unit. Replace the example record and symbol with identities
from the pinned original.

```json
{
  "header": "include/Point.h",
  "before_sha256": null,
  "proposal": "state/proposal.h",
  "units": [
    {
      "program": "bf2-linux-ia32",
      "profile": "targets/bf2-linux-ia32/profile.json",
      "experiment": "1",
      "unit": "12:4",
      "symbol": "12:5"
    }
  ]
}
```

For an existing header, set `before_sha256` to the lowercase SHA-256 of its
current bytes. The target must be a regular `.h`, `.hh`, `.hpp`, `.hxx` or
`.inl` file under `src/` or `include/`. The source rules permit ordinary include
guards and includes. Keep compiler-specific tricks and pragmas out of headers.
Use frozen copies of calibration inputs. Changing a header pinned by the
selected calibration would immediately invalidate the profile and is refused.

```
python3 -m recon worker header state/header.json
```

Include **every** source record with a nonempty source mapping in all
`targets/*/build.json` files. An added header can take precedence over an
existing include. The command scans dependencies again for both trees, even
on cache hits. A selection needs a validated profile and a named function in
the file with an independently measurable result before and after the edit.
An incomplete unit can pass. The comparison covers all the unit's verified
function identities, bindings, data, order and layout. The baseline must still
support prior accepted function and header receipts. A lost fact in any unit blocks
publication. At least one compilation must use the proposed bytes.
Foreign changes to protected files, missing mappings or stale inputs also
block publication.

Review the changed header together with `results/headers/*.json`. Each receipt
records measurements for the proposed digest, including profile, original,
toolchain, dependencies, objects, verified facts and their digest. The
receipt is written first and marked applied after publication. Pending
publication blocks conflicting integrations. After interruption run the same command with the same
request. It repeats the comparison if the old bytes remain. If the new bytes
are already present, it checks all current measurements against the receipt
and leaves the file alone. No model is called and no commit is made.

## Evidence for the pinned ia32 headers

No complete project header qualifies for publication from the available
measurements. The reference commit is
`f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582`. Its
`docs/tracks/bf2/ledger-summary.md` defines `done` as a body attribution.
An address, a size assertion or a matching function can support a specific
part of a declaration. Fields unused by that code, uninstantiated templates,
other virtual slots and omitted definitions can remain invisible to it.
Even matching every emitted method cannot recover private identifiers or
prove the original spelling of source types.

The [inventory script](../tests/audit_headers.py) reads Git objects directly.
It checks the calibration inputs, original, object hashes and judge identity,
then runs the independent unit checks on the two complete candidate sources
from [game experiment 1](calibration.md#full-dedicated-c98-units). This is
an offline replay. It needs the measured objects and makes no source changes.

```sh
python3 tests/audit_headers.py 1479f8549529a238b434122a4828ccdb4e27bbcd32a6be0909a727115a9c3136
```

`state/header-audit.csv` lists paths under `Code/BF2/`, including the
separate `External/` inventory. It joins old ledger rows by path, address
and size. `state/header-evidence.json` retains the unit checks with original
symbol identities, conditional results and measured dependency hashes.
An empty measurement cell means that the study supplied no corresponding
evidence. The quoted-include check follows literal project include paths
recursively, including inactive branches. It cannot establish semantic
coverage or identify a definition supplied by a system header.

| Scope | Count |
| --- | ---: |
| Project headers and inline files | 1,669 |
| External headers and inline files | 731 |
| Project files attributed at least one row in the original server ledger | 172 |
| Project files with only `done` rows among those 172 | 129 |
| Distinct project headers included in the two builds | 68 |
| Byte-identical to the pinned reference | 38 |
| Also unchanged throughout the quoted project include tree in a consuming unit | 18 |

Of those 18, six have ledger entries. Only one check on that group matched
an attributed address and size. The two translation units both remain
incomplete. The following findings cover all five files where unit checks
could be joined to the reference ledger. The address ties are hints about
ownership. The independent matcher decides each symbol result.

| Header | Observation |
| --- | --- |
| `Scene/Object/ObjectPredicator.h` | The 11-byte copy of `ObjectFlagPredicator::getFlags() const` matches `33:32109`. The other 15 prior attributions remain unconfirmed here. |
| `Game/Objects/Base/Camera.h` | The two destructor definitions differ at `33:28361` and `33:52525`. Several accessors and arithmetic probes match in the same build. |
| `Game/Objects/CameraTemplate.h` | Three expected definitions are absent, including both destructor variants. The candidate also moves one inline setter out of the class. |
| `Physics/CollisionGeometry.h` | The unit lacks the `Lod` constructor at `33:42244`. The matching collision methods exercise selected fields only. |
| `Math/LocalBoundingBox.h` | One check of `calcRadius` at `33:34116` is unresolved and the compared copy differs. The header was adapted. |

### Independent declaration evidence

- The linked type information for `IPersistant` at `33:50819` references
  `IBase` at `33:35341`. Both `IObjectTemplate` at `33:19100` and `IObject`
  at `33:57429` reference `IPersistant`. The type information for
  `IConsoleSaveable` at `33:67598` references `IBase` as well. This supports
  those base relationships. Destructor visibility and the complete method
  signatures require separate evidence.
- `Core/Flag32Bits.h` has one `done` row for constructor `33:13411`.
  The executable scopes static object `33:54502` to that constructor.
  The reference scopes its static to a separate `usedFlags()` helper.
- `Core/WeakPtr.h` leaves the ordering operator unverified here. The two
  `Core/ClassManager.h` attributions leave registry fields untested.
  `IO/Input/Input.h` uses a chosen array extent. The two `IO/Stream/IStream.h`
  ties cannot verify the stream interface's full virtual order.
- The reference itself leaves declarations unresolved or partial in
  `Core/Debug.h`, `Core/Ids.h`, `Game/GameServer/ServerInfo.h`,
  `Game/MapInfo.h`, `Game/Objects/IObjectComponent.h`, `Math/Quat.h` and
  `Sound/ISoundNode.h`. No complete instantiation coverage was found for
  `Core/SmartPtr.h` or the `IO/Input/PlayerInput.h` specialization.

### Fixed-setting matrix check

A separate check examines the five methods declared by `Math/Mat3.h` in
record `33:3809`. The [preparation script](../tests/prepare_mat3.py)
pins both reference blobs, converts the 36-byte size assertion to a C++98
array bound, retains the declarations and tests portable arithmetic in
the implementation. The two full products expand the dedicated write order.

```sh
python3 tests/prepare_mat3.py
python3 -m recon flagsearch cache/mat3.json --limit 1
```

The compile-time layout assertion held. The compiler emitted all five
definitions with the expected names. None matched exactly, covering
0 of 986 original bytes at the settings of game experiment 1.

| Method | Symbol | Original bytes | Candidate bytes |
| --- | --- | ---: | ---: |
| `setInverse` | `33:18277` | 94 | 76 |
| `mult` | `33:34328` | 149 | 149 |
| `fullMult` | `33:14114` | 250 | 250 |
| `rotMult` | `33:67821` | 87 | 87 |
| `operator*` | `33:25129` | 406 | 272 |

The experiment digest is
`4d89e8ec89f821d36778dd146ee4f31bcad1eb4fb4569644f12a4e9faf7de0c8`.
These differences do not isolate a header defect. The source expressions
and compiler choices can also change the instructions.

### Expanded game evidence

An additional check used the [game study](dice.md) discovery winner and
both held-out objects. The same dependency and unit checks over all seven
units found 76 project headers, 44 unchanged reference files and 22
unchanged quoted include trees. All seven units were incomplete.
The earlier two-unit inventory remains independently reproducible.

The MemStream unit supplies an exact copy at `33:65308` tied to
`IO/Stream/IStream.h` in the prior ledger. Of six addresses attributed to
`IO/Stream/MemStream.h`, three matched and three differed. Together with
the ObjectPredicator copy this gives five matching observations across three
files. No file has evidence for every declaration. These additional header
observations do not participate in compiler ranking or the holdout score.

The [fixed-setting source comparisons](abi.md) reproduce three Mat3
products without changing the matrix header. They also show how a matching
Camera virtual table can coexist with regressions in other header evidence.

### Publication status

The checkout has no mapped production units or accepted header receipts.
[Game validation](dice.md) now has a separate route to header review. It
requires a validated profile for each mapped source record. The game study
matched the twelve required probes and five of the twelve independent
functions. Its measured profile cannot authorize publication. The
[TinyXML score](tinyxml.md) has no bearing on that decision.

The audit writes no header, receipt or ledger. The reviewed integration
path still requires a baseline, an after-build, actual consumption of the
proposed header and preservation of every established fact. This protects
against regressions without claiming knowledge of unobserved declarations.

The [type comparison](types.md#generate-and-check-a-candidate) tests
candidate class definitions against the original tables, methods,
constructor writes and independent getters. Its scope is a fixed study.
It issues no header receipt. Moving a definition into a header can also
require a coordinated implementation change, as in the MemStream example.
