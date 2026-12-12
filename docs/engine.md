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
| `run` | Ordered stages, gate handling, then the subprocess job pool. |
| `status` | Stage state, job counts by kind/state and parked reasons, as JSON. |

The implemented stages are `reference` (a gate), `identify`, and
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
through. `identify` outputs are reviewable tree files: their uncommitted changes
are reported as `to be committed`. The generated-output journal records hashes
so unchanged outputs do not block the next run; a subsequent foreign edit does.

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
