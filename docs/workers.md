# Workers

The engine selects a model directly from the named tier. Each model has its own
entry under `models`; a tier can name several enabled models. Tier order in the
configuration is escalation order. Size routing chooses the first fitting bound:
128 bytes for `small`, 512 for `medium`, otherwise `large`. `design` is selected
explicitly for headers and class layouts and never by size. Batch sizes are 8,
3, 1 and 1; each function has three compare attempts inside its job.

The committed command arguments contain `MODEL` and `EFFORT`. Copy the model
entries from [recon.local.example.toml](../recon.local.example.toml) into the
ignored local file. These starting values can be changed independently:

| Entry | Command | Local model | Local effort | Seconds per job |
| --- | --- | --- | --- | --- |
| `agent-low` | `codex exec` | `gpt-6-luna` | `medium` | 600 |
| `agent-medium` | `codex exec` | `gpt-6.2-sol` | `medium` | 1800 |
| `agent-high` | `codex exec` | `gpt-6.2-sol` | `high` | 3600 |
| `agent-xhigh` | `codex exec` | `gpt-6.3-astra` | `high` | 7200 |

`model` and `effort` are local values. `efforts` in the committed entry lists
allowed efforts. Missing local values prevent running. `recon worker check
[NAME]` resolves the argument vector and reports whether its executable exists;
it never starts the command. No shell interprets the arguments. Only `{job}`,
`{prompt}`, `MODEL` and `EFFORT` are substituted. Unknown model and tier keys,
unknown formatting fields, disabled tier members, nonascending size bounds and
out-of-range limits fail configuration loading. Time limits are integer seconds
from 1 through 86400; attempts are 1 through 100, batch sizes 1 through 1024.

To enable another model, add a command entry with `argv`, `time_limit`, `enabled`,
`efforts` and `limit_pattern`; add its local values, then include its name in a
tier's `models` list. Run `worker check` before dispatching. Selection is
round-robin within a tier and its cursor persists in `state/workers.json`.
A nonempty `limit_pattern` is a regular expression matched against that run's
retained stdout and stderr, excluding the truncation marker. Discarded output
does not match the pattern. A match pauses the model for 60 seconds, doubling on each
limit report up to 86400 seconds. Other models in that tier can take the job.
Expired pauses permit selection again. `recon status` lists models, tiers and
pause timestamps. Configure a bounded, simple pattern for the command's own
usage or limit diagnostics; the engine does not infer a match verdict from them.

`kind="chat"` reserves `protocol`, `endpoint` and `key`. The key is an identifier
for a value in the local file, never a credential in committed configuration.
This adapter reports `not built yet` when selected; it sends no requests.

## Job folder and comparison

`recon.workers.create_job(config, tier, functions)` creates
`state/jobs/ID/`. Stages supply plain function identifiers in groups no larger
than the tier's batch. Packets currently contain a placeholder; real analysis
packets and the match-test hook are outstanding. The folder contains:

| Path | Owner and use |
| --- | --- |
| `TASK.md` | Engine: language rules, functions, attempt limit and return protocol. |
| `packet/FUNCTION/placeholder.md` | Engine: placeholder for the function packet. |
| `try.sh` | Engine: standalone script that copies a candidate, waits, prints the result. |
| `try/FUNCTION/N/candidate.cpp` | Worker: one candidate per numbered attempt, starting at 1. |
| `try/FUNCTION/N/result.txt` | Engine: compare-hook verdict and differing lines. |
| `answer.md` | Worker: best attempt and the percentage returned by comparison; never judged. |
| `log.txt` | Engine: command stdout and stderr. |
| `job.json` | Engine: functions, input hashes, evaluated candidate hashes, verdicts and run records. |

Run `./try.sh FUNCTION N answer.md` inside the job after writing that candidate
to `answer.md`. The script writes the candidate once and waits for the engine's
result. A source path must remain within the job folder. The worker can also
write `candidate.cpp` directly, then wait for `result.txt`. Do not change a
candidate once submitted. Results are immutable and attempt numbers must be
sequential. The engine records verdict ownership before atomically publishing
the result, so interrupted publication resumes without another comparison.
Candidate reads and result publication hold directory descriptors and refuse
links in parent directories, including directories changed during comparison. Resume keeps evaluated candidates and does not compare them again.

