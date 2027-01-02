# Function matching

`match/` is a stand-alone Python 3.11+ package using only the standard library.
It imports nothing from the reconstruction engine. All inputs are read-only.
The command runs no compiler, disassembler or input program.

```
./match.sh function --program PROGRAM --object OBJECT --name SYMBOL
python3 -m match function --program PROGRAM --object OBJECT --all --json
python3 -m match function --program IMAGE --object OBJECT --pdb DATABASE --all
```

For i386 PE images, see [Windows function matching](windows-match.md).
The same command selects the reader from the program header. PE comparisons
use the same exit codes. A provisional range never establishes an exact match.

## ELF function matching

This path supports little-endian ELF ia-32 REL objects and linked ELF ia-32
programs with `.symtab`. Functions are selected by symbol, including ordinary
`.text`, `.gnu.linkonce.t.*` and COMDAT member sections. `--all` selects all named,
defined function symbols in the object, including weak and local functions.
Undefined functions are references, not requested comparisons. Padding between
functions is ignored.

Exit status is 0 if every requested function is `exact`, 1 if any function is
`different` or `unverified`, and 2 if an input or requested function is `unusable` or
`unsupported`. An empty selection is unusable. A malformed file produces a
one-line error on stderr without a traceback. Per-function refusals are rows,
so other requested functions can still be reported. JSON is an array of the
same function rows shown by the short text output, with full relocation and
data-range details.

Parsing is bounded to 256 MiB per file, 65,536 sections, one million symbols
and one million relocations. Names are at most 65,536 bytes with a 16 MiB
aggregate name pool. Every table, field and compared range is checked before use.

A function needs a nonzero symbol size and a file-backed code section. Repeated
function names are selected using the candidate's `STT_FILE` record
against the program's file records. A file record name occurring once selects that
scope. A repeated name is `unusable`: `file record name occurs N times; pass --file-record`.
`--file-record N` selects the program's `STT_FILE` at zero-based symbol-table index N,
the same number written as `unit_index` in `symbols.csv` and `index` in
`targets/<program>/units.csv` by `recon symbols`. This counts all symbol-table entries,
not just file records. The index must identify exactly one file record, and its name
must equal the candidate's unique file record name. Candidate local names never
choose a scope. Local targets and repeated function names resolve only within the
selected scope; a unique global/weak function keeps its global binding.
The selected scope must have one
section/address/size tuple for the function. Missing scope and remaining ambiguity
are `unusable` with a reason; no entry is silently chosen. Distinct symbol aliases
are allowed. No function extent is inferred. Sizes must agree and every byte
outside a relocation field must agree. Supported fields are four-byte
`R_386_32` and `R_386_PC32` REL relocations; partial or overlapping fields are
unusable. Arithmetic is modulo 2^32. The original field plus its place for
PC32 gives S+A; subtracting the candidate addend gives the named symbol address.
A changed callee therefore fails even when all plain instruction bytes agree.

Named function and object targets must have the same symbol name and compatible
binding in the program. Undefined or global/weak candidate symbols resolve only
to global or weak program symbols. A defined local candidate symbol resolves
only to a local program symbol in its own file scope, with a unique candidate
file record and a uniquely selected program scope. A global function cannot supply
file ownership for a local reference. Missing or ambiguous scope prevents exactness
even when a name has only one address. Undefined global/weak symbols can resolve to the program's
PLT: `.rel.plt` and `.dynsym` name classic SysV i386 16-byte PLT slots (after the
resolver slot). Other PLT layouts are refused.

An executable can allocate a copy of a versioned external object. A named
`R_386_32` reference to that storage requires all the following evidence.

- The sole nonlocal candidate symbol of that name is undefined, default-visible,
  global or weak, with object or unspecified type. Its value is zero and its size is either zero
  or the copied size. The addend lies within the object. The linked field
  must equal the verified address plus that addend.
- A unique `.dynsym` entry and `R_386_COPY` in `.rel.dyn` identify the same
  named object at its start. The writable storage has nonzero size.
  Exactly one allocated section covers every byte of the copy. No other
  relocation write may overlap it, including the tail of an earlier copy.
  The static symbol must spell `name@@version` exactly and agree with the
  dynamic symbol on binding, visibility, address, section and size.
- `.gnu.version` supplies a non-hidden index above 1. The linked
  `.gnu.version_r` entry identifies a required library and version with its
  matching hash. Dynamic table addresses, sizes and links must agree.
  The reader supports packed version records and at most 4,096 copies.

The relocation row records the addend, a reason and a `copy` object containing
the two symbol identities, copy location and extent, relocation index, library
and version evidence. A suffix alone cannot resolve a reference. This checks
the imported object's identity only. Its runtime contents remain external.
Other uninitialized objects follow the rules for uninitialised data below.

Section-symbol targets establish identity before comparing content:

- A target inside the function under test must be at the original function's
  address plus the same offset. This includes its own address and case labels.
- A covering candidate symbol is resolved by name and binding in its file scope.
  The original target must equal the resolved symbol address plus the candidate
  offset into that symbol. Equal bytes at another address cannot replace this
  check. A pointer one past the last sized object at the section end uses that
  identity and offset.
- The compiler numbers the local object `__PRETTY_FUNCTION__.<n>` of a C function
  in each translation unit, so its name alone does not identify it. The number is
  ignored, and the string identifies the object: the program symbol must have a
  name of the same form in the same file scope, and the same size and bytes
  through the full size. Both objects must be read-only data of the file without
  a relocated field, with one NUL as the last byte. Without an equal string the
  target is `different`. With equal strings at two addresses it is `unverified`.
  The original target must still equal the address of that symbol plus the
  candidate offset. This holds for direct symbol targets too. Other local names
  with a number keep the rule of the exact name. Each accepted reference whose
  number differs is listed in `by_string` with both names, the program address,
  the size and the string: in the function result, and in the unit check's data
  rows. An exact function with such a list is exact only through this rule. The
  unit check pairs these objects in the same way.
