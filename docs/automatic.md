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
| `python3 -m recon auto bulk` | Compile the converted reference in bulk and refresh the [ledger of exact functions](bulk.md). Add `--apply` to install the source of those functions and build it. No worker calls. |
| `python3 -m recon auto console` | Count bounded bindings by file and show the current automatic batch totals separately from verified progress. |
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
together when every tier uses [guarded HTTP keys](workers.md#direct-text-requests)
or [bounded command text routes](workers.md#text-requests-through-a-command).
Each key needs either provider-managed spending or a positive daily limit
and bounded outputs. Jobs sharing a local cap reserve estimated costs
before sending. A command text route needs a limit pattern and its local
`parallel` and `daily_requests` values, and `http_only` refuses it. Agent
commands keep the job sequence serial.
The admission and total job limits still apply. An interrupted batch
replays alone before fresh work. The supervisor waits for each group to
finish before reranking, verifying production or publishing. A pause file
prevents new work and allows the current jobs to checkpoint.

`jobs_per_pass` accepts one through 24, and up to 96 while the first model of
a tier has [batch settings](workers.md#batch-requests). The larger value also
applies to every stage after the bulk stage. The supervisor saves each pass's
allowance before reserving jobs. Resuming keeps the current allowance and
all previous debits. The publication pilot still admits one function at
a time. With `workers_first = true`, a validated applying supervisor can
dispatch private batches before the expensive production comparisons.
Interrupted production transactions always recover first. A shared header
comparison which selects owners consumes the same pass's promotion budget.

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
[SSH reuse](remote.md) on the configured build host. Independent jobs
share that bound. The supervisor can also split a private multi-unit
build across the connections. It uses the same calibrated builder for
each group and checks the program, description and full unit list before
joining the manifests. The compiler cache still scans dependencies on
hits. Joint production checks can separately reuse verified objects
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
No proposal modifies a frozen queue, installs a header or earns credit.
The normal compiler, ownership, comparison and publication checks apply.

### Continuing the supervisor

Newly measured or rejected files, queue checkpoints, production changes
and cached failed owner comparisons allow another pass. Repeated reports
and unchanged failures do not. A dashboard error stops publication.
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
size tiers escalate on misses. Header requests can reach the design tier
and are retained for review. Workers cannot publish headers. Each accepted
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

Discovery independently regenerates a candidate for the ordinary owner
queue when all identified bindings in a small file have constructors,
activity and dispatch code with no unresolved layouts. The module list
and registration targets must agree with original calls. The ordinary
lifecycle methods must map to independently indexed signatures. These
files receive compiler trials only. The regular owner comparison, weak
provider checks, joint replay and publication rules apply unchanged.

### Checking the header pool

`python3 -m recon.auto_header_pool` counts non-external project headers
whose converted include closures pass the server's draft checks.
`python3 -m recon.auto_header_pool --compile --workers 2` builds each
eligible root in a disposable translation unit, starting with the
smallest closures. Use `--limit 16` to bound new checks. The next
invocation skips unchanged successes and compiler failures. Changed
includes reopen the affected checks. A failed size probe can still
yield a successful include-only build.

`state/auto-evidence/header-pool.json` records the profile, source
revision, dependency hashes, compiler results and candidate class sizes.
The scheduler discounts a changed header's cost when its bytes match an
observed input. Worker hints include a size only for a class named in
the signature with the same measured project dependencies. A probe
cannot establish the original layout, approve a header change or
contribute to production coverage.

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

By default production scheduling prefers larger `issue_impact` counts, providers and retries supported by new
evidence, then opportunities to finish an otherwise complete file.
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
The supervisor records these offers in `last.refill`. Normal ownership,
header, budget and comparison checks still apply.
Independent queues can run concurrently. Each new function checkpoints
before another is selected from the same queue.

### Reproducible random selection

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

With no ordinary offers or new admissions, the same sampling can select
one untried sibling per stalled file without the default size, call-count
and percentage cutoffs. Incomplete graphs and direct calls to parked
functions still disqualify these offers. The ledger records the seed,
dependency counts and scores. The supervisor logs the selected symbol
and seed when it saves a new batch. Selection never changes comparison,
retry, publication or spending rules.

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
strength of its cross-build identity. One further bounded paid job is possible
on a header change, new supported observation or stronger identity.
For a complete procedure sample, the worker can also receive up to four
signatures of direct callees with exact comparisons. The coordinator checks
the measured source and its compiler dependencies. An increase in the
recorded set of callees can qualify a body for the same single retry
when it has no outstanding declaration request. The
new job consumes another reservation and retains the prior attempts and
costs. Earlier jobs without these inputs stay parked. A different sibling
body alone cannot trigger a retry. A full byte agreement awaiting proof of
uninitialized storage goes to the owner trial instead of another tier.

### Recompiling saved bodies

The Linux scheduler checks saved implementations after local repairs and
again between batches. It checks both the parked job and its earlier
attempt, even after the paid retry has been spent. It can also use a body
explicitly pinned by the continuation. It verifies the original, compiler
settings, source, slot, body and comparison records before a new build.
Candidates include measured improvements and relevant compilation failures
such as a missing declaration.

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

The compiler checks all mapped methods in the affected file. An exact
body must preserve every earlier fact and pass a second comparison before
the isolated source changes. The previous worker reports and costs stay
intact. Production publication still requires its own checks. An improved
but unresolved comparison can supply the starting body for an independently
eligible paid retry.

When ordinary work and sibling candidates run out, the Linux scheduler
can spend that same single retry on a retained worker body. Its earlier
comparison must have reached at least 50 percent and improved on the
current body by at least five percentage points. The scheduler checks
the source, pinned compiler inputs, baseline and original comparison,
excludes pending declarations and limits this fallback to functions of
at most 512 bytes. It offers one body per file at the lowest available
number of unresolved calls. The engine compares the retained body again
before requesting another expression. Earlier attempts keep their costs.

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
Editing the blocker ledger cannot approve a retry or a source change.

When a production comparison reports missing weak definitions, the
scheduler looks for other measured objects with matching checks and
bindings. It ranks potential providers by how many distinct source files
are waiting. Randomized selection compares demand within the same
dependency group. The ledger lists those paths under `needed_by`.
A queued copy is a lead. Only checked
production evidence can satisfy a missing definition, and the consumer
must pass a fresh joint comparison. A binding mismatch can also trigger a
local trial of a simple virtual definition inside its declaring class.

Isolated methods can lose declarations when the original file is reduced.
For diagnosed compiler failures, discovery tries literal includes from the
pinned source preamble and checks the resulting header closure. It stores
the derived plan and compiler results in a separate `-includes` queue.
If ordinary work and sibling offers run out, the Linux supervisor can
also retry an untouched file whose entire baseline failed to bind. It
selects whole methods at the measured file boundary and builds them in
a `-boundary` queue. Both paths preserve the original enrollment and
honor its pause file. Neither path changes the production proof rules.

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
for its one existing retry. All pilot and spending limits remain in force.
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
can replace its own marked source. It cannot change an earlier input or
shadow a staged include. The combined build must
reproduce every selected object and preserve earlier evidence. A joint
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
work, fewer changed project headers and a higher adjusted exact fraction. Unchanged
blocked candidates yield to other files. A changed mapping for a provider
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
update. A conflicting edit, changed branch or failed push blocks the run.
Inspect `git status` and `python3 -m recon auto status`. Resolve the cause
and resume the same supervisor command with `--resume`. For a single
applying command, repeat that command. Keep `state/auto-publication.json`
and the destination settings intact during recovery. A saved commit is
verified and delivered before new jobs start. An already delivered commit
is recognized by its remote ID. The supervisor's `last_push` records the
verified commit and source paths.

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