The engine polls candidate files and invokes the injected callable
`compare(function, candidate_path) -> verdict_text`. The candidate path is a
stable engine-owned temporary copy outside the worker folder; it is removed
after comparison. It writes that text to
`result.txt`. Without a hook, the result says that the compare hook is not built
yet; no exact claim is made. A command's successful exit means only that its
process completed. Worker prose never changes a ledger or any kit verdict.

The job must be a direct child of `state/jobs`. Links, hard links, unexpected
paths, changed packets, forged results and changed evaluated candidates fail
the job. Candidates and results are limited to 1 MiB each, retained log output to 8 MiB,
the whole folder to 32 MiB and directory entries to 10000. The worker must write
only `try/` and `answer.md`; all other worker-created files are refused. Engine
metadata stays in memory while the worker runs and is checked against disk.
These checks protect the exchange protocol. The configured command supplies
its own sandbox and network restrictions; this adapter does not implement an
operating-system sandbox.

The command inherits the engine's resource limits; the engine applies no child
resource limits. Stdout and stderr share a pipe drained independently of the
compare hook. The engine keeps at most 8 MiB of output in `log.txt` across all
runs of a job. On the first excess byte it appends exactly one marker line,
`[worker log truncated]` (preceded by a newline), then keeps draining and
discarding output. The marker is allowed beyond the byte bound. Each run records
`log_truncated: true` if any of its output was discarded. Reaching the bound
exactly does not add a marker. State files written by the command outside the
job folder are unaffected by this log bound.

## Running and resuming

```
python3 -m recon worker check
python3 -m recon worker run --tier TIER --model NAME --job state/jobs/ID
python3 -m recon worker run --trial --tier TIER --model NAME --job state/jobs/ID
python3 -m recon status
```

`worker run` operates on an engine-created job. It takes the run lock and a
queue lease, starts a fresh process group, applies the model's time limit and
records exit status, seconds, status, log truncation and the matched limit message in `job.json`.
An exit caused by a signal also records its name, for example `signal: "SIGXFSZ"`,
alongside the negative exit status.
Timeouts and interruption end the process group, including children. Interrupted
jobs keep their folder and return their lease without consuming a failure
allowance. Rerun the same command to resume. The engine's `dispatch` interface
selects a model and hands a limited run to another available tier member.
Once the process group has been ended, the engine drains remaining pipe bytes
for at most 0.25 seconds, then closes the pipe even if a descendant still holds
it open.

For a trial, call `create_job(config, tier, functions, trial=True)` or
`dispatch(config, tier, functions, compare, trial=True)`. The CLI's `--trial`
can also mark an existing job before its first run. Trial mode persists in
`job.json`; resuming or dispatching that job without the flag keeps it a trial.
A job that already has run records cannot be converted; create a new job.
Trial jobs keep the same leases, comparisons, retries, pauses and time limits,
but write nothing under `results/`, including queue definitions and attempt
receipts. Existing files there are left alone. Their SQLite job payloads and
attempt results contain `trial: true`; their CSV attempt rows have `trial=true`.
These records are disposable with `state/` and cannot rebuild a trial after
state deletion. Normal jobs continue to publish reviewable receipts.

`state/attempts.csv` is written from the first run. Its columns are `time`,
`function`, `tier`, `model`, `attempts`, `verdict`, `seconds`, `trial`. The `trial`
column is `true` or `false`. Existing logs without it are atomically upgraded,
with earlier rows marked `false`; manifests without a trial flag remain normal jobs.
Each comparison
produces a row, preserving its multiline verdict as a quoted CSV field. Its
seconds value is elapsed time since that run started; process-only rows carry
the full run duration. A run
that produces no comparison for a function records zero attempts and its process
status, including interruption. The cost-based selector will build on this log;
it is not implemented yet. State is disposable, so deleting it also deletes
pauses, selection cursors, the runtime attempt log and job folders. Queue
definitions and process receipts under `results/` use the engine's existing
reviewable receipt protocol.
