# Reconstruction engine

Requires a POSIX host, Python 3.11 or newer, the standard library and Git. Commands work with
`python3 -m recon` or `./recon.sh`. Use `--root FOLDER` before or after the command
to select the folder containing `recon.toml`. Relative paths, including input file
arguments, resolve there. `recon.local.toml` overlays the main configuration
recursively; machine paths belong only in that ignored file.

| Command | Result |
| --- | --- |
| `config` | Merged configuration as sorted JSON; invalid values name their key. |
| `setup --only toolchains [--name NAME] [--resolve]` | Pinned scratch images; see `docs/toolchains.md`. |
| `toolchain run [--work FOLDER] NAME -- COMMAND…` | Offline compiler command with the work folder and caller UID/GID. |
| `toolchain prove NAME` | Measured identity and compiler-owned-code report, intended for commit. |
| `setup --only ref [--update]` | Detached worktree at `reference.commit`; changing an existing pin requires `--update` and a clean reference. |
| `ref SYMBOL_OR_ADDRESS [--program NAME]` | Unverified file hints and uniquely located definitions. |
| `identify FILE [--json] [--units]` | ELF or PE metadata, input size and SHA-256; never executes the input. |
| `identify --program NAME [--json]` | Same metadata, saved deterministically to `targets/NAME/identify.json`. |
| `inventory [--json]` | Shallow original-file inventory in `targets/inventory.csv`; report includes unconfigured reconstruction files. |
| `symbols [--json]` | ELF function and file-scope lists, with coverage summary, for configured programs with symbol tables. |
| `run` | Ordered stages, gate handling, then the subprocess job pool. |
| `status` | Stage state, job counts by kind/state and parked reasons, as JSON. |

The implemented stages are `reference` (a gate), `identify`, `inventory`, `symbols`, and
`prove-toolchains` (a gate for proofs 1 and 2). `analyse`, `find-options`,
`skeleton`, `match`, and `link` report their missing components and fail.
Analysis still precedes toolchain proofs in `run`; use the direct `toolchain
prove` command until analysis is implemented. Match decisions and model adapters
are absent. Toolchain setup and proofs are described in `docs/toolchains.md`.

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

`run.workers`, `run.lease_seconds`, `run.max_attempts`, `run.executor` and
`run.gates` control execution. Worker crashes and other abnormal exits count as
failed attempts; only workers
ended by the coordinator are exempt. Status output tolerates terminal hangup
and closed pipes. A newly finished gate with `gates="stop"` ends
cleanly; its next unchanged run skips it and continues. `gates="continue"` walks
through. `identify`, `inventory` and `symbols` outputs are reviewable tree files: their uncommitted changes
are reported as `to be committed`. The generated-output journal records hashes
so unchanged outputs do not block the next run; a subsequent foreign edit does.

## Original-file inventory

Stage order is `identify → inventory → symbols → analyse`. Direct commands need
no containers. Set original-folder paths only in `recon.local.toml`.
Inventory visits the configured `linux_ia32`, `linux_amd64` and `windows` roots.
Each root is a single program folder: scanning is always shallow, with no recursion
option. Subdirectories, symbolic links and non-regular files are skipped. Files
ending in `.con`, `.dat`, `.txt` or `.profile`, and profile files named
`profile`, `.profile`, `.bash_profile` or `.zprofile`, are excluded before opening;
they are not program inputs. Other regular files are probed for ELF or MZ signatures regardless of name
or extension. Non-program files contribute no rows. A signature followed by invalid
metadata fails the stage; it is never silently omitted. Originals are never executed.
New binary reads use a held regular-file descriptor, refuse links and changing sizes,
and cap input at 512 MiB. ELF and PE tables use the existing bounded readers.

`[[inventory.rules]]` entries under `[inventory]` run in declared order; the first
matching rule supplies `class` and the mandatory nonempty `reason`. Supported
classes are `reconstruct`, `calibration` and `library`. All predicates on a rule
must pass; omitted predicates impose no restriction:

| Key | Predicate |
| --- | --- |
| `roots`, `names` | Nonempty lists of root keys or exact, case-sensitive plain filenames. |
| `format`, `bits`, `linker_version` | Exact ELF/PE format, 32/64 bits, or linker version string. |
| `compiler_stamps` | ELF only: exact stamp strings whose counts are added. |
| `tool_id`, `build` | PE only: a required pair; matching object counts are added, including duplicate records. |
| `min_count` | Minimum evidence count, default 1 when evidence is declared. |
| `min_fraction` | Minimum share in (0, 1], default unrestricted. ELF divides by all compiler stamps; PE divides by all builds of the declared tool ID. |
| `min_code_sections` | Minimum number of nonempty code sections, default 0. |

Count and fraction predicates require compiler evidence. Unknown keys, conflicting
evidence kinds and invalid values are refused. A name-only rule can force any
supported class, with the person's decision recorded as its reason; place it before
broader evidence rules. No filename-to-class mapping lives in code.