- Content alone identifies a target only when it cannot be a position relative
  to a named object. For an uncovered offset, find the nearest preceding named
  sized symbol ending at `e` and the next symbol start `n` (or section end).
  The target needs the preceding object's identity and the same distance from
  its program address when it is exactly at `e`, or lies in a zero-filled gap
  `[e, n)` shorter than the section alignment. If identity cannot be established,
  it is `unverified`, even when padding bytes agree. Once established, content and
  relocated fields from the target through `n` are compared as before. Other
  uncovered read-only data keeps content identity. The section-end rule above
  is unchanged.
- An anonymous code target without either identity is `unverified`, even if bytes
  at another address agree. Code is never identified by content.
- Only unnamed constants in read-only, non-code sections are identified by content.
  Uncovered writable targets are `unverified`. Mergeable byte
  strings compare through the terminating NUL; other mergeable constants compare
  one whole entry, starting at the entry boundary on both sides even for an
  interior reference. Both references must have the same offset within the entry.
  A covering sized data symbol fixes the range end regardless
  of interior symbols or references from any other function. Otherwise the next
  symbol boundary or section end bounds the remaining anonymous data, marked
  `inferred`. Relocation targets never shorten a range. An unsized covering object
  or inconsistent covering extents cannot establish the end and are `unusable`.
- Every relocated field in a data range follows these rules recursively; bytes
  between fields compare as bytes. Jump tables therefore check label identity,
  not the first instruction byte at each destination. Cycles and depth beyond
  eight remain `unverified`. Work is bounded to 10,000 fields and 16 MiB of
  referenced data per function; exceeding a work bound is `unusable`.

For anonymous PC32 operands, both targets are normalized by four bytes to the
end of the field before applying these rules (the ia-32 relative operand bias).
This preserves negative REL addends without instruction decoding.

Uninitialised sections and COMMON symbols provide only a candidate symbol/range
size and alignment. A reference to them, or to a name whose program symbol at
the target lies in an uninitialised section, carries `data: unverified` and
cannot be function-exact without unit verification, with one exception.

A reference to a name which the candidate leaves undefined (section index 0) is
established by its name, because the candidate object provides no storage for it
and no comparison of the object could verify any. In an executable such a
reference binds to the one global or weak definition of its name. All of the
following must hold:

- The program is an executable (`ET_EXEC`).
- The candidate symbol is undefined, global or weak, default-visible, of object
  or unspecified type, with value zero and a size of zero or the program
  object's size. It is the sole nonlocal candidate symbol of its name, and the
  name holds no `@`.
- The program has exactly one global or weak symbol of that name. It is a
  default-visible object or unspecified symbol in an uninitialised, not
  thread-local section, and the linked field equals its address plus the
  candidate addend.
- The addend lies inside the object or one past its end (from zero to the
  object size), counted from the end of the field for `R_386_PC32`, as for
  section-relative targets.
- No dynamic relocation writes into the object or the field. A copy of a library
  object is storage of the dynamic linker; only the copy rules above establish
  it.

The name and the operand are then the whole proof, as for initialized data and
calls. This establishes the reference, not which file defines the storage, and
not the storage's contents or layout. If the candidate's own original file
defines the object and the candidate leaves it out, the function is still exact;
the unit check reports the object as `missing` only where layout evidence assigns
it to the unit, as for an initialized object which the candidate leaves out.
Each such reference is listed in `by_name` with its name, relocation kind,
original place, symbol address, addend, symbol size and output section, and adds
no data range: in the function result, and in the unit check's data rows when a
data comparison establishes it. Objects which the candidate defines in an
uninitialised section or as COMMON, names which fail any condition above, names
which the program holds only as local symbols and section-relative targets in
uninitialised sections keep their rules.

A percentage of 100 alone is never an exact verdict. Named initialized data
references prove the symbol target, not the object's contents. Section-relative
data additionally checks the referenced range. Anonymous content checks do not
establish whole-unit layout, order or ownership.

For calibration, `ProbeJudge` retries an otherwise unverified function when it
needs data evidence. It runs the unit checks once per candidate and uses only
file-local BSS identities from exact named contributions. Every byte in that
contribution must belong to a uniquely named, sized local object. The object
sequence, section, alignment, scope, visibility and addresses must agree.
An alias, gap, changed binding, overlapping section or provisional contribution
blocks this proof. Each reference records the original symbol index, offset,
size and contribution extent in `bss_evidence`. This establishes the storage
identities only. Function order, startup behavior and unit completeness have
their own checks.

`unverified` means that no concrete difference was found but some target or data
could not be established: missing/ambiguous local scope, anonymous code or writable
data identity, cyclic or overly deep data references, and uninitialised/COMMON data which no
name establishes remain in this category. Such fields are reported as `unresolved`. A proven byte or target
difference still yields `different` when another field is unresolved. Ambiguous
function selection and unknown object extents are `unusable`, never `exact`.

The percentage is
`100 * (equal plain bytes + 4 * equal relocation fields) / max(original size, candidate size)`.
Each relocation field earns its four bytes only when its entire target check
succeeds; differing or unresolved fields earn zero. Recursive checks affect
the containing field, not the denominator. Extra bytes earn zero. The report
includes both sizes, differing plain-byte count, first differing offset, all
relocation fields and the differing/unresolved subset. Inferred extents and
unverified data are explicit in the data-range list.

