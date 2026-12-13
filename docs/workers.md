# Workers

The engine selects a model directly from the named tier. Each model has its own
entry under `models`; a tier can name several enabled models. Tier order in the
configuration is escalation order. Size routing chooses the first fitting bound:
128 bytes for `small`, 512 for `medium`, otherwise `large`. `design` is selected
explicitly for headers and class layouts and never by size. Batch sizes are 8,
3, 1 and 1; each function has three compare attempts inside its job.

The committed command arguments contain `{model}` and `{effort}` fields. Copy
the model entries from [recon.local.example.toml](../recon.local.example.toml) into the
ignored local file. These starting values can be changed independently:

| Entry | Command | Local model | Local effort | Seconds per job |
| --- | --- | --- | --- | --- |
| `agent-low` | `codex exec` | `gpt-6-luna` | `medium` | 600 |
| `agent-medium` | `codex exec` | `gpt-6.2-sol` | `medium` | 1800 |
| `agent-high` | `codex exec` | `gpt-6.2-sol` | `high` | 3600 |
| `agent-xhigh` | `codex exec` | `gpt-6.3-astra` | `high` | 7200 |

`model` and `effort` are local values. Either key in the committed table is
refused before applying the local overlay, even when the local value is identical.
Every local model entry must be a table. `efforts` in the committed entry lists
allowed efforts. Missing local values prevent running. `recon worker check
[NAME]` resolves the argument vector and reports whether its executable exists;
it never starts the command. No shell interprets the arguments. `{job}`,
`{prompt}`, `{model}` and `{effort}` fields can be embedded in arguments. Legacy
`MODEL` and `EFFORT` are replaced only as whole arguments. Substitution takes
one pass: inserted model or effort text is never interpreted again. Unknown model
and tier keys, unknown formatting fields, disabled tier members, nonascending size bounds and
out-of-range limits fail configuration loading. Time limits are integer seconds
from 1 through 86400; attempts are 1 through 100, batch sizes 1 through 1024.

To enable another model, add a command entry with `argv`, `time_limit`, `enabled`,
`efforts` and `limit_pattern`; add its local values, then include its name in a
tier's `models` list. Run `worker check` before dispatching. Selection is
round-robin within a tier and its cursor persists in `state/workers.json`.
A nonempty `limit_pattern` is tested only when the command itself exited with a
positive status and the run is `completed` or `failed`, with no hook or engine
failure. Timeouts, interruptions, signal exits and escaped runs never match.
It searches the current run's last 1 MiB of stdout and stderr, independent of the
job log's remaining budget and excluding the truncation marker. Earlier runs'
output is never searched. Output older than this separate buffer is discarded.
A match pauses the model for 60 seconds, doubling on each consecutive limit
report up to 86400 seconds. A run without a match resets the pause count.
Other models in that tier can take the job. Expired pauses permit selection again.
`recon status` lists models, tiers and pause timestamps. Configure a bounded, simple pattern for the command's own
usage or limit diagnostics; the engine does not infer a match verdict from them.

`kind="chat"` selects an engine-owned request loop. `transport="command"` runs a
private command; `transport="http"` posts the composed request directly. An omitted
transport selects HTTP. The disabled `chat-low` example uses the
same command family as the agent entries, with a read-only sandbox, stdin request
and answer file. It is absent from every tier; enabling it requires a local
configuration change. Tier lists are unchanged.

## Text requests

The engine sends one request for all open functions in a job. Fixed language
rules and answer instructions come first, followed by the group's shared context.
Those two parts remain byte-identical across retries, allowing a provider to
cache their prefix. Job ids, paths, times and counters never precede the function
sections. The first request contains each function's placeholder packet. A retry
contains only each open function's last candidate and bounded compare feedback.
Each open section gets an equal share of the bytes left after the fixed prefix.
Feedback is shortened first. If the last candidate cannot fit its share, the
section omits it with a one-line notice and includes the feedback that fits.
Exact functions are omitted. `create_job(..., shared_context=TEXT)` supplies the
shared context. Indexed real packets are available; a production comparison hook
remains outstanding.
Only trial jobs include the instruction to return dummy bodies for placeholder
packets; normal jobs receive the language and answer rules without that sentence.

