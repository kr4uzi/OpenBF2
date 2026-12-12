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
`different`, and 2 if an input or requested function is `unusable` or
`unsupported`. An empty selection is unusable. A malformed file produces a
one-line error on stderr without a traceback. Per-function refusals are rows,
so other requested functions can still be reported. JSON is an array of the
same function rows shown by the short text output, with full relocation and
data-range details.

Parsing is bounded to 256 MiB per file, 65,536 sections, one million symbols
and one million relocations. Names are at most 65,536 bytes with a 16 MiB
aggregate name pool. Every table, field and compared range is checked before use.

A function needs a nonzero symbol size and a file-backed code section. A name
at multiple section/address/size tuples is unusable; aliases at the same range
are allowed. No function extent is inferred. Sizes must agree and every byte
outside a relocation field must agree. Supported fields are four-byte
`R_386_32` and `R_386_PC32` REL relocations; partial or overlapping fields are
unusable. Arithmetic is modulo 2^32. The original field plus its place for
PC32 gives S+A; subtracting the candidate addend gives the named symbol address.
A changed callee therefore fails even when all plain instruction bytes agree.

Named function and object targets must have the same symbol name in the
program. Duplicate local names require one unique file record for the function
under test and one address for the target in that scope. A global function
without a file scope cannot silently borrow the last file record. Ambiguity is
`unresolved` in the field and prevents function exactness. Undefined symbols
can resolve to the program's PLT: `.rel.plt` and `.dynsym` name classic SysV i386
16-byte PLT slots (after the resolver slot). Other PLT layouts are refused.

Anonymous section targets compare content:

- Mergeable strings with entry size 1 compare through the first terminating NUL.
- Other mergeable constants compare exactly one aligned entry.
- Other sections compare from the target to the next symbol, next relocation
  target in that section, or section end. The report marks this extent as
  `inferred`; it is a conservative range, not proof of an entire data object.
- Relocations in those ranges follow the same target rules recursively. Cycles
  and depth beyond eight are unresolved. The comparison is bounded to 10,000
  fields and 16 MiB of referenced data per function.

For anonymous PC32 operands, both targets are normalized by four bytes to the
end of the field before content comparison (the ia-32 relative operand bias).
This preserves REL addends while allowing section-relative calls and jump-table
entries to be compared without instruction decoding.

Uninitialised sections and COMMON symbols provide only a candidate symbol/range size and alignment.
Any such reference carries `data: unverified`; the function is `different` even
if its code and named targets agree. **It cannot become function-exact until
`match unit` exists.** A percentage of 100 alone is never an exact verdict.
Named initialized data references prove the symbol target, not the contents of
that named object. Anonymous content checks do not establish whole-unit data
layout, order or ownership.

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
four committed C++98 fixtures in `tests/fixtures/match/`, link the base object
with the kit's own driver/linker, and apply `match function --all` semantics to
each object against that base program. No resulting program is executed.

Declared options are `-O2 -fno-inline -fno-exceptions -fno-rtti -fno-pic
-fno-common`; linking uses `-nostdlib -Wl,-e,match_entry`. Disabling inlining
keeps the inline helper's kept copy available for matching and keeps changed
callees from changing their callers by inlining. The initialized static local
avoids an uninitialised-data reference. Volatile stores make exchanged
statements observable. The fixture needs no standard library or startup code.
The sources cover calls, virtual dispatch, strings, floating-point constants,
switch tables, a static local and an inline helper used twice.

A pass requires every base function exact and exactly `match_constant`,
`match_call`, or `match_order` different in its respective variant, with all
other functions exact and the same function-name set. Compiler/link failures,
unusable inputs, missing differences and unexpected differences fail the check.
`toolchains/KIT/matchcheck.md` records input hashes, image/rootfs identity,
commands, per-function verdicts and the final result without host paths.
