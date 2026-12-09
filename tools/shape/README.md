# Comparing server function shapes

`shape.py` is a static, standard-library Python sieve for name-matched x86 ELF
functions. It executes `nm`, `c++filt` and `objdump`, never the input images. A
shape difference is a reason to read instructions and source, not a behavioral
proof. Equal shapes do not prove equal behavior.

From the repository root, with the symbolized Linux dedicated server built:

```sh
python3 tools/shape/shape.py
python3 tools/shape/shape.py --check
python3 -m unittest discover -s tools/shape -v
```

The defaults compare the local symbolized ia-32 reference with
`out/build/linux-x64/bin_linux/bf2`, use the server ledger for source paths, and
write `docs/tracks/bf2/function-shapes.csv`. `--original`, `--rebuilt`, `--ledger`,
`--output`, `--reviews` and `--cache` override those paths. Run from the same
repository root for identical path defaults. `--check` regenerates the complete
table in memory and returns 1 for missing or changed output, 2 for an input/tool
error, 0 for an exact match. It never rewrites the table.

The complete table is a generated artefact of about 69 MB and is not kept in the
repository: generate it with the first command before using `--check`, which
otherwise reports the table as missing.

Binary SHA-256 hashes occur in every row. Scratch JSON caches under
`out/shape/cache` are keyed by the binary hash and feature-extractor source hash. They
can be discarded and recomputed. GNU binutils output is parsed with `LC_ALL=C`;
the validation report records the tool versions. Neither debug timestamps nor
absolute paths to the input binaries appear in the generated provenance.
Absolute source-file literals are reduced to normalized `Code/...` paths before
comparison and CSV serialization. Other machine paths become hash-tagged
`<absolute-path:...>` tokens, preserving distinct identities without publishing
the path. Extraction caches under `out/` can contain the original literals.
Changes to symbol ownership or disassembly traversal in `extract_image` require
a schema `VERSION` bump; its feature-extractor fingerprint covers the instruction
model and its dependencies rather than the traversal loop.

## Inventory and matching

Every defined text symbol in the original has a row, including missing and
ambiguous counterparts. Consequently the number of rows is larger than the
number of comparisons. Exact mangled names take precedence, preserving Itanium
constructor/destructor variants. Otherwise a unique normalized demangled name
may match. Only `std::__cxx11`, `[abi:cxx11]`, the standard `char` string spelling,
and ELF symbol versions are normalized. Integer parameter widths, namespaces,
thunks and compiler clone suffixes are preserved. Multiple destination addresses
with the same candidate name produce `ambiguous`, never an arbitrary match.

Numbered `ConsoleClassNNN` scopes are `unstable_name`, including exact mangling
matches, thunks and missing counterparts. Their ordinal identifies a source
expansion, not a command. No registration-to-command pairing is claimed. These
rows have score zero and unavailable components; they never enter the differing
ranking. They remain in inventory counts, including original-versus-original.

Unsized symbols end at the next text symbol or executable section boundary.
Instructions are bounded by symbol extents. Aliases retain separate rows and
their original addresses. The ledger's source/status columns describe the
original symbol; they do not certify the match or the function body. A function
which exists only in source, or was completely inlined away, has a `missing`
binary counterpart. This is a binary survey, not a replacement source ledger.

## Components

- Calls retain instruction order and multiplicity. Resolved direct calls and
  interprocedural tail jumps use normalized demangled names. PLT calls use the
  import name. Indirect calls whose tracked operand comes from a candidate
  vtable use `virtual, slot N`, dividing the byte displacement by that image's
  pointer size. Other indirect calls are explicitly unresolved. Tracking a
  pointer followed by its first word is a vtable heuristic, not type evidence.
- Floating constants retain width and exact bits, including x87 built-in
  constants represented as binary64. Read-only memory used by floating
  instructions is read directly from allocated ELF sections. Packed loads are
  split into lanes. Plausible immediate DWORD/QWORD stores are marked
  `candidate_f32`/`candidate_f64`, because machine instructions alone do not
  establish their source type. These remain distinct from typed FP loads.
- Integer immediates include `mov`, `movabs`, `push`, `cmp`, `add`, `sub`, `imul`,
  `idiv` and `div` operands with absolute value above 16. Stack/base-pointer
  adjustments, mapped addresses, shifts, masks and bit tests are omitted.
  Address displacements never enter the immediate list. This omits small enum
  and default changes, and still admits allocation sizes and bounds above 16.