The supplied rules follow the measured table in `PLAN.md` section 3, in this order:
interpreter calibration names on both systems; the primary 32-bit compiler stamp;
the 64-bit compiler stamp; the 32-bit PE linker and C++ build; then a catch-all
library rule. Reconstruction evidence requires at least one matching contribution
and a share of at least 0.51. PE reconstruction also requires a code section.
These thresholds describe classification evidence, not proof of source ownership
for each object. Startup and foreign contributions remain visible. No decisions
are supplied for unseen program names beyond the plan's calibration names.

`targets/inventory.csv` is UTF-8 CSV with a header, LF endings and rows sorted by
root key then filename. Columns are `root`, `file`, `size`, `sha256`, `format`,
`bits`, `kind`, `linker_version`, `compiler_evidence`, `code_sections`,
`code_section_bytes`, `c_cpp_objects`, `resource_only`, `class`, `reason`.
`compiler_evidence` is compact JSON: a stamp-to-count object for ELF, or a sorted
array of `{tool_id, build, count}` for PE. PE duplicate records are combined.
ELF kind distinguishes shared objects from executables, including executables
with an interpreter; PE kind uses the DLL flag. PE code metrics use section code
flags and declared virtual sizes. `resource_only` is true when there is no nonempty
code section or the build-tool records contain zero C/C++ objects; it is an
observable indicator, not proof that all contents are resources. PE-only fields
are empty on ELF rows. Size and SHA-256 cover the entire original file.

No matching rule yields `unclassified`, with the file listed in the stage failure.
The CSV is still published for review. Every configured program must have an
inventory row classified as `reconstruct` or `calibration`; absence and other
classes fail. Reconstruction rows without configured programs are listed as
information, without failure. `--json` returns file/unclassified counts,
`unconfigured_reconstruct` and `problems`; normal success prints
`inventory: N files; 0 unclassified` and any unconfigured reconstruction names.
Malformed binaries fail before publishing a new CSV.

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

Each `targets/PROGRAM/` receives three generated files:

| File | Contents |
| --- | --- |
| `symbols.csv` | `address` (zero-padded hexadecimal), `size`, `binding`, `section`, `name` (mangled), `alias`, `unit`, `unit_index`, `unit_table`. Sorted by address then name, with stable tie breakers. Every symbol at a shared address is marked `alias=true`. Global, weak and unscoped local functions have empty unit fields. |
| `units.csv` | `index`, `table`, `file`, `local_functions`, `code_bytes`; one row per STT_FILE in table order, including empty scopes. Index is the zero-based symbol-table index. Bytes sum sizes of the scoped local functions, including aliases. |
| `symbols.json` | Input SHA-256, bit width, symbol source, counts by binding, total, zero sizes, distinct addresses, aliases, summed sizes, union coverage, file records, functions with/without units, every overlap pair, gap ranges and count/byte totals by gap class. |

Coverage unions nonzero ranges separately within each executable section. Every
pair of intersecting nonzero ranges is listed, including aliases; zero-sized
records have no covered range. Excessive overlap output (over 1,000,000 pairs)
fails rather than truncating the list. Gaps include leading and trailing section
bytes and whole uncovered executable sections. On the supported x86 architectures,
only complete filler encodings already used by the proof reader, optionally ending
in all-zero bytes, count as padding; all other gaps are unexplained. Other
architectures accept only all-zero gaps as padding. The summary never hides gaps
by extending a zero-sized function. CSV files are UTF-8 with LF endings; JSON is
sorted and indented with no timestamps or machine paths.

Both stages publish through `journal.generated`, so foreign edits are refused and
pending generated files remain reviewable. `run` fingerprints original content,
program mappings and inventory rules, and skips unchanged stages whose outputs
exist. Added/removed binaries or changed rules invalidate inventory; changed
symbol inputs or missing symbol outputs rerun symbols.

On the machine holding the originals, run:

```
python3 -m recon inventory --json
python3 -m recon symbols --json
```

A good inventory exits 0 with no unclassified rows and no program disagreements;
review its unconfigured reconstruction list before extending `[programs]`.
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

Set `run.executor="package.module:execute"`. Its `execute(job)` function runs in
a separate Python subprocess with JSON job fields, decoded payload and root.
Return a JSON object with `ok: bool`, optional `reason`, and optional `cost`
object. Stdout is the result protocol; diagnostics go to stderr. Nonzero exit,
invalid output and exceptions become failed attempts; exhaustion parks the job.
Route by `job["kind"]` inside the executor if needed. Workers must not modify the
protected tree. Subprocesses receive their own process groups and file-backed
output streams, preventing pipe-buffer deadlocks.

The fake executor is available only with the explicit `run --test-mode` argument,
`run.executor="fake"`, and `testing.enabled=true`. Testing settings are `jobs`,
`sleep`, `failures` (initial failures per job), `record`, `dependencies` (a chain),
and `gate`. They are absent from the real configuration.

Run checks with `python3 -m unittest discover -s tests`. Fixtures are constructed
in temporary folders; original-dependent tests read `recon.local.toml` and visibly
skip if it is absent. Tests never execute original programs.