Answers contain only sections in this format:

````
## F1
```cpp
void placeholder() {}
```
````

Headings use short labels `F1` through `Fn` assigned in job order. A function
keeps its label across requests, even after earlier functions become exact; the
engine maps labels back to function ids. The label list stays in the function
sections, outside the fixed prefix. Each heading is followed immediately by
exactly one fenced block (`cpp`, `c++`, `c`, or no language). Text outside sections
is ignored; its nonblank lines are counted in the run's `outside_lines`.
Unknown ids are ignored and counted. A missing, unclosed or repeated fence,
an oversized candidate, or a duplicate requested label invalidates only that
function. Missing or invalid functions consume an attempt without calling the
comparison hook; valid functions in the same answer still run. Lines split only
at LF; carriage returns and other line separators inside a candidate are preserved.
When any requested section is lost, the manifest keeps the answer's first 8 KiB
as `answer_head`, ending at a UTF-8 character boundary. Each request replaces this
diagnostic; a complete answer or an unanswered request clears it. Accepted code
goes through the same private comparison snapshot, immutable verdict publication and attempt
rows as an agent submission. Only the hook's exact verdict removes a function.
The loop finishes when all functions are exact or their attempts are exhausted;
its job status is respectively `completed` or `failed`.

`[chat]` configures UTF-8 byte bounds: `request_bytes` (4 MiB), `context_bytes`
(256 KiB), `packet_bytes` (256 KiB per packet), `feedback_bytes` (64 KiB per function),
and `answer_bytes` (4 MiB). Each is an integer from 1 to 32 MiB. Candidate and
verdict bounds remain 1 MiB. Feedback truncation ends at a UTF-8 character boundary;
any remaining composition failure marks the job `failed` with its reason before
launching the command.

Chat command arguments support `{model}`, `{effort}`, `{work}`, `{answer}` and
optional `{request}` with one-pass substitution and no shell. Agent-only `{job}`
and `{prompt}` are refused. `stdin=true` feeds the entire request; `stdin=false`
uses the request file. `answer="file"` reads the answer path; `answer="stdout"`
collects bounded stdout independently of stderr. Both streams feed the bounded
diagnostic tail used for limit patterns; token patterns search only stderr when
stdout is the answer. Each invocation runs in a fresh mode-0700 folder under
`state/requests/`, containing the request and
transport log. It receives no job folder, source tree or compare command. The
command supplies its sandbox. The engine removes the folder afterwards, including
on timeout or interruption, and sweeps stale request folders before another
invocation. Cleanup uses the same bounded, iterative directory-descriptor sweep
as `work/tmp`, with `run.tmp_entries` and `run.tmp_depth` limits (all request-folder
entries count, including transport files). Owned directories regain owner access
before removal. An entry or depth violation fails the request even if removal
finishes. Cleanup also has the separate 512-level depth and operation bounds
described below. A removal failure records `failed` with its reason; `worker check`
reports any leftover. Later requests use fresh folder names and can proceed even
if a stale entry still cannot be removed. Timeouts, process-group shutdown,
output bounds, limit detection and model pauses follow the agent rules below.

A request's pending answers and attempt numbers are persisted before comparison.
Resume completes any pending publication without comparing accepted candidates
again, then starts the next request. A limit, timeout, launch failure, nonzero
exit or interruption without an answer records the run and known tokens, but
creates no function results and consumes no function attempts. Resume of an
unanswered request starts with the same attempt numbers. A resumed limited
request respects the model's pause before sending again. Limits and timeouts are
resumable, subject to pauses. An escaped process cannot resume.

## Direct text requests