- Strings are printable UTF-8, NUL-terminated sequences of 3 through 4095 bytes
  in read-only, non-executable sections, referenced by an immediate address or
  RIP-relative `lea`. Memory byte loads are not interpreted as taking a string's
  address. Global pointer indirection and strings built at runtime are missed.
  Printable vector copies and immediate/register tail stores also reconstruct
  straight-line ASCII literals. Contiguous bytes must start at offset zero and
  have a NUL or a matching length immediate. Calls, returns and unconditional
  jumps end a copy region. Indexed stores and pointer aliases are not tracked;
  this is a literal-copy heuristic, not general string dataflow. Printable vector
  copy bytes are excluded from FP constants, and printable immediates actually
  copied to memory are excluded from integer constants. Strings compare as sets.
- The floating arithmetic histogram unifies x87 and SSE/AVX add, subtract,
  multiply, divide, square root, compare and conversion to integer. Integer
  address arithmetic is excluded. Packed instructions count lanes. FP negation,
  transcendental operations, rounding, FMA and comparison predicates are outside
  this coarse histogram; the raw instructions remain necessary evidence.
- Conditional branches count `jcc` and `loop` instructions. The loop measure is
  the number of intrafunction backward branch edges, including unconditional
  jumps, not a count of natural loops. Exception edges and jump-table targets
  are not reconstructed.
- Candidate `this` provenance starts at SysV x86-64 `rdi` or the i386 entry stack
  word. Moves, simple `lea`/constant adjustments and stack spills propagate it;
  calls clear caller-saved registers. Fields report distinct read and written
  offsets but comparison uses only the two counts. Static functions, namespace
  functions, aggregate return conventions, control-flow joins, pointer casts and
  complex indexed addressing make this uncertain. `this_candidate` explicitly
  records the heuristic. These offsets are not ABI/layout evidence.

`original_shape` and `rebuilt_shape` are JSON cells carrying raw extracted features,
instruction counts, unresolved indirect counts, call-site addresses, entry targets,
outline targets and guard pairs. Structural expansions are named in the folded
columns; the cache retains each symbol's shape before expansion.
The component columns say `equal`, `equal_after_folding` or `different`.
`unavailable` applies when no counterpart can be selected. Overall `incomplete`
means components compare equal but indirect call identities are unresolved.

## Folding and ranking

Structural expansion supplies additional body pairs on both images before
optional inlining hypotheses. The raw pair remains a candidate: two forwarding
wrappers with the same call need not inherit compiler noise from their shared
callee, whose own symbol row compares that body independently. Selection uses
the least weighted component distance before the complexity discount.

- Follow a single terminal direct jump through moves, register adjustments,
  balanced push/pop/leave frames and
  stack argument forwarding, without conditionals, calls or non-stack stores.
  This follows adjustor thunks and entry veneers symmetrically. A thunk already
  containing its target's body needs no replacement. Adjustments are not layout
  evidence; receiver-dependent effects and changed arguments remain blind spots.
- Fold referenced `.part.N` and `.cold[.N]` clones into the same named parent,
  including conditional branches to a cold clone or its interior. Include a
  clone body once per parent, without the ordinary 256-instruction limit; union
  receiver-relative fields for these same-function fragments. Expansion stops
  at cycles, ambiguous definitions or depth eight. Unreferenced clones, `.isra`
  and `.constprop` clones and unrelated callees are not implicitly attached.
- Recognize GCC virtual-target guards only when a compared register has a tracked
  vtable slot and the other operand names a concrete local function. Require a
  unique fallback slot occurrence and one guard/callee pair. Try folding that
  callee's body on the opposite image. The guarded comparison removes the native
  alternative fallback and its guard branch; it substitutes the concrete body
  for the opposite virtual call. The raw guard and fallback remain evidence.
  Bodies are limited to 256 instructions, without nested guards or recursion.
  Slot identities, code duplication, field provenance and compiler simplification
  can still prevent a match. This hypothesis does not prove runtime receiver type.
- Omit named `std::string`/`std::basic_string` construction and destruction calls
  from call components. Keep literal sets and all other features. For two narrow
  literal wrappers (no loop, no numeric arithmetic other than comparisons, no
  non-string/allocation/unwind calls), additionally try a literal-only comparison,
  with a string ABI call required on at least one side. This removes string ABI,
  allocation and hidden-return noise only in that hypothesis. It can conceal
  non-string stores inside such wrappers; do not interpret equality as proof.
  Mixed logic, dynamic strings and unrecognized copies retain their other noise.

