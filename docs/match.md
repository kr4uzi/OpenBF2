# Function matching

`match/` is a stand-alone Python 3.11+ package using only the standard library.
It imports nothing from the reconstruction engine. Both inputs are read-only;
no compiler, disassembler or input program is executed by this command.

```
./match.sh function --program PROGRAM --object OBJECT --name SYMBOL
python3 -m match function --program PROGRAM --object OBJECT --all --json
```

This level supports little-endian ELF ia-32 REL objects and linked ELF ia-32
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

Section-symbol targets establish identity before comparing content:

- A target inside the function under test must be at the original function's
  address plus the same offset. This includes its own address and case labels.
- A covering candidate symbol is resolved by name and binding in its file scope.
  The original target must equal the resolved symbol address plus the candidate
  offset into that symbol. Equal bytes at another address cannot replace this
  check. A pointer one past the last sized object at the section end uses that
  identity and offset.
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
size and alignment. Any such reference carries `data: unverified` and cannot be
function-exact without unit verification. A percentage of 100 alone is never an
exact verdict. Named initialized data references prove the symbol target, not
the object's contents. Section-relative data additionally checks the referenced
range. Anonymous content checks do not establish whole-unit layout, order or
ownership.

`unverified` means that no concrete difference was found but some target or data
could not be established: missing/ambiguous local scope, anonymous code or writable
data identity, cyclic or overly deep data references, and uninitialised/COMMON data remain in
this category. Such fields are reported as `unresolved`. A proven byte or target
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
function. Other unknown kinds, RELA, non-byte mergeable strings, Windows
objects, and non-ia-32 inputs are unsupported. Unit matching is described below. Program matching is a later level; the
function command makes no claim about either.

# Compiler check

`recon matchcheck gcc336-i386` and `recon matchcheck gcc424-i386` compile the
five committed C++98 fixtures in `tests/fixtures/match/`, link the base object
with the kit's own driver/linker, and apply `match function --all` semantics to
each object against that base program. All variants compile as `fixture.cpp` so
their file-private symbols have the same file scope. No resulting program is
executed.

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
./match.sh unit --program PROGRAM --object OBJECT --file-record N [--json] [--report FILE]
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

The JSON object contains `state`, verdict `counts`, `checks`, `header_copies`,
`program_sha256`, `unit`, `claims`, and explanations of header findings and
conditional completeness. Each claim contains the gap identity (section index,
symbol kind, first and last entries), its side (`before`, `after`, or `inside`),
the entries `claimed`, the entries `left`, and claim validity. Entry identities
include symbol table/index, name and address. `--json --report FILE` saves this
JSON for the boundary checker; without `--json`, `--report` saves text. Every
check row has a category, name, verdict and any applicable reason, size, field
comparisons or function result.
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
   joint claim rules above. Zero-sized bodies and unsupported
   relocation kinds remain unverified.
2. **Header copies (`headers`).** A weak function kept in this unit is required
   and compared like an own function, including a missing candidate copy. A
   candidate copy kept in another established unit is compared against the kept
   copy and goes into `header_copies`. A difference in that list is a finding
   about the header: **it is shown but does not fail this unit**. Undecided weak
   copies are always compared: exact content is exact; differing content goes
   into the header list and produces a required `unverified` row because the kept
   copy may belong to another unit. These comparisons retain all function-judge
   refusals.
3. **Order (`order`).** Own functions and this unit's kept header copies have
   separate relative-order checks, including functions in separate object sections.
   Named data has one order check per object section; BSS and COMMON have their
   own checks. The first name whose program position precedes its predecessor is
   reported. Missing/undecided entries retain their separate findings; an exact
   order row cannot cancel one. No adjacency is required for header copies kept
   elsewhere or mergeable constants.
4. **Read-only data (`data`, `rodata`).** Named constants have their sizes,
   permissions, observable alignment, plain bytes and every relocated field read.
   Named data comparisons use the function judge's recursive field rules. Unnamed
   nonmergeable constants are located only through relocation places in otherwise
   matching functions. A contribution with an established end is compared whole;
   otherwise exact function references account for their compared ranges, marked
   inferred where applicable. Unreferenced bytes remain unverified. For mergeable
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
   location from references, an established end, and no overlap with another
   record. Once all of it compares, function references into it must land at the
   same distance. Only that established identity resolves anonymous writable
   references; named BSS/COMMON references are resolved by their verified objects.
   Unknown ends and unsupported thread-local layout remain unverified.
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
   relocation or a unique function target are unverified or missing.
8. **Coverage (`coverage`).** Every allocated object byte belongs to a comparison
   above or an explicit leftover range with section name and size. Only recognised
   code filler can be accounted as padding. Code gaps inside the assigned unit
   extent are read and must be compared functions or recognised padding. An
   unexplained gap, an interval crossing another/undecided function, an unknown
   allocated section or any unread contribution is unverified. A missing body
   retains its missing row even if a symbol-sized interval also bounds a gap.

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
anchors, and a static object's constructor and destructor. Ten variants
exercise function order, missing/extra functions, missing global data, table entries, data order,
virtual slots, static-object removal, strings and changed inline code. Variants
keep the base file spelling. A header change recompiles its users. Base and
permuted link orders must both give complete units and closed all-unit boundary
checks. Variants are judged against both link orders. Changed units need the
named check; missing functions and missing global data must leave the boundary
check open or the unit incomplete. Unaffected reports must equal their base
reports. Inline changes must appear in each
user's keeper checks or separate header list. A changed referenced constant may
also make the function that references it different, as required by the function
rules; this is not a second changed source file.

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
./match.sh boundaries --program PROGRAM REPORT.json... [--all-units] [--json]
```

`match.ownership.check_boundaries(program, reports, all_units=False)` provides the
same standalone check. For every touched gap, the given units' claims must form
an ordered, exact partition: no entry claimed twice and no entry left between
tested neighbours. Duplicate claims and unclaimed entries are listed by name.
Anchorless units' runs must also follow file-record order. A malformed individual
claim fails the partition even if another report happens to fill its holes.

A gap whose other neighbour was not supplied is listed as an `open end` and is
not a failure. With `--all-units`, absent neighbours and untouched gaps are open
failures too. Overlapping claims fail even at an open end. Exit 0 means closed
for the tested neighbours (possibly with open ends); exit 1 means open or
overlapping; exit 2 means unusable inputs. JSON reports must identify the same
program hash, distinct valid file records and all their adjoining gaps. Gap ids,
entry identities, partitions, sides and validity are checked again against the
program. Reports are evidence records, not signed attestations; regenerate them
from the unit judge when evaluating changed objects. All units complete plus a
closed `--all-units` boundary check is the coverage gate.
