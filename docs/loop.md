# Comparing one original function

Use `python3 -m recon worker solve TASK` to run or resume **one** function.
The coordinator owns the working source, comparison and publication. A worker
receives a packet and submits one braced body at a time. Choose the mode before
dispatching. All three commands below can contact configured models.

| Command | Evidence and effects |
| --- | --- |
| `worker trial --tier small --functions 1` | Synthetic comparison, even with `--real-packets`. Tests the protocol only. |
| `worker solve TASK --pilot` | Real compilation and comparison. Allows a candidate profile. Saves evidence in disposable state without publishing source or receipts. |
| `worker solve TASK` | Requires a validated profile for the selected scope. A fresh exact result can publish source and a reviewable receipt. |

## Prepare the inputs

Configure the original folder and the [pinned compiler kit](toolchains.md)
locally or use an [existing build host](remote.md). Keep the original available
locally for the judge. This path supports non-PIC Linux ia32 executables with
one static symbol table, `gcc336-i386` for C++ and `gcc424-i386` for C.

```sh
python3 -m recon symbols
python3 -m recon describe bf2-linux-ia32
python3 -m recon disasm bf2-linux-ia32 --report
```

Choose a named, sized function with unambiguous file ownership. Use the
file record's `table:index` from `units.csv` and the function's **own**
table and index. Resolve repeated names by address, scope and original symbol
identity. The following lookup prints the original symbol keys and addresses
for two overloads. The pilot uses the non-const overload at `33:45429`.
The disassembly packet id is a separate identifier.

```sh
python3 - <<'PY'
from pathlib import Path
from match import ELF
from recon.config import Config

image = ELF.read(Config(Path.cwd()).original('bf2-linux-ia32'))
for item in image.symtab:
    if item.kind == 2 and 'getValidLodRaw' in item.name:
        print(f'{item.table}:{item.index}', hex(item.value), item.name)
PY
```

Prepare a [calibration declaration](calibration.md) for this program. Use
`flagsearch PROFILE --limit N` to measure a bounded number of combinations.
Production requires saved and reproducible `validated` evidence. A pilot may
also use an unmeasured candidate or a measured profile. Blocked or stale
evidence stops selection. A declared library record cannot be used as a game
task. A unit override applies only to its own record and source.
A [version 2 game profile](dice.md) can select only its locked winner and
the measured game records. Its pilot mode allows a measured result after
the held-out evaluation. Workers use the declared source include roots and
recheck both required sets, including all selected object hashes.
The [TinyXML experiments](tinyxml.md) supply separate library evidence.

## Map the source and task

These identifiers are illustrative. In `targets/bf2-linux-ia32/build.json`,
set the matching entry inside `units`. Keep the original name and other
records. Each `bodies` entry maps a function key to a unique marker name.

```json
{
  "12:4": {
    "name": "Point.cpp",
    "kind": "source",
    "source": "src/Point.cpp",
    "bodies": {"12:5": "point_x"}
  }
}
```

The source basename and language must agree with the file record. Supply a
compilable translation unit, with one ordered pair of standalone block comments
around the existing braced body. For example, after the class declaration use

```cpp
int Point::x() const
/* recon:point_x */ { return 0; } /* end:point_x */
```

Use a simple identifier of at most 128 characters for each slot. Submit only
the replacement body with braces in UTF-8 C++98 or C89. The automatic path
refuses preprocessor directives, inline assembly, pragmas, attributes, compiler
extensions and source markers in a submission. Keep source files under `src/`
and use ordinary files and directories under `src/`, `include/` and `third_party/`.
Production rejects shared translation units and edits to pinned inputs.
Review and commit hand-written source and mapping changes before production.
The integration guard refuses unrecognized changes in protected paths.

Save a task such as `state/task.json`. The first four fields are required
strings. The experiment number starts at `"1"`. Optional `declarations` and
`pseudocode` contain text to send with the disassembly. Include only relevant,
shareable context. The selected experiment supplies the compiler settings.

```json
{
  "profile": "targets/bf2-linux-ia32/profile.json",
  "experiment": "1",
  "unit": "12:4",
  "symbol": "12:5",
  "declarations": "class Point { int value; public: int x() const; };"
}
```