Position-independent kinds `R_386_PLT32`, `R_386_GOT32`, `R_386_GOTOFF` and
`R_386_GOTPC` yield `unsupported: position-independent` and exit 2 for that
function. Other unknown kinds, RELA, non-byte mergeable strings and
non-ia-32 inputs are unsupported. ELF unit matching is described below.
Program matching is a later level.

## Calibration and worker comparisons

The [option search](calibration.md) uses the independent function judge
for Linux ia32 non-PIC executables. The original symbol table and file record
identify each function. Only the judge's `exact` result for that identity
counts. The calibration report groups aliases by address and counts the
union of byte ranges. The [TinyXML study](tinyxml.md) shows how unresolved
ownership affects the denominator. The symbol-level CSVs from
`match all` retain their existing totals described below.

The engine compares submissions from both [worker adapters](workers.md) in
the owning translation unit against the pinned original. It checks the
selected definition and preserves verified functions, bindings, data and
layout facts from the baseline. An incomplete unit can gain an exact
function. A changed target,
lost fact, unsupported comparison or worker's assertion of success cannot
establish acceptance. [Header changes](headers.md) require a separate review
and rebuild. Protocol trials and calibration results never update ledgers.

An [optional build host](remote.md) may compile the object. All byte and
relocation checks still run locally. Kit runtime-library proofs cover
installed pieces only. A Windows game function needs independent evidence
from the original image and its symbol database.

# Compiler check

`recon matchcheck gcc336-i386` and `recon matchcheck gcc424-i386` compile the
five committed C++98 fixtures in `tests/fixtures/match/`, link the base object
with the kit's own driver/linker, and apply `match function --all` semantics to
each object against that base program. All variants compile as `fixture.cpp` so
their file-private symbols have the same file scope. No resulting program is
executed. These options exercise the fixtures only. They provide no evidence
for a production profile.

Declared options are `-O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic
-fno-common`; linking uses `-nostdlib -Wl,-e,match_entry`. Disabling inlining
keeps the inline helper's kept copy available for matching and keeps changed
callees from changing their callers by inlining. The initialized static local
avoids an uninitialised-data reference. Volatile stores make exchanged
statements observable. The fixture needs no standard library or startup code.
The sources cover calls, virtual dispatch, strings, floating-point constants,
switch tables, a static local and an inline helper used twice. Two equal-content
file-private tables are retained using volatile accesses; a separate function
references interior elements, exercising range boundaries independently of
relocations from other functions.

A pass requires every base function exact and exactly `match_constant`,
`match_call`, `match_order`, or `match_private` different in its respective
variant, with all other functions exact and the same function-name set. Compiler/link failures,
unusable inputs, missing differences and unexpected differences fail the check.
`toolchains/KIT/matchcheck.md` records input hashes, image/rootfs identity,
commands, per-function verdicts and the final result without host paths.

# Unit matching

```
./match.sh unit --program PROGRAM --object OBJECT --file-record N [--runtime N=OBJECT] [--json] [--report FILE]
```

This asks whether one source file is complete. Inputs have the same ELF ia-32
requirements and relocation field rules as function matching. Each input needs
one static symbol table. The object needs exactly one file record, whose name
must equal the selected program record. The judge reads both inputs; it does not
execute them, invoke a compiler, search for equal data bytes, or read generated
symbol lists. The symbol stage uses `match/layout.py` to retain program-only
layout hypotheses. The unit judge uses joint evidence in `match/ownership.py`.

In each code section, a unit's certain extent spans its file-private functions;
in each data section, it spans its file-private objects. Global entries between
the certain extents of neighbouring units form a gap in program address order.
The object claims the entries it defines. After its extent, a claim must be a
contiguous prefix of the gap; before its extent, a contiguous suffix. Claimed
entries are compared normally as `exact` or `different`. A claim with a hole,
the wrong end, or a definition outside the unit's certain extent and adjoining
gaps is `different` (misplaced). A unit without private symbols has no certain
extent: the gap spans to the next anchored unit and its claim must be one
contiguous run inside that gap. These rules apply independently per section;
code boundaries never supply data ownership.

Entries left by the object belong to its neighbours. Each is a `boundary` row
with name, gap identity and side; these rows do not make the unit incomplete.
The verdict states in one line that completeness requires neighbouring units to
claim the listed entries. An omitted definition in a gap therefore cannot prove
whole-program coverage through a unit verdict alone.

### Distant code with no established owner

When the last two private code ranges reverse file-record order, the
intervening globals have no usable adjoining gap. The matcher retains
them as unplaced. A separate, earlier unit can exclude these globals
from its required definitions under a narrow set of conditions.

* The executable has a single ordinary `.text` section. The private
  ranges are disjoint and their earlier file records are ordered.
* The candidate has one fully verified ordinary code contribution.
  Its local functions match the linked private anchors. A separate
  sized private function intervenes before the unplaced range.
* Any additional executable input sections are individually verified
  weak copies placed before that intervening range. The candidate
  defines none of the excluded names and has no other failed checks.

Each exclusion is an `extent` row with state `boundary`. It records the
original symbol, verified input span and separating records. Neither
endpoint, an anchorless unit nor an unverified layout can use this
rule. Data stays subject to ordinary ownership checks. In a joint
`--all-units` check each unplaced global still has an open coverage row.

### Runtime data supplied by a separate object

`--runtime N=OBJECT` selects the startup object by its own program
file-record index. This permits an absolute, zero-addend reference
to the localized `__dso_handle` in an executable. A standalone function
check has no such evidence. The unit checker compares the startup
input independently, without a runtime input of its own.

