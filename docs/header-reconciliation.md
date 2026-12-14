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
* Conflicting declarations, unrecognized macros and calls through the
  geometry adapter still require independent review. The scheduler reports
  the remaining header paths. It never substitutes a guessed interface.

A cached blocked trial depends on the relevant installed headers, including
any generated enum dependencies. Owners using the supported differences
also include the reconciliation policy digest in their retry key.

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
