# Reconstructing interfaces from virtual tables

A virtual call through a forward declaration needs special care. C++ lets
a caller hold a pointer to an incomplete class. To write `reader->size()`,
the caller needs a declaration of that member, which can come from an
abstract interface. The concrete implementation can stay unknown.

The ia32 compiler can produce the same caller from an ordinary virtual
call and from code that reads a table through an opaque pointer. The
[synthetic example](../tests/dispatch_example.py) compiles both spellings
with the fixed game settings. Each version emitted the same 21 bytes for
`length(const Reader*)`, with no relocation fields in the function.
The call reads the second slot at runtime. No field in the caller names
the final callee. The example only compares compiler output. A manual
lookup depends on the object layout, the subobject pointer and the call
signature. Calling through an incompatible function pointer can have
undefined behavior.

## What the game candidates do

A source review of the [ordered snapshot](abi.md#ordered-mesh-definitions)
found two helpers that read a table directly.

| Source | Helper | Callers in the seven units |
| --- | --- | --- |
| `Game/Objects/GeometryPartAccess.h` | `geometry_part::slot` through geometry wrappers | `Camera::changeSubGeometry` |
| `Physics/CollisionMeshTemplate.cpp` | `collisionDebugSlot` | `CollisionMeshTemplate::drawDebugMesh`, `createDebugMesh`, `extractAdjacencyFromDebugMesh` |

None of these four methods is a selected probe. Among the 67 probes,
`Camera::handleMessage` calls `changeSubGeometry` directly. Its own
comparison remains unverified. A call to the right function can match
while the called body remains incomplete. The reference code also
contains casts for data access, which are a separate source review issue.

`Camera::disableCachedObject` uses the C++ call `resetCameraView(true)`.
`CollisionMeshTemplate::addVertex` uses `getValidLod`, `push_back` and
`expand`. Neither manually reads a virtual table. No production header or
body has been published from these snapshots.

## Evidence for a class

The [reader](../recon/type_evidence.py) starts from a named complete-object
table in the original Linux ia32 executable. Each table entry retains its
address and every defined function symbol at that address. An empty target
list means unresolved. Multiple targets remain ambiguous. For a named
non-virtual thunk, the report records the signed adjustment in the symbol
and the corresponding method name. A thunk adapts the incoming `this`
pointer before entering the method.

The reader follows the linked type information and type names, retaining
direct base edges, access flags and fixed base offsets. It groups slots by
address point, the address stored in a subobject's virtual table pointer.
Offsets in the hierarchy are relative to the containing class. Subobject
offsets in the groups are relative to the complete object. Several bases
can share an address point. The reader rejects virtual bases, ambiguous
type records, unsupported layouts and inconsistent offsets. Construction
tables, PE and other architectures are outside its scope.

The [type report](../tests/report_types.py) replays the same seven-unit
measurements and calls the unit judge on both candidate versions of the
two relevant objects. Only the judge supplies the comparison states.
The report keeps header copies and unit checks separate. An empty check
list means the object supplied no check for that type.

| Complete class | Subobject offset | Interface at this address point | Slots | Named adjustment thunks |
| --- | ---: | --- | ---: | ---: |
| Camera | 0 | Camera and its primary bases | 131 | 0 |
| Camera | 128 | IConsoleSaveable | 5 | 5 |
| Camera | 316 | ISoundNode | 2 | 2 |
| Camera | 432 | ICameraObject | 33 | 31 |
| MemStream | 0 | MemStream and its primary bases | 26 | 0 |
| MemStream | 4 | IAsyncStream | 16 | 15 |

Camera's primary slot 129 at byte offset `0x204` names `resetCameraView`
(`33:12425`). The ICameraObject slot 20 at `0x50` names a thunk
(`33:27311`) adjusting `this` by −432 for that same method. An interface
recovered from the secondary call alone would miss the primary position.

The ordered Camera object passes the 716-byte table comparison
(`33:26619`). The reduced object had seven differing relocation targets
involving `Vec3`. The ordered Camera object has separate matching type
information checks for Camera and IBase. Nine of the eleven reachable
types have no separate check in this object. MemStream's 184-byte table
(`33:19855`) and all seven reachable type information records match in
both objects. The MemStream destructor still differs. Neither unit is
complete.

## Using the evidence

After preparing and measuring the [ordered candidate](abi.md#ordered-mesh-definitions),
run the following commands from the checkout.

```sh
python3 tests/dispatch_example.py
python3 tests/report_types.py > state/dice-abi-types.json
```

The JSON includes the original digest, judge digest, symbol keys, both
study fingerprints and object hashes. The reader writes no source or
ledger. Its current pilot covers Camera and MemStream.

A broader reconstruction can use these records in four steps.

1. Group calls by the static interface, subobject and slot. Preserve the
   original symbol identities and the evidence for each signature. Leave
   missing return types, parameter types and calling conventions open.
2. Check constructors and destructors for pointer placement. Cross-check
   member loads, stores, array strides and allocation sizes in independent
   callers. A vtable alone cannot recover private fields or a complete
   class size.
3. Propose one [reviewed header](headers.md) and replace individual opaque
   calls with named methods in isolated builds. A partial interface with
   guessed filler virtuals cannot establish the missing declarations.
4. Compare every affected unit, the table targets including thunks, type
   information, function bodies and data layout. Preserve previous facts.
   Record what was verified for the measured target and retain unresolved
   declarations as open questions.

The missing geometry interface is a useful next candidate. Before replacing
the wrappers, identify the concrete tables behind the stored geometry
pointers. Renderer evidence may be needed for operations absent from the
dedicated executable.