The supported layout has an eight-byte initialized data contribution.
Its hidden global definition and the executable's hidden local definition
are unique and zero-sized. The first word is zero. The local `p.0` in the
selected scope independently places the second word. That word contains
the sole absolute section reference to the end of a four-byte `.dtors`
sentinel. The matcher verifies the sentinel contribution first, checks
the two local array labels in distinct startup records, then requires
the linked pointer to equal the address of the zero terminator. Missing
anchors, aliases, conflicting ranges or dynamic relocation writes prevent
the proof. The rule confers no general permission to point past a section.

The ordinary relocation comparison uses this address only when both
defining contributions are exact. The JSON `runtime` record identifies
the startup object digest, file record, linked marker, contributions and
section-end evidence. The startup object's own unit verdict is independent.
For a [worked example](stream-units.md), see the two stream objects.

### Unit reports

The JSON object contains `state`, verdict `counts`, `checks`, `header_copies`,
`program_sha256`, `object_sha256`, `weak_symbols`, `unit`, `claims`, and explanations of header findings and
conditional completeness. Each claim contains the gap identity (section index,
symbol kind, first and last entries), its side (`before`, `after`, or `inside`),
the entries `claimed`, the entries `left`, and claim validity. Entry identities
include symbol table/index, name and address. `--json --report FILE` saves this
JSON for the boundary checker; without `--json`, `--report` saves text. Every
check row has a category, name, verdict and any applicable reason, size, field
comparisons or function result.
Both digests are SHA-256 of the complete input files. `weak_symbols` lists each
kept weak function or data object defined and compared by this object, with its
program symbol identity and comparison verdict, including copies kept elsewhere.
Text reports also show the input digests and kept weak comparisons.
The text output and optional UTF-8 LF report contain the same check rows. Reports
exclude host paths, escape control characters in binary names, and refuse over
100,000 rows or 16 MiB of serialized content rather than silently truncating.
Data work is limited to 16 MiB and 10,000 relocation fields across the unit.

The unit verdict is `complete` and exit 0 when every required comparison is
`exact`, permitting conditional `boundary` rows. `different`, `missing`, `extra`
or `unverified` makes it `incomplete`, exit 1. All six counts, including
`boundary`, are always present. Unreadable/malformed inputs, invalid
file-record selection and exhausted work/report bounds are unusable, exit 2.
Unsupported individual fields/sections are `unverified` findings, never exact.

The checks are:

1. **Functions (`functions`).** Every function assigned to this unit must be
   present and pass the function judge, including its local-target identity rules.
   Certainly owned absent bodies are `missing`. Nonweak candidate bodies absent
   from the program are `extra`; misplaced definitions are `different` under the
   joint claim rules above. Function and data bindings must agree: local, global
   and weak substitutions are `different` (binding), even for equal bytes or
   header copies kept elsewhere. Zero-sized bodies and unsupported
   relocation kinds remain unverified.
2. **Header copies (`headers`).** A weak function kept in this unit is required
   and compared like an own function, including a missing candidate copy. A
   candidate copy kept in another established unit is compared against the kept
   copy and goes into `header_copies`. A difference in that list alone does
   not fail the unit. It can still prevent proof of a string's placement or a
   code boundary, as in the [isolated duplicate links](linkonce.md). Undecided weak
   copies are always compared: exact content is exact; differing content goes
   into the header list and produces a required `unverified` row because the kept
   copy may belong to another unit. These comparisons retain all function-judge
   refusals.
   Every kept weak function and data object also participates in the joint
   boundary check, including symbols without an assigned owner. A unit can be
   complete while omitting an unassigned weak copy; the joint check must settle it.
3. **Order (`order`).** Own functions and this unit's kept header copies have
   separate relative-order checks, including functions in separate object sections.
   Named data has one order check per object section; BSS and COMMON have their
   own checks. The first name whose program position precedes its predecessor is
   reported. Missing/undecided entries retain their separate findings; an exact
   order row cannot cancel one. No adjacency is required for header copies kept
   elsewhere or mergeable constants.
   In each allocated nonmergeable data section, the first paired named object
   establishes the program base as its program address minus its object offset.
   Every other paired object must be at that base plus its object offset, in the
   same program section. A disagreement is `different` (spacing) on the object;
   contradictory bases from references are also `different`.
4. **Read-only data (`data`, `rodata`).** Named constants have their sizes,
   permissions, observable alignment, plain bytes and every relocated field read.
   Named data comparisons use the function judge's recursive field rules. Unnamed
   nonmergeable constants are located through paired named objects or relocation
   places in otherwise matching functions. Each allocated input data section is
   one contribution, including `.data`/`.rodata` variants, BSS and constructor or
   destructor lists. Its entire span is compared, including unnamed bytes and
   padding, with relocation-aware fields. Its base must satisfy the input section
   alignment. An unlocated contribution remains unverified, even if individual
   references account for some bytes. For mergeable
   strings and fixed-width constants, every contributed entry needs a referencing
   place in a compared function or named object. Every such place must reach that
   entry, including the same interior offset. Sharing and suffix sharing are
   allowed; order and adjacency are not required. An unreachable entry, cyclic
   target, unsupported string width or unknown extent is unverified.