## Measure existing implementations first

Both pilot and production compare the mapped body before selecting a
worker. An exact result stops dispatch, including paired pilots. For an
ordinary out-of-class C++ method the coordinator can also use the local
reference index. The program, original address, prototype, file and
line range must resolve uniquely. The path under `src/` must correspond
to the same path under `Code/BF2/` at the pinned commit. The definition,
parameters, qualifiers and marked body must agree. A missing or ambiguous
reference leaves the mapped body available.

The coordinator reads the pinned Git blob locally and tests a distinct
body in the mapped translation unit. A reference match goes through the
same fresh acceptance checks as a worker match. Neither local comparison
consumes a worker attempt. A new task with only unverified comparisons
parks for investigation before spending a request.

For a mismatch the worker receives the measured source, its diagnostics
and any separately measured reference body. The linked Linux ia32 primary
table can supply up to twelve named slots. The coordinator checks the
original symbol and instruction bytes before identifying a call through
the receiver's first virtual pointer. Only a narrow first-call pattern
has this annotation. Aliases, thunks and ambiguous targets are omitted.
These observations allow runtime overrides and do not prove a whole type.
Optional sections fit as complete units within the packet limit. The
saved packet is reused across tiers for the same comparison inputs.

## Check and run the route

Merge the [local example](../recon.local.example.toml) as described in
[workers.md](workers.md). The default tiers use commands. For direct HTTP set
the endpoint, key source, model id, maximum output, account prices and a
spending policy for the key. Configure separate account limits and
sandboxing for CLI agents. Check the selected entries without sending requests.

```sh
python3 -m recon status --json
python3 -m recon worker check chat-direct-low
python3 -m recon worker check agent-high
python3 -m recon worker check agent-xhigh
```

Inspect `routing` for entry, model, kind, transport, effort, attempts and
any `blocked` reason. Also check `pauses` and `spending`. The separate
`model check` command sends a potentially billable request.

