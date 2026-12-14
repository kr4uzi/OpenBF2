# Compiler profiles and bounded option search

This path supports Linux ia32 non-PIC executables with one static symbol
table, using `gcc336-i386` for C++ or `gcc424-i386` for C. The existing
toolchain proofs establish separate facts about the kits. No production
settings are established by the example or the offline tests.

```
python3 -m recon flagsearch docs/calibration.example.json --limit 2
```

The example pins the executable digest from the checked identification report
and declares 2,048 hypotheses. Its corpus is deliberately empty. A missing
original, kit or pinned corpus blocks this command. Use a copy of the manifest
with a reviewed corpus, then repeat the same command to resume. The search
runs without models.

The [DICE study](dice.md) uses version 2 of the manifest and selects a game
profile on a frozen discovery corpus before opening separate validation units.
[Library measurements](tinyxml.md) have their own scope. The remaining
sections describe version 1 declarations and their combined gates. The following
separate study checks whether the full reference units can supply the game
probes.

## Twelve game probes

The [probe preparation script](../tests/prepare_probes.py) fixes twelve
original identities and their categories before compilation. It reads two
translation units and their quoted include trees directly from pinned Git
objects. The reference is an unverified source candidate. No file from it
enters `src/`. The script writes 77 individually pinned inputs and a generated
declaration under `cache/`. It uses the [pilot settings](../targets/bf2-linux-ia32/pilot.json)
with `DEDICATED=1` and a project include root.

```sh
python3 tests/prepare_probes.py
python3 -m recon flagsearch cache/probes.json --limit 1
```

| Original file record | Symbol indices in table 33 | Coverage |
| --- | --- | --- |
| `33:1738` Camera.cpp | 25511, 23148, 15235, 60004, 58978, 67191 | Accessors, direct call and floating-point arithmetic |
| `33:3739` CollisionMeshTemplate.cpp | 32612, 26380, 45429, 18117, 43097, 64673 | Constructor, destructor, bounds checks, loops and vector insertion |

The measured inventory has 12 distinct addresses covering 1,600 bytes.
Both dependency scans exited 1. The pinned reference's `Platform/X87Compat.h`
requires `<cfenv>` and `<cstdint>`, unavailable in the original C++ kit.
The search returns `blocked` with command exit 2. No probe was comparable.
The [two-function pilot](loop.md) uses partial units and supplies no credit
toward this gate.

### Full dedicated C++98 units

[Prepare the adapted units](../tests/prepare_game.py) from the same 77 Git
blobs. The script checks their aggregate digest and the digest of the 70
resulting input pins. It specializes dedicated branches, replaces newer
syntax and headers, uses portable math, and retains layout constraints as
compile-time array bounds. The [camera](../tests/camera_probe_edits.py) and
[mesh](../tests/mesh_probe_edits.py) changes test hypotheses about declarations,
initialization, linkage, evaluation order and signed comparisons. These choices
use observations from the same original methods. They can establish byte
agreement for those probes, but they give no independent evidence of a unique
historical command line. Source files outside the two units remain untested.

```sh
python3 tests/prepare_game.py
python3 -m recon flagsearch cache/game98.json --limit 3
```

On a new study the command measures the three rows below. Repetition starts
the next three outstanding combinations, up to the declared bound of 16.
All rows use `-fno-pic -fno-omit-frame-pointer -fno-strict-aliasing -march=i686`
and `-DDEDICATED=1`.

| Experiment | Additional options | Exact addresses | Exact code bytes |
| --- | --- | ---: | ---: |
| 1 | `-fno-exceptions -O2` | 12/12 | 1,600/1,600 |
| 2 | `-fno-exceptions -O3` | 1/12 | 45/1,600 |
| 3 | `-O2` | 11/12 | 969/1,600 |

With exceptions enabled the 631-byte collision destructor differs. At
setting 1 the constructor has four independently identified references to
versioned external storage. Two camera references point to original objects
`33:1755` and `33:1753` within a 124-byte BSS contribution with 31 local
objects. The [matcher](match.md) requires unit evidence for this storage.
The measured study digest is
`1479f8549529a238b434122a4828ccdb4e27bbcd32a6be0909a727115a9c3136`.

Only setting 1 of the three measured combinations passes the game gate.
Thirteen settings in this particular grid remain unmeasured. The
[larger discovery study](dice.md) independently varies aliasing and CPU choices. Both units are incomplete in the [header audit](headers.md).
The independent [library requirement](tinyxml.md) is unsatisfied.
The profile remains measured. No production profile was published.

## Search bounds

A combination selects one option list per axis. Axes are sorted by name,
the last varies fastest, and combinations are numbered from `"1"`.
An empty `axes` object has one combination. The product is limited to 65,536.
`--limit` bounds **new combinations per invocation**, including compilation
failures. Each builds all declared translation units. Interrupted combinations
can reuse completed objects. The build cache scans dependencies even on a hit.
Several combinations may satisfy the same evidence.

## Preparing the inputs

1. Configure the original folder and install the pinned kit as described in
   [toolchains.md](toolchains.md). Run `python3 -m recon symbols` for the
   configured originals. Use `table:index` for file records and
   `symbol_table:symbol_index` for functions. Read the latter pair from
   `match.ELF.read(path).symtab` using the symbol's `table` and `index`.
   The exported symbol CSV omits those two fields. Record
   the SHA-256 of the original in `program_sha256`.