5. **Writable data and BSS (`data`, `bss`).** Named objects have size, address
   alignment evidence, section permissions and initialized fields compared. BSS
   and COMMON prove name, size, observable alignment and order, without inventing
   file-backed bytes. COMMON may be coalesced. Independent data-section locals
   anchor certain named-object extents, with joint claims settling adjoining
   globals separately in each data section. A missing certainly owned object is
   missing; an unclaimed gap object is a conditional boundary. A whole anonymous writable contribution needs a
   location from references and no overlap with another
   record. Once all of it compares, function references into it must land at the
   same distance. Only that established identity resolves anonymous writable
   references; named BSS/COMMON references are resolved by their verified objects,
   and undefined names by the name rule of the function judge.
   Bytes before and after the established contribution are outside the unit's
   coverage. They cannot by themselves make a unit unverified; the joint boundary
   check settles them from the neighbouring contributions' program addresses.
   A zero-initialized contribution located only through references needs two
   distinct agreeing reference fields, or a paired named object. One reference
   leaves its location `unverified`, even when all bytes or its BSS extent agree.
   Its contribution and data check say `neighbours required`; only the joint
   check can confirm that location as described below.
   A thread-local symbol (kind 6) on either side, or an allocated `.tdata`/`.tbss`
   contribution, makes the unit `unverified` with an explicit thread-local reason;
   thread-local ownership and layout are unsupported.
6. **Virtual tables and type data (`types`).** `_ZTV`, `_ZTI`, `_ZTS`, `_ZTT` and
   `_ZTC` objects are compared field by field, including relocation targets in
   every slot and plain type-name bytes. Weak kept data uses the same separate
   header-findings policy when its other unit is established by data-section
   evidence. With undecided kept ownership, exact content is exact; differences
   appear in the header list and as required `unverified` rows. Missing extents,
   unsupported fields and recursive cycles remain unverified. No class-name heuristic supplies ownership.
7. **Startup and shutdown (`startup`).** Compiler-made initialization,
   destruction and `__tcf_N` functions use the function judge. Source-dependent
   compiler names resolve within their constructor/destructor/helper family by
   section position when the counts agree, never by equal-byte searching. The
   object's `.ctors`, `.dtors`, `.init_array` and `.fini_array` entries must point
   to their corresponding program functions; both named and section-relative
   relocations are supported. Multiplicity is checked. Original entries pointing
   into this unit must also exist in the object. Entries without a supported
   relocation or a unique function target are unverified or missing. A symbol-less
   section's base follows from its entries' own function targets. Several candidate
   bases remain unverified; disagreeing unique bases are different.
8. **Coverage (`coverage`).** Every allocated object byte belongs to a comparison
   above or an explicit leftover range with section name and size. Only recognised
   code filler can be accounted as padding. Code gaps inside the assigned unit
   extent are read and must be compared functions or recognised padding. An
   unexplained gap, an interval crossing another/undecided function, an unknown
   allocated section or any unread contribution is unverified. A missing body
   retains its missing row even if a symbol-sized interval also bounds a gap.
   The report's `contributions` list identifies every nonempty allocated input
   section: input index/name and offset, output section index/name, program start,
   size, alignment, location basis (`named object`, `reference`, `array entry`), and
   comparison state. Unlocated spans carry null output/start and are unverified.
   Mergeable sections report their separately located entries, including suffix
   sharing; they need not remain one contiguous input span. Kept weak contributions
   carry their program symbol identities so shared header copies count once.
   Code bases follow paired function addresses minus their input offsets; every
   function must agree on the base. Input and program padding inside that span
   must both be recognised filler. Contribution bases retain strict input alignment.

A single unit test cannot settle a gap's whole partition, prove alignment
stronger than an address shows, or verify removed/garbage-collected definitions and discarded
weak bodies that have no kept copy. It cannot infer source semantics from equal
bytes. It does not establish whole-program equality or cover unsupported binary
formats, architectures, relocation models or linker layouts. Unverified means
there is insufficient evidence, not an estimate of equality; no percentage can
promote it to complete.

The compiler check also builds `tests/fixtures/unit/`: four source files and two
shared headers, with inline/template copies, file statics, duplicate private
function names, initialized and zero-initialized globals, pointer tables, strings,
a virtual class, a unit without private symbols, globals before/after private
anchors, unique template function and virtual-table instantiations, and a static
object's constructor and destructor. Thirteen variants
exercise function order, missing/extra functions, missing global data, table entries, data order,
virtual slots, static-object removal, strings, changed inline code, missing unique
header instantiations, removed data alignment and omission of the last BSS object. Variants
keep the base file spelling. A header change recompiles its users. Base and
permuted link orders must both give complete units and closed all-unit boundary
checks. Variants are judged against both link orders. Changed units need the
named check; missing functions and missing global data must leave the boundary
check open or the unit incomplete. The BSS-tail variant removes only the last
BSS definition from its candidate object, retaining the program's space and the
function reference through an external declaration; its unit must differ or the
joint check must be open. Removed unique instantiations must leave both
the kept weak function and virtual table open with no defining report. Removed
alignment must produce a data spacing difference. Unaffected reports must equal their base
reports. Inline changes must appear in each
user's keeper checks or separate header list. A changed referenced constant may
also make the function that references it different, as required by the function
rules; this is not a second changed source file.

Every joint compiler check supplies `--all-units` and each report's object.
Separate planted omissions leave out each unit's report and object in turn,
including the unit without file-private functions or objects. Each omission must
leave allocated-symbol coverage open; the kit report names whether an absent
file record or an allocated symbol without a tested definition caught it.

The kit driver only compiles and links. After the container is removed, ordinary
Python reads the resulting objects, programs and linker maps, runs the judges and
writes all results to `toolchains/KIT/matchcheck.md`. No fixture program is run.
The layout truth check uses allocated input-section contributions from the linker
map and confirms each function's section offset against its object. Discarded
weak copies do not count as kept copies. Program-only assignments are compared
with that independent truth separately for functions and weak emissions, by
`record`, `anchored`, `bounded` and `ambiguous` basis. Wrong assignments fail;
undecided assignments are listed. Missing map/object truth evidence also fails.