An HTTP entry selects `protocol="chat-completions"` or `protocol="messages"`.
`endpoint` is the HTTPS service root or its protocol's full request URL. Credentials,
queries, fragments and other paths in URLs are refused. Only literal loopback
addresses and `localhost` allow HTTP for local tests. Certificates and hostnames
are verified, redirects are refused, and environment proxy settings are not used.
The HTTP sender receives an injectable opener, so protocol tests need no service.
Requests are serial; there is no background request pool.

Each entry names `key`, `model`, `time_limit`, and local `price_input`, `price_output`
and `price_cached` amounts per million tokens. Optional `max_output_tokens` bounds
the answer (`messages` requires it); `temperature` and `effort` are sent only when
set. The first protocol sends effort in its reasoning field; the second uses an
output configuration with an effort field. `headers` holds fixed extra headers;
authentication, routing and framing headers cannot be overridden. The second
protocol requires its version header in this table. It also accepts `cache=true`
to mark the fixed system text for caching. The system text contains rules, output
format and shared context, with function sections in the user message. Both are
exactly the corresponding parts of the command request, with stable system text
across retries. The local example has two disabled direct entries; tier lists do
not change automatically.

Store secrets only in the ignored tree-root `keys.local.toml`, for example:

```toml
[keys]
your-key-name = "replace-with-secret"
```

The entry's `key` is the name in this table. If the name is absent, `key_env` names
the fallback environment variable. Keys in either configuration file are refused.
Missing-key errors name the key and `keys.local.toml`. Parser errors from the key
file omit its contents. Credentials stay in memory and authentication headers
are redacted in request records. All returned text is redacted by credential value
before any answer, service error, job diagnostic or usage record is written.
Keys never enter command arguments or request folders.

Limit responses pause the entry using the same exponential pause as commands.
`Retry-After` seconds or HTTP dates can extend that pause, bounded by 86400 seconds.
The second protocol's overload response is also a limit. Other server errors and
network failures make at most three sends, waiting one then two seconds only
when time remains within the entry's total `time_limit`. Other client errors and
redirects are not retried. Records include HTTP status, error class and a bounded,
redacted service message. An exhausted transport failure consumes one failed
function attempt per open function, then returns; resume uses the next attempt.
A length stop records `truncated`, its usage and cost, consumes an unusable attempt,
and never enters the answer parser. Limit and interrupted requests consume no
function attempts. Successful answers use the usual parser and compare feedback.

HTTP usage adds `input_tokens`, `output_tokens`, `cached_tokens`,
`cache_write_tokens`, `key_name`, UTC `day`, and `cost` to each usage row. Input
counts include all input tokens: for the second format this is ordinary input
plus cache reads and writes. Cost is uncached input at `price_input`, cache reads
at `price_cached`, and output at `price_output`; cache writes use the input price.
Missing optional cache counts mean no reported cache use for pricing; the stored
count remains unknown. Missing input or output counts leave tokens and cost
unknown. Status includes these per-model totals and today's per-key spending.

Set `[spending.daily_limits]` entries by key name to money amounts. All entries
sharing a key, checks and trials share that UTC day's allowance. No configured
limit means no daily cap for that key; zero permits no request. Before a request,
the engine replays completed usage and checks the total. A reached limit returns
`budget` with exit status zero and leaves the job resumable the next day. The
last request can cross the limit; subsequent requests stop. A request with unknown
cost stops further spending for a capped key that day. Usage is never discarded
at midnight; the daily calculation selects the matching date.

```
python3 -m recon model check NAME
```

This sends the fixed request `answer with the word ready`, prints whether the
service was reached, bounded answer text, token counts, cost and elapsed seconds,
and accounts for the probe under `state/model-checks/` and `state/usage.jsonl`.
It accepts a disabled chat entry for explicit testing, like `worker trial`.
A good response has `status="completed"`, `reached=true`, answer `ready`, known
input/output counts and cost. It checks connectivity and framing, not matching.

## Protocol trial and token accounting

```
./recon.sh worker trial --tier small --model NAME --functions 2
./recon.sh status --json
```

