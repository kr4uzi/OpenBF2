# Shared headers for automatic owner comparisons

The production scheduler and [owner promotion](automatic.md) use the same
in-memory header proposals. The inputs are the source and project dependencies
recorded by the isolated build plus a snapshot of the production tree.
An unresolved conflict blocks dispatch for that owner. An available proposal
allows comparison. It gives no credit to a function, type or unit.

## Supported differences

* For known pairs of isolated and installed stream or input header hashes,
  try the narrower installed declarations. The compiler checks whether the
  owner uses any omitted API.
* When the full identifier registry matches its pin, retain referenced
  declarations, excluding comments and string literals. The namespace
  constant merge checks existing types and values and permits at most 32
  additions.
* Recognize specific repeated enum guards in the game interfaces only in
  their expected namespaces. Use one ordinary guarded project header per
  shared type. Empty enums express that their values are unknown. A use of
  a generated placeholder enumerator blocks the proposal.
* A known bit stream layout can share the installed subset and add two
  nonvirtual error accessors. The include graph removes only unreachable
  vector math dependencies. The prepared release diagnostic header can
  add error names and a stream insertion member from a pinned input.
  The release assertion macro must survive byte for byte.
* The Camera proposal replaces a particular geometry adapter with the
  [partial interface](#partial-geometry-interface) below. Conflicting
  declarations and unrecognized macros still block the owner.

A cached blocked trial depends on the relevant installed headers, including
any generated enum dependencies. Owners using the supported differences
also include the reconciliation policy digest in their retry key.

## Partial geometry interface

Run the following read-only check from the checkout to inspect the evidence.

```sh
python3 -B -c 'from recon.config import Config; from recon.interface_evidence import inspect; from recon.util import dumps; print(dumps(inspect(Config("."))))'
```

The [reader](../recon/interface_evidence.py) checks the indexed Linux
ia32 instructions against the original. Camera's `changeSubGeometry`
(`33:22232`) calls the insertion helper for a vector of `geom::IGeometry*`
twice. The signed count check and two single-argument operations account for
seven indirect calls. The cached procedure independently reports the same
three offsets when available. The dedicated image has no named table for
this interface.

The reader takes the named interface and base IDs from Linux and checks
their use in relocated renderer table prefixes. It found 11 retail and
seven editor prefixes whose release path dispatches to slot 13 with the
delete flag on the last release. Six distinct retail targets and two editor
targets also show the checked deleting destructor pattern. One retail
prefix has a record count and a level selector calling the selection slot
on its reset path. These observations support a single destructor
declaration, which consumes two slots on Linux and one on Windows.

| Proposed operation | Linux slot | Windows slot |
| --- | ---: | ---: |
| Select subgeometry | 28 | 27 |
| Get count | 30 | 29 |
| Select detail level | 31 | 30 |

The [generator](../recon/auto_interfaces.py) requires both renderer inputs,
the original listing and the reviewed adapter, forwarding helpers and
caller body. It proposes an abstract prefix with inaccessible declarations
for unknown positions. Their signatures, exact inheritance, qualifiers,
operation names and unused return values remain unresolved. The proposal
adds no concrete implementation or data members. Other raw dispatch sites,
including the collision debug helpers, remain outside this rule.

When the caller comes up for reconstruction, the [worker comparison](../recon/auto_interface_worker.py)
uses a disposable source tree with the generated interface and typed
calls. The compiler must read the expected header and retain prior facts.
The worker can change only the marked body. If it finds an exact result,
the coordinator rechecks the original inputs and rebuilds every affected
definition twice. The queue records the header, source and job outcome in
one recoverable update. A differing body leaves the original queue files
unchanged. Production still requires the separate owner and joint checks.

The isolated Linux build retained all 19 exact functions among 40 mapped
Camera functions and lost no recorded facts. The caller used all seven
expected displacements and both typed insertion relocations. It remained
different at 637 bytes versus 658, improving from 4.71% to 6.08%. The unit
remained incomplete. Three standalone Windows callers compiled from the
same declaration used the expected offsets. The full Windows Camera
compilation stopped because the existing math compatibility header includes
`fenv.h`, which is absent from that kit. The Windows check establishes only
the generated caller slot positions.

## Recheck

Use `python3 -m recon auto promote --unit 33:3739 --limit 1` to try one
eligible, unmapped owner with at most one completion proposal. This compiles
and compares without installing changes. A trial must retain the existing
facts and satisfy the [whole-unit and joint gates](automatic.md). Production
replay rebuilds every prior object and requires identical hashes, including
for owners that did not previously include a proposed header. Installation
also requires an explicit applying command.

In a bounded check, four proposed owners compiled without losing isolated
facts. IPlayer had 0 of 1 mapped functions exact, CollisionMeshTemplate 24
of 36, SimpleSoundTemplate 4 of 4 and UpdateTriggerEvent 1 of 5. All four
units were incomplete. In a separate header-only check, the combined
proposals retained all six previously mapped source objects and the runtime
provider byte for byte. Both joint measurements counted 124 exact functions
and 13,276 exact code bytes. This comparison covers only those six source
units. No new owner qualified for installation from these checks.