## Boundaries across units

```
./match.sh boundaries --program PROGRAM REPORT.json... [--all-units] [--object UNIT=FILE]... [--other OBJECT]... [--json]
```

`match.ownership.check_boundaries(program, reports, all_units=False, objects=None, others=())`
provides the same standalone check. The optional `other_records` sequence supplies
a program file-record index (or `None` for inference) for each other input; it
keeps repeated library file names distinct when reading a build manifest.
`others` is a sequence of relocatable ELF
objects. For every touched symbol gap, the given units' claims must form
an ordered, exact partition: no entry claimed twice and no entry left between
tested neighbours. Duplicate claims and unclaimed entries are listed by name.
Anchorless units' runs must also follow file-record order. A malformed individual
claim fails the partition even if another report happens to fill its holes.

For each allocated output section, located contributions are sorted by program
address, independently of file-record order or the order reports were supplied.
Overlaps are `overlapping`, except independently compared mergeable entries and
identical kept weak spans with the same symbol identities. Between two tested
contributions, an uncovered range is `open` unless the later input's alignment
explains it: fewer bytes than that alignment, ending on that alignment, with zero
fill for data, no file bytes for BSS, or recognised x86 linker NOP fill for code.
The output section's alignment and a later symbol's address do not substitute
for the later input's alignment. Output rows give section, start and end.

Without `--all-units`, section starts and ends outside the supplied contributions
are `open end` findings. With it, every allocated output section must be covered
from start to end; unexplained prefixes, suffixes and wholly unclaimed sections
are `open`, even if zero-filled. One specific linker rule covers GNU i386's final
`.bss` word rounding: a tail shorter than four bytes ending at a four-byte boundary,
with `_end` at that end, `__bss_start` marking the section start or earlier, and
no object occupying the tail. The report names this rule. No general output-end
alignment allowance covers other bytes.

Padding must contain no symbol defined in that output section,
with any kind or binding, including an unnamed or zero-sized label; no sized
definition in that section may overlap it. Undefined, absolute, COMMON and
other-section symbols do not occupy this section, even when their numeric values
fall in the gap. A thread-local symbol in a thread-local section uses its value
as an offset from the `PT_TLS` segment address; the resulting section address
and extent veto padding in `.tdata` and `.tbss` too. Without a thread-local
segment it remains ignored. Addresses and extents are read from the program symbol table. A veto produces `open` with section, range and first
symbol name. The same test applies to interior alignment gaps and the `.bss`
end rule. That rule can exclude tails of four or more bytes, wrong word
boundaries, missing script markers and any symbol-bearing or symbol-overlapped
tail. It cannot distinguish a symbol-free input contribution of one to three
bytes from script rounding at exactly those addresses. Script markers and zero
initialization alone do not prove that no such input existed.

With `--all-units`, coverage also starts from the program symbol table and its
derived layout, independently of the supplied reports. Every file record owning
an allocated function or object, with any binding, needs a report or compared
`--other` definitions covering its symbols. An absent record is `open`, with its
numeric record index and name. Every allocated symbol without a layout owner
also needs a tested definition; uncovered entries are `open` by symbol identity.
The JSON `coverage` rows retain these findings even if other contributions cover
the same bytes. Records with no allocated symbols impose no record requirement.

A zero-initialized contribution pending location confirmation can be
`confirmed by neighbours` only in the joint output. It must tile exactly between
two independently exact contributions from other inputs, with no overlap or
alignment violation. A section boundary, alignment padding, an unverified
neighbour or two pending locations cannot supply this confirmation. The unit
report remains unverified. This confirmation settles only its specific location
check; every other unit comparison must still pass.

Repeatable `--other OBJECT` inputs explicitly name start-up objects or extracted
library members outside the reconstruction. The unit machinery locates and
compares their allocated contributions and relocation targets; BSS has its
uninitialised extent checked. A unique matching file record supplies local-name
identity when available; objects without a file record can use unique named
global definitions and references. Unlocated or differing inputs leave the check
open. Exact contributions count as covered, and their compared definitions can
settle symbol gaps and kept weak entries. `other_objects` records their digests,
verdicts and contributions. Their source paths do not enter reports.

Every kept weak function and data object in the program is checked independently
of ownership and gap partitions. It is settled when at least one supplied report
defines it and compares it exactly. If every defining report differs, it is
`different`; unresolved comparisons leave it open. With no defining report, it
is an `open end`, or an `open` failure with `--all-units`. The output lists each
symbol and defining reports' verdicts. Discarded weak copies without a kept copy
remain outside this check.

A gap whose other neighbour was not supplied is listed as an `open end` and is
not a failure. With `--all-units`, absent neighbours and untouched gaps are open
failures too. Overlapping claims fail even at an open end. Exit 0 means closed
for the tested neighbours; the text summary says `closed, N open ends` when any
remain. Exit 1 means open, different or overlapping; exit 2 means unusable inputs.
JSON reports must identify the same program hash, distinct valid file records,
an object digest, allocated contributions, kept weak comparisons and all their adjoining gaps. Gap ids,
entry identities, partitions, sides and validity are checked again against the
program. `--object UNIT=FILE` is repeatable, with UNIT the program's numeric
file-record index. When supplied, an object is required for every report, with
no extra or repeated units, and each file's SHA-256 must equal its report's object
digest. A mismatch is unusable. The Python API accepts the same index-to-ELF
mapping in `objects`. After validating the digest, the joint checker runs the
same unit judge on the object and program again. All verdicts, claims and
contribution starts, sizes and alignments come from that result. The JSON only
names the unit/file record and expected digests. Any difference from the newly
derived result is an `open` finding named `stale report` in `reports`; an
incomplete comparison also leaves the joint check open except for the specific
neighbour confirmation above. Contribution output section names retain their
raw identity for comparison; unsafe names are escaped only for display.