`worker trial` creates placeholder packets by default and uses an engine stand-in comparison:
the first candidate per function is near, the second exact. It works for either
adapter kind and prints requests/runs, compare calls, seconds and tokens. An explicit
`--model NAME` accepts any configured entry with its local values, including a
disabled entry or one absent from every tier; this exception is only for the
disposable protocol trial. Omitting `--model` uses normal tier selection and
limit fallback; omitting `--functions`
uses the tier batch size. Trials never write `results/`. Disposable job state and
accounting remain under `state/`, just as for the existing `worker run --trial`.
Tests use local stand-in commands for correct and malformed answers, timeouts and
limits; no live model command is needed to test the protocol.

A model's optional `tokens_pattern` is a regular expression of at most 1024 UTF-8
bytes with exactly one capturing group. It takes the last match in the current-run
1 MiB output tail, including on failures and interruptions. Answer text is never
searched: `answer="stdout"` uses only a separate stderr tail; file answers are
also excluded. The capture must be decimal digits, optionally grouped in thousands with commas,
spaces or underscores. No match or invalid digits means unknown (`null`), never
an assumed zero. Model command output determines tokens, never match acceptance.

Every agent run or chat request records model entry and resolved model value,
tier, adapter kind, function ids, exact-function count, seconds, tokens and trial
flag in append-only `state/usage.jsonl`. A run lists only functions open when it
started, and its exact-function count counts each of those functions that ended
exact once. Saved manifests allow idempotent replay; a pending chat comparison
finishes before its usage row is appended. The file
has a hard 64 MiB cap: archive disposable state before continuing when reached;
rows are never silently dropped. `recon status` (also `--json`) includes `usage`
per model: runs, function appearances, exact functions, known token sum, tokens
per function and per exact function, and unknown-token runs. Retries count as new
function appearances. Ratios divide the known token sum by the reported counts;
unknown-token runs make them partial measurements. All-unknown sums and ratios
with no denominator are `null`. Trial rows are included and explicitly labelled
in the underlying log.

## Job folder and comparison

`recon.workers.create_job(config, tier, functions)` creates
`state/jobs/ID/`. Stages supply plain function identifiers in groups no larger
than the tier's batch. Packets use an indexed listing when present; absent listings
and default trials use placeholders. The match-test hook is outstanding. The folder contains:

| Path | Owner and use |
| --- | --- |
| `AGENTS.md` | Engine: short reconstruction-worker rules; no engine plan. |
| `TASK.md` | Engine: language rules, functions, attempt limit and return protocol. |
| `packet/FUNCTION/packet.md` or `placeholder.md` | Engine: real function packet when available, otherwise a placeholder. |
| `try.sh` | Engine: standalone script that submits a complete candidate, waits, prints the result. |
| `work/` | Worker: drafts, with the candidate byte bound and the same link, entry and total-folder rules. |
| `work/tmp/` | Engine-created command `TMPDIR`; exempt from entry-kind and per-file bounds; limited by `run.tmp_entries`, `run.tmp_depth` and total job bytes. |
| `try/FUNCTION/N/candidate.cpp` | Worker: one candidate per numbered attempt, starting at 1. |
| `try/FUNCTION/N/result.txt` | Engine: compare-hook verdict and differing lines. |
| `answer.md` | Worker: best attempt and the percentage returned by comparison; never judged. |
| `log.txt` | Engine: command stdout and stderr. |
| `job.json` | Engine: read-only protocol copy for the worker; never an engine input. |

The authoritative manifest is `state/manifests/ID.json`, outside the writable
job folder. It contains functions, tier, attempt limit, protected hashes,
evaluated candidate hashes, verdicts, run records and the trial flag. Every save
writes the manifest first, then rewrites `job.json` from it. Resume never reads
that copy back. A failed copy write adds a one-line `job_copy_note` to the run
record; it cannot replace another error or prevent a later run. An empty
directory at `job.json` is tolerated as an unwritable output copy. A folder
without its manifest is refused; create a new job.
There is no migration from an older writable manifest.

Write a draft inside `work/`, then submit it with this single protocol:

```
./try.sh FUNCTION work/candidate.cpp
```

