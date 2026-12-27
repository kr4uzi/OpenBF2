# Automatic function reconstruction

`python3 -m recon auto run` starts or resumes a bounded queue for the
Linux ia32 dedicated executable. It uses the real compilers, independent
unit judge and [function workers](loop.md). The queue can spend against
the configured model endpoints. Its initial working tree is
`state/auto/current/src/`. The isolated queue writes only private state. Production publication has a separate gate.

## Inputs and commands

Use the configured original, [build host](remote.md), pinned reference,
reference index and complete disassembly. Prepare the [stream study](dice.md)
and measure its first discovery experiment. It supplies eight C++98
translation units, the header closure and one candidate setting. The
[component lifetime study](dice.md#component-lifetime-validation) describes
the current limits of the compiler evidence.

| Command | Effect |
| --- | --- |
| `python3 -m recon auto prepare` | Freeze the source and selection, compile eight units and measure all mapped bodies. Repeating this checks the frozen results. |
| `python3 -m recon auto verify` | Rebuild the working tree, applying the initial file-order and runtime checks if needed. No model calls. |
| `python3 -m recon auto run --pilot --limit 4` | Process up to four outstanding differences within the 100-function pilot. |
| `python3 -m recon auto run` | Prepare missing inputs from the study, process the pilot, recheck it, then process the reserved group and recheck the combined tree. |
| `python3 -m recon auto continue --limit 6` | Continue from a completed queue. Dispatch up to six outstanding functions, including local candidate replays. |
| `python3 -m recon auto recheck` | Prepare or recheck all continuation owners without model calls. |
| `python3 -m recon auto status` | Read coverage, pending differences, tier use and costs. The isolated totals include the continuation and all measured additional files. |
| `python3 -m recon auto efficiency` | Read the current supervisor's API spend, repeated attempts, truncations, exact functions and accepted units. |
| `python3 -m recon auto attribution` | Compare prompts, models, effort, supplied evidence, complexity and verified output. Add `--symbol 33:52316` to trace a single symbol. |
| `python3 -m recon auto evidence` | Build the private editor index, compare supported methods across images and read cached procedure observations. No worker calls. |
| `python3 -m recon auto evidence --symbol 33:56334` | Also show the observations for this Linux symbol. Repeat the selector for other functions. |
| `python3 -m recon auto schedule` | Preview pending worker priorities, saved batches, deferrals and new file admissions for production. No builds or worker requests. |
| `python3 -m recon auto ledger` | Refresh the private Linux IA-32 target ledger and show the first ten eligible functions. Uses saved evidence without starting a compiler, decompiler or worker. |
| `python3 -m recon auto blockers` | Rebuild the private blocker ledger and list shared issues, their assigned symbols and waiting functions. No builds or worker calls. |
| `python3 -m recon auto discover` | Refresh the private list of eligible owners and reasons for exclusion without compiling or calling workers. |
| `python3 -m recon auto expand --units 2 --limit 1` | Examine up to two owners and dispatch at most one function. Omit the function limit to measure new files without workers. |
| `python3 -m recon auto recheck --unit 33:85` | Replay the enrolled file and its dependencies without workers. |
| `python3 -m recon auto repair --limit 1` | Try one supported declaration change from retained evidence in the continuation. |
| `python3 -m recon auto profiles --limit 4` | Complete up to three discovery builds and one independent validation. |
| `python3 -m recon auto globals` | Replay the evidence for [unresolved globals](data-owners.md#global-prerequisites) and list possible defining units. |
| `python3 -m recon auto templates --limit 1` | Rebuild a [shared weak function](linkonce.md#compiler-controls) and test one new setting across the observed copies. |
| `python3 -m recon auto bulk` | Compile the converted reference in bulk and refresh the [ledger of exact functions](bulk.md). Add `--apply` to install the source of those functions and build it. No worker calls. Add `--plan` to show what the next passes would ask, without compiling or writing; `--sessions TIER COUNT` serves jobs by [sessions](bulk.md#sessions), which are worker calls. |
| `python3 -m recon auto console` | Count bounded bindings by file and show the current automatic batch totals separately from verified progress. |
| `python3 -m recon auto console --dashboard` | Refresh the [local dashboard](#local-dashboard) of experimental matches and unresolved layouts. |
| `python3 -m recon auto console --unit 33:6213 --limit 32` | Compile one private C++98 expansion of up to 32 bindings and measure the emitted methods. |
| `python3 -m recon auto advance --units 1 --limit 2` | Run a bounded pass with one additional owner and a shared budget of two function dispatches. |
| `python3 -m recon auto supervise --passes 2 --units 1 --limit 3 --apply` | Run up to two passes with a total budget of three function jobs. Install only independently verified changes. |
| `python3 -m recon auto windows --compile` | Compile the current shared production sources for the Windows dedicated server and record a provisional comparison. Omit `--compile` for an offline replay. |
| `python3 -m recon auto bootstrap` | Preview the first complete production units. Add `--apply` to request installation after validation. |
| `python3 -m recon auto promote --units 2 --limit 1` | Try up to two new production units with one completion proposal per file. No worker calls. Add `--apply` to install verified changes. |
| `python3 -m recon auto promote --unit 33:571` | Select one unmapped continuation or enrolled file, including a previously blocked file. |
| `python3 -m recon auto eligible` | Inspect production mappings for exact checkpoint bodies. |
| `python3 -m recon auto publish --symbol 33:51921 --unit 33:85` | Request an independent production comparison for a mapped pool body. Omit `--unit` for the continuation. |

Create `state/auto/pause` to pause between functions. Remove that file and
repeat the run command to resume. An interrupted worker retains its job
identity and attempts. The last dispatch describes the recorded process and
its job manifests. A stale dispatch after interruption can be resumed with
the same command. While a job runs, its costs appear separately from the
group totals. A budget pause includes completed attempts in the group
totals. Unknown delivery or cost can block further requests under the
configured spending policy.

### Replaying queues after a matcher change

Ordinary commands reject a queue from another matcher. With the supervisor
idle or paused between two passes and the new studies prepared, a maintainer can use
`recon.auto_migrate` under `journal.run_lock(config.root)`. Call
`stage(config, work)`, `finalize(config, work)` and `install(config, work)`
in that order, using a fresh absolute directory under `cache/` for
`work`. Start from a guarded Python entry point for parallel comparisons.
The first two calls leave live queues untouched. A stopped replay can
reuse checked intermediate results while the inputs are unchanged.

Staging freezes the pilot again and checks the original, compiler,
options, sources and population. It compares each measured baseline
and working snapshot with its recorded runtime inputs. Two identical
inputs share one measurement. New object hashes and diagnostics stay
with the new observations. Scores, dependencies, comparison facts and
verdicts must agree. Prior compiler failures remain blocked.

Finalization replays the method selections, links each retry to its
original owner and checks the worker accounting against the supervisor.
Installation checks the live and staged hashes again and moves the
previous queues into `work/archive`. The original claims, worker jobs,
publication receipts and spending records retain their identities.

### Supervising repeated passes

`auto supervise` runs in the foreground under the coordinator lock. Without
`--passes` it continues until it reaches the job limit, runs out of work,
encounters a stop condition or sees an unchanged pass. The default is one
file per pass for each of discovery and promotion. A positive `--limit`
enables workers, with three function jobs per pass by default and one total
limit for the run. Each job can include multiple attempts and model tiers.
Omitting `--limit` allows local measurements only. Omitting `--apply`
previews production comparisons. With Git publication configured, supervised
worker jobs require `--apply`. Dispatch requires a validated compiler study.
An applying supervisor can also [update the installed bulk source](#automatic-bulk-source-updates)
between passes. This step has its own switch and uses no worker allowance.

An applying run with a positive job limit starts with a publication pilot.
The coordinator tries local repairs and whole files first. After a batch of
deterministic rejections has been saved, a worker may start in the same pass
if the production inputs are unchanged and no integration is pending. Changes
to production, failed delivery and infrastructure errors stop fresh dispatch.

If the compiler reports different project dependencies from a proposed file,
the coordinator repeats the build in a fresh directory. Only identical
dependency reports and object bytes with unchanged queue and production inputs
let it defer that file. The private record under `state/owners/blocked/` lists
missing and unexpected paths. A changed candidate, a changed dependency or a
new header that can shadow one of those inputs triggers another comparison.
Unrelated workers can continue. The rejected object earns no match credit.

Until a verified source change reaches its destination, at most 25 fresh
function jobs can start, one per pass. Earlier pilot reservations count
toward this limit. A function in an existing production file takes priority.
For new files, every unfinished body must be ready and the entire set must
fit the remaining allowance. Fewer measured unit gaps take priority.
A file that can supply a requested dependency can also qualify. The
independent checks for data, linkage and other unit properties still apply,
as do the per-job attempt and spending limits.

With Git publication enabled the pilot needs a successful push including a
verified change under `src/`. For local installations it requires a production
change and a successful dashboard rebuild. A successful pilot releases the
remaining job budget for this run. Otherwise the coordinator can continue
local checks and stops as blocked when it runs out of work. Inspect
`pilot`, `last.local_only`, `last.owner_trials` and `last.ledger` in the
supervisor status. The latest counts for shared issues and notifications
appear in `last.issues`. An unfinished pilot retains its used reservations across
restarts. Resume an interrupted pilot pass with the same options.

The supervisor records each function reservation before the worker starts
in `state/auto-supervisor.json`. Repeat the same command after interruption
or a pause to recover the existing reservations. Add `--resume` to require
recovery of the same run, including after resolving a blocked pass. It
refuses changed command options, missing checkpoints and exhausted runs.
An idle Linux publication run with a passed pilot can resume explicitly
if the pass and job allowances have room and the last pass finished.
This lets new admissions or repairs use the original remaining allowance.
Without this guard, changing the options or starting again after a
terminal result starts a fresh run allowance. This cannot refill an
unfinished publication pilot. Prior queue outcomes, attempts and
publication receipts remain in effect.
`auto status` includes the latest pass summary. An SSH timeout or transport
exit 255 gets one retry per pass by default. Use `--retries 0` to stop on
the first transport failure. Model delivery and attempt recovery remain
under the worker protocol.

### Automatic bulk source updates

The following defaults belong in `[run]`. To enable updates, set
`bulk_publish = true`, configure [source delivery](#pushing-accepted-source)
in `recon.local.toml` and run `auto supervise` with `--apply`.

```toml
[run]
bulk_publish = false
bulk_publish_min_exact = 500
bulk_publish_hours = 12
bulk_publish_max_loss = 0
```

The supervisor compares the [bulk ledger](bulk.md#results) with its committed
version. Each newly exact original address counts once, including aliases.
An update is due when either limit is reached. `bulk_publish_min_exact` is
a positive integer number of new addresses. `bulk_publish_hours` is a positive
number of hours since the last ledger commit and can be fractional. The time
limit still requires at least one new address. The fresh corpus measurement
must meet the same rule before installation.
Without a committed ledger the first comparison starts at the current commit
with an empty set of addresses.

The coordinator checks after a completed pass, including the last allowed
pass. It holds the run lock and waits for a boundary with no active requests
or pending production integration. A submitted batch can stay open.
The update runs no model and grants no publication pilot credit.

The installation and build follow `auto bulk --apply`. The full production
measurement of `bf2-linux-ia32` supplies the progress pages and commit totals.
The loss limit counts previously exact **function symbols** missing from
that measurement, even when the total has grown. A nonnegative integer
`bulk_publish_max_loss` allows up to that many losses. The first comparison
rebuilds the committed source to recover the symbol identities and checks
the result against published progress. Later comparisons reuse those identities
only while the published measurement and production inputs agree.

An excessive loss restores the published files and prevents another attempt
until the corpus changes. An installation, build, measurement, render or
commit failure also restores the files. The supervisor continues. Its log and
the `source_update` field in `auto status` show the outcome and reason.
A pause or interruption
before the branch moves allows the next applying start to repeat the update.
After the branch moves, recovery finishes the index and delivery without
another installation. Keep `state/auto-source-*.json` intact. These private
files hold the checkpoint, the comparison baseline and any bulk edits saved
across a rollback. The next bulk pass can use those edits again.

### Measuring throughput

Use `verified_bytes_per_hour` in `auto efficiency` to measure production
throughput on the Linux IA-32 server. The `production_window` records the
change in verified bytes and function counts between dashboard observations
during this invocation. Resuming starts a new window. A measured zero
means the verified byte count stayed flat. Missing observations, inconsistent
counters, or a change of program or judge leave the rate unknown.
Private comparisons and partial bodies earn no production bytes. For a
target of one percentage point per day, divide the server's unique function
bytes by 2,400 to obtain the required hourly rate.

`auto efficiency` joins the saved reservations to worker manifests, including
separate reservations for retries. It counts each recorded request once.
The numerator includes unsuccessful requests with a recorded price. The
two denominators count distinct functions solved by a worker and distinct
units published by this supervisor. Baseline matches do not count as worker
successes. A function can match while its file still awaits verification.
After an interrupted push, the reports can recover a file count from the
applied owner receipt in the recorded local commit. They count each owner
once, even if both the original pass and the recovery reported it. Editing
a function in an existing source file adds no new unit.
An empty denominator gives `null`. Pending requests, unknown charges or
missing manifests leave the full cost unavailable. Fields beginning with
`known_` sum just the recorded charges. Repeated source and truncated output
are breakdowns of that spend. Command runs contribute time only.

When a run includes instruction-guided retries, `instruction_retries`
shows their claims, attempts, API requests, charges and exact results.
`improved_functions` counts a function once when the worker's retained
body beats both the current source and any locally rechecked candidate
without losing verified facts. `percentage_points_gained` sums those
improvements across functions. Only verified matches count toward the
production dashboard.

The separate `production` entry shows the most recent validated Linux
dashboard totals across runs. It includes exact functions, exact bytes,
complete units and partial units. It is `null` when the dashboard cannot
be validated. Local comparisons can increase those totals during a pass
with zero worker claims.

The `activity` section reports the current phase, last source build and
running counts of built, cached and failed source objects, including builds
on the configured compilation host. These counters include repeated checks.
File trials, repairs and local-only passes update at pass completion.
`first_pass` marks where local accounting began when resuming an older run.
The report also includes the pilot reservation count and stop reason.

**Watching Linux reconstruction.** In another terminal at the checkout
root, run `python3 -m recon.auto_live`. The viewer polls once a second.
Press Ctrl-C to leave the supervisor running. Use `--once` for a snapshot
and `--pending` to include up to ten outstanding weak symbols.

Run `python3 -m recon.auto_live --pause` to request a graceful pause.
The viewer reports the request immediately. Wait for `Supervisor paused.`
before disconnecting the compilation host. The request creates
`state/auto-next/pause` so that a temporary maintenance checkpoint
cannot clear it. Repeating the request leaves the supervisor paused.
To resume later, remove your pause marker and start the supervisor
with its original options and `--resume`.

The opening report shows the last completed pass. Further reports name the
source file, function or weak member when the local evidence identifies it.
A staged file can belong to another local build. Short builds can finish
between polls, so the build count can advance by several while the viewer
shows only the last completion. The queue lists possible repairs. A local
acceptance still requires production verification. The production dashboard
and private scheduling ledger refresh independently. Only the production
totals contribute to the displayed changes in verified bytes and functions.

**Measuring reconstruction.** The `attribution.window` section of
`auto efficiency` starts with the first instrumented applying supervisor
checkpoint and survives a restart. Its `new_bytes_per_usd` divides newly
verified production code bytes by function and class review request
costs in that window. Failures and escalations contribute to spending.
Earlier work can reach production during the window. Wall hours include
compilation, verification, waiting and pauses between resumptions. The
clock stops at a recorded stop. Unknown charges leave cost rates null.

Each delivered comparison records exact symbols, address intervals,
normalized source body hashes where slots exist and changes from the
preceding build. When publication is configured, credit waits for
delivery. An unchanged verified baseline earns zero. A missing baseline
or gap in measured comparisons leaves the gain unknown. Overlapping
aliases cannot multiply byte credit.

`auto attribution` also groups currently mapped functions by their source.
It recognizes reference baselines, mechanical rewrites, checked decompiler
expressions, worker candidates and dependency repairs. Missing or
conflicting origins remain unclassified. Compiler-generated functions
and symbols without individual C++ slots can appear in the joint totals
without a unique author. A prompt receives production credit only for a
matching owner, symbol and body with a unique supporting claim.

A model receives credit for its own winning request. A prompt group
includes the entire claim, including escalation. Only claims started
within the window receive prompt-specific new production credit.
Older prompts remain unversioned. Historical packet contents and effort
are reported only when their original hashes can still be checked.
The private ledger under `state/auto-attribution/` contains checksummed
claim records, production comparisons and source attribution. It stores
hashes and observed facts, omitting prompt text, replies and credentials.
It cannot grant matches, authorize spending or affect job selection.

**Comparing prompts.** Set `prompt_experiment_percent = 10` in the local
`[run]` section to assign 10% of fresh automatic Linux HTTP function jobs
to each of two groups. The control uses the standard instructions. The
treatment asks for one change explaining the first differing instruction
while preserving the matching prefix. The remaining 80% follow the ordinary
route. The default is zero and the maximum is 50. Allocation uses a stable
hash of the experiment, original program and symbol. A saved session keeps
its group through escalation and recovery. No extra job or attempt is
created. The publication pilot, manual work, scoped recovery and earned
retries are excluded from new experimental assignments. Design instructions
stay unchanged.

Each experimental request records hashes of the common template,
instructions, variant and composed prompt, plus the model, effort,
evidence sections and available graph counts. The detailed report shows
the raw groups. `comparisons` additionally pairs completed control and
treatment groups using the same initial model, effort, tier, template,
allocation, evidence and bands for size, open dependencies, indirect
calls and initial match. Sizes split at 64 and 256 bytes. Open dependency
counts split at zero and seven. The initial match splits at 80%.
Unknown graph counts stay separate. Each comparable group is weighted
by the smaller arm. `exact_rate_difference` is treatment minus control,
expressed as a fraction. Without comparable observations the list is
empty. Supplied evidence alone cannot tell which hint caused a match.
Small samples are descriptive and never change prompt selection.

To overlap independent work, set the following keys in the existing
`[run]` table of the ignored local configuration.

```toml
[run]
http_only = true
parallel_jobs = 3
compile_workers = 4
```

`parallel_jobs` defaults to one and accepts one through twelve. The
supervisor can dispatch one function from each of several isolated queues
together when the models of every tier are
[guarded HTTP keys](workers.md#direct-text-requests) or
[bounded command text routes](workers.md#text-requests-through-a-command), and
the sessions of every tier are bounded
[session entries](workers.md#session-entries).
Each key needs either provider-managed spending or a positive daily limit
and bounded outputs. Jobs sharing a local cap reserve estimated costs
before sending. A command text route needs a limit pattern and its local
`parallel` and `daily_requests` values, a session entry an `environment` list
and the same two values, and `http_only` refuses both. Other agent commands
keep the job sequence serial.
The admission and total job limits still apply. An interrupted batch
replays alone before fresh work. The supervisor waits for each group to
finish before reranking, verifying production or publishing. A pause file
prevents new work and allows the current jobs to checkpoint.

`jobs_per_pass` accepts one through 24, and up to 768 while the first model of
a tier has [batch settings](workers.md#batch-requests). The larger value also
applies to every stage after the bulk stage. The supervisor saves each pass's
allowance before reserving jobs. Resuming keeps the current allowance and
all previous debits. The publication pilot still admits one function at
a time. With `workers_first = true`, a validated applying supervisor can
dispatch private batches before the expensive production comparisons.
Interrupted production transactions always recover first.

After the publication pilot, a supervised pass with a positive job limit
tries eligible console files and shared header consumers first. If they
take fewer than `--units` slots, ordinary owners can fill the remaining
slots in the same production transaction. The scheduler ranks provider
groups against the remaining capacity. For example, with four slots and
one shared header conflict, up to three ordinary files can still be tried.
Every selected file counts toward the limit, including rejected files.
The compiler checks ordinary files against any staged header changes.
Without an eligible priority file, the usual mapped body checks and owner
selection run in their original order.

For fresh work after the publication pilot, `near_match_attempts` can be
set from one through eight. Eligible functions with at least 80% agreement
move ahead within their ordinary or fallback queue and use the large tier
with that attempt ceiling. Random selection applies this preference only
within each dependency group. The selected route and bound persist with the
session. A zero or absent setting leaves ordinary routing unchanged.

If a model leaves its tier while an automatic job is paused for budget,
the coordinator can finish the job using its saved comparisons. This
requires completed, priced replies, unchanged task inputs and no pending
answer or other saved job. The original measurements and charges stay
with the old route. Fresh work follows the current tier settings.

`compile_workers` defaults to zero. Values from one through four enable
[SSH reuse](remote.md) with that many connections to each configured build
host. Independent jobs share the connections of all hosts, and the
supervisor sizes its compiler work by their total. It can also split a
private multi-unit build across the connections. It uses the same
calibrated builder for each group and checks the program, description and
full unit list before
joining the manifests. The compiler cache still scans dependencies on
hits. The installed dashboard build splits those scans across the same
connections. It keeps empty file records, restores the original file order
and rechecks the program and production inputs before replacing the
manifest. Joint production checks can separately reuse verified objects
within one applying supervisor.
These two concurrency settings can change between invocations of the
same interrupted run without resetting its reservations.

### Class evidence and private proposals

The optional Linux class review requires a validated applying supervisor
with a positive function allowance, a passed publication pilot and a
design tier using a capped HTTP key. Set `class_jobs` from one through
three, below `parallel_jobs`. Set `class_budget` to a positive whole amount
in the same units as the key limit. Both default to zero. Design requests
use a separate allowance within the shared cap and the same accounting
period, including any local `spending.cumulative_since` date.
They consume no function reservations. They share network slots with
the body workers and may continue during compiler and publication checks.
New sends stop at the configured cutoff, on a pause or on an unknown charge.

Under `state/auto-classes/`, `inventory.json` records original symbols,
direct bases, virtual targets, observed getter accesses and differences
from pinned declarations. `drafts.json` collects convertible C++98 header
drafts. Multiple classes can share a header. Each family request includes
bounded original instruction excerpts and related declarations. The
private job folder keeps the packet, charge receipt, answer and any
validated proposal. Identical packets reuse paid answers. `status.json`
reports progress and stop reasons. The scheduler stops the review after
three consecutive invalid responses.

The proposed declarations, return types and layouts are hypotheses.
New worker packets may quote bounded observations for their own class.

In the local `[run]` section, `dependency_share_percent` defaults to zero
and accepts whole percentages up to 50. A positive share prioritizes
drafts for measured functions with type, dispatch or dependency blockers.
Only reviews with an exact draft hash in a private consumer's compiler
inputs may use a share of the remaining key budget above `class_budget`.
The coordinator deducts other charges, the base allowance and pending
holds before calculating that share. The overall cap stays fixed.

A matching program and ledger checksum are required. The coordinator can
test a proposal in a private queue if the current compiler receipt names
the exact draft and the function still needs that declaration. When work
runs out it can wait up to 30 seconds for a proposal. A change must survive
repeated comparison without losing prior evidence. The normal ownership
and publication checks still apply.

With class jobs and a positive dependency share, the scheduler checks
saved specialist answers after local comparisons and saved body retries.
It checks at most twice the file limit per pass, up to eight independent
queues. It selects one answer per queue and refreshes the affected
consumers after the first successful edit. If no saved answers qualify,
it can request up to the same limit, further bounded by `class_jobs`.
Requests run in sequence under the design route, class allowance,
pending reservations and overall cap. An active class review, a pending
replay, an interrupted job or an accepted local repair takes precedence.

A request identifies one measured declaration, an event registry helper
in a recognized draft, or one missing weak member with a known strong
definition. It includes the pinned compiler inputs, original instructions
and available failure evidence. The response can replace a single
existing declaration or propose one function body. The coordinator
controls the paths and placement and checks diagnostic locations. Each
input can receive a second proposal only after a compiler rejection or
measured failure. The compiler excerpt starts at the first error found
in the first 256 KiB and includes wrapped identifiers. Weak members get
their own content and binding checks and a short instruction comparison.
Registry helpers may use shift assignments with constant counts from 1
through 31.

When a member moves into a header, its original direct `Core/Ids.h`
include can follow it if the compiler recorded the same header. A read
of a linked identifier can reuse an installed external declaration only
when the original symbol, type and stored value agree. If this lets a
previously rejected answer compile, a saved follow-up remains eligible
when the inputs, rejected answer and earlier compiler failure all match.
Additional local diagnostics can accompany a saved provider answer if
the queue still records the original compiler failure for that member
and verifies the earlier feedback. A changed input invalidates the answer.

Completed responses persist under `state/auto-classes/jobs/family-specialist-*`.
A new decline allows one more scheduling pass. An unchanged response or
an unanswered request cannot keep the supervisor running. Private edits
must reproduce their results on a second build, preserve earlier evidence
and pass ordinary production checks before publication.

### Continuing the supervisor

Newly measured or rejected files, queue checkpoints, production changes
and cached failed owner comparisons allow another pass. Repeated reports
and unchanged failures do not. A dashboard error stops publication.

The scheduler can fill unused file admission slots even with a full
worker batch or a tentative fallback offer. It checks additional methods
against the server branch and original symbol boundaries. Existing saved
plans keep their original inputs. A pause or unfinished replay takes priority.

For an otherwise skipped file, a method can be indexed in a different
reference source. The scheduler requires a unique address and prototype,
a contiguous group under the original ELF owner and unambiguous includes.
It preserves line positions and rejects overlap with earlier candidates.
The plan records the secondary path and hash under `split_source`. These
files still need ordinary baseline builds and comparisons.

An exhausted supervisor records `idle_analysis` with counts of uncovered
work and possible next checks. An external watcher can use these counts
to select up to three distinct approaches per run between verified gains.
Repeating a failed comparison or adding private candidates does not reset
the limit.

Use `--windows` to check the production source snapshot after a pass,
reusing a current Windows comparison and checking again after the source
or build mapping changes. The Windows result is reported separately and
cannot award production credit. The supervisor summary in `auto status`
sets `windows.current_inputs` to false when its comparison predates a
source or mapping change. Use `auto windows` for the current replay.
The supervisor also checks the shared compilation against the dedicated,
client, diagnostic and editor images. Independent editor probes can run
even when shared compilation is blocked. Each supervisor invocation tries
at most three fresh probes, bounded by `--units`. These use no worker jobs.
The `probes` entries link to separate reports. Provisional PE observations
cannot change the Linux queue or keep a pass running by themselves.

## Reading the measurements

The queue checks the listing against original ownership, ignores aliases
and weak definitions, and maps ordinary definitions by scope, parameter
types and qualifiers. Unsupported constructs and ambiguous overloads stay
outside the selection. The coordinator marks existing bodies without
adding lines. The source hashes, slots and two ordered populations live in
`state/auto/plan.json`. Selection takes one function per file in turn,
ordered by original address within each file. It does not use scores.
Within a population, shorter outstanding functions run first.

Discovery can also admit a file whose only indexed bodies are the three
strong destructor variants of one class. It checks each linked name,
address, extent and prototype against the same file. The complete-object
entry (D1) identifies one source body. The deleting and base-object entries
(D0 and D2) remain part of the full unit comparison. These families receive
no independent worker jobs. An isolated projection of the template leaf
used by DynamicBundle keeps unrelated declarations out of its header set.
All emitted definitions, data and initialization still need independent
verification before publication.

The frozen source contains 125 mapped bodies. Of the first 100, 50 match,
22 differ and 28 lack complete verification. The initial working-tree check
restores a missing constructor and script method to their original location
in Camera.cpp using two pinned reference files. The constructor emits two
variants. The judge can then establish the file's full sequence of 45 strong
symbols. A separate startup object supplies evidence for the hidden runtime
handle in the five files that reference it. These changes raise the pilot
to 59 exact, 37 different and four unverified before worker changes.
The 25 reserved bodies have 16 matches and nine differences at that point.

A local check then tries the shared release assertion in both overloads
of `CollisionMeshTemplate::getValidLod`. It uses the mapped slot and the
active geometry's vector size. The mutable overload still indexes directly
and the const overload still clamps. Both match on two comparisons of the
combined file, adding 114 bytes and bringing the pilot to 61 matches before
model work. The predicate is a hypothesis. Release code cannot identify the
exact editor expression. A parked worker outcome remains in the history
even when this check subsequently resolves that function. All counts
refer to the isolated study.

The queue dispatches only measurable differences. It compares a distinct
indexed body first when available. Workers see the current source, original
listing, declaration hints and comparison diagnostics. The configured
size tiers escalate on misses. Each visit of a tier whose job has sent no
request yet takes the first of its entries which takes a request now; a job
keeps the entry of its first request, see the order of a tier under
[text requests through a command](workers.md#text-requests-through-a-command).
Header requests can reach the design tier and are retained for review.
Workers cannot publish headers. Each accepted
body needs another exact comparison without lost unit facts. The source
write has a durable intent so recovery works on either side of the rename.
An identical nonmatching source within the same task reuses its comparison
only while the inputs still agree. This consumes the submitted attempt.
Failed attempts and their strongest candidates remain in private state.

`baseline.json` records the first build. `run.json` records the current
source hashes, completed jobs and the latest full comparison under
`checks/`. The status command counts exact functions and their original
byte sizes. A 100% provisional score remains unverified. A byte match
cannot recover spelling or establish the contents of optimized-out code.
Review the candidate source before considering publication. Production
requires a separately validated profile, applicable matching gates and
ordinary reviewable receipts.

## Continuing after the reserved group

The continuation uses `state/auto-next/current/src/`. Its pilot column
contains the completed queue's entire population. Its remainder column
covers additional definitions from previously measured validation units.
Count each definition once. Adding the two queues' scores would count
the original functions twice. The working tree includes a nested geometry
type proposal and a file-local matrix compiler experiment. The startup
provider stays pinned to the original settings. These proposals must
preserve every previously verified fact.

The engine checks the study selection, source hashes, listing and ownership
before marking additional definitions. It excludes unrevealed validation
studies and only accepts the same target and compiler setting. A retained
body needs its old comparison, identity and hash. The engine measures it
again against the new tree before dispatch. A match can finish locally.
All declarations are partial hints from actual header dependencies.

The coordinator persists up to three eligible differences at a time.
It replays their translation units before selecting more. It stops at the
requested limit, a pause, a budget stop or exhaustion of the frozen inputs.
A bounded continuation can spend its remaining dispatches on additional eligible files. Without a limit, each
eligible difference in the frozen continuation can consume one bounded
routing sequence. Repeating the command resumes a partial batch
and skips completed jobs. The continuation does not train a new compiler
profile or authorize production publication.

### Local procedure evidence

The coordinator runs the local analysis command directly. Configure its
argument list in `rea.command` and runtime paths in `rea.env` in the local
file. Workers receive bounded observations in their packets. They need no
analysis connection. `rea.startup_seconds` bounds each command, including
any initial import. Set `rea.on_demand = false` to keep automatic dispatch
in cache-only mode. Explicit preparation commands can still fill the cache.

Run either inventory without a bound to inspect coverage. Add `--limit N`
to cap new requests or `--all` to prepare the entire selection.

```sh
python3 -m recon analysis programs
python3 -m recon analysis programs --all
python3 -m recon analysis queue
python3 -m recon analysis queue --all
```

* `programs` checks pinned images, including editor targets and the separate
  `_r` references. It imports each distinct available image once and checks
  the packed project and its manifest under `cache/analysis/`. Use repeated
  `--program ID` options for a subset. The serial importer can run alongside
  the supervisor. Queries for the same image share an exclusive lock.
* `queue` uses the scheduler's measured, eligible Linux IA-32 functions.
  It checks the provider, operation, binary digest, address and function
  identity before reusing pseudocode under `state/analysis/`. Use repeated
  `--symbol ID` options for a subset. Queue preparation needs an idle
  coordinator. It makes no model requests and reserves no jobs.
* Create `state/analysis/pause` to stop explicit preparation between requests.
  Remove the marker and repeat the command to continue. Inspect the JSON
  report for unavailable inputs, rejected caches or failed requests.
  Partial or cancelled runs exit with status 1. A project alone establishes
  neither a function boundary nor a match.

Before reserving a new batch the scheduler prepares its procedure listings
and updates the private index under `state/rea-index/`. The index joins
byte-checked direct calls and jumps, incoming references, unresolved indirect
sites, possible first-argument accesses and type observations with production
and pinned reference declarations. Instruction coverage and supported operand
forms limit the graph. A matching field offset can still have a conflicting
width. Hidden result storage can occupy the first argument. Neither an offset
nor a table slot identifies the receiver on its own.

Before a new automatic job uses a model, the comparison loop checks
the existing candidate. If it remains unmatched, a complete cached
procedure can suggest a small expression such as a constant return,
typed field access or sentinel conversion. The generator requires the
actual method signature and checks its declaration inputs against compiler
hashes. It emits ordinary expressions using the declared names. Unknown
forms, stale observations and duplicate bodies are skipped. Any exact
candidate must still pass fresh comparison and preserve earlier facts.
Interrupted jobs retain their saved attempts.

| Tier | Maximum pseudocode budget in bytes |
| --- | ---: |
| Small | 4,096 |
| Medium | 8,192 |
| Large and design | 32,768 |

Long excerpts keep whole lines at both ends and mark the omitted range.
Each packet can also include up to 1,800 bytes each of graph and declaration
hints and correlated type observations. The overall packet limit takes
precedence. The coordinator freezes each tier's decision before dispatch,
including omissions. Large and design share one decision. Previously issued
packets keep their contents. Only independent compilation and comparison
can earn credit.

Use `python3 -B -m recon.auto_math` to compare matrix settings and the
separate zero-store proposal. `python3 -B -m recon.auto_data` replays
external storage references from the original queue's cached objects.
It concerns only the references which the function judge leaves
unresolved; an undefined name of uninitialised program storage which
meets the name rule of [function matching](match.md) is established by
the name and never reaches it.
When an equal, named read-only operand accompanies an unresolved BSS
reference, the diagnostic checks both operands and reports only the
pending allocation. Every pending range must still be accounted for.
Ambiguous ownership remains unverified until defining objects provide
the required evidence.

## A bounded pass

A supervised pass starts with the [bulk comparison of the reference](bulk.md)
and returns to it until it has no jobs left. The stages below follow then.

Once the original pilot and reserved group are complete, `auto advance`
checks the [registered compiler study](dice.md#component-lifetime-validation),
tries a retained type request and measures one more source file by default.
It makes no model calls without an explicit positive `--limit`. With a limit,
it resumes interrupted work and shares the dispatch budget between the
continuation and all eligible measured files. In production, `--units`
bounds new baseline builds per pass. Previously measured files do not
consume those slots. Each fresh draft is compiled and checked before it
can receive a worker request. The same bound applies separately to local
prerequisite trials on measured files and to production promotions. A dispatch
can include several worker attempts. Each completed batch with a parked
function can trigger one more local declaration trial. Repeating the command
continues from disk. No background service starts.

The pool lives under `state/auto-pool/units/<file-record>/current/src/`.
The reference index locates a source blob in the pinned revision. Admission
requires a unique source and original file record, an independent match of
address and signature, non-overlapping original bytes, a marked definition
and a convertible include closure. The reserved wrapper and component files stay
outside this selection. An unsupported file has a recorded reason. A failed
compiler invocation for a source is separate from a host or identity failure.
Only measured files enter coverage. The status command counts the earlier
pilot through the continuation, then adds the disjoint pool.

For duplicate filenames and differences in capitalization, discovery pairs
strong definitions with unique index entries by address and signature. All
usable entries for the file must agree on one unclaimed path. The reference
spelling locates the input. The original file record supplies the spelling
for the compiler. Two pinned trigger managers use different containers, so
their iterator conversions also check their respective declarations.

The catalog groups shared compiler failures by header path and content hash.
It lists the affected files and function counts, including groups with no
known repair. Supported Linux retries use separate `-headers` queues tied to
the original plan and failure. They preserve the failed inputs and inherit
their pause marker. Recovery comes first. Among new builds, a repair for
more functions takes priority. A missing `<cstdint>` can use the C header
and global fixed-width names. The pinned file manager draft uses a single
inherited virtual pointer and checks the 68-byte server allocation. This
size check leaves method signatures subject to independent verification.

For a rejected source with a matching sibling header, discovery also tries
groups of ordinary out-of-line methods. It resolves overloads against the
original signature before and after extracting each definition. Conditional
methods, unbalanced scopes, unsupported extensions, ambiguous mappings and
files without a usable declaration remain excluded. Definitions retain their
original namespace and order. A group in a gap between file records must
touch the appropriate edge and contain no holes. The unit matcher still
has to establish ownership from the compiled object.

Before freezing a new group, the compiler can identify methods with missing
dependencies by line number. Up to five trial builds may remove complete
methods and recheck the remaining boundaries. A successful reduction saves
only the original draft digest, the omitted symbol identities and the
resulting plan digest in `method-selection.json`. Discovery regenerates the
input from the pinned source on every replay. A selected group goes through
ordinary baseline compilation, checkpoint comparison and production guards.
A failed trial or an exact isolated function confers no publication credit.

Discovery keeps existing conversions intact. For a skipped draft
it can retain simple callback, array and map declarations, normalize a
template parameter or remove inactive client declarations under the dedicated
build settings. Linux IA-32 drafts can select width-specific layout checks
and a dedicated type alias with a supported declaration. The compiler
still checks the retained sizes and offsets. Ordinary opaque enum drafts
require parameter declarations in headers, a unique definition and no
other uses in the file or its include closure. For six reviewed weapon and
projectile enums, the server can instead check shared C++98 declarations
against four-byte accesses. Each declaration has a size assertion. The
converted headers must match the reviewed hashes and additional uses must
pass scope and signature checks. Enumerators and signedness remain unknown.
An unsupported use can exclude a whole isolated method if the remaining
methods still satisfy the ownership checks.

For previously rejected sources the Linux server profile
can select literal `#if DEDICATED` and `#if !DEDICATED` branches when the
build unambiguously sets the switch to one. With the registered server
compiler and a restricted set of options, it also recognizes the conjunction
of dedicated mode and an absent client compiler macro, and its two literal
negations. It can also select the non-Windows arm of a literal
`#if defined(_WIN32)` even in a file without a dedicated switch.
If an entire source still fails conversion, isolated methods may come from
the selected server branch. This fallback accepts only known literal guards,
preserves line positions and checks the full conditional structure before
extracting definitions. An unknown condition, even in a discarded branch,
prevents the projection. Existing successful plans take precedence.

When ordinary conversion of an unpinned header fails, the same profile
can retain simple method declarations, select a paired type alias or
preserve width assertions for the target. Field and virtual declarations
cannot be selected this way. The projected header must pass conversion
and the ordinary checks on the whole include closure.
It checks both arms against the source rules. Discovery preserves line
numbers and rebuilds the affected include graph. A pinned draft with a
known three-argument vector constructor can use C++98 direct initialization.
These conversions establish no layout or match facts.
The measured examples cover StatsMonitor, ClientInfo and
SimpleSoundTemplate. Seven of their ten bodies match on the first build.
A worker also matches `ClientInfo::getNetBuffer`. The four matches in
SimpleSoundTemplate cover 34 bytes in total. These are isolated measurements.

### Files with ambiguous boundaries

When no ordinary body qualifies, a unique indexed address, signature and
reference path may nominate an additional local compiler trial. The file
must occur exactly once among the original gap candidates. The trial keeps
only complete definitions adjoining an anchor and restores the directly
included declarations they use. The original owner remains unknown in the
inventory. The proposed file appears separately as the candidate.

The compiled definitions must form a valid contiguous claim on the correct
side of the gap. The unit matcher must pair each definition to its original
symbol. A missing pair blocks the trial. These files receive no paid jobs.
Admission still requires the regular owner comparison and joint replay.

### Console bindings

The reference generates a separate class for each binding. Its current line
numbers can differ from the original class numbers. The local inventory uses
the original scoped instances, weak methods, initializer stores and read-only
strings to recover the binding identity. A bounded emission site and a
reproducible anonymous namespace are required for an expansion. Unknown
argument types, unsupported declarations and ranged properties are omitted.

The generator recovers the local list, defaults and constructor stores from
the original initialization code. It emits ordinary C++98 for supported
activity checks, getters, setters and conversion methods. Receiver addresses,
call targets and ID values must agree with the pinned declarations. A scalar
field projection requires the same field offset on both read and write and
a corresponding named field in the reference. Unresolved layout spans stay
marked in private experiments. The compiler checks the generated functions
with the same profile as the measured queue.

An activity check through `getActiveTemplateComponent` with a single
interface identifier (`IID_I...`) requires that declaration in the
reference's `ObjectTemplateUtil.h`. A dispatch whose two arms call the same
lookup and then one member function each takes both names from the original:
a virtual call from a slot of the primary table of a class, whose entries up
to that slot must all be named functions, or a direct call from its named
target. The setter takes the property type, where an int property also
accepts unsigned int and the reverse, and the getter takes nothing. Their
names must pair as `setX` with `getX`, `isX` or `hasX`. A class lookup and a
two-identifier lookup return the implementation of the class they name: that
class is the view and its table is read. A single-identifier lookup returns
the interface `IX`: it is the view, and the table read is that of the class
`X`, only where the type information of the original leads from `X` to `IX`
through first bases at offset 0 which are not virtual. Then the table of `IX`
begins the table of `X`. A virtual view declares placeholder slots before the
named ones, so only the named slots come from the original. A view which
already has projected fields or whose names collide with declared members
gets no table, since its virtual pointer would move those fields; its
dispatch keeps only the activity check.

After the publication pilot a supervised run with a validated compiler and
a positive job limit can take one batch per pass. It checks whole small
families first, then up to 32 eligible properties ordered by the size of
their original methods. These checks do not request model jobs. A saved
receipt prevents a second selection on recovery of the same pass. A
compiler rejection is recorded against its inputs. An unavailable build
host leaves the selection pending. A change to the reference, compiler
profile, linked image or generator starts a separate set of measurements.

Manual `--limit` accepts 1 through 64 properties. `--offset` skips eligible
properties in original class-number order. Each manual invocation rebuilds
its selection. Large objects can exceed the unit checker's work bound.
The source and measurements under `state/auto-console/` are private.
The automatic totals cover distinct measured hooks in the scheduled
partition. Ordinary module functions, startup checks and unresolved
providers are reported separately. These receipts cannot grant credit,
publish source or authorize a worker.

Discovery regenerates the source independently. Alongside complete families
it can propose a subset of a larger original module, including a module
whose reference file moved. An explicit path mapping only locates a possible
source. The unique original file record, scoped instances, registration
calls, independently indexed lifecycle methods and ordinary body comparisons
establish eligibility. Ambiguous owners stay out. The generator selects up
to 32 supported bindings by original byte size, restores declaration order
and requires a constructor, activity check, dispatch and resolved layouts
for every selected binding. The queue records the selected numbers, hooks
and original population. Unselected bindings receive no credit.

For a missing module, a lifecycle method can lie in an ordinary gap next
to the file record. The compiler can try a complete run up to that record
when the registry, factory pointers, class identifiers, list storage and
intervening stream operators all have independent support. The resulting
object must establish the contiguous claim. Only the indexed lifecycle
method enters the ordinary queue. The properties use a named global
interface pointer. Both call displacements, the primary base and its
linked virtual targets must agree with the macro and the complete public
interface. The usual conversion methods still require byte comparisons.

The private queue records the exact header preimages and the last
first-parent commit touching that set. Reopening the queue verifies local
ancestry and content, even during an interrupted publication. Production
reconciles the draft with the current tree. A single unused empty enum can
receive the paired stream projection when its declared scope and width,
every output token and switch destination, every input comparison and
assignment, and the fallback range agree. The spellings are proposed C++98
identifiers. The original source names remain unknown. Competing declarations,
uses and name collisions block the edit. The header enters the ordinary
change set and requires replay of existing consumers.

Exact lifecycle slots get a production trial before more worker dispatch.
For a complete family with a missing hook provider and both lifecycle slots
exact, the first available retry can recover a single-factory module.
It regenerates the frozen projection and requires identical source and
slot mapping. It checks the linked factory, constructor stores, primary
base chain, virtual slots and paired accessors against the pinned receiver
declarations. The compiler checks the complete allocation size. Module
reference methods require their own weak emission sites, identifier reads,
reference count accesses and deallocation call.

The same retry orders the generated overrides by their linked addresses.
The stores at each list insertion must support initializing the object
and function names in the base and setting both flags in the observed
order. A changed module rule reopens eligible private rejections. Subsets
and applied partial receipts retain their own selection history.

When differing string conversions prevent integration, the compiler can
test the pinned conversion macros adapted to C++98. The linked static
variable name and direct extraction are preserved. An alternative is always
compared against the previously measured facts. The normal partial source
markers, missing provider checks, joint replay and publication rules apply.

Failed owner comparisons depend on the measured source, compiler profile,
inputs and active repair rules. The scheduler rechecks include resolution,
reused headers and relevant provider changes. A different unrelated queue
snapshot or a rejection enabling an already tested repair does not require
the same build again. These hints can skip a negative trial. Only a fresh
comparison can supply evidence for production.

#### Verifying console receiver classes

After the scheduled binding comparisons finish, an applying Linux pass
can test one group of properties on the same template class. The group
requires consistent reads and writes at the same offsets, the original
class factory allocation and base construction, named fields and access
through the pinned reference declarations. The compiler tests the size
and offsets in an isolated header closure. A failed or ambiguous probe
leaves the receiver unresolved.

A successful probe allows an isolated expansion of the existing module.
It preserves the frozen queue and records the alternative under
`state/auto-receiver/`. Only an alternative that preserves earlier facts
and improves the measured lifecycle results can enter the normal owner
comparison. Missing definitions, invalid file boundaries, registration
or shared header conflicts can still prevent publication. The last
supervisor report records the receiver trial separately from the private
console dashboard.

#### Comparing a complete module interval

Once the receiver trials finish, the supervisor can assemble the ordinary
functions of `ModuleWorldObjTemplBF.cpp` from the split reference sources.
It checks the original gap against the linked enum operators, factory and
identifier records, and recovers static object order and squad names from
the initializer. It first compares the baseline, then each saved receiver
with its verified header inputs. A receiver that exceeds the unit data
limit gets two smaller groups of console bindings. Both retain all 44
ordinary functions. The judge and its limits stay the same.

Each pass tries at most one variant. See `last.module` and the private
`ordinary/*/comparisons.json` receipts below the receiver checkpoint for
the paired symbols, exact bindings and remaining differences. A paired
symbol only establishes which function to compare. The collision checker
still uses incomplete declarations. All these builds remain private and
cannot update accepted source or the production dashboard.

#### Local dashboard

Run `python3 -m recon auto console --dashboard` to print the private Linux
IA-32 report and refresh `state/auto-console/dashboard.md`. This reads the
current automatic measurements without compiling or calling a model.
A fresh checkout reports the missing compiler baseline. Once prepared, the
report uses the original image, disassembly index and current batch receipts.
It excludes manual trials and superseded measurements. A compatible prior
automatic result can be reused after regenerating identical source and
coverage metadata against the same selection, reference, program and
compiler profile. The supervisor updates this report after each measured
batch. Verified progress always comes from the production dashboard.

The report counts matching methods and distinct original byte ranges across
batches. A property with all methods matching may still have layout gaps.
Blocker counts refer to batches at measurement time. Overlap with verified
bytes requires a production snapshot for the same source, dashboard and
original. The report gives no production credit and cannot publish source.

`python3 -m recon auto efficiency` also shows `console_experiment` when the last
supervisor pass has a private summary. This quick reading sums method sizes
and can lag the saved receipts. Use the dashboard for current unique bytes.

### Checking the header pool

`python3 -m recon.auto_header_pool` counts non-external project headers
whose converted include closures pass the server's draft checks.
`python3 -m recon.auto_header_pool --compile --workers 2` builds each
eligible root in a disposable translation unit, starting with the
smallest closures. Use `--limit 16` to bound new checks. The next
invocation skips unchanged successes and compiler failures. Changed
includes reopen the affected checks. A failed size probe can still
yield a successful include-only build.

An applying supervisor outside the publication pilot refreshes up to
one missing header probe per file slot, capped at eight per pass.
It prefers headers shared by more current drafts and requires the exact
candidate hash. A different profile or reference revision requires fresh
compiler observations. The supervisor reports the new and cumulative
probe counts in `last.header_probes`. Pending jobs and publication
recovery take precedence. Probing alone cannot keep an idle run alive.

`state/auto-evidence/header-pool.json` records the profile, source
revision, dependency hashes, compiler results and candidate class sizes.
The scheduler discounts a changed header's cost when its bytes match an
observed input. Worker hints include a size only for a class named in
the signature with the same measured project dependencies. A probe
cannot establish the original layout, approve a header change or
contribute to production coverage.

### Reusing class implementations

The compiler measures a converted source file with its header dependencies before a fresh
function request. When the current body reproduces the pinned implementation, the packet
identifies this provenance without sending a second copy. Up to three small methods in the
same class can show earlier expressions and the spelling matched in the current object.
The packet size limit still applies. These examples carry no production credit.

A supervised Linux pass can learn a bounded change to a getter or Boolean assignment from
a matched sibling and test the corresponding expressions in one compilation. The original
class, types, field names, parameters, body markers and current compiler dependencies
constrain the trial. A second comparison must reproduce every proposed match without
regressing earlier evidence. An interrupted job takes precedence. A successful local trial
holds the edited queue, other queues reading the changed files, and known direct callers
for the rest of the pass. Once mandatory saved candidates have been checked, independent
queues can still use the ordinary worker slots. The scheduler skips new class work and
fallback offers during that pass. Workers never write to a queue undergoing local repair.

The scheduler estimates the bytes that a shared missing definition could unblock from
current rejected source comparisons. It excludes already covered bodies, divides a file's
remaining matching bytes among its distinct missing symbols and combines contributions
from consumers. This estimate guides otherwise eligible work and grants no match credit.

### Diagnostic evidence

Use an inline comment such as `// BF2_r.exe line 146` after the statement when the
corresponding diagnostic call establishes a source line. The line belongs to that build.
Adding the comment must preserve the newline count. A stack allocation alone establishes
neither an assertion nor its predicate. Missing, stale or ambiguous evidence leaves the
site unannotated.

The paired image readers check the original file, method, guard, arguments and call
sequence for supported sites. The Linux compiler still has to reproduce the method under
the shared release header. Existing mapped sources can acquire verified line comments
during a joint replay. Their old object hashes must remain identical. The automatic body
and owner comparisons reject unused stack arrays and literal dead branches even when
the resulting stack frame would match.

### Instruction feedback during retries

A Linux IA-32 function job can show the instructions responsible for a mismatch.
The coordinator reads the original indexed listing and uses local `objdump` on
a temporary copy of the measured object. The source, dependency and object hashes
must agree with the cache receipt. Instruction coverage and bytes must agree with
both functions. Missing tools, unresolved inputs and unsupported listings leave
the ordinary byte comparison in place.

The comparison aligns the two instruction sequences, allowing insertions, deletions
and adjacent swaps. It resolves direct calls from relocations and checks local jumps
against aligned destinations. The feedback lists representative original and compiled
instructions with offsets relative to their own functions. A stack displacement,
register choice or encoding change costs less than changing a call, branch or operation.
The alignment score ranges from 0 to 1000. A high score can still hide a wrong constant,
call, reference or layout. Listings over 2048 instructions or two million alignment
cells are skipped in full.

When every differing submission has a usable score, the next prompt can select a body
using the mean of its byte percentage and its alignment score converted to percent.
Ties keep the usual byte winner. An exact or unresolved result, a regression or a
missing score cannot displace that winner through alignment. Advice is local to the
current comparison and appears in worker feedback and tier handoffs. The saved best
body, repeated-attempt checks, job budgets, match reports, source integration and
progress still use the original comparison rules.

### Sharing one Windows method for review

Use `python3 -m recon.scratch` from the checkout root. The command works offline.
It does not run in the supervisor. The [public service guidance](https://www.decomp.me/faq)
reserves this workflow for people. Never connect the service to model jobs, polling
or batch retries.

```sh
python3 -m recon.scratch demo
python3 -m recon.scratch targets
python3 -m recon.scratch prepare 33:45664
```

The demo is a self-contained synthetic function. Real previews use a provisional
`bf2-w32ded` range with a unique Linux symbol correspondence. They require the
pinned originals, disassembly index and reference. The symbol selects the method,
but the target bytes come from the Windows executable. Use the site profile
`win32` with `msvc7.1` and `/TP /O2 /MD`. The site compiler build is unverified.
There is no equivalent profile here for the Linux compiler.

By default the source comes from one installed body slot. Use `--reference` to
select from the pinned reference or `--source Candidate.cpp` to supply a scoped
method definition. Unsupported signatures or conditional scopes can prevent
extraction. The command isolates the implementation and its namespaces. It does
not follow includes. Supply a minimal self-contained `--context Declarations.h`
for class methods. The **entire context file** becomes part of the public
request. The tool does not copy other methods, full objects or local settings
from the project automatically.

Each preview prints a path under ignored `cache/scratch/` and a SHA-256 digest.
Review the complete JSON including comments, strings and declarations before
deciding whether to publish. The assembly uses byte directives to preserve the
linked encoding. External calls, pointer values and alignment may differ in a
relocatable object. Source line positions in an isolated function are provisional.

#### Optional manual API exchange

Replace `DIGEST` with the full reviewed digest. The following step only prepares
a local copy. It refuses changed previews and previously recorded creations.

```sh
umask 077
id=DIGEST
dir="cache/scratch/$id"
python3 -m recon.scratch request "$id" > "$dir/reviewed.json"
```

The next request **publishes a public scratch**. Run it manually once only
after reviewing the file. The raw response contains a private ownership token.
Keep it private and do not retry an uncertain creation automatically.

```sh
curl -q --fail --silent --show-error --max-time 60 --max-filesize 2097152 \
  --header 'Content-Type: application/json' --data-binary "@$dir/reviewed.json" \
  --output "$dir/reply.json" https://decomp.me/api/scratch
python3 -m recon.scratch created "$id" < "$dir/reply.json"
```

Only share the printed public URL. Open the link in `claim.url` privately in
your browser to take ownership. The importer checks the echoed settings and
source and stores a separate receipt without the token. To inspect one compiler
result, replace `SLUG` with the identifier at the end of the public URL.

```sh
curl -q --fail --silent --show-error --max-time 60 --max-filesize 2097152 \
  https://decomp.me/api/scratch/SLUG/compile | python3 -m recon.scratch score "$id"
```

The reader checks the returned target text bytes and reports compiler diagnostics
and the site's advisory score when available. Lower scores are closer. A zero
score cannot establish object identity, symbol bindings or a verified boundary.
Any suggested source still has to enter through the usual compare loop. No
scratch command writes to source, job state, progress or acceptance records.

### Comparing related methods

Fresh automatic requests can include one short example from another production file
when room remains after the target evidence. The current program, compiler receipt,
source hashes, exact body and binding facts, and complete indexed instruction bytes
must agree. Unresolved slots, tiny routines, aliases at the same address, ambiguous
ties with different bodies and unsupported signatures are excluded.

The lookup compares sets of four consecutive instructions. It preserves registers,
immediates and calls while normalizing field displacements and local branch direction.
Methods with matching parameters and qualifiers need at least four shared sequences.
For the same method name, the intersection must cover at least 35% of the union.
A different name requires 70% and a shared direct engine call. The example includes
selected differences using the original operands. It cannot grant credit or replace
the target listing. Resumed jobs keep their saved context.

Run `python3 -m recon auto similarity` to refresh the searchable Linux index.
A supervised pass refreshes it automatically. Each line names one method and a
related method in a different class. The static index can cover methods with no
verified source yet. It requires the same method name, parameters and qualifiers,
at least four shared windows and at least half the combined set in common.
Ties resolve by shared count and symbol ID. Full overlap can still hide different
field offsets or behavior. The counts measure instruction windows only.

```sh
grep -n RECON_SIMILAR state/auto-similarity/bf2-linux-ia32.cpp
git grep -n RECON_SIMILAR -- src
```

A joint source comparison can stage a `/* RECON_SIMILAR ... */` comment containing
both symbol IDs, the related signature, its mapped path when available and the
shared/total counts. The comment occupies an existing blank line or prefixes the
signature. It leaves function bodies, slot markers, assertions, original file and
line annotations and physical line numbers intact. A previously verified object
must still reproduce its original digest. The generated index is output only.
Editing its comments cannot change a trial or authorize publication.

### Parallel comparisons

Independent files can use up to four configured build channels. Local processes
compare the resulting objects against one immutable original image. The supervisor
keeps those processes between batches and discards them on image or capacity changes
and on shutdown. The coordinator consumes results in selection order. A successful
staging change invalidates speculative results against the previous source tree.
Pending transactions replay in order. Whole-program comparison and the independent
checks of previously measured bodies still guard publication.

An owner trial can move a related group of unbound virtual implementations into a
staged header together, retaining the definitions needed by adjusting thunks. It can
also restore external identifier declarations when the qualified names, values and
read-only storage agree with the linked program. Both use the ordinary trial allowance.
The compiler and joint replay must still preserve every previously measured fact.

### Choosing work

`auto schedule` shows the measured differences in `ready` and `deferred`.
Saved batches in `replay` keep their original order and checkpoint coverage.
An interrupted job resumes first. Newly eligible work is ranked again after
each checkpoint. `admissions` lists new files in the order proposed for
measurement. Requested providers come first, followed by files with fewer
mapped bodies. The reference include closure and current production file
hashes estimate how much header work each file needs.

`auto ledger` writes a checksummed snapshot to
`state/auto-evidence/ledger.json`. It covers the continuation and discovery
drafts, including build failures and files awaiting measurement. It records
the queue state, blockers, dependencies, measured gaps and selection order.
`pilot_candidate` shows the best current file for the unused allowance
in `pilot_remaining`. A null candidate means no measured file qualifies.
The supervisor recalculates the choice after admissions and local work,
using the actual remaining allowance. Saved work takes precedence.

The same command records the original Linux IA-32 symbol inventory in
`state/auto-evidence/linux-symbols.json`. Its checksum and counts accompany
the queue summary. File bytes, executable sections, sized function starts
and non-overlapping function bytes describe the original. Every symbol has
one scheduling disposition. Scheduled symbols include frozen, blocked and
unmeasured drafts. Only the ready list describes immediate worker jobs.
A weak definition with an indexed reference identifies a retained emission
site. The ownership of its source declaration needs separate evidence.
The inventory reports methods omitted by compiler diagnostics separately
from methods outside a viable file boundary. Recomputing priorities or
selecting a smaller group cannot change the original totals.

The inventory also writes `state/auto-evidence/predecessors.json` and
returns counts under `inventory.predecessors`. A task links an original
definition to a measured file, any matching declaration in its pinned
header, and later bodies sensitive to its position. Identifiable constructor
and destructor variants share a task. Unknown object contents stay unknown.
The report distinguishes absent definitions from unmarked ones and lists
extra definitions preceding each measured target. It cannot infer source
ownership from emission order alone. A missing declaration requires separate
evidence before a body can enter a queue.

Among eligible jobs, `predecessor_bytes` gives priority to earlier definitions
by the distinct bytes waiting behind them in the same file. A declaration
hint cannot reopen a parked job or create a new worker slot.

Before fresh supervised worker selection, the coordinator refreshes the
private procedure index for up to 1,024 distinct functions and writes the
ledger. The graph comes from checked disassembly. The `ghidra` count covers
only current, validated observations of individual functions. A completed
program import alone supplies no pseudocode credit. The snapshot omits
pseudocode. The scheduler recomputes priorities from current inputs and
never uses the snapshot to award a match.

`blockers` and `blocked_files` distinguish virtual dispatch, declarations,
dependencies, compiler settings, storage and body differences. The category
selects the next check. A diagnostic alone cannot establish a cause.
After interrupted work and saved batches, the coordinator prioritizes
shared blockers, missing weak providers and possible global owners
from [data ownership trials](data-owners.md).
`providers` identifies the waiting consumers. A provider still passes
the same compile, mapping and comparison checks as any other owner.

`prerequisites` lists measured pool files with unresolved work, their
providers and the files waiting on them. A parked file can receive a local
declaration trial even when it has no eligible worker. The trial checks
saved requests against the current inputs, rebuilds affected owners and
replays a successful result. An unchanged rejected proposal stays parked.
Full byte agreement awaiting storage proof can trigger an independent unit
trial even when the queue has no exact function for that file.

Within a priority group the scheduler ranks shared dependencies by
`issue_bytes`, then `issue_impact`, potential providers and retries
supported by new evidence. It counts distinct uncovered bytes waiting
on a shared repair. These estimates guide declaration, storage and
worker selection and give no progress credit. The scheduler then favors
opportunities to finish an otherwise complete file.
For ordinary work it next prefers independent functions with a complete
call graph, no unresolved or indirect sites, and only verified direct
callees. An unknown graph earns no such preference. Independent candidates
with fewer header changes come first. Remaining ties favor fewer
unfinished siblings, fewer unverified functions and
fewer other unresolved checks in the same object. The queue stores these
counts separately from the function evidence. Stale or missing object
counts produce an unknown gap (`null`) that sorts after measured values.
When ordinary work runs out, an unmapped file with one parked body can
receive one fresh sibling job per pass. Among comparable siblings the
scheduler favors corroborating evidence and higher baseline agreement.
Two unresolved parked bodies normally suspend fresh sibling jobs.
After the publication pilot, if there are no regular offers or new
admissions, the coordinator can offer one untried sibling per stalled
file. It requires a complete procedure sample with no direct edge to a
parked body. It prefers at most two callees and no open sites, or at
least 80% baseline agreement and at most one open site. A measured body
of at most 512 bytes with positive agreement and at most two callees can
also qualify with one unresolved or indirect site. Two such sites require
at least 25% agreement or a checked decompiler observation.
If three parked functions in one file each remain below 25% agreement
and gain less than five percentage points, additional fallback jobs in
that file require verified callees and no open sites, or at least 80%
agreement with at most one unresolved site. This also applies to random
selection. The scheduler checks the latest measurements each time.
If local compiler checks withdraw all fallback offers before a worker
reservation, the scheduler may try up to three replacements in the same
pass. Each must come from a different queue and undergo the same checks,
including its own temporary position sweep when enabled. The original
holds stay in force. Replacements cannot increase the paid job limit.
The supervisor records these offers in `last.refill`. Normal ownership,
header, budget and comparison checks still apply.
Independent queues can run concurrently. Each new function checkpoints
before another is selected from the same queue.

### Estimating verified bytes per worker hour and dollar

The unrestricted applying Linux scheduler uses settled requests for the
same original and checks which uniquely attributed worker bodies still
exist in verified production mappings. A second name at the same address
cannot earn a second byte credit. Each claim needs complete HTTP charges
and request durations. Unknown costs, unfinished claims, local trials
and other originals are excluded. Fewer than twelve eligible claims or
no attributed bytes leave the ordinary ordering in place.

The estimate groups functions by size, first attempt or retry and current
byte agreement. Each group borrows six average jobs from the overall
sample to reduce the influence of a lucky or expensive first attempt.
The weight combines expected bytes per dollar and per worker hour using
the geometric mean relative to the overall rates, bounded between a
quarter and four times the usual weight. Worker time is summed request
time. Parallel requests can overlap. Use the production dashboard and
attribution window to measure actual wall time.

Inspect `yield_history` in the private ledger summary and
`yield_estimate` on ready items. The scheduler uses the estimate for
file and body draws, for ranking ordinary offers and to choose between
instruction retries at equal unresolved call counts. Recovery, provider
requirements, spending limits and acceptance still take precedence.

### Reproducible random selection

After two consecutive Linux supervisor passes without a worker
dispatch or an accepted production change, new file admissions
alternate between a random file and the next file in the existing
ranking. Each draw uses the remaining candidates. A single vacancy
continues the alternation on the next pass. The run keeps its seed
and measured files through a restart. It uses a fresh random seed
when no seed is configured. The ordinary ranking still applies before
the stall and resumes on progress.

An empty validated ledger with no dispatch, acceptance, ready work
or file admissions can end the run after one pass. On explicit resume
that report also enables exploration immediately, including when a
tooling change has made new files eligible. An empty draw never keeps
the supervisor running.

The draw cannot change a provider slot, an existing queue, a console
family or a reserved file. Pauses and recovery take precedence.
It adds no dispatch, pass or file allowance. With no fresh candidates
the supervisor can still stop idle. The latest draw and its highest
ranked alternative appear under `last.file_choices`.

`auto efficiency` reports both groups in `file_exploration`. The
private figures use the first measured baseline, counting compiler
failures as zero-byte attempts. These figures describe the files tried.
The separate `verified_new_bytes` counts newly delivered address
ranges for the selected owners, excluding work before their selection.
Missing delivery history, missing baselines and ambiguous byte
attribution across groups leave this comparison unavailable.

Set `random_seed = 42` in the local `[run]` section to sample work after
the publication pilot. Any integer from zero through 2^63 minus one
works. Omit the key to restore the default ordering. The preview and
supervisor use the same seed. A saved batch or interrupted job always
resumes first.

Within ordinary work, the scheduler first draws among files with a
complete graph and no outstanding calls. Files with open dependencies
come next, then files with incomplete graph evidence. Within each group,
near matches take priority, followed by demand for shared definitions.
Fallback siblings follow the same order. Each file gets one draw in each
group it qualifies for, regardless of how many bodies it contains.
A second draw orders functions within the file. Shorter functions and
fewer outstanding callees and call sites improve the odds.
The file draw also favors fewer header changes. Incoming calls carry no
penalty. A new finished job changes the file's next draw.

For unrestricted sampling after the pilot, a method with at least eight
known open dependencies gets at most one place per parallel batch for
its signature. The scheduler groups ordinary methods by namespace, name,
parameter types and const qualification across declaring classes. After
two distinct files park measured differences in that group, fresh siblings
follow other offers. If only stalled groups remain, the scheduler tries
one such body per pass. It rebuilds the counts from active queues and
current graph evidence. Saved work and retries earned by new evidence
remain eligible independently.

Graph refresh spends its per-pass limit on missing rows first, then changed
analysis and finally changed declaration hints. Current rows consume no
slots, so later files remain reachable even with a large catalog.

With no ordinary offers or new admissions, the same sampling can select
one untried sibling per stalled file without the default size, call-count
and percentage cutoffs. Incomplete graphs and direct calls to parked
functions still disqualify these offers. The ledger records the seed,
dependency counts and scores. The supervisor logs the selected symbol
and seed when it saves a new batch. Selection never changes comparison,
retry, publication or spending rules.

If those options are exhausted, a caller that already compiles can be
tried once when its only known direct callee is parked solely for a body
difference. This fallback selects one fresh small or near-matching caller.
It excludes truncated graphs, pending declarations and data issues, and
leaves the callee and its retry history alone.

For measured work the compiler supplies the actual dependencies. Count each
project header once, excluding the source itself and kit files. For otherwise
equal work prefer fewer headers that need adding or changing, then fewer
headers overall. Break ties
by unambiguous cross-build confidence, current type evidence, more owners
sharing the [same declaration](automatic-types.md) and the procedure graph.
Prefer complete samples, fewer unresolved and indirect sites, fewer distinct
callees, current decompiler evidence and more distinct callers. Unknown
graphs rank below known samples. Call cost, function size and symbol identity
break remaining ties. Calls help order work without requiring every callee
to be reconstructed.

An automatic single-function job can stop early after five consecutive
non-exact comparisons across at least two tiers, including at least two
attempts on the current tier. The object hash, diagnostics and checked
report must agree after excluding source spelling. An equal percentage
alone is insufficient. Pending replies are recovered first. Declaration
requests use the separate repair route.

For fresh sampled HTTP jobs with at least eight known open dependencies,
two consecutive checked `different` results with identical object bytes
and equivalent full reports can end the job before escalation. The job
retains its strongest attempt and records the dependency count. The count
is fixed when the job starts. Compiler failures, missing declarations and
incomplete comparisons cannot trigger this shorter rule.

New automatic HTTP jobs cap each reply at the smaller of the configured
limit and 49,152 tokens. A truncated reply ends the job. A repeated body
with the same measured result in the same context ends the tier. A
stronger tier may try another expression. Repeating the same result
again across tiers ends the job. Saved sessions retain their request policy.

After a worker exhausts its attempts, the engine stores the hashes of that
function's compiler-observed headers and procedure observation, plus the
strength of its cross-build identity. A first paid retry is possible on
a header change, new supported observation or stronger identity.
For a complete procedure sample, the worker can also receive up to four
signatures of direct callees with exact comparisons. The coordinator checks
the measured source and its compiler dependencies. An increase in the
recorded set of callees can qualify a body for a retry when it has no
outstanding declaration request. Earlier jobs without the required inputs
stay parked. Each retry consumes a reservation and keeps the full history
of earlier attempts, comparisons and costs.

A parked function can receive up to three paid retries in total. After
the first retry, evidence must be new across the entire history. A header
change alone then requires a fresh local comparison of a saved body that
beats all earlier scores and preserves prior evidence. It must reach
90 percent or gain at least five percentage points and reach 50 percent.
A different sibling body alone cannot trigger a retry.
A full byte agreement awaiting proof of
uninitialized storage goes to the owner trial instead of another tier.

### Whole-file trials before paid work

The Linux index first uses the exact address and prototype. For a missed
entry with a single indexed signature and source at that address, a
second lookup recognizes adjacent closing template brackets and the
standard string specializations with their default traits and allocators.
The lookup keeps the listing's original prototype and symbol. Existing
drafts reserve their address ranges before any new file is considered.
An alternative spelling supplies no ownership evidence. Gap candidates
still need a valid claim adjoining the file and a bound compiled symbol.

When there are spare admission slots, the coordinator also tries extra
methods in measured files without a production mapping. It keeps the
previous queue intact, skips pending or paused owners and independently
compiles both the original baseline and the latest working source. For
complete files the only edits are body markers and the object bytes and
verdicts must stay identical. For isolated methods the trial uses only
unoccupied source lines and a contiguous claim. Earlier scores, exact
results and verified facts must survive both comparisons.

A successful comparison activates a separate expanded queue. Discovery
reconstructs its selection from the pinned input and predecessor. The
new queue inherits the reports, original job keys and retry history.
Accounting counts these jobs once. A saved body still needs its original
compiler receipts. Reusing an unchanged worker context requires verifying
the source hash after removing just the new markers. The coordinator
skips a redundant saved-body build only when both the measured source
and the substituted candidate reproduce the earlier input after
removing those comments. It checks the original comparison or a
matching rejected replay and retains the body for future changes.
An unsuccessful expansion consumes one alternative for that checkpoint.
The production comparison and all publication requirements still apply
to every file.

A failed isolated build can open a separate source retry queue when
the compiler names a missing identifier in a retained method.
Discovery checks the original source for namespace-scope storage,
static functions and anonymous namespace helpers. It takes the
complete overload group and its local dependencies in source order.
A direct include can supply a diagnosed declaration when only one
eligible header provides that name. Conditional definitions, ambiguous
scopes and changes to an earlier body or assertion location are rejected.
An expanded index match can also supply additional methods in that file.
Both inputs and the compiler failure are pinned to the original queue.
A measured queue or a worker checkpoint cannot be displaced. Each new
queue needs its own build, symbol checks and production comparisons.

For failed Linux IA-32 fragments, another diagnostic can reveal an
incomplete class or a missing include. Discovery follows at most three
such failures in separate `-dependencies`, `-dependencies2` and
`-dependencies3` queues. Each step pins its predecessor, compiler
failure, selected directives, project header hashes and resulting
inputs. A later pass reconstructs the chain in order. It can offer one
new queue with up to four additional includes. An unchanged failure
with no new eligible include stays blocked. All earlier queues and
pause files remain in effect.

The compiler must identify a retained method. A missing class needs a
matching forward declaration and a unique definition in a direct
header. An undeclared virtual call can identify a class through the
method's sole pointer parameter, the original prototype and the
provider's virtual declaration. Discovery skips conditional includes
and preserves every existing header and method body. It uses spare
preamble lines first. A compact fragment can move only when it has no
line-sensitive expressions or assertions. Split sources and external
storage declarations keep their separate evidence requirements.

For a new header which fails ordinary conversion, discovery can unwrap
a private guard around one class or expand a literal list of virtual
declarations with an unused argument. An aggregate header may omit
whole unrelated classes that depend on opaque enums or platform
conditions. It keeps the bases, fields and virtual order of every
retained class. Layout checks or line-sensitive expressions rule out
these conversions. The resulting closure still needs the ordinary
header checks, a private build and independent production comparison.

When an owner extends an installed header of namespace constants,
the merge keeps the existing text and appends the missing declarations
in the order measured in the isolated header. This includes each
reopening of a namespace. Sorting by identifier can change the order
of constants emitted in read-only data. A changed proposal goes through
the usual independent owner trial and joint consumer checks.

Provider priorities include the waiting file's uncovered ordinary
methods and its measured weak functions. The latter require one content
check and one binding in the same object. The scheduler skips ambiguous
addresses and already supplied symbols, divides duplicate copies between
consumers, then divides the estimate between outstanding dependencies.
The private ledger records the additional estimate in
`weak_bound_bytes`. A small shared repair that can finish several
consumers competes on estimated bytes with single-member repairs.
These estimates affect scheduling only.

The Linux scheduler can test ordinary definition order and inline placement
in measured, unpublished files. Enable either option in `recon.local.toml`.

```toml
[emission]
repair = true
positions = true
```

With `repair` enabled, eligible files share up to two trials per requested
unit, capped at eight trials and two object rebuilds per pass. The scheduler
prefers files with more near-matching bytes. The trial must preserve the
marked bodies, diagnostic locations and prior evidence. A new exact marked
function must survive the ordinary queue comparison. A change to an
unmarked definition's inline status still needs shared declaration and
consumer checks before publication.

A header trial can displace an earlier object because both builds
share the same source bytes and compiler options. With `repair` enabled,
the scheduler spends the same two rebuild slots on missing objects.
File repairs have first use. The scheduling inventory lists remaining
misses in `missing_objects`. Spare slots can replay eligible measured
files, including partial owners. A preview or inventory read alone
never starts a rebuild.

Replay checks the frozen and current trees, plan, snapshot, original,
judge, compiler settings and dependencies. A private build must reproduce
the exact object digest and every comparison row for the file, including
facts and diagnostics. The compiler's object and receipt are then kept
together in a separate comparison cache entry. The displaced variant,
source files, queue history and match totals stay unchanged. A missing
member of a damaged pair or a linked entry requires inspection.

A failed comparison leaves a diagnostic in
`cache/comparison/bf2-linux-ia32/replay-failures/`. A different object
digest blocks reuse even if the only change is a compiler-generated name.
Inspect the recorded expected and compiled digests for unstable output.
The scheduler skips that failure across restarts until the measured
inputs or results change.

With `positions` enabled, one file per pass normally receives a temporary probe
of up to eleven compiler register choices. A marked body must agree on at
least half its bytes to trigger a sweep. A match in a probe never enters
the source, the match ledger or progress totals. The scheduling ledger
records the position and input digest in `context`. The function remains
`different`. The `context_dependent` counts show how many functions and
distinct bytes are waiting on the surrounding file. Rewriting the same
body and permuting it stay on hold across restarts while the source,
dependencies and compiler context agree. Disabling position checks
releases these holds.

With both options enabled, the scheduler may use up to half the file
repair allowance to recompile an improved saved definition earlier in
the same file. Original addresses estimate the affected functions. Each
trial keeps diagnostic lines fixed, preserves earlier evidence and must
make at least one affected function exact in an ordinary build. The
scheduler records skipped candidates and their reasons. Temporary probes
never supply definitions for these trials.

The scheduler separately checks one pinned diagnostic stream header
alternative per discovery batch, using consumers with chained insertions.
Only a gain on a measured consumer with prior evidence preserved can
advance a private queue. An individual source owner cannot change that
shared return type in production. Its consumers need a joint replay.

### Local expression and interface trials

The Linux coordinator derives a library of checked source forms at
`state/auto-transformations.json`. It regenerates this advisory index
from current queue receipts. Familiar forms in other files can guide
a predicate, return, integer cast, iteration or operand order change.
A typed getter or setter can reuse an independently measured expression
pattern with the recipient's own field. The generator skips sensitive
instructions such as assertion macros and preserves source line counts.

An eligible body must reach 65 percent on the current source or a checked
alternative and have at most 768 original bytes. The local search uses
the current body and up to two stronger seeds. It checks up to eight
distinct variants per input and up to twice the file limit per pass,
capped at eight. Up to four disjoint queues can use separate compiler
channels. The coordinator records rejected trials, including object
hashes, and remeasures any stronger seed before presenting it to a worker.

Interface methods can match in content while the linker still expects
a weak definition. The scheduler checks the original symbol, candidate
object, receiver declaration and pinned reference before testing inline
definitions for reference counting and interface queries as a group.
All participating methods must have the required bindings and contents.
For `addRef`, `release` and `queryInterface`, the scheduler can reuse the
same verified counter field and linked identifier reads. It tests the
combined definitions first and isolates smaller changes on failure.
It keeps the installed declarations in `Core/Ids.h` and adds only required
identifiers. The source edit preserves line positions.

For an interface query with several IDs, the scheduler can check each
comparison against the original read-only object in its namespace. The
early branches must share a return and the final branch may adjust the
receiver to a declared secondary base. A getter's block declaration can
be removed only when its existing content, binding and load address prove
the same external ID. A fully matched private queue can supply that
evidence even if a registry change invalidated a previous owner trial.
The scheduler derives the strong definitions from the current object.
If the getter reads private storage through a section relocation, the
query can call the existing getter with its class qualifier to suppress
virtual dispatch. This keeps the prior storage and its checked references
together. The old object must have a whole verified read-only section
containing exactly those IDs. Their namespace, original symbols, values,
offsets, order and getter relocations must agree. Any unresolved binding
of the storage remains visible to the ordinary unit and joint checks.

The same file can declare a second class alongside its method definitions.
Its ID getter, query and counter can stay inline in the source file. The
scheduler tries compatible repairs for up to eight members together,
preserving the marked bodies and their line numbers. Rejected groups can
fall back to smaller trials. All members still require matching content
and binding in one build, followed by the ordinary replay.

When inline `getRef` and `release` already match, the scheduler can try
`addRef` for up to eight compatible classes in a file together, then
individually. The field, original load and store offsets and increment
instructions must agree. The candidate qualifies the counter as
`volatile` and decrements a local copy in `release`, preserving the
deletion condition and return value. The comparison must retain the
existing matches and verify the new definitions and bindings.

When a file needs several weak definitions, the scheduler also searches
for a compatible set of up to four provider files to build together.
Consumers still wait for verified providers and a fresh joint comparison.

The supervisor records file, header, expression and interface trial
results under `last.local_search`. These trials consume no model budget.
An otherwise quiet pass can also compare one translation unit under
the alternate settings from the registered compiler study. It requires
two exact controls and two parked differences. Only a unique best
alternative gaining at least two matches without losing any prior facts
is suggested in `compiler_observation`. Measurements are saved under
the queue's `settings/` directory. They cannot change production flags
or establish a match. When a survey needs a runtime provider, the coordinator
checks the single changed option against the registered alternatives and
uses the frozen plan to verify the unchanged startup object.

### Recompiling saved bodies

The Linux scheduler checks saved implementations after local repairs and
again between batches. It checks both the parked job and its earlier
attempts, even after the paid retries have been spent. It can also use a body
explicitly pinned by the continuation. It verifies the original, compiler
settings, source, slot, body and comparison records before a new build.
Each job can supply up to three distinct improved worker objects,
an improved reference and a relevant compilation failure such as a
missing declaration. Previously measured expressions can accompany the
next request. An automatic worker stops before another request if a
checked object repeats the current source, an earlier attempt or a
compatible saved attempt for this function. The check compares the
entire object digest and the other dependency hashes. A prior matcher
version can supply a historical example only when the original and
compiler inputs still agree. The current matcher must independently
reproduce the object and score before this can stop a request. Below
50 percent initial agreement the first duplicate can still use a second
attempt within the existing limit.

A change to the owning translation unit, a compiler-observed header or a
previously missing include can enable a new local trial. The trial records
the candidate hash and the input hashes that distinguish the build. A
change in an unrelated file or a new analysis hint alone does not repeat
the build. An interruption or unavailable compiler leaves the trial open.

Each pass allows up to three local comparisons per unit of the discovery
limit. With `--units 4`, the scheduler can try twelve bodies. It finishes
the backlog over subsequent passes before reserving fresh worker jobs.
The supervisor reports attempts, acceptances and remaining work under
`last.recompiles`. These local trials use no model allowance. Each distinct
set of relevant compiler inputs can qualify again.

When a worker matches a neighboring body, the supervisor can batch
recompilations of saved bodies that previously scored below 90 percent.
It checks that only the neighboring marked body changed. A fresh candidate,
a header change or a close match still receives an immediate comparison.
The supervisor checks the latest version before a paid retry of that body,
when a batch reaches its limit, or when no job was dispatched. After an
early exit, a deferral lasts at most two passes. Restarting clears the
deferral. `last.recompiles.deferred` counts the candidates still waiting.

The compiler checks all mapped methods in the affected file. An exact
body must preserve every earlier fact and pass a second comparison before
the isolated source changes. The previous worker reports and costs stay
intact. Production publication still requires its own checks. An improved
but unresolved comparison can supply the starting body for an independently
eligible paid retry.

When ordinary work and sibling candidates run out, the Linux scheduler
can use the first retry on a retained worker body. Its earlier
comparison must have reached at least 50 percent and improved on the
current body by at least five percentage points. The scheduler checks
the source, pinned compiler inputs, baseline and original comparison,
excludes pending declarations and limits this fallback to functions of
at most 512 bytes. It offers one body per file at the lowest available
number of unresolved calls. The engine compares the retained body again
before requesting another expression. Earlier attempts keep their costs.

If that leaves the queue empty, a parked Linux IA-32 function can use
its first retry to see instruction differences for the first time.
The scheduler requires a body mismatch with no outstanding header request,
at most 512 bytes, fewer than eight unresolved calls and a verified
alignment score of at least 700 out of 1000. Differences confined to
displacements or references do not qualify. Each pass offers up to four
functions from separate queues. It starts at the lowest unresolved call
count and fills spare slots in order of increasing count. It weighs
alignment by the historical yield estimate when one is available, then
uses byte percentage and size to break ties.

When no short candidate qualifies, one larger body up to 2,048 bytes
can receive that first guided retry. It must already match at least
90 percent with alignment of at least 850 out of 1000, stable calls,
at most 18 pending dependencies and at most two unresolved and two
indirect calls. A difference confined to offsets, references and
registers is insufficient.

The worker sees the measured source and its instruction differences.
A saved alternative with a better combined score can be recompiled first.
If the required feedback is unavailable or exceeds the packet limit, the
job stops before any paid request. Each retry uses one HTTP chat tier
with at most two attempts. The reservation and saved packet survive a
restart. All existing spending, comparison and publication checks apply.

With a validated study, `auto advance` checks registered paths, compiler
overrides and [shared header compatibility](header-reconciliation.md)
before requesting new worker jobs.
Compatible production headers can satisfy dependencies. Files with conflicting
headers or unsupported settings remain available for isolated measurements.
Explicit `continue` and `expand` runs can work on isolated differences
outside production scope. They use byte equality to estimate header reuse.

All three commands skip a pending job when a current applied production
receipt verifies its owner, binding and function. This requires the original,
judge, settings, mapping, source inputs, dependencies and joint object
evidence to agree. A subsequent checked body edit can retain this scheduling
hint when a function receipt connects the two source hashes, the entire
object and all comparison facts are unchanged, and the only dependency
change is that source file. A skipped job stays pending in isolated totals and uses
no worker budget. The next pass checks the evidence and prerequisites again.
No scheduling decision supplies a match fact.

When a unique installation receipt uses an earlier judge, an applying
Linux supervisor first replays the installed files with the current
validated compiler settings. It checks all previous obligations and
requires the same verified symbol bindings. The resulting scheduling
hints live in that supervisor process and expire when the installation,
receipt or judge changes. Historical publication receipts stay unchanged.

### Shared blockers

The coordinator connects the continuation and measured file queues.
It collects reports after parallel workers finish, assigns each unresolved
shared issue to one function and prioritizes the number of waiting functions.
The assigned symbol identifies the next local repair or eligible worker job.
Other members keep their existing retry allowances. If no supported local
proposal remains for the assigned symbol, the coordinator can give another
waiting file a turn within the same build limit. A saved batch always keeps
its original selection.

Run `python3 -m recon auto blockers` between runs to inspect the assignments.
The command, `auto ledger` and coordinated production passes write
`state/auto-evidence/blockers.json`. The file includes individual issues,
their members, the next check and the applicable queue snapshots.
`auto schedule` computes the same priorities without writing either ledger.
The coordinator reconstructs assignments from queue records on restart.
The ledger records why a skipped declaration is waiting. The next check
can reconsider it when the evidence changes. Editing the blocker ledger
cannot approve a retry or a source change.

When a production comparison reports missing weak definitions, the
scheduler looks for other measured objects with matching checks and
bindings. It ranks potential providers by how many distinct source files
are waiting. Randomized selection compares demand within the same
dependency group. The ledger lists those paths under `needed_by`.
A queued copy is a lead. Only checked
production evidence can satisfy a missing definition, and the consumer
must pass a fresh joint comparison. A binding mismatch can also trigger a
local trial of a simple virtual definition inside its declaring class.

The scheduling ledger records `weak_tasks` for current failed production
comparisons. Each task identifies the consumer checkpoint, missing symbol,
possible providers and next action. A file's uncovered bytes are divided
among its unresolved symbols for ranking. Where no measured provider
exists, the scheduler can use a unique original weak function in a
non-overlapping text range to prioritize an eligible source file. A new
file competes only for an ordinary admission slot. For a measured file,
the scheduler checks the named member against the pinned reference and
the current class declaration before trying a local repair. Ambiguous
locations, cycles and unavailable files remain visible in the ledger.
Only the joint build can resolve the dependency.

If a unique original emitter lies outside the pool, the scheduler can
instead check an unmarked strong definition in the measured consumer.
It verifies the object receipt, the reference body and a unique class
declaration. It can try inline placement in the same file or move a
definition to a private header. Rejected groups can split into smaller
jobs. The ledger retains the original emitter.

A newly bound weak function can move from the object function checks
to the header copy checks. Only the named provider group can use this
transition. Every measured row must gain the original binding and retain
the exact same function content. The coordinator checks every other fact
as usual. Queue migration rechecks both builds before recognizing that
transition. No comparison receipt is rewritten to change a verdict.

Local trials favor files that could clear a consumer's last missing definitions.
The scheduler weighs the bytes at stake against the remaining group size
and can replay related definitions from the pinned reference. Both the
consumer and the proposed provider must still have the measured checkpoints. The scheduler groups up to eight requested members from one
class with the same level of evidence. A failed group costs one trial.
Later visits try smaller groups and then individual members. Interface
and reference counting methods keep their separate checks. The supervisor
lists the member symbols under `last.local_search`.

After a verified change to a private source and its sibling header, the
scheduler can give the production slot to another ready file for up to
two passes. This requires another local repair to try and at least two
remaining weak symbols. Each deferral requires a fresh verified edit.
The next ledger marks carried requests with `carried`. A restart or a
change to the rejection record, other inputs, production or verified
providers ends the carry. Requested providers, pending integrations and
explicit selections bypass deferral. No earlier rejection or private
repair substitutes for a new production comparison.

Isolated methods can lose declarations when the original file is reduced.
For diagnosed compiler failures, discovery tries literal includes from the
pinned source preamble and checks the resulting header closure. It stores
the derived plan and compiler results in a separate `-includes` queue.

If the original build or its include retry fails on an undeclared name
in a retained method, a `-declarations` queue can try up to four direct
includes from the reference file. The diagnostic must name an identifier
on the reported line. Supported declarations cover `game`, `gameLogic`,
`playerManager` and registry identifiers. The scheduler checks original
symbol evidence and header hashes from installed build receipts. It fills
blank lines in the preamble or the guarded sibling header, preserving
method positions and freezing the resulting inputs for replay.

For a split source, the scheduler verifies the secondary file hash and
looks for direct includes in that file. A cast diagnostic can identify
a single named enum on the reported line if its provider is unique.
The scheduler rebases those includes into the source preamble, checks
that they resolve and freezes their compiler inputs for replay.

If ordinary work and sibling offers run out, the Linux supervisor can
also retry an untouched file whose entire baseline failed to bind. It
selects whole methods at the measured file boundary and builds them in
a `-boundary` queue. These retries preserve the original enrollment,
honor its pause file and use the ordinary production checks.

Requests share an identity only under the same program and compiler profile,
blocker kind, supported signature and compiler-recorded header version.
The recognized cases are a zero-argument inline helper with a matching
relocation and a zero-argument override with an unambiguous named base.
Ambiguous requests and other diagnostics remain individual issues.

The separate `owner_issues` list covers missing startup and data definitions
in whole-file comparisons. The coordinator checks the retained comparison
against the current queue, dependency hashes and original file record. Each
member needs a unique local object of the expected section and size.
Initialized data must also agree in content. Repeated names of generated
functions alone cannot group files. Counts refer to remaining discrepancies
in the best retained comparison. Supported groups prioritize independent
local trials for affected files. Each file still needs its own full replay.

| Status | Meaning |
| --- | --- |
| `open` | At least one function is waiting. There is no transferable repair. |
| `rechecking` | A verified header change is available for independent consumer checks. |
| `conflict` | Verified trials disagree on the resulting header. Notifications are withheld. |
| `closed` | Every recorded member has an exact comparison or current production coverage. |

An accepted header trial must still agree with its measured snapshot, the
provider's current exact function and the file on disk. A notification
identifies the issue, provider, unit, header and content hashes. The packet
omits other workers' free-form requests. Later jobs with the verified header
can see the finding. Existing packets stay frozen.

For an isolated consumer still using the previous header, the coordinator
can try that single changed header locally with the consumer body unchanged.
The normal declaration checks below apply. A rejected replay grants no paid
retry. A new finding on a matching compiler input can qualify a parked job
within its existing retry allowance. All pilot and spending limits remain in force.
Individual queue commands such as `auto expand` operate separately from
this cross-queue coordination.

The blocker ledger lists supported declaration problems in
`repair_tasks`. The coordinator shares the local repair allowance between
these tasks and ordinary declaration trials. For the event client return
type it checks the base slot, derived declaration and definition together.
For the event registry width it can test a diagnostic expression in
isolation. This expression cannot enter production. An individual request
about `IID_IGameServer` can trigger a header-only trial when the pinned
definition, the linked read-only value and the exact event method loads
agree. The trial tests external linkage without changing the caller.
A comparison awaiting
proof of external storage can supply a lead for the global provider
inventory. Rejected trials stay recorded against the compiler inputs.
Unrelated queue activity cannot renew them.

In a single measured file, an exact boolean setter can also identify a
candidate field type for its paired getter. For simple byte fields with
an observed declaration offset, a local trial changes the declarations
and removes redundant zero comparisons in the marked getters together.
Every proposed getter must match. All previous facts must survive and a
second build must reproduce the comparison before the isolated queue
can keep the changes. The normal production checks still apply.

### Private evidence index

With the [editor source](editor-units.md) configured, an `auto advance`
pass with remaining worker budget prepares missing evidence and refreshes
changed inputs before choosing new work. An unavailable index is reported
and contributes no priority. `auto schedule` only reads current hints.
To rebuild explicitly, run `python3 -m recon auto evidence` after preparing
the Linux disassembly and the Windows originals. The command reads existing
procedure observations without launching a decompiler or a worker.

The index lives under `state/auto-evidence/`. The file `windows.json`
contains per-image observations and `hints.json` holds function links,
file diagnostics, procedure observations and input digests. They remain
private. A changed original, listing database, reader or extraction lock
invalidates the combined index. New cached procedure observations can be
incorporated without scanning the Windows images again.

The `correspondence` field in the schedule reports the strongest usable
association. A missing value means there is no unambiguous supported
association for the function and owner. `type_evidence` indicates a current
procedure record with at least one supported observation. Neither field
can override blocked prerequisites, reserved validation data or a saved
batch. A Windows assertion can enter the worker packet as a file hint
only if the normalized project path matches and the expression occurs
in the candidate body. Workers must verify all hints against the target.

### Declaration changes

A failed draft with an unambiguous map iterator in a const method can
receive a separate C++98 comparison using the declared iterator type.
The original failed inputs and diagnostic remain pinned to that retry.

A retained request can suggest a nested container element when original
callee prototypes establish its qualified name. A failed comparison can
suggest vector arithmetic when the diagnostics, operands and field types
agree. The coordinator generates the declaration from verified input bytes.
Worker text and worker-selected paths cannot edit headers. Other types
remain unresolved. A trial rebuilds every consumer of an edited header
and needs two identical comparisons, an exact target and preservation of
verified facts. Successful writes share a recoverable intent. Rejected
proposals retain their evidence and do not change the working tree.

For a single event owner, the engine can trial an empty `executeClient`
override when the original base returns one and the override returns a
constant zero or one. It checks the base and derived declarations, including
one intermediate override when its original also returns one. The compiler
then tests the corresponding boolean return before worker dispatch.
The same check runs on `auto recheck --unit`. For UpdateTriggerEvent the
ten-byte implementation matched and the existing match survived both
measurements. The source-level choice of `bool` remains an inference.
Other source-level return types can produce the same instructions.

### Production publication

The default pass reports the production decision. `auto advance --apply`
requests installation under the selected profile. A measured profile
allows isolated work and blocks installation. The first installation
requires an empty production tree and complete MemStream and StreamUtil
objects with the reduced declarations and matching runtime provider.
The engine replays the comparisons and records the source hashes and
mapping in a generated receipt. An interrupted installation resumes before
another dispatch.

For a complete mapping the engine compares changed bodies with the
ordinary function publication checks. It verifies the original, compiler
identity, settings, dependencies and runtime, then replays the queue
comparison and independently checks production for regressions.
`auto eligible` checks mappings only. Both `eligible` and `publish` accept
repeated `--symbol` selectors. Without selectors they inspect all exact
bodies in the chosen queue.

### Adding a source file

After the initial installation, `auto advance` also tries up to `--units`
new production mappings per check, with up to four distinct repair proposals
per file. By default an applying pass checks production before requesting fresh workers.
If it attempts a file or publishes a body, the next pass reassesses the
queue. Otherwise it can dispatch workers and check their results in the
same pass. A regression-free improvement that preserves newly matched
symbols can supply the starting point for another proposal within the same
bound. Each proposal still needs the complete independent comparison.

Use `auto promote` to run just this stage. Its `--limit` sets
the number of completion proposals per file, in addition to the first
source comparison. Both bounds default to one. A preview runs the real
compiler and joint comparison without installing sources.

A candidate needs a frozen checkpoint, an exact body, validated compiler
settings and a registered path. The path can come from the discovery
study or a separately enrolled file. For the latter, the coordinator
regenerates the plan from the pinned inputs and checks it against the
saved plan and baseline. Enrolled files cannot supply compiler validation
evidence. Experimental overrides and independent validation files stay
outside this selection. The coordinator checks that all rows refer to
one object and the same resolved dependencies. It recreates the body
markers and builds a private tree from the production sources and the
compared include closure.
Compatible declarations can be reused. Small sets of missing constants
can be added. Conflicts block the file. Some inputs allow a narrower
declaration set, such as the input record without the device interfaces.

The unit report directs bounded repairs for startup, storage, constructors,
method placement, binding and definition order. Some proposals depend on
specific original symbols and source forms. Other findings remain open.
A differing weak copy can explain an unplaced reference without proving
its placement. The [isolated link study](linkonce.md) reproduces this
case for `DemoAvailableInfo`. These diagnostics never change a match verdict.

Enrollment is automatic. A regenerated draft must agree with a single
original file identity, the frozen input tree, a complete set of results
from one compiled object and a checked queue snapshot. The first scheduler
pass that measures the draft can select it. A blocked build, settings
override or reserved study file prevents enrollment. The compiler selection
still checks the original filename, language, validated settings and
independent controls. Enrollment never changes the study population.

For `MapInfo`, `ClientInfo` and `DemoAvailableInfo`, the loop can propose
the reader and writer together. It checks the original image, file and
symbol identities, function sizes, local helpers and both input bodies.
Both functions must still differ. The proposal uses a common C++98 bit stream declaration and
the existing release assertion macro. Map and client strings use 16-bit
lengths and bulk reads. Demo announcements use 8-bit lengths and individual
characters. All three share the final stream check and buffer trimming.
Other files that depend only on their own header and the same bit stream
include tree can try the installed declaration without a body rewrite.
Both the queued layout and the installed subset must match the expected
inputs. The compiler checks the reduced dependency list on the fresh build.

When a file includes `Core/Ids.h` transitively and uses no registry
names, the proposal keeps the installed declarations after the registry
and linkage checks. When narrowing the stream header removes a required
`<vector>` include, the known file system interface can supply it on a
blank line. Both changes require a fresh comparison.

Run `python3 tests/serialization_debug_sites.py --installer <installer>`
with the pinned editor installer to check the eight assertion expressions
and their source lines independently. The check distinguishes assertions
from four size messages. It supplies evidence about the editor
build only. The Linux comparison still decides whether the proposal matches.

Completion requires a complete unit verdict, exact mapped bodies,
no binding conflicts and preservation of earlier facts. An incomplete
unit can enter production when it has at least one individually verified
body with the correct binding. The coordinator first tries the bounded
completion proposals and keeps the strongest eligible result. A second
fresh build with the annotations must reproduce the selected object and
leave the other production objects unchanged. Joint comparisons must
retain all earlier exact functions and complete units and confirm the
new exact bodies. Unused declarations still need separate type evidence.

A partial file starts with `/* RECON: partial 3:15 */` using its original
file record. Before each unresolved body the tool writes a comment such
as `/* RECON: different 3:2 */` or `/* RECON: unverified 3:3 */`.
The comments share existing lines so assertion line numbers stay intact.
The build mapping lists the unresolved symbols under `partial`. An empty
map still marks an unfinished file when other checks such as data ownership
remain open. Only the measured production comparison establishes credit.

The receipt lists the exact symbols separately. Workers can reuse their
declarations while unresolved functions remain eligible for further
evidence and the ordinary retry allowance. The coordinator skips unchanged
inputs. An upgrade must preserve the current file's verified facts and
either add verified bodies or complete the unit. It replaces the source,
markers and mapping together through the same recoverable installation.
Completion removes the partial markers. A single-body edit cannot bypass
the file replay. The efficiency report counts partial files separately
from completed units.

After recovery and before general discovery, the coordinator tries unmapped
files that already have a measured exact body and can reuse a checked
out-of-line declaration. Both header hashes must match the supported pair.
The event base destructor is one such declaration. When an event reader has
several scalar fields, a trial can separate the temporary storage for each
read after checking the call targets, bit widths and conversions. The reader
itself must gain an exact match for that alternative to be retained.
Parked event overrides can share a trial proposal when their base header
hash agrees. Each client override in scope must have the expected virtual
slot. Writers with a one-bit flag can try scalar helpers after the registry
trial compiles and differs. Each file has an independent result. Unresolved
storage still prevents credit even with identical instructions.

Up to `--units` compatible partial files or improvements can share one
production comparison. Each file first passes its own trial. A later file
can replace its own marked source. No file may shadow a staged include.
The only shared edit allowed between new partial files is a compatible
extension of `Core/Ids.h` with up to 32 distinct external `CID_` or
`IID_` constants across the group. Each affected earlier file must
compile again against the final declarations and reproduce its selected
object, partial result and bindings. The combined build must reproduce
every selected object and preserve earlier evidence. A joint
conflict triggers one fresh comparison of the first file alone, unless
that file produced different objects from identical inputs. A blocked
trial then records a bounded section comparison, including changes to
`.text` and a count of renamed anonymous symbols. Recovery
always requires the original group and order. Both trees are staged.
With parallel compilation enabled, the supervisor overlaps the joint
comparisons and uses spare processes to check individual files, including
new bindings. The installed tree must pass a fresh production build
before publication.

An applying supervisor builds the first production baseline from scratch
and keeps one set of verified object bytes and dependencies in memory.
An unexpected change to the installed inputs or build description starts
a fresh baseline. A proposal always compiles new and upgraded files.
For other files it checks the mapping, compiler profile, source and
dependency hashes and rejects reuse for possible include shadowing or
time-dependent sources. It checks the original, judge and runtime provider
and verifies the hashes of the staged objects. Restarting clears this
memory. In supervisor status, `activity.production_objects` shows totals
and the latest baseline and proposal counts, including the runtime.

The supervisor can reuse the previous exact rows and complete units for
regression checks only when the program, judge, mapping, source hashes,
ordered object bytes, compiler identities, options and dependencies match
the staged baseline. Independent body checks also require an unchanged unit
mapping, object and runtime. New and upgraded files receive fresh checks.
Every proposal still runs the full joint comparison over all objects,
including boundary and discard proofs, and checks prior receipts.

A differing weak copy can invalidate an earlier proof of a discarded
definition, even in another file. A trial records the symbols still
waiting for a verified provider in `missing_weak`. A provider makes
the candidate eligible for fresh comparison. A reproducible conflict
in the joint comparison leaves the candidate out of production while
the coordinator tries other files. A changed mapping reopens the trial.

For a new file, a group of original weak members emitted as strong definitions
can receive one alternative within the existing comparison limit. It preserves
mapped bodies and bindings. Verified member content moves into the class
definition in a newly proposed header. Other unbound methods may remain
declarations in a partial file. Previously accepted headers stay untouched.
Every prior fact and every exact body must survive the independent replay.

Reordering methods can move a mergeable string within the input object.
If this is the only apparent loss in a complete unit, the coordinator
rebuilds the frozen queue object and verifies its hash and prior facts.
Both comparisons must establish the same string bytes, linked span,
alignment and references from the same original instructions. The receipt
records both object offsets and the checked references. Replaying the
installation must reproduce this evidence. An unplaced string in a
discarded weak copy cannot qualify for this offset translation.

When all selected bodies already match and the remaining checks concern
a single foreign literal and distant extents, a trial can request its
mapped provider through `requires_joint_owner`. This only stages the
candidate. The fresh production measurement must supply a
[joint discard proof](match.md#discarded-weak-functions) for the same
consumer and provider objects. The receipt keeps the standalone findings
and records the proof separately as `joint_discard`. Subsequent source
and header edits must preserve the complete units in a joint replay.

Each trial lists newly matched symbols and their byte sizes in
`new_matches`, relative to its frozen queue. These figures can overlap
between trials and give no production credit on their own.
With `--apply`, automatic selection records blocked trials under `state/owners/blocked/`.
An improved, regression-free source can be retained privately under
`state/owners/trials/`. Promotion first tries files where every mapped body
matches. Within each group it prefers requested providers, less outstanding
work, fewer changed project headers and a higher adjusted exact fraction.
When the queue exceeds the batch limit, one ordinary slot goes to an
unmapped file with every marked body exact. Files with new matches since
their frozen baseline take priority. Within that group the largest number
of distinct uncovered original bytes wins. Pending installations, explicit
selections, generated console families and complete provider groups retain
their existing priority. Within a completion group, files that cleared
their last known weak binding go first, followed by files with no current
gap count and then files with the fewest outstanding bindings.

When at least two files can be compared, the last slot can go to one
unfinished file with a measured repair. This keeps the first ordinary
slot for the existing completion order. Console files, complete unit
comparisons, closure of the last known weak binding and provider groups
retain priority. A batch that already includes such a repair keeps its order.

The scheduler checks the accepted edit against its previous and current
snapshots under the same plan. It requires a newly exact, bound body or a
newly bound member alongside uncovered exact bodies. A known missing weak
provider prevents this preference. Clearing the last known binding comes
first, followed by new body matches and then other member repairs.
Within each group, current object counts take precedence. The scheduler
divides distinct newly matched body bytes by one plus the number of open
checks, including unresolved slots. For a member repair it uses uncovered
body bytes that the new binding could make usable. This only ranks
comparisons. The independent build and joint replay decide admission.

An installed partial with no unresolved marked bodies needs a complete
unit to improve. After the reserved completion and repair opportunities,
a new file can take another such slot if its current object has both fewer
missing entries and fewer open checks overall. It must have a measured
body with matching binding. Unknown counts give no preference. Requested
providers keep their priority. The displaced file stays eligible.

Unchanged blocked candidates yield to other files. A known change confined
to the diagnostic stream declaration can reuse an earlier rejection if the
file and its observed inputs exclude that declaration. The coordinator
still checks provider, mapping and dependency hashes. Unknown rule changes
require a fresh comparison. A changed mapping for a provider
named by a foreign literal can trigger a fresh trial. Use an explicit
`--unit` to retry. A partial batch reports the outcome
of every selected file. Partial files carry their unresolved markers.
The header receipt records the preimages and new hashes. The mapping
is written last. An interrupted publication must replay the same evidence
before new work can run. A conflicting edit stops recovery.

### Updating progress

Applying commands run the ordinary production build and refresh the
dashboard after production inputs change. A private intent permits
recovery if the build or render is interrupted. User edits to generated
files block replacement. Text outside the progress block in the README
is preserved. Only production comparisons contribute to the meter.
Within one applying command, the dashboard can reuse the proposed tree's
joint result once. It verifies the installed build receipts and object
bytes and checks the program, judge, source hashes, mapping, ordered
objects, compiler identities, options and dependencies. A mismatch
requires a fresh measurement. Nothing is cached across commands.
Check a local measurement with `python3 -m recon progress --measure bf2-linux-ia32 --check`
and the saved pages with `python3 -m recon progress --check`.

### Pushing accepted source

Git publication is off by default. To enable it for applying automatic
commands, add the following table to the ignored `recon.local.toml`.

```toml
[publication]
remote = "origin"
branch = "matching"
```

Switch to the configured branch and bring it level with its upstream
before starting. Keep the production inputs, receipts and dashboard clean.
The supervisor checks the local branch at the start of each applying pass.
It contacts the remote only to deliver a verified source change.

After installation and a successful production build and progress refresh,
the coordinator checks each applied receipt against the previous and final
file hashes. It creates one commit per applying pass that changed `src/`.
Only the accepted sources, accompanying receipts, required build mapping
and generated progress changes are eligible. This includes partial files
with checked symbols and explicit unresolved markers. A private index keeps other
staged files out of the commit. Previews, work under `state/` and passes
without accepted source changes produce no push.

The push targets the configured branch by commit ID and never forces an
update. For this receipt-based delivery a conflicting edit, changed branch
or failed push blocks the run.
Inspect `git status` and `python3 -m recon auto status`. Resolve the cause
and resume the same supervisor command with `--resume`. For a single
applying command, repeat that command. Keep `state/auto-publication.json`
and the destination settings intact during recovery. A saved commit is
verified and delivered before new jobs start. An already delivered commit
is recognized by its remote ID. The supervisor's `last_push` records the
verified commit and source paths.

[Automatic bulk source updates](#automatic-bulk-source-updates) use the
same local destination and branch checks. Their private index can include
additions, replacements and removals in `src/`, `include/`, `results/`,
`targets/`, `docs/progress/` and `README.md`. Keep these paths clean apart
from the generated bulk records. Unrelated staged changes stay staged.
A failed bulk push leaves the measured commit on the branch and records
`source_update.status` as `pending`. The next update sends the outstanding
commits together. Intervening passes accept only the recorded local commits
ahead of the configured upstream.

## Windows comparison

Use [shared production verification](windows-shared.md) for the current
production sources and `auto targets --program editor-engine --units 3`
for the independent export replay. The `windows` section of `auto schedule`
lists the available programs, provisional extents, shared names and source
hypotheses. The following historical comparison uses frozen
isolated files. A changed queue plan or judge invalidates its saved replay.

With the original Windows dedicated executable and the matching compiler
kit on the configured host, run the following commands once per frozen
input set. Omit `--compile` to replay the stored objects offline.

```sh
PYTHONPATH=. python3 -B tests/auto_windows.py --compile
PYTHONPATH=. python3 -B tests/auto_windows.py --compile --portable
```

The baseline builds four of eight files. The other four include
`Platform/X87Compat.h`, which requires the unavailable `fenv.h`. A failed
compilation gives exit code 1 on both the build and its replay. Five of
the 100 functions have both a compiled object and an independently
located range. All five differ.

The separate compatibility check changes two headers for Mat3,
ActionBuffer and Vote. All three files compile. Of their 22 selected
functions, 19 have usable ranges and three have full provisional byte
agreement. No trusted retail debug database establishes their boundaries.
Neither comparison awards Windows match credit.
