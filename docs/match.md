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
function-exact until `match unit` exists. A percentage of 100 alone is never an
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
objects, and non-ia-32 inputs are unsupported. Unit and program matching are
later levels; this command makes no claim about either.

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