The script chooses the next sequential attempt, writes a bounded temporary
`.candidate-HEX` file, flushes it, and publishes `candidate.cpp` by hard link,
then removes the temporary name before waiting for and printing `result.txt`.
An existing final name makes the caller try the next number, so concurrent calls
keep their own submissions and wait for their own results. The engine ignores
the temporary/final pair while both names exist; after unlinking the temporary,
the final file must have one link. Other hard links are refused. Temporary
candidates still count toward bounds. If SOURCE already
names a submitted candidate for that function, the script only waits and prints;
it does not copy the file or allocate another attempt. All script refusals are
one-line errors. Do not change a submitted candidate. `TASK.md` documents only
this submission method and includes one example using job-relative paths.

`[worker].interpreter` configures the executable used by `try.sh`, defaulting to
`python3`. The generated shebang uses `/usr/bin/env` and that executable, never
the creating engine's interpreter path. It must be one executable name or path
without whitespace, available in the worker environment; Python 3.11 or newer
is required.

For compatibility the engine also observes directly written `candidate.cpp`
files. All new candidates must have unchanged inode, size and timestamps over
two polls before comparison. This also settles submissions published by hard link.
Results are immutable and attempt numbers must be sequential. The engine first stores the verdict, its row values and a `row_pending` mark in
the manifest, then writes the attempt row, then clears the mark. Resume replays
only pending rows. The saved row and job/attempt identity make the atomic CSV rewrite idempotent
even after an interrupt between writing a row and clearing its mark. CSV updates
hold a separate lock, so concurrent jobs cannot overwrite each other's rows.
It then publishes the result by hard link, which refuses
to replace any worker-created result. On resume it removes `.result-HEX`
and `.candidate-HEX` publication temporaries in valid attempt directories,
including the extra link left by a kill after publication, and
`.job.jsonXXXXXXXX` atomic-copy temporaries
at the job root (eight lowercase letters, digits or underscores). It then recovers
saved results without comparing again. Candidate reads and publication hold directory descriptors and refuse
links in parent directories, including directories changed during comparison.

The engine polls candidate files and invokes the injected callable
`compare(function, candidate_path) -> verdict_text`. The candidate path is a
copy under `state/compare/` in a random directory with mode 0700, outside the
worker's writable job and temporary directory. Each run removes its private
folder afterwards, and startup removes leftovers without locking.
One worker run at a time per root is supported.
Verdicts must
be text of at most 1 MiB encoded as UTF-8.
The engine rereads both the snapshot and submitted candidate after the hook and
refuses changes before saving or publishing the verdict. Saved results are compared as bytes,
so invalid UTF-8 in a worker-modified `result.txt` gives a protocol refusal.
It writes the hook's text to `result.txt`. Without a hook, the result says that
the compare hook is not built yet; no exact claim is made. A command's successful exit means only that its
process completed. Worker prose never changes a ledger or any kit verdict.

The job must be a direct child of `state/jobs`. Links, hard links, unexpected
paths, changed packets, forged results and changed evaluated candidates fail
the job. Candidates and results are limited to 1 MiB each, retained log output to 8 MiB,
the whole folder to 32 MiB and directory entries to 10000. The worker must write
only `work/`, submissions under `try/` and `answer.md`; all other worker-created
files are refused. Entries or directories that disappear during inspection are
skipped until the next pass; other inspection errors refuse the job. The log descriptor
must pass a post-open regular-file and single-link check before any log write.
These checks protect the exchange protocol. The configured command supplies
its own sandbox and network restrictions; this adapter does not implement an
operating-system sandbox.