2. Identify an embedded component from its linked file records, symbols and
   upstream history. Record the complete linked file list and eligible
   function count **before** varying flags. Review upstream provenance,
   patches, headers, assumptions and the classification of every probe.
   A name match alone cannot establish a version. Mark unproved identity
   `uncertain` and an incomplete survey `subset`.
3. Put the complete translation units, local headers and applied patch files
   under the project root. Map paths to SHA-256 digests in `pins`. Map
   file records to pinned paths in `units`. Only pinned copies are mounted
   at `/checkout` alongside the kit. The compiler sees the exact argument
   `/checkout/` followed by that path. The file basename must match the file
   record. A different historical path remains an uncertainty. Keep the
   calibration snapshots separate from mutable reconstruction files. An edit
   to a pinned input invalidates profiles that depend on it.
4. Fill the include directories `includes`, the macro array `macros` (for
   example `["NDEBUG","FEATURE=1"]`) and fixed `options`. The driver comes
   from the kit's `expect.toml`. The installed driver digest, its live
   version, and compiler stamps in both the original and the compiled
   objects are checked. A stamp in the original establishes presence
   only. It cannot assign the driver to a particular file. Only options in
   `recon/calibration.py` are accepted. The engine appends the selected flags,
   macro definitions and include paths. Unsupported flag combinations on an
   old driver yield recorded compilation failures.

These illustrative fields use invented indices. Replace them with the file
inventory, reviewed evidence and real hashes.

```json
{
  "pins": {
    "third_party/example/codec.cpp": "<sha256>",
    "third_party/example/types.h": "<sha256>",
    "third_party/example/changes.patch": "<sha256>",
    "probes/logic.cpp": "<sha256>"
  },
  "units": {"8:2": "third_party/example/codec.cpp", "8:91": "probes/logic.cpp"},
  "library": {
    "name": "example",
    "version": "<release or revision>",
    "identity": "uncertain",
    "coverage": "subset",
    "evidence": "<version evidence and linked-file inventory basis>",
    "assumptions": "<build assumptions, patch order and source differences>",
    "patches": ["third_party/example/changes.patch"],
    "files": ["codec.cpp"],
    "functions": 40,
    "explanations": {"8:17": "<specific cause of a remaining difference>"}
  },
  "probes": [
    {"symbol": "8:98", "unit": "8:91", "kind": "call", "evidence": "<call and ownership evidence>"}
  ]
}
```

The patch list documents changes already applied to the pinned sources.
Use an empty list for an unmodified component. To hold independently measured
library flags fixed while searching game settings, add a `settings` object
inside `library` with its own `options`, `macros` and `includes`. Otherwise
the component tests each combination too. Library-only and probe-only
searches supply partial evidence. An optional top-level
`"override": {"unit":"8:91","source":"src/logic.cpp","evidence":"<basis>"}`
limits a profile to that unit and source. Validation then also requires a
probe in that unit.

## What the two gates count

* The library denominator comes from the original. Every occurrence of a
  declared file record participates. All sized functions assigned to those
  files by the independent layout analysis are eligible, including weak
  emissions. Ambiguous candidates touching the library remain visible and
  prevent validation. A reviewed, predeclared `library.assignments` map
  can place an unresolved symbol using an entry such as
  `"8:33": {"unit":"8:2","evidence":"<ownership evidence>"}`.
  It cannot contradict established ownership. Zero sizes are listed as
  ineligible. Sized aliases of one address count once and require an
  exact check of every alias. Byte coverage uses unions of address intervals.
  Missing definitions never shrink the denominator.
* The library passes with confirmed upstream identity, whole coverage, every
  declared file built, the expected eligible count, at least 95% exact and
  an explicit reason for every remaining ordinary difference. Unsupported,
  ambiguous and unresolved checks cannot be excused by giving a reason.
  Changes to explanations start a new study. Reviewers must verify that the
  inventory covers the component and that each explanation holds.
* Game probes require twelve distinct eligible functions, all exact under
  one combination. Use complete translation units. Include an `accessor`, a
  `call`, a `float` operation, a `loop` or `container`, and for C++ both a
  `constructor` and a `destructor`. At least one call probe must exercise a
  verified `R_386_PC32` field and one probe must exceed the project's
  16-byte trivial-function range. A probe cannot also count as
  library evidence. Labels and source context require review. Only the
  independent function judge establishes equality, including relocation
  targets.

## Evidence and limitations

The summary points to `state/calibration/<digest>/inputs.json`. This records
the manifest, frozen corpus, kit image and root filesystem, driver, lock,
expectations, judge and build logic hashes. Each numbered JSON result records
resolved flags, dependencies, object hashes, up to 16 KiB of diagnostics per
failed compilation, both gates and the individual judge reports. Results are
saved atomically. No experiment updates a progress ledger. Preserve the
declaration and inputs to reproduce measurements after state deletion.

An unmeasured combination is a **candidate**. A successful comparison yields
a **measured** profile. Version 1 requires both passing gates for **validated**
status. Version 2 requires the twelve original game probes and the complete
held-out sample to match in the selected game scope. Missing
inputs or failed compilation are **blocked**. Production selection verifies
the scope and fingerprints and reruns the selected comparison through the
cache. Explicit pilots can select a candidate or measured profile. Changes
to any source, header, original, compiler or judge invalidate old authority.

Shared objects including the ia32 interpreter and AI library require PIC
comparison. The judge refuses GOT, PLT and related PIC relocations.
The [Windows function matcher](windows-match.md) requires original procedure
records for exact results. The Windows calibration corpus still lacks
verified original identities and unit assignments. Neither scope can be
validated here. The candidate template intentionally
supplies no guessed upstream version or probe identities.