Reports with a `runtime` proof require objects for replay. Supply the
startup object's own report and `--object N=FILE` alongside each
consumer report and object. The joint checker selects a unique supplied
definition and repeats the comparisons. A missing or changed provider
leaves the dependent report stale. The manifest checker uses the same
selection when the provider is a source or library input.

Without objects, text output says once that reports were not checked against
objects; JSON has `objects_checked=false`. With `--all-units` this is unusable,
exit 2, even if the report claims full coverage. Partial or extra object mappings
are also unusable. Reports are evidence records, not signed attestations;
regenerate them when evaluating changed objects. A closed, object-verified
`--all-units` check, with all unit comparisons complete or specifically confirmed
by neighbours, is the coverage gate.


### Discarded weak functions

For an IA-32 executable, the joint checker can settle one specific
[linkonce case](linkonce.md). It requires both source objects and fresh
reports that reproduce under the same runtime and symbol context.

* The linked weak function has a unique, earlier emission owner established
  by anchored or bounded layout. That unit is independently complete. Its
  full, unaliased weak definition matches the surviving function. Both inputs
  use one whole, equally aligned `.gnu.linkonce.t.` function section.
* Every reference to the larger copy comes from verified ordinary code.
  Each PC-relative field targets the surviving entry. The larger section's
  only local data dependency is one complete `.rodata.str1.1` string.
  Every reference to it is an absolute field wholly beyond the retained
  function's end. Other fields must refer to external symbols or verified
  weak code.
* The emission owner has an identical, independently located mergeable
  string with matching flags, entry size and alignment. Ordinary verified
  code must point to that complete string. A byte search, interior pointer,
  unrelated supplier or unverified reference cannot establish this.
* All remaining contributions must be exact. Any pending distant globals
  must pass the ordinary extent exclusion with just the unselected code
  section omitted. Its defined names still participate. Conflicting claims
  and overlapping contributions prevent the proof.

The JSON `discarded` list records the source and provider identities and
digests, both sizes, live references, input string hash and relocation
offsets, verified provider location and each conditional extent exclusion.
The unselected inputs claim no output range or exact bytes. The standalone
report and its differing header findings are unchanged. `match all` reports
the consumer as complete only while that proof is present. Global coverage,
ordinary gaps and the function ledger remain independent.

## Linker-made output

The last `STT_FILE` record has one additional boundary rule. Linker-created
symbols and globals that the linker turns local follow the locals of all input
objects, so the final record's scope can contain symbols from outside that input.
With its object supplied, a named local in that scope is appended only when the
object does not define its name and its address/extent lies outside every
allocated section contribution of that object. A zero-size symbol at a
contribution's end is outside; a symbol starting inside or overlapping any
contribution remains required (`missing` if its definition is absent). Unlocated
contributions cannot prove exclusion. Earlier file records keep their ordinary
ownership rules. Without the last record's object, its scope remains uncovered
under the ordinary coverage rules.
Once the last object's contributions establish appended symbols, the joint check
recomputes ownership without using those symbols as file anchors, then rechecks
the supplied inputs. This also prevents an appended symbol at an earlier address
from distorting the neighbouring globals' ownership. The all-unit measurement
uses the same object-backed context. Original symbol identities and program bytes
remain unchanged.

An appended symbol produces a unit `boundary` row with `kind: appended`, rather
than failing that unit. The joint check reports each in `appended_symbols` and
requires one of these settlements:

- A supplied unit or other input defines a global or weak symbol of that name
  with hidden (2) or internal (1) ELF visibility. Its definition is compared at
  the local program symbol's address, using the ordinary function/data and
  relocation checks. Exact comparison closes the symbol. A zero-size localized
  data definition needs its location established by an exactly compared input
  contribution; its name alone supplies no bytes.
- No supplied object defines the name, its size is zero, and its name is in this
  fixed linker-definition list: `_DYNAMIC`, `_GLOBAL_OFFSET_TABLE_`,
  `__preinit_array_start`, `__preinit_array_end`, `__init_array_start`,
  `__init_array_end`, `__fini_array_start`, `__fini_array_end`. It is
  `linker-made`. `__dso_handle` and `__i686.get_pc_thunk.*` are excluded: they need
  object evidence.

Otherwise the joint check remains `open`, naming the symbol. Any supplied
definition, including a local, default-visible or protected definition, prevents
the linker-name fallback. Reports without objects cannot settle appended
symbols. Section coverage is still required independently: a zero-size marker
does not cover bytes. Text output lists `appended NAME: STATE`; the
`linker_made` summary includes the settled linker definitions.
Compared appended functions are attributed in the function ledger to the input
defining the hidden/internal symbol, rather than to the final file record.

The joint check exempts an allocated output section only when its name and ELF
section type match this fixed table, read directly from the program:

| Names | Type |
| --- | --- |
| `.dynamic` | `SHT_DYNAMIC` (6) |
| `.got`, `.got.plt`, `.plt`, `.interp` | `SHT_PROGBITS` (1) |
| `.hash` | `SHT_HASH` (5) |
| `.gnu.hash` | `0x6ffffff6` |
| `.dynsym` | `SHT_DYNSYM` (11) |
| `.dynstr` | `SHT_STRTAB` (3) |
| `.gnu.version` | `0x6fffffff` |
| `.gnu.version_d` | `0x6ffffffd` |
| `.gnu.version_r` | `0x6ffffffe` |
| `.rel.dyn`, `.rel.plt`, `.rel.bss` | `SHT_REL` (9) |
| `.rela.dyn`, `.rela.plt`, `.rela.bss` | `SHT_RELA` (4) |