The command receives `TMPDIR` set to the engine-created `work/tmp/` in its job.
The engine never opens files there: inspection uses metadata only and includes
regular-file and special-entry sizes in the total job byte bound. Sockets, FIFOs,
links, large individual files and many entries there are ordinary temporary use.
Links are never followed. All entries, including empty directories, empty files
and links, count toward `run.tmp_entries` (default 20,000); their relative depth
below `work/tmp/` is at most `run.tmp_depth` (default 64, immediate children have
depth 1). Both values must be positive integers; depth cannot exceed 512. Exceeding either fails the run,
including at command exit before cleanup. Traversal and descriptor-based
postorder removal are iterative, independent of the interpreter recursion limit.
After the command group has ended, and again before
the first inspection on resume, the engine removes the entire temporary tree
using directory descriptors and creates an empty `work/tmp/`. Drafts elsewhere
in `work/` retain the strict protocol rules.
Cleanup separately permits at most 512 directory levels. Its operation budget is
`(tmp_entries + 1) * (4 * (tmp_depth + 1) + 16)`, derived from the configured
inspection limits, charging for reopened path components, listings and removals.
Each listing unlinks all non-directory entries before postorder directory removal.
Exceeding either bound raises an error naming the job folder and marks the job
failed, including before launch on resume. A continuously refilled directory
therefore cannot keep cleanup running indefinitely. Links are never followed.
It inherits the engine's resource limits; the engine applies no child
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

`worker run` operates on an engine-created job. Before any queue or manifest
write it validates tier and model against configuration, the manifest's tier,
attempt limit and batch, local command values, executable and pause state.
Invalid selections leave the job usable. It takes the run lock and a queue lease,
starts a fresh process group, applies the model's time limit and records exit status, seconds, status, log truncation and the matched limit message
in the external manifest and its `job.json` copy.
An exit caused by a signal also records its name, for example `signal: "SIGXFSZ"`,
alongside the negative exit status.
Timeouts and interruption end the process group, including children, then perform
a final inspection. Whenever shutdown ends a live group, only candidates observed before shutdown can be compared in that pass, with the same unchanged
signature. The post-kill observation must equal the pre-kill observation; stopping
an in-place writer cannot settle a newly created or changed partial candidate.
Any published candidate left without a verdict fails the run (interruption keeps
its resumable status).
After a natural exit with no group members remaining, final submissions can
still settle over two polls.
Interrupted jobs keep their folder and return their lease without consuming a failure
allowance. Rerun the same command to resume. The engine's `dispatch` interface
selects a model and hands a limited run to another available tier member.
Shutdown sends TERM and KILL with bounded leader waits; wait timeouts do not
escape cleanup. After KILL, it waits up to one second for group membership to
disappear. A group still present records a cleanup failure and reason. Only
then does the engine start the pipe-drain deadline. It drains remaining bytes
for at most 0.25 seconds, independently of any final
comparison, then closes the pipe even if a descendant still holds
it open. Failure to reach EOF records `escaped`, even after an exit of zero,
and prints the reason. An escaped job can never be continued or dispatched
again; create a new job. A log-write error records `failed` and its reason,
without classifying the broken log drain as an escape.
The command's configured sandbox must deny writes outside its job folder;
external manifests do not provide an operating-system sandbox.

For a trial, call `create_job(config, tier, functions, trial=True)` or
`dispatch(config, tier, functions, compare, trial=True)`. The CLI's `--trial`
can also mark an existing job before its first run. Trial mode persists in
the external manifest; resuming or dispatching without the flag keeps it a trial.
A job that already has run records cannot be converted; create a new job.
Trial jobs keep the same leases, comparisons, retries, pauses and time limits,
but write nothing under `results/`, including queue definitions and attempt
receipts. Existing files there are left alone. Their SQLite job payloads and
attempt results contain `trial: true`; their CSV attempt rows have `trial=true`.
These records are disposable with `state/` and cannot rebuild a trial after
state deletion. Normal jobs continue to publish reviewable receipts.