Start with the first tier that fits the original byte size. The coordinator
uses the first entry of each eligible tier in order, skipping repeated entries
and reserving `design` for explicit header requests. A later entry of a tier
stands in while the first one cannot take a request, see the
[order of a tier](workers.md#text-requests-through-a-command). With the local example
a function through 512 bytes starts in HTTP chat and can advance to the large
agent. Larger functions start with that agent. For separate small and
medium models, define two local HTTP entries and select a distinct entry
in each tier. The coordinator checks every eligible escalation route before
the first request. A missing large-tier model can therefore prevent even
a small task from starting. The design route is checked when requested.
A missing listing, shortened packet or unusable baseline also prevents
dispatch.

Choose **one** of these commands. Use `--both` only for a paired pilot, with
a chat and an agent available from the starting tier onward. It runs each
independently on the same input, even after a first success. Check the chat
transport in `routing` when comparing HTTP with the CLI.

```sh
python3 -m recon worker solve state/task.json --pilot
python3 -m recon worker solve state/task.json --pilot --both
python3 -m recon worker solve state/task.json
```

Chat retries include the original packet, best body and focused diagnostics.
The tier attempt limit also bounds chat invocations, including interrupted
requests. HTTP transport retries are described in [workers.md](workers.md).
An agent gets one timed session and the tier's submission limit through
`try.sh`. Ordinarily a failed tier passes its best attempt and evidence to
the next one. A chat `header` block or an agent's `HEADER REQUEST` asks for
design review and skips ordinary escalation. Review proposals separately
using [`worker header`](headers.md). No worker writes shared headers.

## Retry a saved body with a checked declaration

For an isolated pilot, the coordinator can permit a single local retry
by adding a pinned `type_plan` to the task. The example below is a task
fragment for the [MemStream plan](../targets/bf2-linux-ia32/memstream-type.json).

```json
{
  "type_plan": {
    "path": "targets/bf2-linux-ia32/memstream-type.json",
    "sha256": "2bf4789a326dea482ab3a703fa8227182aa911ecf733c5d16f2a24f0bff6bb4e"
  }
}
```

Run `python3 -m recon worker solve state/task.json --pilot` on a mapped
unit. The unit must match the proposal's implementation outside the
marked body. This matters when the proposal moves definitions into the
header. Keep source paths under `src/` relative to the snapshot include
root. The header must match its source pin or the optional reviewed
`type_plan.before_sha256`. Any additional dependencies must already agree
with the proposed files. The worker cannot supply a path or replacement.

After submitting a candidate, the worker can request the approved class
in a chat `header` block or after the CLI's `HEADER REQUEST` marker.

```json
{"type":"dice::hfe::io::MemStream","reason":"The size limit getter reads the position field."}
```

An incomplete-type or missing-member compiler diagnostic naming that
class can also trigger the retry. The coordinator persists the body and
retry intent, runs the [type checks](types.md#persistent-type-evidence)
and verifies the ledger, compiler and source identities. It overlays the
header for one saved body, verifies actual dependencies and compares
against both the baseline and any compiled first attempt. The original
and revised results are in `before_type.json` and `comparison.json`.
The loop report records the trigger, candidate and ledger hash or a
blocking reason. Resume rechecks the same evidence. There is no new
model request for this retry. Production rejects tasks with `type_plan`.

`python3 tests/type_retry_pilot.py` exercises the compiler and coordinator
without a live worker. It swaps the last two fields of the generated
MemStream header in a private copy while preserving its size. It simulates
an interruption after saving the request and resumes the identical body
for `getSizeLimit` (`33:19085`). The first comparison was 90.91% and
different. The retry matched exactly with zero lost facts. The fixture
shows recovery from a controlled declaration error. Its result adds no
new game match to the calibration corpus.

## Inspect results and resume

The coordinator builds each body in place in an isolated source snapshot.
The [judge](match.md) checks identity, ownership, binding, bytes and relocation
targets. A measured `different` outranks `unverified`, which outranks a refused
body or compiler failure. Percentage breaks ties. Even 100% can remain
unverified. Transport failures have no measured candidate.

The report records the origin of the strongest non-regressing result in
`retained` and its evidence in `strongest` after dispatch. Ties favor
existing source. The per-tier evidence still shows every measured attempt.
Before publication it rebuilds and compares the baseline and candidate,
checking prior receipts and preserving verified functions, data, ordering and
layout. An incomplete unit can gain an exact function. Review the source diff,
`results/functions/*.json` and associated queue and attempt receipts together.
Direct `worker solve` leaves the commit to the operator. Applying automatic
commands support [optional publication of accepted source](automatic.md#pushing-accepted-source).

| Location | What to inspect |
| --- | --- |
| `state/loops/ID.json` | Saved route, jobs and pending source publication for this original digest, symbol and pilot mode. |
| `state/loops/ID.report.json` | Best result, per-tier runs, attempts, comparisons, exact count, seconds, usage and transport outcomes. |
| `state/comparisons/CONTEXT/` | `baseline.json` and each candidate digest's `body` and `comparison.json`, including failures. |
| `state/manifests/JOB.json` and `state/answers/` | Authoritative attempt records and saved chat answers. Keep the matching `state/jobs/JOB/` folder. |
| `state/attempts.csv` and `state/usage.jsonl` | Comparison rows and usage per run. Filter out `trial: true` for production. Pilots additionally carry `pilot: true` in usage. |

`worker solve` exits 0 for exact, 1 for `parked` or `budget`, 2 on command
errors and 130 on interruption. Check the report for unknown cost and token
counts. Totals cover reported values only. The last HTTP request can cross a
local limit. Unknown spending stops further requests on a capped or
provider-managed key for the UTC day. Aggregate usage in `status` includes
protocol checks and trials.

Repeat the **same command** after interruption. Keep the task, mode, route
and state intact. Recovery finishes saved answers or pending agent submissions
locally. A request with no durable answer can have uncertain delivery. Inspect
`delivery_uncertain` in usage. The engine retains the consumed request budget,
rechecks stale comparisons and reconciles pending publication with the source
digest. A foreign edit, missing job or escaped process requires inspection.
Deleting state loses spending history and recovery information.

## Reproduce the two-function pilot without model calls

After disassembly, use the [fixed inputs](../targets/bf2-linux-ia32/pilot.json)
and [pilot runner](../tests/real_pilot.py). The interruption check requires a
fresh pilot. It stops after saving the first answer and exits 130. The second
command resumes. For an uninterrupted run use only the second command.

```sh
python3 tests/real_pilot.py --stop-after-answer
python3 tests/real_pilot.py
```

This uses a separate tree in `cache/pilot/`, minimal source fixtures and two
fixed submissions per adapter. Both command chat and the CLI fixture exercised
real compilation and comparison against the pinned executable. Both reached
`exact` on their second submission for `CameraTemplate::setHasTarget`
(`33:23148`, first comparison 19.05%) and the bounds-checking
`CollisionMeshTemplate::getValidLodRaw` (`33:45429`, first comparison 22.22%).
The fixtures use a candidate profile. These results establish no validated
profile, complete unit, live service performance, token count or model price.

| Function | Command chat time, two requests | CLI session time, two submissions |
| --- | ---: | ---: |
| `setHasTarget` | 0.145 s | 12.706 s |
| `getValidLodRaw` | 0.142 s | 13.742 s |

Chat time measures the responder processes. CLI time includes waiting for
comparisons. The two timings cannot rank the adapters. The runner also prints
wall time per function including the coordinator's work. Replaying the same
jobs after a comparison change rechecked the saved bodies without launching
either responder again. The usage log retained six rows. No production
receipt or ledger was produced.

## Isolated stream worker comparison

The [stream table study](retail-streams.md) is independent of this
two-function Linux ia32 pilot. The pilot measures `MemStream::skip`
and `MemStream::read` from original file record `33:4677`. Neither a
model response nor an earlier source comparison selects Windows tables.

Prepare the [ordered source snapshot](abi.md) and the original Linux
disassembly index. The local small or medium tier selected by function
size must start with an enabled HTTP chat worker. Use the
[worker preflight](workers.md) to check local model, credentials, output
bound, token prices and spending policy. The following preview builds the
controls without sending a model request.

```sh
python3 -B tests/stream_pilot.py
```

The next command can incur charges. It submits or resumes one job per
function with up to three requests per job, subject to the lower
configured attempt limit. There is no escalation. Select only one
function by appending `--function skip` or `--function read`.

```sh
python3 -B tests/stream_pilot.py --send
```

The pilot uses experiment 1 of the pinned ordered snapshot as a
candidate profile. It keeps the complete source tree and replaces one
body with a zero return for each baseline. The worker receives the
original listing, prototype and class declaration. The untouched
source is compiled independently as a control. This control supplies
no candidate body or feedback to the worker.

The canonical checkout holds the job, saved answers and spending
records. Use the same command to resume. A changed packet, model or
comparison context cannot silently start a new budget. The preview,
packet, separate `source-control.json`, worker report and comparison
evidence are under `cache/stream-pilot/<method>/`. No source, profile,
production receipt or progress record is published.

| Function | Zero-return baseline | Existing source | Best HTTP body | Attempts | Worker seconds | Tokens |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| skip | 1.64% | Exact, 61 bytes | 96.72% | 3 | 7.34 | 5,674 |
| read | 5.56% | 23.33% | 10.00% | 3 | 12.02 | 7,082 |

The six worker requests returned 10,350 input tokens, including 5,632
cached tokens, and 2,406 output tokens. The recorded price estimate
was $0.0147879 for the six requests. The connection check was separate.
Replaying the pilot reused both reports without another request.

All three `skip` attempts called slot 9 (`canRead`) and tested a byte.
The original uses slot 7 (`getAvailableBytes`) and tests a 32-bit
integer. Two bytes differ. The return values of these methods can
differ even when the stream is readable. For `read`, the best submission
and existing source both reserve 24 stack bytes. The original reserves
376. The call operand for `memcpy` is also at a different offset.
The separate [release assertion study](stream-frames.md) reproduces
the stack reservation and matches the complete method.

## Stream comparison starting from existing source

The same runner has a separate three-method pilot on the ordered
snapshot. It keeps the existing body inside the markers and compares
the complete object, judge report and header dependencies against the
untouched control. A discrepancy stops the pilot. The preview is local.
Adding `--send` can incur charges on differing functions. Use
`--function seek`, `--function write` or `--function beginRead` to
restrict either command.

```sh
python3 -B tests/stream_pilot.py --source-first
python3 -B tests/stream_pilot.py --source-first --send
```

The existing bodies for these three methods coincide with the pinned
reference bodies. All three controls produced the same complete object.
The packets include the measured body, comparison diagnostics, class
declarations and linked virtual slots. Each differing method had at most
three HTTP attempts. The runner retained the existing source on ties.

| Function | Existing source | Best HTTP body | Requests | Worker seconds | Tokens |
| --- | ---: | ---: | ---: | ---: | ---: |
| seek | Exact, 76 bytes | Skipped | 0 | 0 | 0 |
| write | 8.05% | 8.05% | 3 | 11.09 | 10,247 |
| beginRead | 8.75% | 8.75% | 3 | 9.45 | 9,018 |

The six completed requests used 16,566 input tokens, including 9,984
cached tokens, and 2,699 output tokens. The estimated cost was $0.0178308.
Replaying the command produced identical reports and an unchanged usage
log. Reports, packets and local comparison evidence are under
`cache/stream-source-first/<method>/`. The candidate profile and pilot
results confer no production credit.

For `beginRead`, the original reserves 360 stack bytes at offset 3.
The control reserves 24, using a three-byte instruction in place of a
six-byte instruction. Comparing the remaining ranges separately
(original offsets 9–79, control offsets 6–76) accounts for all 59 plain
bytes and three four-byte relocation fields. The plain bytes agree,
and the corresponding fields resolve to the same copy routine, allocation
routine and virtual table. This diagnostic explains the low positional
score. The frame sizes and instruction positions still differ, so the
judge reports `different`. For `write`, the original reserves 376 bytes
and the control reserves 24. The growth calculation also differs.
The original selects the size with a conditional branch and the
control emits a conditional move.

The [release assertion study](stream-frames.md) compares an isolated
proposal containing both source changes and the refined class. Its
results are independent of the HTTP attempts above.

## Independent comparison of three function tiers

The [paired stream runner](../tests/stream_pair.py) withholds the body of
`MemStream::beginWrite` (`33:49311`, 80 bytes) from the
[isolated stream tree](stream-units.md#inspect-the-isolated-source-tree).
The zero-return baseline scores 1.25%. The separate control matches
the original function and reproduces the complete memory stream object.

Use the measured [stream study](dice.md#stream-compiler-profile) and
the Linux ia32 disassembly index. Configure distinct HTTP models for
small and medium and a CLI agent for large. The first command checks
the source and routes without sending a request. The second incurs
model usage and can resume the same bounded jobs.

```sh
python3 -B tests/stream_pair.py
python3 -B tests/stream_pair.py --send
```

Each route receives the same packet with the original listing, callee
names, class declarations and the availability of `BF_ASSERT`. Workers
receive neither the control body nor another route's answers. This
isolates the routes even when one would normally produce a handoff
or end the search. Each has up to three attempts, subject to any lower
local limit. The design route is outside this function comparison.
The runner saves the control, packet, per-tier and combined reports in
`cache/stream-pair/`. It records usage in the regular ledger. Its
jobs are pilots and cannot publish source.

| Tier | Adapter | Attempts | Best match | Worker seconds | Tokens | Estimated cost |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Small | HTTP | 3 | 13.75% | 16.40 | 7,635 | $0.0013951 |
| Medium | HTTP | 2 | Exact | 4.91 | 4,093 | $0.0092500 |
| Large | CLI | 1 | Exact | 32.09 | 9,403 | Unknown |

HTTP time covers model requests. CLI time also includes the agent waiting
for its comparison. The small worker produced a 77-byte function with
a 24-byte frame. All three attempts missed the disabled assertion. The
medium worker made the same omission on its first attempt. Its second
attempt and the large worker's first submission both added
`BF_ASSERT(offset + n <= m_size)`. Both bodies reproduced the control's
complete object, including the 360-byte frame and all three relocation
fields in the function.

The [editor evidence](stream-frames.md#evidence-from-the-editor) gives
`mData && buffer != 0` at line 193. The staged source retains the
corresponding pointer check. The two checks differ when enabled, but
both disappear in the Linux build. This comparison establishes that the
two larger routes can recover one release function. The original Linux
assertion and the success rate across other tasks remain unknown.