For a direct callee absent from the other function's call list, try substituting
its local shape once. Eligible callees have 1 through 256 instructions and an
unambiguous definition. Recursive bodies are excluded. Try original-only,
rebuilt-only and simultaneous folding and choose the least distance. Call order
is preserved at each substituted site. Multiplicity, constants, strings,
arithmetic and branch/back-edge counts are summed. Field offsets stay relative
to the original receiver and are not merged from callees. Folded names are
reported in their own columns; bodies are never folded recursively.

This tests an inlining hypothesis; it does not prove inlining. It cannot account
for optimized-away branches, constant propagation, multi-level inlining,
unrecognized outlining, template implementation changes or intrinsic libm
expansions without a local body. Two equal components on the base pair remain
`equal`; newly equal components say `equal_after_folding`. An overall folding
equality requires all components to agree on the same folded pair.

The score is a weighted normalized distance: calls as a multiset 8, call order
4, float bits 24, integer immediates 8, strings 12, arithmetic histogram 30,
conditional branches 4, back edges 2, field-read count 4, field-write count 4.
For multisets/histograms use the L1 difference divided by the sum of component
maxima; call order uses `SequenceMatcher` with autojunk disabled; scalar counts
use absolute difference divided by the larger count. Divide the total by
`max(1, sqrt(max_instruction_count / 80))` to reduce incidental differences in
large bodies. Sort descending, then by function, symbol and original address.
The score has no probabilistic meaning. A score of zero is no semantic proof.

## Interpretation and blind spots

Read the original with bounded `objdump -d` and, when useful, the corrected
Ghidra export from the same image. Read the matching source and the rebuilt
instructions to distinguish a real difference from a compiler/build artifact.
`reviews.csv` records hand verdicts by original address; regeneration incorporates
them without modifying scores. Both input hashes must match the observation's
hashes; otherwise its hand verdict becomes `stale_observation`. Findings never
suppress a mechanical mismatch. Measurements and the function observations
are in [validation.md](validation.md).

The histogram cannot associate an operation or constant with a particular field,
value or branch. Wrong-member writes with unchanged field counts, exchanged
operations, ignored arguments, changed comparisons, signedness, NaN behavior,
calling-convention mistakes and equal-cardinality side-effect substitutions can
all compare equal. Stack constants and spills are not followed as typed FP
values. LTO, stripped symbols and compiler/STL differences reduce coverage or
increase false positives. Disassembly scans instructions statically; counts do
not reflect runtime path frequencies. No network, map, gameplay or lifecycle
behavior is established by this table.

## Sensitivity measurements

`mutations.json` specifies one edit in each of 32 distinct functions across 12
source files. `mutate.py apply` requires clean touched files, confirms their
baseline verdicts are equal, and checks each replacement within a named body.
It prepares all replacements before writing any file. The state file records
original and mutated hashes. `restore` refuses intervening edits, uses a private
index for scoped `git checkout -- <files>`, and checks every restored hash.
Use a fresh state path for every application; preserve any unrelated changes.

The build interface accepts these request contents, one request at a time:

```text
build bf2 bf2_ragdoll_debug_0_check
run out/build/linux-x64/Code/Tests/ragdoll_debug/bf2_ragdoll_debug_0_check
```

Use a fresh request name, wait for its `.done` file, read its exit code and log,
then continue. Do not copy a binary from an incomplete or failed build. The
measurement sequence is:

```sh
mkdir -p out/shape/mutants/baseline out/shape/mutants/set-a
cp out/build/linux-x64/bin_linux/bf2 out/shape/mutants/baseline/bf2
python3 tools/shape/shape.py --original <original>
python3 tools/shape/mutate.py apply
# Submit build request, then wait for completion and require exit 0.
cp out/build/linux-x64/bin_linux/bf2 out/shape/mutants/set-a/bf2
python3 tools/shape/mutate.py restore
git status --short
# Submit a fresh build request after restoration; require exit 0.
python3 tools/shape/measure.py --original <original>
python3 tools/shape/shape.py --original <original>
python3 tools/shape/shape.py --original <original> --check
python3 tools/shape/shape.py --original <original> --rebuilt <original> --reviews out/shape/none.csv --output out/shape/self.csv
python3 -m unittest discover -s tools/shape
```

Do not run the mutant as a server. `measure.py` extracts complete images and
compares both against the original. It requires every specified baseline to be
equal or equal after folding. A detection requires the same original symbol to
become `different`; the CSV gives every differing component and its position
among all differing rows in that mutant comparison. Scores are never adjusted
using the mutation specification or hand observations. All three binary hashes
are recorded in [mutation-results.csv](mutation-results.csv). These selected
simple functions are a sensitivity sample, not a population estimate or a
measurement of gameplay correctness. Changed code can also affect callers and
aliases; the denominator counts the specified functions once each.