`state/attempts.csv` is written from the first run. Its columns are `time`,
`function`, `tier`, `model`, `attempts`, `verdict`, `seconds`, `trial`, `job_attempt`.
`job_attempt` identifies a comparison as `JOB/FUNCTION/N`; process rows leave it empty. The `trial`
column is `true` or `false`. Existing logs without the trial or identity columns are atomically upgraded,
with earlier rows marked `false`; engine manifests without a trial flag remain
normal jobs, but a job-folder copy alone is never sufficient to resume.
Each comparison produces a row, preserving its multiline verdict as a quoted CSV field. Its
seconds value is elapsed time since that run started; process-only rows carry
the full run duration. A run that produces no comparison for a function records zero attempts and its process
status, including interruption. The cost-based selector will build on this log;
it is not implemented yet. State is disposable, so deleting it also deletes
pauses, selection cursors, the runtime attempt log and job folders. Queue
definitions and process receipts under `results/` use the engine's existing
reviewable receipt protocol.


## Worker rule discovery

Every job has its own protected short `AGENTS.md`, containing only the
reconstruction-worker rules, and `TASK.md` begins with "Read nothing outside
this folder." Trial tasks explicitly say the packet is a placeholder on purpose
and request a small dummy body. General tree rules still require reading the
plan for people and engine work, under a heading excluding reconstruction workers.

All four committed command entries (`agent-low`, `agent-medium`, `agent-high`,
`agent-xhigh`) pass `-c 'project_root_markers=["TASK.md"]'` and `-C {job}`.
The job's `TASK.md` therefore establishes the project root for rule discovery;
the parent checkout is not the worker's project root and its general rules and
plan are not loaded. No Git repository is created in the job. The configuration
keeps `--skip-git-repo-check` for this standalone project root. Custom command
adapters must provide an equivalent project-root boundary for their own command;
starting in a child directory alone does not establish that boundary.

## Real function packets

When an indexed listing exists, normal jobs write a protected
`packet/FUNCTION/packet.md`; absent listings keep `placeholder.md`. Both adapters
read the same packet. Function ids are in the generated difficulty and work-item
tables; a unique plain symbol name can also be used. Duplicate names require an id.
The request adapter selects the filename from the protected manifest, and the
command adapter receives the same folder. Packets are deterministic UTF-8 text.

A full packet contains the demangled prototype and mangled name, file-record
assignment and basis, neighbouring functions by address within the same file
record (none at its ends), with counts of intervening functions from other or
undecided records, the separate symbol-table position,
size and difficulty, disassembly, inferred constants, demangled callee prototypes,
an available reference-index excerpt labelled `hint, unverified`, and worker rules.
Demangled signatures contain only types encoded in the symbol; missing return
types and C parameter types remain unknown.
The reference index must already exist in state to supply a hint; packet creation
does not check out reference source or infer an index. Functions of at most 16
bytes use the short prototype/bytes/listing form, retaining referenced constants
when present, and a file-record line. Header copies without their own record say
`Emitted with file record: NAME (table, index; basis)` using their emission
record; functions with neither say `File record: unassigned`. Decode failures and a shared listing's representative remain
explicit even in short packets.

Program text cannot open packet sections: listing, constants and reference
sections use fences longer than every backtick run they contain. String labels
remain valid JSON string literals without extra backslash escapes for backticks.
Prototype, callee and neighbour lines beginning with a heading or fence are
prefixed as plain text. The renderer owns every section fence.
Shortening counts fence lines and closes any retained open fence. All files
written for workers explicitly use UTF-8.

`chat.packet_bytes` bounds one packet for either adapter. If the full packet
exceeds it, the packet names every shortened section and says that the next tier
is required. The generated work-item row records full and emitted sizes, the
shortened sections and the next-tier mark. Optional reference, constants and
callee sections are shortened before the listing. Nothing silently truncates a
packet. A bound too small even for the shortening notice is refused. Request
batch bounds still apply independently and may require smaller batches.

`worker trial` continues to use placeholders and its stand-in comparison. Add
`--real-packets` to select actual indexed functions in the requested size tier:

```
python3 -m recon worker trial --tier small --model NAME --functions 2 --real-packets
```

This changes only trial input. The stand-in comparison remains a protocol test
and cannot establish an original-byte match. Trials still write no reviewable
receipts. A missing listing or too few indexed functions for the tier gives an
explicit error instead of silently substituting placeholders.
