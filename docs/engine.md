# Reconstruction engine

Requires a POSIX host, Python 3.11 or newer, the standard library and Git. Commands work with
`python3 -m recon` or `./recon.sh`. Use `--root FOLDER` before or after the command
to select the folder containing `recon.toml`. Relative paths, including input file
arguments, resolve there. `recon.local.toml` overlays the main configuration
recursively; machine paths belong only in that ignored file.

| Command | Result |
| --- | --- |
| `config` | Merged configuration as sorted JSON; invalid values name their key. |
| `setup --only originals [--name GROUP] [--offline] [--check]` | [Prepare or verify original programs](#setting-up-original-programs) before analysis. |
| `setup --only toolchains [--name NAME] [--resolve]` | Pinned scratch images; see `docs/toolchains.md`. |
| `toolchain run [--work FOLDER] NAME -- COMMAND…` | Offline compiler command with the work folder and caller UID/GID. |
| `toolchain prove NAME` | Measured identity and compiler-owned-code report, intended for commit. |
| `setup --only ref [--update]` | Detached worktree at `reference.commit`; changing an existing pin requires `--update` and a clean reference. |
| `extract NAME [--list] [--all] [--out DIR] [--check] [--write-lock]` | Extract or verify programs from the [patch](#original-programs-from-the-patch-file) or [editor installer](#editor-installer). |
| `ref SYMBOL_OR_ADDRESS [--program NAME]` | Unverified file hints and uniquely located definitions. |
| `identify FILE [--json] [--units]` | ELF or PE metadata, input size and SHA-256; never executes the input. |
| `identify --program NAME [--json]` | Same metadata, saved deterministically to `targets/NAME/identify.json`. |
| `inventory [--json] [--update] [--remove-missing]` | Check originals against `targets/inventory.csv`; only `--update` replaces the reference. Report includes library differences and source-evidence review files. |
| `workitems [--json] [--packet-sizes]` | Disposable clone/shared-name groups, difficulty summaries and optional packet-size distributions. |
| `disasm PROGRAM [--function NAME]... [--report]` | Cached kit disassembly, per-function extent self-check and difficulty tables for ELF ia-32. |
| `symbols [--json]` | ELF function and file-scope lists, with coverage summary, for configured programs with symbol tables. |
| `retail bf2-w32ded [--check-hints]` | [Locate provisional methods](retail.md) from original calls, virtual tables and pinned declarations. Compare earlier locations only after discovery. |
| `describe PROGRAM` | Refresh the file records in `targets/PROGRAM/build.json` while preserving source mappings. |
| `build PROGRAM [--unit TABLE:INDEX]...` | Compile selected mapped units with their configured option sets. |
| `progress [--check]` | Render or check the public [reconstruction dashboards](progress.md) offline, including [known file scopes, estimates and unknown unit totals](progress.md#translation-units). |
| `progress --measure PROGRAM [--manifest FILE] [--check]` | Recompute source coverage and translation unit verdicts for one binary with the independent matcher. |
| `progress --image PROGRAM FILE [--check]` | Compare a rebuilt linked file with the original at identical byte offsets. |
| `flagsearch PROFILE --limit N` | Measure up to N new [calibration](calibration.md) combinations. [Game studies](dice.md) count the held-out evaluation as one additional measurement. |
| `types catalog PROGRAM` | Index the pinned reference headers, literal includes and linked ia32 class tables [without compiling](types.md#mechanical-header-trials). |
| `types batch PLAN --limit N [--retry-blocked]` | Generate and compare [isolated C++98 header variants](types.md#mechanical-header-trials) against a fixed study. |
| `seed PLAN --trials N --functions N [--headers N]` | [Draft headers and compare indexed method bodies](seed.md) against the original in isolation. |
| `types inspect PROGRAM TABLE` | Read a linked ia32 vtable, signatures and [layout evidence](types.md#inspect-one-class). |
| `types audit PLAN` | Compare the pinned inputs and save a [type ledger](types.md#persistent-type-evidence) even for a partial class. |
| `types propose PLAN` | Generate an isolated C++98 class and implementation from a pinned study. |
| `types check PLAN [--site SITE]` | Rebuild all pinned units, compare type and function evidence and optionally test one [named virtual call](types.md#replace-one-reviewed-call). |
| `worker check [MODEL]` | Resolve local configuration and command availability without sending requests. |
| `worker solve TASK [--pilot] [--both]` | Run or resume the [single-function comparison loop](loop.md). |
| `worker header REQUEST` | Compare and publish a [reviewed header](headers.md) under the run lock. |
| `worker trial --tier TIER [--real-packets]` | Exercise an adapter with a synthetic verdict. This can contact a model. |
| `worker run --tier TIER --model MODEL --job FOLDER` | Resume an assigned job. See [workers.md](workers.md). |
| `run` | Ordered stages, gate handling, then the subprocess job pool. |
| `status [--json]` | Stage state, queue counts, parked reasons, resolved routes, pauses, usage and spending. |

The implemented stages are `reference` (a gate), `identify`, `inventory`, `symbols`, `workitems`, and
`prove-toolchains` (a gate for proofs 1 and 2). `analyse`, `find-options`,
`skeleton`, `match`, and `link` report their missing components and fail.
Analysis still precedes toolchain proofs in `run`. Use the direct commands for
[kit setup and proofs](toolchains.md), [calibration](calibration.md) and
[one measured task](loop.md). The task command uses an independent unit
comparison with chat or command workers. The operator supplies a mapped source,
a symbol and a profile. Automatic project-wide discovery and integration remain
outside this command.

The [three-unit pilot](three-units.md) compares an isolated source tree on
Linux and checks the same inputs with the Windows compiler. It runs without
worker dispatch and keeps its results separate from production.

The reference index reads the server ledger, client bodies, renderer attribution
and other `docs/tracks/*/ledger.csv` tables. Table rows and renderer probable-file
hints are all unverified. A function is counted once per program/address even
when several tables or source places name it. Source locations require a unique
qualified-name match or a distinguishable overload. Unsupported syntax, missing
source and ambiguity leave a file-only hint. No hint changes reconstruction source.

ELF function counts include defined symbols, including zero-sized functions and
aliases; `unique_sized_function_addresses` is the count after excluding both.
`code_bytes` sums symbol sizes; `unique_code_bytes` unions their address ranges.
ET_DYN identifies a relocatable image, without proving per-object compiler flags.
Section-less inputs report absent section symbols rather than inventing names;
needed libraries can also be read through a PT_DYNAMIC segment.

`--units` emits ordered compiler strings, STT_FILE scopes and local-function
ranges, with compiler assignments unset. It is evidence, not a recovered unit
list. Global/weak symbols have no file ownership in this table. Root DWARF DIEs
(version 2–4) provide direct producer/name evidence when present; unsupported
DWARF metadata is reported in `debug_unit_error`. Neither string counts nor order
establishes the missing compiler-to-file mapping.

`run.workers`, `run.lease_seconds`, `run.max_attempts` and
`run.gates` control execution. Worker crashes and other abnormal exits count as
failed attempts; only workers
ended by the coordinator are exempt. Status output tolerates terminal hangup
and closed pipes. A newly finished gate with `gates="stop"` ends
cleanly; its next unchanged run skips it and continues. `gates="continue"` walks
through. `identify`, `inventory` and `symbols` outputs are reviewable tree files: their generated changes
are reported as `to be committed` (inventory only on `--update`). The generated-output journal records hashes
so unchanged outputs do not block the next run; a subsequent foreign edit does.

## Setting up original programs

Run setup before analysis or a reconstruction supervisor. Configuration reads,
ordinary runs and worker jobs never fetch original media. Setup checks each
program's file size and SHA-256 against the [inventory](../targets/inventory.csv)
or the [editor file list](../targets/sources/editor.lock). It leaves match
results unchanged.

Merge the relevant settings from [the local example](../recon.local.example.toml)
into the ignored `recon.local.toml`. For a patched installation, set the
paths below to your local inputs. On macOS
the Windows folder can be omitted when a matching installation already
exists under the setup application's GameData folder.

```toml
[media]
bf2_install = "inputs/game-1.50"

[sources.editor]
path = "inputs/BF2_EditorSetup_v1.3.exe"
```

```sh
python3 -m recon setup --only originals
python3 -m recon setup --only originals --check
```

Use `--name linux`, `--name windows` or `--name editor` to select one group.
The default attempts each independently. A missing or changed required input
returns a nonzero exit status. Repeating the command keeps verified files.
`--check` verifies the installed files without writes, media access or
network requests and can run while workers are active. `--offline` permits
local extraction and skips downloading. Keep all supplied originals, caches
and installers out of version control.

| Group | Setup inputs and outputs |
| --- | --- |
| Linux | The pinned 1.5.3153.0 dedicated server archive supplies three files each in `cache/originals/ia32` and `cache/originals/amd64`. Setup checks the nested archives without running the installer. |
| Windows | The 19 reconstruction targets and two calibration files are required. Setup copies matching files to `cache/originals/windows`. The other 41 inventory entries are optional supporting libraries that can vary by edition. |
| Editor | The local 1.3 installer supplies 56 programs, tools and reference images under `cache/originals/editor`. The editor inventory contains 20 targets. |

The Linux group can download its pinned archive over HTTPS once to
`cache/downloads/linux-dedicated.tgz`. To supply it locally, set
`[original_setup.linux]` with `path = "inputs/bf2-linuxded-1.5.3153.0-installer.tgz"`.
An explicit file must match the same size and SHA-256 as the download.
Existing folders in `[originals]` take precedence over the managed cache.
An external folder is read-only and must contain the required files. To import files from
a Windows installation, use `media.bf2_install` and leave `originals.windows` empty.

### Minimum Windows inputs

An installed game folder containing the 21 final files is sufficient.
Standard, Deluxe and Complete share the required hashes. No expansion or DVD
is needed for this route. Setup reports optional library differences separately.

If you already have the 1.50 patch executable, configure `sources.patch150.path`
and run `python3 -m recon extract patch150` first. Its output supplies 16 targets.
Point `media.bf2_install` at a directory with the remaining five **final** files,
then run `python3 -m recon setup --only originals --name windows`.

| Source of final bytes | Files |
| --- | --- |
| Unchanged base game | `BF2VoiceSetup.exe`, `FireWallDLL.dll`, `zlib122.dll` |
| Updated by the 1.41 patch | `BF2ServerLauncher.exe`, `dice_py.dll` |

The earlier disc versions of the two updated files do not satisfy the pins.
Keep those versions available when applying the 1.41 patch.

### Windows from original media

Leave `media.bf2_install` empty. Supply an ISO or disc directory, plus the
official 1.41 and 1.50 patches. Complete Edition includes 1.41 on disc, so
leave `patch141` empty for that edition. For a base-only installation on
Deluxe or Complete, set `special_forces = false` under `[original_setup.windows]`.

```toml
[media]
bf2_disc = "inputs/game.iso"

[sources.patch150]
path = "inputs/patch-1.50.exe"

[original_setup.windows]
patch141 = "inputs/patch-1.41.exe"
```

Run `python3 -m recon setup --only originals --name windows`. When files are
missing, setup builds the command-line tool and disc reader from
[a pinned revision of openbf2-setup](https://github.com/kr4uzi/openbf2-setup/tree/d6a1fec50ea70626fa8f19d0b01841c908f67d10).
The build requires CMake 3.24 or later, Make, a C++23 compiler, zlib development
files and Rust with Cargo supporting edition 2024. A patched folder needs none
of these tools.

The source archive and six dependencies pinned by its Cargo lockfile are
verified with SHA-256 and kept in `cache/downloads/`. The native build runs
offline in temporary storage. For a disconnected build, copy the seven
`openbf2-setup-*` archives into that directory and use `--offline`.

The disc reader selects the matching manifest from that same revision.
Setup checks its SHA-256 and verifies the disc cabinets and both official
patches. Allow space under `cache/` for a full temporary installation.
Setup checks the receipt against the edition, patches and manifest, then
verifies the same programs as for a patched folder. It discards the build
and temporary installation. No game or patch executable runs.

To use a trusted local build instead, set both `command` and `manifest` under
`[original_setup.windows]` to the paths of the `bf2_setup` executable and its
edition-specific content manifest. This override skips the setup downloads
and build and requires both patch paths.

## Original programs from the patch file

Set `[sources.patch150].path` in `recon.local.toml` to the official 1.41 → 1.50
patch executable, then run `python3 -m recon extract patch150`. It checks the
pinned size and streamed SHA-256 and extracts 34 `*.exe`/`*.dll` destinations
under `cache/originals/patch150`. A receipt in `state/extract/` remembers the hash
by path, size, timestamps and file identity. `--out DIR` overrides the output;
`--all` extracts all installable destinations regardless of the filename filter.
No installer or extracted program is executed.

`--list` prints destination, size, MD5, groups and storage kind, checking the
source size without hashing payloads. `--list --all` lists all 381 descriptors,
including invalid entries and installer self-references. The PE overlay contains
name/path/version/decimal-size records with bounded file bodies. These hold a
cabinet header and two volumes: descriptors name the groups, offsets, sizes,
MD5 values and earlier-file links; payloads are stored bytes or length-prefixed
raw-deflate blocks. Group destinations and later-descriptor precedence follow
the setup policy. Differing orphan candidates have no group precedence and fail
with their descriptor numbers and groups.

Each file becomes visible by atomic rename after size and MD5 verification;
verified existing files are kept on resume. The sorted destination/size/SHA-256
rows in `targets/sources/patch150.lock` pin the completed output. Extraction
fails on missing, extra-selected or differing lock rows. `--write-lock` writes
the lock after successful extraction; `--check` verifies output without needing
the patch. Unselected files are ignored unless named by the lock or `--all`.
Malformed bounds, groups, links, storage, hashes and unsafe paths stop extraction.
Absolute paths, parent or empty components, drive letters, NULs, ambiguous
Windows names and symlinks in output paths or ancestors are refused. The source
cannot lie inside the output folder.

When `[originals].windows` is empty, program lookup and inventory prefer the
managed Windows cache and fall back to the patch output. The patch does not supply the
configured `BF2ServerLauncher.exe`, `BF2VoiceSetup.exe`, `FireWallDLL.dll`,
`dice_py.dll` or `zlib122.dll`; those need another original source.

## Editor installer

Set `[sources.editor].path` in `recon.local.toml` to the version 1.3 installer.
Run `python3 -m recon extract editor` to populate `cache/originals/editor/`.
The extractor checks the pinned installer and verifies the 56 selected EXE
and DLL files against [editor.lock](../targets/sources/editor.lock). A repeat
run keeps verified files and restores missing or damaged files. Use
`python3 -m recon extract editor --check` to check the cache without the installer.

| Cabinet group | Cache folder | Selected files |
| --- | --- | ---: |
| `Editor Root` | Cache root, including `BF2Editor.exe` and the `_r` builds | 29 |
| `BF2Editor` | `BF2Editor/`, including `Plugin/` | 11 |
| `Maya` | `Maya/` | 4 |
| `Navmesh` | `Navmesh/` | 12 |

The cache preserves paths within each group. Installer support files stay
out of the export. Unknown groups and ambiguous destinations stop extraction.
`--list` prints the selected paths. `--list --all` shows all 911 descriptors.
`--all` exports 872 files and still checks the program lock. To pin and
verify a full export separately, use `--all --write-lock` and `--all --check`.
These use `targets/sources/editor.all.lock`.

Step 7 registers 20 independent reconstruction targets from this cache.
The host is `bf2-editor` (`BF2Editor.exe`). Eight root DLLs supply editor
services, `BF2Editor/P4Wrapper.dll` exports the editor source-control wrapper,
and all ten DLLs under `BF2Editor/Plugin/` export `LoadPlugin` and
`UnloadPlugin`. Their
[individual reports](progress/README.md#windows-ia-32-editor) list the program
ids and extraction paths. Each needs its own comparison, even when code is
shared with a retail binary.

The 13 `_r` files are excluded from reconstruction counts, including
`dice_py_r.dll`, which both `EditorEngine.dll` and `SinglePlayerEditor.dll`
import. The
[editor report](editor-units.md#reproduction) populates the cache on demand
and pairs 11 of those files with retail programs. Bundled tools and support
libraries outside the 20 registered paths stay outside the editor target set.
Extraction uses the same run lock as reconstruction and never runs the installer.

## Original-file inventory

Stage order is `identify → inventory → symbols → workitems → analyse`. Direct commands need
no containers. Set original-folder paths only in `recon.local.toml`.
The `editor` root uses the configured extraction output. Inventory visits only
its registered relative paths and checks each against `editor.lock` before
applying the Windows PE compiler rule. A missing extraction folder leaves
the checked editor rows intact and reports `editor` as unchecked. An incomplete
or damaged extraction fails. Run `python3 -m recon extract editor` to restore
it before identifying an editor program or running an all-program stage.

Inventory scans the configured `linux_ia32`, `linux_amd64` and `windows` roots
one folder deep. Subdirectories, symbolic links and non-regular files are skipped. Files
ending in `.con`, `.dat`, `.txt` or `.profile`, and profile files named
`profile`, `.profile`, `.bash_profile` or `.zprofile`, are excluded before opening;
they are not program inputs. Other regular files are probed for ELF or MZ signatures regardless of name
or extension. Non-program files contribute no rows. Invalid ELF or PE metadata fails the stage. An MZ file without a PE signature
is retained as `other-mz` (including DOS, NE and LE files); rules classify it.
Unreadable files still fail. A filename that cannot be encoded as UTF-8 produces
a one-line error containing the root and escaped filename. Originals are never executed.
New binary reads use a held regular-file descriptor, refuse links and changing sizes,
and cap input at 512 MiB. ELF and PE tables use the existing bounded readers.

`[[inventory.rules]]` entries under `[inventory]` run in declared order; the first
matching rule supplies `class` and the mandatory nonempty `reason`. Supported
classes are `reconstruct`, `calibration` and `library`. All predicates on a rule
must pass; omitted predicates impose no restriction:

| Key | Predicate |
| --- | --- |
| `roots`, `names` | Nonempty lists of root keys or plain filenames. Names use Unicode `casefold()` on `case_insensitive_roots`, exact matching elsewhere. |
| `format`, `bits`, `linker_version` | Exact `ELF`, `PE` or `other-mz` format, 32/64 bits, or linker version string. |
| `compiler_stamps` | ELF only: exact stamp strings whose counts are added. |
| `tool_id`, `build` or `tool_pairs` | PE only: one scalar pair, or a nonempty array of `{tool_id, build}` pairs. Counts of matching records are added; repeated pairs do not double-count a record. |
| `min_count` | Minimum evidence count, at least 1; defaults to 1 when evidence is declared. |
| `min_fraction` | Minimum share in (0, 1], default unrestricted. ELF divides by all compiler stamps; PE divides by all compiler-produced C and C++ object records across every configured product and build. |
| `min_code_sections` | Minimum number of nonempty code sections, default 0. |

Count and fraction predicates require compiler evidence. Unknown keys, conflicting
evidence kinds and invalid values are refused. A name-only rule can force any
supported class, with the person's decision recorded as its reason; place it before
broader evidence rules. No filename-to-class mapping lives in code.

`[inventory] case_insensitive_roots = ["windows"]` also controls configured
program lookup. Case-folded duplicate names in one rule are refused at load;
duplicate configured filenames on such a root are refused too. Two regular files
in a declared root with case-folded equal names fail inventory, rather than making
classification depend on directory order.

`[inventory.pe_tools.PRODUCT]` declares lists of numeric ids for `c`, `cpp`,
`assembler`, `linker`, `resource`, `import` and `export`. Each id belongs to one
product and kind. C/C++ counts use the union of `c` and `cpp` ids across products;
unknown ids remain in `compiler_evidence` and contribute no C/C++ objects.
The supplied configuration declares the older compiler and 2002, 2003, 2005 and
2008 products, including their declared compiler variants. The tool labels of the
identity reader are descriptive only and do not determine these counts.

The supplied name rules classify interpreter and compression calibration files,
vendor runtimes and the disc renderer before source-evidence rules. Both ELF
reconstruction rules retain the 0.51 stamp threshold: the main stamp must be the
majority of all recorded stamps. The PE rule retains 0.51 but uses all declared C/C++ producer ids 95–104, build 3077, in its numerator, with linker 7.10, 32 bits and a code section
required. C-heavy source programs therefore retain their classification while
foreign compiler products contribute to the denominator. These thresholds classify
files; they do not prove ownership of individual objects.

`targets/inventory.csv` is UTF-8 CSV with a header, LF endings and rows sorted by
root key then filename; declared case-insensitive roots sort by case-folded
filename with exact filename as the tie breaker. Columns are `root`, `file`, `size`, `sha256`, `format`,
`bits`, `kind`, `linker_version`, `link_time`, `compiler_evidence`, `code_sections`,
`code_section_bytes`, `c_cpp_objects`, `resource_only`, `class`, `reason`.
`compiler_evidence` is compact JSON: a stamp-to-count object for ELF, or a sorted
array of `{tool_id, build, count}` for PE. PE duplicate records are combined.
ELF kind distinguishes shared objects from executables, including executables
with an interpreter; PE kind uses the DLL flag. PE code metrics use section code
flags and declared virtual sizes. `c_cpp_objects` counts every declared C/C++ id.
`resource_only` is true only when no nonempty code section exists, regardless of
compiler records. `link_time` is the PE header timestamp in UTC
`YYYY-MM-DD HH:MM:SS`, including zero as the Unix epoch. PE-only fields are empty
on ELF and `other-mz` rows; format-specific metadata unavailable on `other-mz` is
empty as well. Size and SHA-256 cover the entire original file.

No matching rule yields `unclassified`, with the file listed in the stage failure.
A `library` row with any positive record matching a declared `reconstruct`
producer pair is a review problem unless its winning rule names the file explicitly.
This applies even when another source predicate, such as the linker version or
fraction, does not match. `library_with_source_evidence` lists every such file in
the command result and stage output; it fails the stage. Add a named rule with a
reason after reviewing the evidence. The catch-all library rule remains in place.
Every configured program must be present as `reconstruct` or `calibration`.
Reconstruction rows without configured programs fail the check.

The existing `targets/inventory.csv` is the checked reference. Default inventory
commands and the stage never rewrite it. Missing, extra or differing `reconstruct`
and `calibration` rows fail; each differing file and its changed columns are
reported in `reference_differences`. All columns are compared, including exact
filename spelling (case-folded keys pair rows on declared roots). Library changes,
additions and removals are `library_differences` notes; any class change fails.
`recon inventory --update` explicitly publishes a new reference through
`journal.generated`, provided classification and program checks pass. It can
accept intended reference differences but cannot override a source-evidence review
problem. A missing reference is reported by the command; `--update` creates it.
The stage fails with that instruction until the reference exists.

`--json` returns counts, unconfigured reconstruction files, reference status,
reference differences, library notes, the review list and problems, even for a
classification or reference failure (exit 2). Normal output prints the same notes
and problems. `state/inventory.json` stores the full latest result, including a
failed check, and the inventory stage detail stores that result too. Parse/read
errors fail before a result can be produced. No invalid classification is written
to the reference, including with `--update`.

## ELF symbol and unit lists

`symbols` visits configured ELF programs with a static symbol table, falling back
to the dynamic table when no static table exists. Programs without either table
and PE programs are skipped. Defined STT_FUNC records are retained individually;
undefined functions are omitted. Invalid section indices, functions outside
file-backed executable sections and ranges outside their sections fail closed.
Sizes are recorded exactly, including zero. No demangling or extent inference is
performed. Only following local symbols are assigned to an STT_FILE scope;
changing symbol tables or entering nonlocal symbols ends that scope. Compiler
stamps are not assigned to files.

Names are bounded at 65,536 encoded input bytes. Symbol readers accept at most
1,000,000 symbols (ELF across all selected tables, COFF including auxiliaries).
String-table readers cache decoded names by offset and limit each decoded pool to
16 MiB. Thousands of symbols referring to one name share that string. Longer names
or excessive counts/pools fail before unbounded copying.

Each `targets/PROGRAM/` receives four generated files:

| File | Contents |
| --- | --- |
| `symbols.csv` | `address` (zero-padded hexadecimal), `size`, `binding`, `section`, `name` (mangled), `alias`, `unit`, `unit_index`, `unit_table`. Sorted by address then name, with stable tie breakers. Every symbol at a shared address is marked `alias=true`. Global, weak and unscoped local functions have empty unit fields. |
| `units.csv` | `index`, `table`, `file`, `local_functions`, `code_bytes`; one row per STT_FILE in table order, including empty scopes. Index is the zero-based symbol-table index. Bytes sum sizes of the scoped local functions, including aliases. |
| `symbols.json` | Input SHA-256, bit width, symbol source, counts by binding, total, zero sizes, distinct addresses, aliases, summed sizes, union coverage, file records, functions with/without units, every overlap pair with row indices and addresses, every unexplained gap, count/byte totals by gap class, and `padding_gap_sizes` (size-to-count histogram). No per-padding-gap list is stored in JSON. |
| `gaps.csv` | Every gap: `section`, `start`, `end`, `size`, `class` (`padding` or `unexplained`); addresses are decimal integers. |

Coverage unions nonzero ranges separately within each executable section. Every
pair of intersecting nonzero ranges is listed, including aliases; touching ranges
are not overlaps; zero-sized
records have no covered range. Excessive overlap output (over 1,000,000 pairs)
fails rather than truncating the list. Gaps include leading and trailing section
bytes and whole uncovered executable sections. On the supported x86 architectures,
only complete filler encodings, optionally ending in all-zero bytes, count as
padding. ia-32 retains its NOP, LEA, MOV and short-jump-over-NOP table. x86-64
accepts `90`, up to four `66` prefixes followed by `90`, and valid `0f 1f` forms
(up to the 15-byte instruction limit); it rejects the ia-32 LEA/MOV/jump fillers.
Mixed gaps containing any other byte are unexplained. Other
architectures accept only all-zero gaps as padding. The summary never hides gaps
by extending a zero-sized function. CSV files are UTF-8 with LF endings; JSON is
sorted and indented with no timestamps or machine paths.

Symbol publication uses `journal.generated`, so foreign edits are refused and
pending generated files remain reviewable. Existing `targets/PROGRAM/symbols.*`
files, plus `units.csv` and `gaps.csv`, for an unconfigured program, a PE program or an ELF program without a symbol
table are reported as stale problems by both the direct command and stage. They
are never silently deleted. All four outputs must exist for symbols to skip.

`run` fingerprints original content, program mappings, inventory settings and a
module `LOGIC_VERSION` for each of identify, inventory and symbols. Raise that constant when
stage logic changes. A skip also requires every declared output's recorded SHA-256
to equal its current on-disk contents. Hashes are recorded only after successful
completion in `state/recon.db`; older records without hashes rerun. Inventory
tracks its reference and `state/inventory.json`; symbols tracks all four files per
selected program; identify tracks each `identify.json`. Direct commands invalidate
the corresponding successful stage and its hashes before publishing outputs, so
they cannot leave a stale successful skip. Inventory reference edits consequently
force a new comparison. Missing outputs cannot skip either.

On the machine holding the originals, run:

```
python3 -m recon inventory --update --json
python3 -m recon inventory --json
python3 -m recon symbols --json
```

Review an updated inventory before accepting it. A good check exits 0 with no
unclassified rows, review problems, reference failures or program disagreements;
its unconfigured reconstruction list must be empty.
A good symbol report exits 0 and agrees with each committed `identify.json` on
binding counts, total functions, zero sizes, summed sizes and unique code bytes.
The committed identities contain 48,734 function symbols for `bf2-linux-ia32` and
12,170 for `aidll-linux-ia32`; the smaller plan figures count distinct addresses
of nonzero-sized symbols. Both measures remain explicit. The calibration input
currently has no committed identity report to compare; generate its identity on
the machine with originals. Review all overlap and unexplained-gap lists.
Toolchain proofs still require the container host; see `docs/toolchains.md`.

## State and recovery

`state/recon.db` uses WAL, full synchronization and foreign keys. Its tables are:

| Table | Contents |
| --- | --- |
| `stages` | Name, declared input hash, running/done/failed state, start/end times, short detail. |
| `jobs` | Kind/key identity, todo/leased/done/parked state, tier, attempts, priority, payload, holder, expiry, fencing token, result JSON, parked reason. |
| `dependencies` | Job-to-prerequisite edges; only done prerequisites permit a lease. |
| `attempts` | Append-only completed attempts: job, tier, number, token, result JSON, cost JSON, acceptance and completion time. A unique partial index permits one acceptance per job. |
| `reference_entries` | Program, address, symbol, reference file, optional line range and table provenance. |

`results/` is versioned, never ignored. `results/queue/*.json` stores immutable
job definitions; `results/attempts/*.json` stores immutable attempt receipts.
Commit both with reviewed results. The engine reports these files as
`to be committed` and never commits automatically. Pending results remain in the
working tree until review; discarding uncommitted files discards pending work.
Committed files alone reproduce accepted results, failure counts and costs,
without `state/`, `cache/` or a separate receipt backup. Enqueue prerequisites
before their dependents.

The state rebuilds from definitions and receipts, validating missing dependencies
and cycles. Stage outputs remain in the tree; the reference index rebuilds from
its tables. No result exists only in SQLite.

A result is fenced by its lease token and holder, and accepted in one SQLite
transaction. Ownership and Git checks occur before taking the database write
lock; the lease
is checked again inside the transaction. Before the transaction commits, its
receipt is atomically replaced, fsynced, and its directory fsynced. If the process dies between receipt and SQL
commit, startup replays that receipt. Duplicate or fenced results cannot be
accepted. A late result is accepted when its token and holder still match, even
if its wall-clock expiry has passed. Recovery or a new lease fences the old
token. `jobs.attempts` counts completed failure results only; a successful result,
released lease, coordinator-killed worker or recovered lease consumes no failure
allowance. Every other abnormal worker exit, including a signal, consumes one
failure allowance and eventually parks the job.
Receipt `number` orders all completed results, including success. Existing
disposable databases normalize the former lease counts from their receipt log.
Completed receipts retain results and costs; an abnormal exit records its exit
status without inventing a cost. A coordinator-ended execution has no receipt.
Executors may execute more than once and
must leave source integration to the coordinator.

Each holder includes hostname, PID and the process's recorded coordinator-start
time. A kernel file lock in `state/holders/` proves a local holder's lifetime;
PID reuse cannot revive the old identity. Remote holders recover on expiry.
The coordinator heartbeats active leases and periodically recovers dead/expired
ones. An exclusive `state/run.lock` serializes tree recovery and coordinators.
Status can read the WAL while a run holds the lock. State storage requires local
filesystem semantics suitable for SQLite and locks.

First SIGINT, SIGTERM or SIGHUP stops dispatch and drains running executors or
the current stage; the second signal ends them. Stages run in separate process
groups with fresh database connections, so a blocking stage action can be killed.
Every signal-caused coordinator exit, including a failed startup Git command,
returns 130 and releases leases. Worker process groups watch a pipe held only
by the coordinator; its death (including SIGKILL) closes the pipe and kills them.
Stage process groups have the same lifetime guard. A collected stage child is
never signalled again. Runtime containers have checkout-specific names and
kernel-lock owners; interruption removes them by name. Startup also collects
containers with dead owners and stale proof directories (see `docs/toolchains.md`).
SIGKILL leaves leases for
startup recovery, without charging an execution failure.

Before a future integrator changes protected files, call `journal.begin(root,
paths)` while holding the run lock, from a clean protected tree. It durably writes
`state/journal.json`. Make every owned edit with `journal.write(root, name, bytes)`
(or `None` for deletion); the expected hashes are recorded before each atomic
write. After the integrator commits, call `journal.committed(root)`. The engine
never commits itself. Startup validates all current and staged contents before
restoring any listed file to HEAD or removing a listed file absent from HEAD.
A post-crash edit refuses recovery with the path and preserves the journal and
all files. An interrupted atomic write allows only its recorded before/after
hashes. Legacy journals without hashes require manual recovery.

Generated stage outputs and execution records use `journal.generated` or
`generated_json`, which atomically publish files and record expected hashes in
`state/generated/<path digest>.json`, including both sides of an interrupted write.
Each publication updates only its own bounded ownership record, independent of
receipt history. Startup migrates the legacy combined manifest, prunes ownership
records for committed files, and checks staged contents in a batch using at most
three Git calls for the dirty guard, independent of file count. Outputs are
reported as `to be committed`. The dirty guard exempts only those exact working
and staged contents; edits made afterward remain protected. Generated files are
not rolled back. All other changes under `src/`, `third_party/`, `targets/`,
`results/` and `toolchains/` refuse the run and are listed. Deleting `state/`
remains safe for committed results. If it is deleted with pending uncommitted
work, ownership information disappears: the engine refuses those changes for
manual review instead of discarding them.

## Extension points

Add a `Stage(name, inputs, action, gate=False, outputs_exist=...)` to
`stages.registered()` in dependency order. `inputs(config)` returns JSON-compatible
declared inputs (hash file contents, not timestamps); `action(config, state)`
performs work and returns a short detail. `outputs_exist(config)` must validate
required durable outputs so deletion does not produce a false skip. A failed
stage is recorded and retried. Change the stage input schema when its algorithm
changes. Generated results must survive deletion of the database.

Worker manifests live in engine-owned `state/manifests/ID.json`, outside
`state/jobs/ID/`; the job's `job.json` is a disposable output copy and is never
read back. Jobs without an external manifest are refused. Validate run selections
before enqueueing: a wrong tier or model must leave no versioned definition.
Copy-write failures are one-line notes in the run record and do not mask other
errors or block resume. Commands receive a bounded job-local `work/tmp/` as
`TMPDIR`. `run.tmp_entries` defaults to 20,000 and `run.tmp_depth` to 64;
exceeding either limit fails the run like the job byte limit. Inspection and
descriptor-based cleanup are iterative and do not depend on Python's recursion
limit. Comparison snapshots live in private mode-0700 directories under
`state/compare/`, are reread along with the submission after the hook, and are
removed after use or on resume. No changed snapshot can acquire a saved verdict.
Submission uses a hard link that refuses an existing number and retries the next;
inspection ignores the temporary/final pair until the temporary is removed.
Vanished entries are skipped; other inspection errors still refuse the job.
The manifest saves each verdict with its pending attempt row. The engine then
writes the row and publishes the verdict in the job folder.
Group shutdown uses bounded waits, including up to one second for membership to
disappear after KILL, before starting the independent 0.25-second drain deadline.
A pipe still open after that deadline records an escaped job and prohibits
resume; log-write errors instead record failure and a reason. Timeout and
interruption compare only submissions already stable before group shutdown;
natural exits with no remaining group members can settle final submissions.
Usage-limit matching requires a positive command exit and a completed or failed
run without a hook or engine failure. See [workers.md](workers.md) for the submission,
interpreter, usage-limit and recovery rules.

The toolchain runner treats exceptions before yielding as unwinding too. Cleanup
notes retain the escaping exception; when a command failure was caught inside
the context, a later shutdown or container-removal failure reports both failures.

Models and tiers are configured directly; see [workers.md](workers.md) for the
HTTP and command transports, local model values, job folders and comparison protocol. The former
`run.executor` setting is refused. The queue test harness uses `testing.executor`
for invented executions; it does not call a model. Its fake implementation also
requires explicit `run --test-mode` and `testing.enabled=true`. Testing settings
are `jobs`, `sleep`, `failures`, `record`, `dependencies` and `gate`.

Run checks with `python3 -m unittest discover -s tests`. Fixtures are constructed
in temporary folders; original-dependent tests read `recon.local.toml` and visibly
skip if it is absent. Tests never execute original programs.

## Program order and inventory updates

Every reconstruction file has a `[programs.NAME]` entry with a positive integer
`step`. Programs run by ascending step, preserving configuration file order
inside a step. `status` reports `programs_by_step`. Calibration programs omit
`step` and remain available to option search. This ordering does not change the
computed order of headers or functions within a program. Stages skip unsupported
formats and absent symbol tables with their reason; no output is required for a
skipped program.

Inventory refuses any unconfigured reconstruction file. With `--update`, rows
from roots without a configured originals path remain unchanged and are reported
as `not checked here: ROOT`. Removing a reconstruction or calibration row from a
checked root requires `--remove-missing`; configured programs must still agree
with the inventory. Every accepted reference difference lists the actual file,
changed columns and old/new values in text and JSON. Problems prevent rewriting
the reference. Headers and row widths are checked before comparing CSV rows.
Case folding applies only to declared roots; a change of filename case remains
a reference difference.

Producer fractions use all declared C/C++ ids as their denominator and require
numerator ids from that set, so the fraction cannot exceed one. Source rules
include the source product's standard, whole-program and profiling variants.
Catch-all libraries with source compiler evidence require review for PE and ELF;
explicit filename library rules document deliberate exceptions.

Symbol outputs cap emitted UTF-8 name bytes at 16 MiB per program, counting every
appearance in function/unit rows and gap outputs. Overlaps count their full
serialized JSON rows, including numeric fields, field names, indentation and
separators, against that same cap. Overlap
entries identify zero-based `first_row` and `second_row` in `symbols.csv` plus
addresses and section; names and unit text are looked up through those rows.
There are at most 1,000,000 overlaps. The shared-name stress fixture has 64
symbols with 65536-byte names and 2016 overlap pairs; it must stay under 64 MiB
traced peak memory and 5 MiB serialized output. Exceeding the emitted-byte cap
fails with the program name, even when all symbols share one interned name.
The reader's separate decoded-name pool also counts UTF-8 bytes.

## Function-judge compiler check

```
./recon.sh matchcheck gcc336-i386
./recon.sh matchcheck gcc424-i386
```

`matchcheck` requires an already prepared, pinned kit and an available container
engine. It performs no downloads or setup. In an offline container it compiles
`tests/fixtures/match/{base,constant,callee,order,neighbour}.cpp` with the declared options
in [match.md](match.md), links only the base with that kit's linker, and never
executes the outputs. After container removal it reads those outputs and calls
the independent `match function --all` judge. The base must be entirely exact;
each variant must differ in precisely its intended function. Exit 0 prints
`KIT: matchcheck PASS`; a completed failing check exits 1 and prints
`KIT: matchcheck FAIL`. Unavailable inputs or execution failures exit 2.
The reviewable report is `toolchains/KIT/matchcheck.md`, separate from
`proof.md`; passing it does not replace a toolchain identity or calibration proof.

## ELF unit layout evidence

The `symbols` stage preserves local `STT_FILE` scopes as `unit_basis=record`.
For `.text` only, all file-private functions are anchors in address order.
A non-local function between neighbouring anchors of the same record is
`anchored`. Between neighbouring anchors of different records, a `bounded` split occurs only
at its single weak-to-nonweak transition, with consecutive file records in the
same order and no conflicting data order evidence for that pair. This assumes
weak functions in a unit are header copies placed after that unit's own
functions. A function declared weak by hand within a unit's own code would be
misassigned by this boundary rule. With
multiple transitions, no transition, mixed weak/nonweak aliases, reversed records or intervening anchorless
records, the gap remains ambiguous. All intervening records are listed as
candidate units. Before the first anchor and after the last, candidates include
the respective leading/trailing file records; no boundary is invented.

Weak functions remain header code (`unit` empty) and record the kept copy's
`emitted_in` and `emitted_index`. A confidence basis on a weak function describes
that emission location. Non-`.text` globals remain unassigned. Data-section
file-private objects cross-check record order; disagreements are reported and
block only the affected pair, not unrelated boundaries. No function size is
inferred and no ledger state changes.

`symbols.csv` includes `unit_basis`, JSON `unit_candidates`, `emitted_in` and
`emitted_index`. `units.csv` includes `segments`, the number of separate anchor
groups for each record in address order. `address_start` and exclusive `address_end`
are populated only for records with one segment. It also includes
counts `local/global/weak`, confidence counts `record/anchored/bounded/ambiguous`,
and code bytes for its assigned functions and emitted weak copies. An ambiguous
function counts for each candidate unit but contributes no assigned address or
code bytes. Duplicate file names are distinguished by table and record index.
`symbols.json` includes confidence totals, the anchored-unit count, kept header
copy count, records with multiple segments, and code/data record-order check
counts (`pairs`, `disagreements`, `overlaps`). A reversed neighbouring code-anchor
pair makes only its intervening functions ambiguous. Output names and candidate lists
share bounded emission budgets; excessive ambiguity refuses rather than
silently truncating the candidate set.


The derivation lives in the stand-alone `match/layout.py`; the symbol stage
imports it without changing its assignment rule. The unit judge independently
uses `match/ownership.py`: file-private extents are certain, and the object under
test claims a contiguous prefix or suffix of adjoining global gaps. Anchorless
units claim contiguous interior runs. Unclaimed entries become conditional
boundaries. `match boundaries` checks that tested units partition each gap.
Ownership of globals in gaps is settled by joint unit evidence and that boundary
check, rather than promoted to certainty by the symbol stage.

Measured with both compilers on the four-object fixture, in both link orders:
**no wrong assignment**. The linker map's contributions were confirmed against
the objects' section offsets. Counts per link order (right / wrong / undecided):

| Kit | Order | Kind | record | anchored | bounded | ambiguous |
| --- | ---: | --- | --- | --- | --- | --- |
| gcc336-i386 | 0 | functions | 13 / 0 / 0 | 12 / 0 / 0 | 1 / 0 / 0 | 0 / 0 / 5 |
| gcc336-i386 | 0 | kept weak functions | — | — | 3 / 0 / 0 | 0 / 0 / 4 |
| gcc336-i386 | 1 | functions | 13 / 0 / 0 | 12 / 0 / 0 | — | 0 / 0 / 6 |
| gcc336-i386 | 1 | kept weak functions | — | — | — | 0 / 0 / 7 |
| gcc424-i386 | 0 | functions | 13 / 0 / 0 | 11 / 0 / 0 | 2 / 0 / 0 | 0 / 0 / 5 |
| gcc424-i386 | 0 | kept weak functions | — | — | 3 / 0 / 0 | 0 / 0 / 4 |
| gcc424-i386 | 1 | functions | 13 / 0 / 0 | 11 / 0 / 0 | — | 0 / 0 / 7 |
| gcc424-i386 | 1 | kept weak functions | — | — | — | 0 / 0 / 7 |

Every `record`, `anchored` and `bounded` assignment was right. `ambiguous`
entries stay undecided at the symbol stage: globals outside the file-private
anchors, and everything next to a unit without file-private functions or
objects. Unit comparisons and joint contribution coverage settle these claims.
`recon matchcheck KIT` requires every base unit to be `complete` and the joint
`--all-units` check to be closed in both link orders. It checks missing unique
weak copies, changed data spacing and omission of the last BSS object, and writes
the results to `toolchains/KIT/matchcheck.md`.

The original ia-32 symbol-stage derivation was rerun after moving the code; all
assignment counts match the previous generated reports:

| Program | record | anchored | bounded | ambiguous | outside these bases |
| --- | ---: | ---: | ---: | ---: | ---: |
| bf2-linux-ia32 | 4,591 | 383 | 34,113 | 9,645 | 2 |
| aidll-linux-ia32 | 1,634 | 0 | 4,527 | 6,007 | 2 |
| dice-py-linux-ia32 | 2,174 | 515 | 0 | 263 | 2 |

The stand-alone derivation and the symbol stage produced the same counts. Only
program files and the local configuration were read; no original was executed.


## Source work items

`./recon.sh workitems [--json]` reads `symbols.csv` for all configured ELF targets
and their original program bytes. Missing tables trigger the symbol stage first.
The stage follows `symbols` in `recon run`; original hashes, symbol-table hashes,
program steps and size-tier configuration invalidate its saved inputs.

Within each program, nonzero-sized byte-identical bodies form clone groups with
the lowest-address representative. This is a hint: equal relative-call bytes at
different addresses can name different targets. The eventual engine must try the
representative's accepted source on every member and let comparison decide.
Zero-size symbols have unknown bodies and never establish byte clones.

Full public symbol names join across programs when unique within each program.
Local names join only when the name and file-record name agree, both names are
unique per program, and the original file record occurs once on each side.
Missing or repeated local records stay apart. Clone and shared-name relations
are combined transitively into work items; they never claim an exact match.

The disposable, ignored `targets/work-items.csv` has one row per function with
its item id and kind (`single`, `clones`, `shared`, `clones+shared`), representative
program/address/name, member count and per-program counts, summed bytes,
representative size and size tier, and lowest configured step among its members.
Functions also retain program, address, symbol name, size, linkage, file record,
clone group and clone role. Items and ids are deterministic in program-name,
address and symbol order. The item representative is the first member in that
order. Calibration-only items have an empty first step.

`targets/work-items.md` and `--json` summarize every program and the configured
first step alone: function symbols, distinct intersecting work items, members
(functions minus items), member share and summed symbol bytes. Each size tier
also has that split, classified by each function's own size; an item may intersect
more than one tier. Aliases and zero-sized function symbols count explicitly;
bytes sum symbol sizes rather than section coverage. The 20 largest clone groups
include a body hex dump when at most 16 bytes, to expose generator patterns.

Bounds are 500,000 functions overall, 64 MiB per input symbol table, 256 MiB of
function bodies and 128 MiB combined generated output. ELF inputs retain the
inventory reader's file bounds. Output is charged while encoding CSV, before
publication through generated-file ownership. These two work-item reports are
estimates, excluded from version control; comparison ledgers remain versioned.
No source reconstruction or accepted-text propagation runs in this stage.


## Target build descriptions and object cache

```
./recon.sh describe PROGRAM
./recon.sh build PROGRAM [--unit TABLE:INDEX]... [--manifest FILE]
```

`describe` creates or refreshes `targets/PROGRAM/build.json` from the program's
static file records. Version 1 JSON is sorted and indented; refreshing twice
produces identical bytes. Existing values and extra fields are preserved,
including entries absent from the program, so refresh never discards hand work.
The [comparison loop](loop.md) uses each source record's optional `bodies` map
to locate a single replacement in a compilable translation unit.
Only current program records are built. Each unit key is `TABLE:INDEX`, the same
symbol-table and record index used by the symbol stage. Repeated file names keep
separate entries. No description implies a source reconstruction or a match.

A description has `option_sets`, `defaults` and `units`:

```json
{
  "version": 1,
  "option_sets": {
    "code": {
      "kit": "gcc336-i386",
      "compiler": "g++-3.3",
      "options": ["-O2", "-fno-pic"],
      "includes": ["include"]
    }
  },
  "defaults": {"c": "", "c++": "code"},
  "units": {
    "9:12": {"name": "example.cpp", "source": "src/example.cpp", "kind": "source"}
  }
}
```

Each unit has its original `name`, a relative tree `source` (empty until source
exists) and a `kind`. C defaults apply to `.c`; other names use the C++ default.
`option_set` on a unit overrides the language default. An empty/missing option
set is unresolved; a unit with source fails with a retained diagnostic until
configured. Include folders are relative tree paths. Paths must stay within the
checkout, including symlinks. The checkout is read-only at `/checkout` in the
kit; compiler outputs go to a fresh writable `/work` directory. Compiler paths
and options describe the kit, never the host.

A `library` unit is linked as supplied. It uses the selected option set's kit and
has `input` naming an absolute object/archive path **inside the kit**, and an
optional `member` for an archive. Object inputs are read with `cat`; archive
members with `ar p`; the bytes are validated as relocatable inputs and stored
in the cache. `source` stays empty. A missing library input gives `failed`.
Archives themselves are not passed to the judge; describe one kept member per
file record. This build/judge path supports ELF ia-32 and dependency flags from
the supported C/C++ kits; other compiler dependency formats require a driver.

`build` selects all current records, or just repeated `--unit` keys. It proceeds
past each unit failure. The default manifest is
`cache/build/PROGRAM/manifest.json`; `--manifest` chooses another location.
The deterministic JSON array is ordered by numeric table/index. Each row has
unit, kind, object path, object SHA-256, status (`built`, `cached`, `failed`,
`no source`, `library`), option-set name and identity (verified kit image id,
rootfs hash and full option set). Failed compiler output is retained as
`compiler.log`; its path and diagnostic are in the manifest. Build exits 1 if
any selected unit fails, 0 otherwise; unusable descriptions/selections exit 2.

Cache lookup hashes the verified image/rootfs, command and source path. Before
each lookup, a preprocessing pass with the configured compiler and the same
options resolves the current dependencies; their compiler spellings, normalized
paths and content hashes must equal the receipt. Keeping spellings detects
symlink shadows of equal bytes that can still change `__FILE__`.
This pass runs even on cache hits, so a new
shadowing header in the source directory, beside an including header, or in an
earlier include directory invalidates the object, as does removal of a header
that shadowed another. Search order comes from the compiler, including include
paths in option flags; directory timestamps are not trusted. Compilation uses
`-MD -MF unit.d -MT unit.o` so dependencies include system headers. Escaped make
paths and continuations are decoded. Read-only kit dependencies are covered by
the image/rootfs identity; checkout dependencies are SHA-256 hashed individually.
Paths containing `..` are resolved with symlinks before checking containment;
checkout dependencies must remain inside the checkout. Times are not cache
inputs. A missing dependency, a failed preprocessing pass or a changed object
digest prevents cache reuse. Dependency hashes from preprocessing guard every
checkout input before compilation; the compile's dependency paths and hashes
must still agree afterward, or no new object or receipt is published. Kit
dependencies remain covered by the verified image/rootfs identity. The small
`compile_step` function is the single execution boundary for preprocessing,
compilation and extraction and is replaced by fake compiles in tests.

A compiler writes only to a temporary work directory. Completed objects are
atomically published, then an atomic receipt records source, dependencies and
object hash. A receipt is invalidated before replacing an existing result.
Interruption cannot publish a partly written object as complete. A missing or
corrupt receipt/object is rebuilt on the next invocation. The engine runs one
build at a time; this cache has no concurrent-run coordination.

The compiler check also uses the four-file fixture as a temporary mini target,
linked in order 0. It creates a description, builds through this cache and runs
standalone program measurements. Its compact report checks base exactness and
closure, cached digests, the ledger gate, a single changed body, absent source,
compile failure and header dependency invalidation. The gate must return 0 for
the base and 1 naming the changed function against the base CSV. No fixture or
original program is executed. Run `./recon.sh matchcheck KIT`; a pass prints
`KIT: matchcheck PASS`. Tests substitute invented object bytes at the compile
boundary and do not install or run a compiler.

## Indexed disassembly and difficulty

```
python3 -m recon disasm bf2-linux-ia32 --report
python3 -m recon disasm aidll-linux-ia32 --report
python3 -m recon disasm bf2-linux-ia32 --function MANGLED_NAME --function FUNCTION_ID
python3 -m recon workitems --packet-sizes
```

`disasm` supports linked little-endian ELF ia-32 inputs with symbols. It never executes
an original. It uses `objdump -d -z -w` from `gcc336-i386`, in an offline kit container
with the original mounted read-only. Zero blocks are disassembled explicitly. One
raw export covers all executable sections, including `.plt`; selecting a function
never launches a separate disassembler. All function, object and imported names go
through one batched kit `c++filt` call. `recon.disasm.container_call` is the replaceable
container boundary used by sample-based tests.

`cache/disasm/` keys the raw text by original SHA-256, verified kit image/rootfs
identity and disassembler argv. Demangling has its own name-input, image and argv
key. `targets/PROGRAM/disasm.json` points to a SQLite index in that cache and stores
the self-check report. `targets/PROGRAM/difficulty.csv` contains the function id,
name, address, coverage and difficulty columns. Both target files are ignored,
as are the existing work-item tables. No listing, difficulty number or packet
changes a match ledger. An unchanged input, kit and analysis version reuse the
checked index. Removing a cache database causes the next export to rebuild it
from the cached raw output. A missing database blocks measured worker dispatch
until `disasm` rebuilds it. Changed originals or symbol logic require another export.
The export record hashes `difficulty.csv`; a missing or foreign table is rewritten
from the current export instead of reused.

Each function is independently checked against its symbol-stage extent: instructions
must start at the extent start, abut without gaps or overlaps, stop at its end,
and concatenate to exactly its original bytes. `(bad)` is a failure even when its
printed bytes agree. Zero-sized symbols have an empty extent, not an inferred end.
Window headers are advisory; a window starting inside an instruction never extends
a symbol or proves coverage. `--report` prints function, exact-coverage, failure,
instruction and shared-listing counts, inferred-reference counts by kind, and the
first 20 failing names. It also counts byte-identical groups split by differing
normalized targets and lists jumps into instructions. The manifest retains every
failure. Failures return exit 2;
a complete decode returns 0. A cached report describes the check against the same
original content, not a new match decision.

Listings store offsets, raw bytes, mnemonic and operands. Internal branches use
local labels; a target inside the extent but between instruction starts carries
`(inside instruction)` instead of a label definition. Prediction suffixes such as
`je,pn` and `jne,pt` remain branches. External calls and branches name functions
and offsets; imported
calls use the `.plt` name (including slot offsets). Import names are taken from
the ELF PLT relocation table and raw PLT labels. Function listings are indexed
individually, so reading one does not load the program's text. Every function is
normalized at its own address, with its own targets and demangled callees.
Listings share storage only when their normalized text, callee list, prototypes,
reference contents and coverage result agree. The representative is chosen in
the same sorted function order as work items; a sharing packet identifies it.
Passed and failed extent checks never share a listing. The reported shared-listing
count is the number of distinct stored listings. Byte-identical groups split by
differing normalized text or callees are counted separately. Extent checks always
use each function's own original address.

Data-reference annotations are **inferred**. For `ET_EXEC`, hexadecimal
absolute displacements and address immediates are looked up at named functions
and objects, including their nonzero extents. Exact-start symbols take precedence;
a containing symbol is selected by size then name. The annotation is `symbol`
or `symbol+offset`. Displacements off ordinary run-time registers and arithmetic
immediates do not establish addresses. Mutable data supplies names, not constants.
No linked-text relocations or unwind tables are assumed.

Only an address taken by an immediate push, move or store, or by `lea`, is a
string candidate. A NUL must appear within 4096 file-backed read-only bytes, and
all preceding UTF-8 characters must be printable or ordinary text whitespace.
Labels remain JSON string literals, bounded to 256 characters; shortening is
stated outside the literal. Reading memory as a number never tests it as text.
A coincident value can still be a false reference; annotations remain inferred.

Read-only numeric references use the instruction's memory width alone when
known. x87, SSE, integer suffixes and explicit register sizes establish widths.
A 4-byte view labels `float`, `int32` and `uint32`; an 8-byte view labels `double`
and `int64`. Binary32 decimals use the shortest round-trip precision. Ten-byte
and packed views contain hex only. Unknown widths supply 4- then 8-byte views;
an incomplete section or object tail supplies only its available bytes. Named
read-only objects retain their names. Taking a nonzero-size object's address
supplies at most 64 bytes, bounded by its end; a zero-size object name does not
hide the bytes at that address. Constants count as data references.

A read-only location beginning with a nonzero address inside allocated program
code or data is an address table. Consecutive 4-byte entries stop at the first
non-address, section or nonzero-size object end, or 64 entries. Targets use local
labels inside the current function, named functions or objects with offsets,
or section offsets when no symbol supplies a name. Tables have no numeric views.
Indexed indirect jumps and calls use this rule too. `switch_tables` counts
instructions referencing such tables; `other_indirect_jumps` counts indirect
jumps without a table. These inferred tables do not prove source-level switches.

For `ET_DYN`, plain numerical values never infer addresses. A direct call to
`__i686.get_pc_thunk.REG` followed immediately by `add $N,%REG` establishes a
table register only when the add instruction's address plus N, modulo 32 bits,
equals `DT_PLTGOT` from the dynamic section exactly. Hexadecimal and decimal
addends are accepted. The pair can appear anywhere in the function. Across the
whole function, the register may be written only by that setup and full-register
`pop` restores; partial and implicit writes also veto inference. For a register
other than EBX, any call other than the setup thunk also vetoes inference.
Inline call/pop patterns do not establish a table register.

After the add, simple displacements off the validated register resolve as
`@GOTOFF`, following the same address-use and constant-width rules. Dynamic
symbol relocations name table slots as `@GOT`. Scaled-index operands
`disp(%REG,%index,4)` identify address tables whose entries are offsets relative
to the established table address. Instructions below the add's address receive
no annotations. This is a bounded inference rule, not general register dataflow.
The position-independent report counts functions with validated setups,
functions receiving annotations, skipped functions by reason (`no_setup`,
`missing_got`, `got_mismatch`, `register_write`, `other_call`, `no_references`), and annotated
operand occurrences by reference kind. A valid setup without a resolvable
reference counts as a setup and as skipped with `no_references`, not as an
annotated function.

Difficulty columns are `size`, `instructions`, `conditional_branches`,
`backward_jumps`, `calls`, `indirect_jumps`, `switch_tables`,
`other_indirect_jumps`, `floating_point`, `stack_frame`, `string_references`
and `data_references`. Backward jumps are direct branches back inside the
function. Floating-point counts recognise x87 mnemonics and SSE floating-point
and vector operations; an early `sub $N,%esp` or `enter $N,$0` supplies an evident
frame allocation, otherwise the frame is unknown. This is an observed allocation,
not proof of maximum stack usage. Reference counts count annotated operand
occurrences. Missing listings leave difficulty fields empty, not zero.

Work-item rows include function ids and these numbers without changing size-tier
boundaries. Tier summaries count functions with a backward jump, floating point,
address tables and other indirect jumps, and state how many have listings. Packet metadata adds emitted and full
byte sizes, shortened sections, an exceeds-bound flag and `next_tier`. The latter
marks routing to the following size tier, or the design tier/parking after the
last size tier; it does not change the size tier or a ledger. `--packet-sizes`
prints per-tier median, nearest-rank 90th percentile and maximum for emitted and
full packets, plus the number exceeding `chat.packet_bytes`. Unavailable listings
are reported explicitly. The full sizes permit request-token estimates to be
recomputed without treating bounded packets as complete context.

A good full-input export has zero failures and exact coverage equal to the symbol
count (48,734 for `bf2-linux-ia32`, 12,170 for `aidll-linux-ia32` in the recorded
identities). Review any difference rather than adjusting extents to hide it. A good
packet-size report has one packet per function of these programs, numeric size
distributions, and a next-tier mark for every packet exceeding the bound. Other
architectures may still have work items with unavailable listings.

Build dependencies whose spelling enters `/proc` are refused before kit-file
classification, including dotted prefixes and process root/cwd aliases. Checkout
paths resolve symbolic links before `..` and hash the resolved checkout file while
retaining the compiler's spelling. An escaping checkout link is refused. A
last-record local absent from its object is appended only after every local that
object defines in the original symbol-table order. An appended localized symbol
can close only with an exact definition and a verified defining contribution.
