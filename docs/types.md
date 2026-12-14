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

## Inspect one class

The type commands use the original executable and a fixed study. Build the
[disassembly index](engine.md) for demangled signatures and prepare the
[ordered snapshot](abi.md#ordered-mesh-definitions) for the build steps.

```sh
python3 -m recon disasm bf2-linux-ia32
python3 -m recon types inspect bf2-linux-ia32 _ZTVN4dice3hfe7console12LocalConsoleE > state/types-console.json
python3 -m recon types inspect bf2-linux-ia32 _ZTVN4dice3hfe2io9MemStreamE > state/types-stream.json
python3 -m recon types inspect bf2-linux-ia32 _ZTVN4dice3hfe5world6CameraE > state/types-camera.json
```

The original symbol key, mangled name, address and size must agree with
the index entry. Aliases, thunk identities and destructor variants remain
separate. The index resolved 26 distinct normal method targets for MemStream
and 133 for Camera, including inherited entries. It supplies parameter lists
and qualifiers. Ordinary method symbols leave return types open.

The `destructor` section traces the adjacent D1 and D0 slots through
single public base tables. Each link records its table and symbol keys.
An uninterrupted chain can show which class introduced the pair.
A missing base table leaves ownership unresolved unless a separate
witness supports a proposal. For LocalConsole, the report includes the
typed constructor stores and member deallocation sites described in the
[compiler study](dice.md#component-lifetime-validation). These observations
do not assign a match verdict or modify an existing type snapshot.

The layout reader recognizes a limited set of ia32 instruction sequences
starting at function entries. It checks complete constructor stores and
destructor entry sequences against every table address point. A proposed
four-byte field requires a consistent initializer and a separate simple
getter. Destructor reads alone cannot qualify. The report preserves the
symbol keys and instruction offsets behind each observation. Unrecognized
sequences appear in `layout.ambiguities`. Camera has a separate reader
for base constructor calls, saved receiver pointers and secondary thunks.

For MemStream, both constructor variants and three destructor variants
store the primary table pointer at +0 and the IAsyncStream pointer at +4.
The original factory `33:36766` passes 32 to scalar operator new and hands
its result to complete constructor `33:16458`. This corroborates the
32-byte span observed in the methods. Allocation can include extra
storage. The names, field types and any unobserved padding remain hypotheses.

| Byte offset | Getter | Candidate field | Type hint |
| ---: | --- | --- | --- |
| 8 | getRef | m_refCount | int |
| 12 | getPtr | m_buffer | char* |
| 16 | getSize | m_size | unsigned int |
| 20 | getMaxSize | m_maxSize | unsigned int |
| 24 | getPosition | m_position | unsigned int |
| 28 | getSizeLimit | m_sizeLimit | unsigned int |

## Generate and check a candidate

```sh
python3 -m recon types propose targets/bf2-linux-ia32/memstream-type.json
python3 -m recon types check targets/bf2-linux-ia32/memstream-type.json
```

The [plan](../targets/bf2-linux-ia32/memstream-type.json) pins the study
by file digest, names the complete table and gives the owning file record
and header relative to the single include root. The study pins the
original, sources, options, macros, units and probes. The proposal uses
one existing declaration-only class as context. It derives public bases
from RTTI and orders virtual declarations by primary slot, combining the
two destructor entries and retaining inherited implementations. The other
declarations and surrounding interfaces come from the pinned hints.

A missing virtual needs a uniquely identified method and an out-of-line
definition for its return type. A missing member can take a type hint
from a direct getter. A cast requires a separate field declaration.
Unsupported signatures, extra virtuals, ambiguous targets and gaps in the
observed word layout stop generation. The generated C++98 size check tests
the candidate against the observed span. It cannot prove original spelling.

The proposal directory under `state/types/` contains `proposal.json`,
`proposal.h` and `definition.cpp`. The generator tries inline header
definitions for weak virtual methods. The original binding makes this a
candidate placement. Only the comparison can show what it changes.

The check rebuilds the pinned baseline and proposal using the same
compiler and paths. It checks the recorded baseline when present, rejects
dependencies outside the pins and records who consumed the header.
Each unit goes through the independent judge. Lost probe identities or
unit facts block the comparison, including binding, spacing, contribution
spans and verified header copies. It also requires the table, reachable
type information and names, adjustment thunks, constructor placements and
independent field witnesses. Conflicting allocation sizes block the check.
The output gives the path to `report.json` and adjacent before and after
measurements. A measured result can still list open methods.

### MemStream results

The candidate has two direct bases and 24 virtual declarations. It places
`addRef`, `getRef`, `release` and `queryInterface` inline. Only the MemStream
unit consumed this header in the seven-unit study. The comparison lost no
probe or unit fact. All seven units remain incomplete.

| Check | Ordered snapshot | Generated candidate |
| --- | ---: | ---: |
| Complete table, RTTI records and type names | 15/15 | 15/15 |
| Supported normal targets, including destructor variants | 14/26 | 16/26 |
| Supported adjustment thunks | 11/15 | 15/15 |
| Fields with matched constructor and getter | 5/6 | 6/6 |
| Selected probes across seven units | 46/67 | 46/67 |
| Matched probe bytes | 4,665/9,350 | 4,665/9,350 |

Support requires a matching body with settled references and compatible
binding. The additional supported methods are `getRef` and `release`.
The factory still has a binding conflict. Both constructor variants match.
The destructor variants, `addRef`, `queryInterface`, `read`, `write` and the
four asynchronous read and write methods still differ. This study uses
the [measured game settings](dice.md). It creates no production source,
receipts or production ledger entries and cannot authorize [publication](headers.md).

## Replace one reviewed call

`python3 -m recon types check PLAN --site SITE` takes one JSON object
containing the original caller's file record key in `unit`, its function
key in `caller`, and an `adapter` object. The adapter fields are as follows.

| Fields | Required evidence |
| --- | --- |
| `path`, `sha256` | Caller implementation relative to the include root and digest after proposing the header |
| `function`, `receiver` | Free forwarding function and named, class-typed pointer parameter |
| `helper` | Verified lookup template name, or JSON null for a direct table lookup |
| `index`, `method`, `symbol` | Zero-based primary ordinal, member name and original target key |
| Optional `range` | One-based inclusive lines covering the entire adapter at file scope |

The [examples](../tests/test_type_calls.py) show the accepted grammar.
The check requires a supported original caller and target, a matching
indexed caller prototype, a unique primary target and consistent typedef,
receiver and forwarded arguments. It tests the named call against the
original and checks all units again. Only a successful comparison writes
the isolated `named.cpp`. Erased receivers, unresolved slots and secondary
adjustments require further type evidence.

### Compiler diagnostic

```sh
python3 tests/type_pilot.py
```

The diagnostic uses two synthetic callers and the generated MemStream
header. Each reads primary slot 14, `getSize` (`33:37348`), at byte offset
56. Both named versions call `stream->getSize()`.

| Original expression | Raw bytes | Named bytes | Equal caller bytes |
| --- | ---: | ---: | --- |
| Direct table lookup through a local pointer | 21 | 21 | Yes |
| Lookup through the forwarding template | 23 | 21 | No |

All four callers have one indirect call and no relocation fields. The
helper version loads the target into a register before calling it. The
other versions call through the memory operand. The diagnostic saves both
comparisons under `example/` and exits 1 when either pair differs. These
callers supply no game matches.

The four geometry callers above still use opaque pointers. The dedicated
executable lacks the concrete renderer tables needed to establish the
receivers and higher slots. Resolving them requires renderer evidence and
a supported comparison for that target. No game call was changed.

## Persistent type evidence

```sh
python3 -m recon types audit targets/bf2-linux-ia32/camera-type.json
python3 -m recon types check targets/bf2-linux-ia32/memstream-refined.json
python3 -m recon types check targets/bf2-linux-ia32/camera-type.json
```

An audit measures the plan's original pinned snapshot. A check generates
a separate proposal and measures both versions. Each command prints a
`ledger` path and a `ledger_sha256`. The JSON file is named by its content
digest under `state/types/ledger/`. The record binds the original, study,
plan, proposal, compiler, settings, judge, dependencies and unit objects.
Rechecking the same content reuses the file. A changed object produces
a separate record. A damaged record at the expected digest is rejected.

Read the properties individually. The full header always requires
[separate review](headers.md).

| Property | Original observation | Candidate corroboration |
| --- | --- | --- |
| Inheritance | Direct base, offset and access | Both RTTI records and their names match |
| Virtual dispatch | Group, slot, symbol, indexed prototype | Table and target match, including binding and any required adjustment thunk |
| Scalar storage | Read and independent write to the same range | A matching getter and complete constructor or setter from separate symbols |
| Size | Highest observed byte plus one and any factory request | Generated size check compiled, with conflicts reported separately |
| Header | Plan and declaration digest | Actual consumers, previously verified facts and blocking results in the comparison |

Member names, return types, access choices and qualifiers reconstructed
from source hints remain hypotheses. The ledger records the states
returned by the unit judge alongside those hints. Missing comparisons,
unresolved references and incompatible bindings stay open. An observed
slot can have an unsupported target. A blocked check still records the
properties the judge could assess. Neither command writes `src/` or
issues a receipt. The [pilot retry](loop.md#retry-a-saved-body-with-a-checked-declaration)
requires successful validation and checks the ledger against the pinned
plan and actual build inputs before recompiling the saved body.

### MemStream refinements

The [refined candidate](../targets/bf2-linux-ia32/memstream-refined.json)
uses a volatile counter with an explicit local decrement and store. This
is a source hypothesis about access order. It establishes no synchronization
guarantee. The straightforward volatile predecrement caused an additional
load and lost the previous `release` match. The separate decrement and
store preserve that match and recover `addRef`.

The original `queryInterface` compares against six global identifier
objects. Each must have a unique global four-byte definition in the
original, with exactly the value in the pinned declarations. The candidate
uses external declarations for those six identifiers and one return per
supported interface. The comparison now accepts the function including
all six relocation targets. Camera, CollisionMeshTemplate and MemStream
consume the revised identifiers. Only MemStream consumes the revised
class. The proposal folder includes both header candidates.

The refined study supports **18/26 normal targets**, **15/15 adjustment
thunks**, **6/6 field ranges** and all 15 table and RTTI checks. All
46 matching probe identities and 4,665 matching bytes survive across the
seven units. The two new supported methods are outside those probes.

Remaining differences have distinct causes or constraints.

* Implicit destructors throughout the base chain reproduced the three
  MemStream destructor variants but lost the existing IBase table order
  check. Keeping the shared base explicit emits two extra table stores.
  The complete destructor is 62 bytes against 43 in the original.
* The factory body matches but its definition is global where the
  original is weak. Simply marking the unused definition inline removed
  it from this object and lost a verified body. Resolving ownership needs
  a real consumer of the factory.
* Seven methods reserve unexpectedly large stack frames. The
  [release assertion study](stream-frames.md) reproduces all seven
  functions exactly in an isolated proposal. It keeps the refined class
  declaration and tests the bodies against the original Linux program.

### MemStream release assertions

The [stream checks plan](../targets/bf2-linux-ia32/memstream-checks.json)
supports **24/26 normal targets**, all **15 adjustment thunks** and
all **6 field ranges**. Both open targets are destructor variants.
The unit also has a factory binding conflict. Across the same seven
units, the candidate preserves all 46 probe matches and adds four,
reaching **50/67** and **5,003/9,350** unique bytes. These are
post-evaluation observations. Production and the locked compiler
selection are unchanged.

### Shared interfaces and factory registration

The [interface comparison](stream-lifetime.md) retains the assertion
changes and reproduces the three destructor variants. That brings the
stream class to **26/26** supported virtual targets and the fixed probe
set to **51/67**. It also reproduces both Camera destructor targets.
The separate eight-unit comparison recovers the weak factory binding
and the six registrations in `FileModule::getClassList`. The original
file record remains ambiguous.

The [stream unit comparison](stream-units.md) splits out `StreamUtil.cpp`
and checks all 59 attributed functions across the two stream objects.
All 59 match when the judge also receives the pinned startup object,
giving both units conditional `complete` verdicts. Without that input
57 match. The whole-program check still has 21 unplaced globals.

### Camera and multiple inheritance

The [Camera plan](../targets/bf2-linux-ia32/camera-type.json) tests one
change to a partial class. It moves nine weak definitions into the header
after checking their symbol identities. It leaves the rest of the
declaration intact. It makes no claim about the total size of Camera.

The linked constructor entry blocks preserve the receiver across a call
to the RotationalBundle constructor. Both constructors and two destructor
variants write the four expected address points, giving 16 observations.
The reader checks the instruction sequence, adjustment, jump destination
and corresponding primary slot for 38 named thunks. Secondary slots 31
and 32 at +432 are ordinary entries without this adjustment evidence.

| Check in Camera's own object | Ordered snapshot | Partial proposal |
| --- | ---: | ---: |
| Complete Camera table | 1/1 | 1/1 |
| Supported normal targets | 0/133 | 9/133 |
| Supported adjustment thunks | 18/38 | 28/38 |
| Corroborated scalar ranges | 0/5 | 3/5 |
| Selected Camera probes | 11/16 | 11/16 |

The denominator of 133 includes inherited methods. Many have no body
in this object. A byte match can also have a binding conflict. The nine
newly supported bodies had such conflicts. Of the 28 supported thunks,
ten also have supported normal targets. A matching adjustment cannot
establish its destination's implementation.

The corroborated ranges are the active byte at +480, trace object ID
at +596 and camera ID at +672. Each has a separate matched getter and
setter. The reference count at +436 and view mode at +440 have original
constructor stores but lack matched constructor evidence. A setter at
+676 lacks an independent reader. The audit keeps it in the ambiguities.

The seven-unit check retained all previous facts and all 46 probe matches.
It exits 1 with a blocked result. Nine of eleven reachable types lack
separate RTTI and type-name comparisons. The complete constructor is
unconfirmed, two observed fields remain open and ten thunks lack support.
The original observations are useful for reconstruction even though
the partial header cannot trigger an automatic retry.

## Mechanical header trials

Use the local reference commit, the configured ia32 original and its
indexed function signatures. The batch also needs the compiler kit and
the [ordered snapshot](abi.md#ordered-mesh-definitions) with the exact
study digest in the [batch plan](../targets/bf2-linux-ia32/type-batch.json).

```sh
python3 -m recon types catalog bf2-linux-ia32
python3 -m recon types batch targets/bf2-linux-ia32/type-batch.json --limit 1
python3 -m recon types batch targets/bf2-linux-ia32/type-batch.json --limit 4
```

For dependency-ordered drafts and function comparisons using the measured
headers, see [Matching methods from the reference](seed.md).

### Inventory

The catalog reads regular header and include blobs under `Code/BF2`
from the configured Git commit. It needs no working copy of the reference.
It reads the original ELF locally and never compiles candidates or calls
a model. Under `state/types/catalog/`, `index.json` gives source digests,
include edges, direct bases, virtuals, member annotations, possible C++98
edits and linked tables. The inventory retains both sides of conditionals.
It records unresolved directives and includes in `queue.json`. A unique
qualified name provides a starting point only. Multiple definitions,
unsupported table encodings and missing declarations remain separate.

### Plan and bounds

A version 1 plan pins the reference revision and a fixed C++ study with
one include root. Each target names a class, the owning file record,
additional headers to import from its reference include graph and a list
of variants. Every import must have a path in the pinned study. Other
files come from that study, including the platform-specific base headers.
The compiler dependency list must confirm the projected class headers
and imported bytes in the owner's object.

* `converted` applies the recorded language edits. Supported forms include
  simple integer enums, class and method specifiers, and constant size
  assertions. Unknown directives or unsupported declarations in an import
  stop that target.
* `order` moves standalone virtual declarations within their access level
  by unique primary implementation slot. It leaves destructors in place.
* `inline` tries header placement for uniquely identified weak definitions
  with simple bodies. It can carry over a guarded direct include from the
  owning source when that header supplies a referenced scalar constant.
* `order-inline` applies both placement experiments.

The plan allows 1 to 64 classes and the mandatory limit allows 1 to 64
new variant attempts per invocation. A failed compilation spends one
attempt. A class with no usable declaration goes straight to the queue.
The limit excludes the inventory, baseline and one diagnostic compilation
per attempted class per invocation. A trial checks all study units. Byte
identical inputs reuse the baseline. No body is synthesized.

The batch stores `report.json`, `queue.json`, proposed sources, diagnostics,
comparison details and links to the type ledgers under `state/types/batches/`.
The identity covers the plan, catalog, compiler study and tool code. Each
class also binds the extracted evidence and declaration comparison. Rerun
the command to resume. Saved trial records, candidate files and ledger
digests are checked before reuse. Use `--retry-blocked` to repeat failed
generation, compilation or layout diagnostics. Exit 1 means every trial was blocked. Check the
`pending` and `review` counts on a partial result.

### Reading the evidence

The declaration projection follows the primary inheritance chain and
resolved secondary interfaces, checking repeated overrides and destructor
pairs. The report compares method names, parameter types and constness at
each position before and after the edits. Ordinary mangled names leave
return types open. Offset annotations and this projection are hypotheses.

A separate diagnostic compilation measures the converted class before
reordering or moving bodies. It adds a static member declaration to a
private copy so it can take addresses of private fields. The object records
`sizeof` as initialized data and member offsets as relocation addends
against one undefined instance. Nothing is linked or executed. Candidate
size, annotated offsets, independently observed ranges and corroboration
by matching functions have separate entries. A minimum observed size
cannot establish total object size.

The shortlist only considers variants with a matching complete table,
no lost probe identities or unit facts, and no conflicting size, offset
or dependency evidence. It orders them by supported fields, methods,
thunks and matching probes, retaining ties. Open checks remain in the
queue even for a shortlisted variant. Only the independent comparisons
supply match results. Neither command publishes a header, writes to
`src/`, changes the compiler profile or starts a reconstruction worker.

### Linux ia32 measurements

At the reference revision in the plan, 2,423 of 2,431 header and include
files decoded as UTF-8. The inventory recorded 3,372 class or struct
definitions, 3,215 project include edges, 216 unresolved includes and
possible C++98 edits in 51 headers. Of 1,849 supported named tables, 678
had a unique qualified declaration. The declarations can still contain
unsupported constructs.

The five trials use one fixed compiler setting and the same seven units.
Method counts include inherited targets. Each thunk adjusts the receiver
for a secondary interface. A matching thunk alone cannot establish the
body it calls.

| Class and variant | Complete table | Supported methods | Supported thunks | Corroborated fields | Study probes |
| --- | --- | ---: | ---: | ---: | ---: |
| Camera converted | Differs | 0/133 | 18/38 | 0/5 | 45/67 |
| Camera order | Matches | 0/133 | 18/38 | 0/5 | 46/67 |
| Camera order-inline | Matches | 9/133 | 35/38 | 3/5 | 46/67 |
| MemStream inline | Matches | 16/26 | 15/15 | 6/6 | 46/67 |
| CollisionMeshTemplate converted | Matches | 2/2 | None | No witnesses | 46/67 |

Camera's converted header agreed at 107 of 131 primary positions.
The first difference was at zero-based slot 104. Moving 33 declarations
restored all 131 positions, the 716-byte table and the lost
`disableCachedObject` probe. All 40 secondary positions agreed throughout.
The combined trial also moved 13 weak definitions and included
`Core/Ids.h` for constants used by `queryInterface`. It preserved all
previously verified unit facts and matched seven more thunks than the
[nine-method proposal](#camera-and-multiple-inheritance). Ten thunks
also have supported normal targets. The three remaining thunks belong
to `Object::makeScript`, `RotationalBundle::getTransform` and
`RotationalBundle::getVelocity`. The last has differing return type
spellings in the supplied headers. The complete constructor, two
observed fields and separate checks for nine reachable types remain open.

All 50 Camera annotations agree with the compiler offsets for the
816-byte candidate. Only five ranges have independent linked evidence.
The 32-byte MemStream candidate has six agreeing offsets and a factory
allocation of that size. Its four moved definitions leave ten methods
open. The [separate stream refinements](#memstream-refinements) still
support two more methods. The converted CollisionMeshTemplate header
already equals the pinned snapshot. Its 13 annotations agree with the
56-byte candidate, but there is no independent field, full-size or
matched constructor placement evidence in this check.

The four trials retaining the baseline matched 4,665 of 9,350 unique
probe bytes. Camera with the converted declaration order matched 4,619.
These source experiments reuse the study corpus. They do not change
the [independent compiler evaluation](dice.md#measurements).

## Following Camera dispatch into base classes

After preparing the ordered study, use the same local reference revision
and the configured compiler host.

```sh
PYTHONPATH=. python3 tests/prepare_parents.py
python3 -m recon types batch targets/bf2-linux-ia32/camera-parents.json --limit 1
```

The [parent study](../targets/bf2-linux-ia32/camera-parents.json) adds
`Scene/Object/Object.cpp` and `Game/Objects/Game/RotationalBundle.cpp`
with their remaining includes. These are complete dedicated-server
translation units. The preparation step keeps the three target definitions
verbatim and adapts surrounding code for C++98. It uses the ordered
study's math types and native math library hypothesis. It retains the
83 earlier pins, paths, flags and 67 probe identities in a 106-input,
nine-unit manifest. The original study still copies only its own inputs.

A target's optional `bases` list identifies up to 16 primary ancestors by
qualified name and original file record. Each ancestor requires a separate
layout diagnostic. Its headers must be shared unchanged with the child.
The linked image must show the same secondary slot, receiver adjustment,
direct jump destination and primary slot in both tables. The manifest
must include probes for each selected thunk and its normal target in
the original emitting unit. This matters for the two distinct file
records named `Object.cpp`.

The child ledger retains the local measurements. The trial's `family`
section includes the ancestor ledgers and separately lists inherited
symbols. A shared primary method must have the same original slot,
address, name and symbol, a resolved signature without aliases, a
known owning or emitting unit and a supported definition in that unit.
Any explicit probe must also match. Both complete tables must match
before that evidence contributes to the combined counts. An external
reference in Camera alone cannot satisfy these conditions.

| Defining unit | Normal targets supported in that unit | Shared with Camera | Camera thunks supported |
| --- | ---: | ---: | ---: |
| Camera | 9/133 | 9 | 35 |
| Object | 20/96 | 18 | 1 |
| RotationalBundle | 3/104 | 3 | 2 |
| **Distinct Camera coverage** | | **30/133** | **38/38** |

All three complete tables matched. The original entry blocks for C1, C2,
D0, D1 and D2 show 10 address-point writes in Object at offsets 0 and
128, and 15 in RotationalBundle at 0, 128 and 316. The compiled layout
diagnostics measured 300 bytes for Object and 432 for RotationalBundle.
The rebuilt complete constructors remain unmatched. The measurements
do not establish original size or every member type. The ordered headers
introduce `dice::hfe::Vec3` into `Math` with a using-declaration. This
explains how the two `getVelocity` return spellings compile together.
The original return type remains unconfirmed.

The added probes matched all three adjustment thunks and both
RotationalBundle accessors. That is 5/6 functions but only 67/1,680
unique bytes. The Object thunk at +128, slot 4 adjusts the pointer and
jumps to `makeScript`. Its 1,613-byte destination differs. The pinned
body emitted 1,540 bytes and first differed at byte offset 482. The
original writes the position label before fetching the absolute position.
A separate trial that saved the output stream after writing that label
improved the comparison from 33.97% to 38.62%. Using vectors for the
angles and rotation scored 35.59%. Both kept the thunk and previous
unit facts. Neither change entered the pinned inputs.

The extended study matched 51/73 probes and 4,732/11,030 unique bytes.
All 67 prior probe results and all seven prior sets of verified unit
facts were unchanged. The mesh object's compiler-generated anonymous
namespace names differed in the section and symbol string tables.
The production compiler evaluation remains separate.