An allocated section of the same name in **any supplied object**, including an
other input and a zero-sized input section, disables the exemption for that
output section. A symbol in a listed section counts as linker-made only when
the program assigns it to no file record (neither file scope nor layout owner)
and no supplied object defines it. A last-scope appended symbol settled as
`linker-made` by the rule above is also eligible. Any other symbol belonging to a file record makes
that record required like every other allocated symbol, even when its object
is absent. Its section is then judged as an ordinary section for that program
in both individual and joint measurements. A supplied definition disables the
section exemption even when its input section has a different name.
A name alone, dynamic linkage alone, or an unexplained span in
ordinary code/data never grants an exemption. RELA remains outside the ia-32
reader's supported input formats; its listed types do not enable decoding it.

Symbols defined in exempt sections need no unit report. The joint result's
`linker_made` object has state `linker-made`, the static-symbol count, names
(including empty names for unnamed section symbols), and output section names.
Text output prints `linker-made: COUNT; NAMES`. These sections are excluded as
whole output sections; their bytes are never accepted as padding inside a unit
contribution. Their bytes and symbols remain for the program-level test.

## Program measurements and regression gate

```
./match.sh all --program PROGRAM --manifest MANIFEST.json --ledger ledger.csv --units units.csv --progress progress.md
./match.sh all --program PROGRAM --manifest MANIFEST.json --ledger ledger.csv --units units.csv --check
```

This command reads only program, manifest and object bytes, plus existing CSVs
for `--check`. It imports only the independent judge and the standard library.
The manifest is version 1 JSON with a `units` array. Each entry identifies `unit`
as `SYMBOL_TABLE:FILE_RECORD_INDEX`, `kind` (`source` or `library`), `status`
(`built`, `cached`, `failed`, `no source`, `library`), `object` and `sha256`.
Objectless entries use empty object/digest strings. Paths in the manifest are
absolute or relative to its containing folder. An optional `program_sha256`
must match the input. Unknown/repeated keys and changed object digests are
unusable. The empty manifest is `{"version":1,"units":[]}`.

Every source object gets a unit comparison. Library objects are compared as
other inputs. The joint check receives the objects and the derived reports.
Within one manifest measurement, the checker prepares the program layout
once per active set of appended symbols. It recalculates linker exemptions
for each input and reuses ownership only for the same layout and exemptions.
The final file's appended symbols can affect only its own working copy.
Each consumer must pass the runtime reference checks. Eligible consumers
share the proof of the same provider object and file record.

The joint check can use an internally computed report and its discard
evidence for the same object, record, appended symbols and runtime.
It still checks the full partition, contributions, kept definitions and
coverage. All prepared data expires when the measurement returns.
The standalone boundary command independently replays external reports
against supplied objects.

`--all-units` is used only when every allocated-symbol file record has a report
or compared library definitions. Missing records produce `joint.state=partial`
and `joint.uncovered` lists keys and names. Missing candidate records next to
unsettled, unassigned symbols are listed with `basis=unsettled ownership`.
When all required records are supplied, failed comparisons or missing symbols
leave the joint state `open`; supplying objects alone cannot close it.

The function CSV has columns `name,file_record,address,unit,size,state,percentage`,
sorted by name, file-record key and address. Every allocated function symbol is
a row, including aliases and zero-sized functions. File-record and unit keys
use the symbol stage's table/index identity; unsettled ownership has an empty
key until tested definitions establish it. A known emission owner needs its own
object, including kept weak copies; a foreign header copy cannot fill a missing
owner in the ledger. No object or no corresponding function gives `todo`; a function
judge result of `exact` alone gives `exact`; other compared functions are `near`
with that judge's percentage. Library definitions are `library`. A 100-percent
unverified function remains `near`. The function judge runs with unit-verified
data and symbol pairing, as in `match unit`; its result retains the original
symbol identity. Neither a complete unit nor a closed joint check creates an
exact function row.

The unit CSV contains `unit,kind,functions_exact,functions_total,code_bytes_exact,
code_bytes_total,verdict,failing_checks`. Verdicts are `complete`, `different`,
`unverified`, `failed`, `no source`, `library`; failing checks are a JSON array
of category/name strings inside the CSV field. Totals sum symbol sizes, including
aliases, rather than deduplicating byte ranges. Progress reports exact functions,
exact code bytes, complete units and joint state. Ledgers and unit tables contain
no timestamps or filesystem paths. Each output is atomically replaced, and
identical inputs give identical bytes.

`--check` writes nothing, including progress. It requires both existing CSVs,
recomputes every measurement and refuses any exact row that is not measured exact,
a higher saved percentage, a complete unit that is not measured complete, or
higher exact function/byte counts. Every stored unit verdict must agree with
measurement, and every stored function state must be supported: `todo` can
advance to `near` or `exact`, and `near` can advance to `exact`. A stored
`library` function or unit requires a measured `library` result; a change
between source and library is reported as a kind mismatch in either direction.
It prints at most 40 offending row identities
and the total; exit 1 means overclaims, exit 0 prints `check: 0 overclaims`.
Missing/malformed inputs, duplicate rows and invalid percentages exit 2.
Missing measured functions count as `todo` for this gate. Ordinary measurement
exits 0 after producing its results, even for partial/open programs; unusable
inputs exit 2. `--json` prints the full measurements, or the bounded gate findings.
Output destinations must be distinct and cannot overwrite any input.
