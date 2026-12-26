# Workers

## Hybrid routing

The base tiers use CLI agents. Merge [recon.local.example.toml](../recon.local.example.toml)
into the ignored `recon.local.toml` to select the hybrid routes below. Preserve any
working local model and toolchain settings. Set the four selected routes before
starting a pilot.

| Tier | Selection | Adapter in the local example | Batch limit | Attempts per function |
| --- | --- | --- | --- | --- |
| `small` | through 128 bytes | `chat-direct-low`, HTTP | 8 | 3 |
| `medium` | 129–512 bytes | `chat-direct-low`, HTTP | 3 | 3 |
| `large` | above 512 bytes | `agent-high`, CLI | 1 | 3 |
| `design` | explicit header or layout investigation | `agent-xhigh`, CLI | 1 | 3 |

Replace the selected model ids and service endpoint. Set actual account prices
per million tokens and a spending policy for `routine`. Use a positive daily
limit or explicitly select provider-managed spending in the local file.
The example's zero values disable paid work. Supply the secret through `ROUTINE_MODEL_KEY` or
`keys.local.toml`. Review the CLI effort values and the command's own account,
sandbox and spending controls. Command billing cannot be inferred from a token count.

```
python3 -m recon status --json
python3 -m recon worker check chat-direct-low
python3 -m recon worker check agent-high
python3 -m recon worker check agent-xhigh
```

These checks resolve configuration locally without sending a request. Inspect
the tier lists, model availability and pauses. An unqualified `worker check`
also checks unused and disabled entries.

`kind="chat"` puts the engine in charge of composing each request and scheduling
retries. HTTP is the default transport. To explicitly choose the command
transport, set a local model and effort for `chat-low`, enable that entry and
replace the desired tier's `models` list with `["chat-low"]`. This command
receives one text request in a private folder. The entries `chat-json-low`
through `chat-json-xhigh` run a client which prints one JSON object. They can
take [parallel work](#text-requests-through-a-command). A `kind="command"` agent instead
works in its job folder with the packet, drafts and `try.sh`. Both submit
candidate bodies to the engine. The independent matcher decides exactness.

To restrict all worker requests to HTTP, select only HTTP entries in each
tier's `models` list, including `design`, and set `http_only = true` under
`[run]` in the local file. Validation rejects command fallbacks. Explicit
trials and saved routes also check this restriction before launch. Unused
command entries can stay defined. Their checks report the policy restriction.
Local compilation, comparison and analysis tools still run as usual.

### Command configuration

`model` and `effort` are local values. Either key in the committed table is
refused before applying the local overlay, even when the local value is identical.
Every local model entry must be a table. `efforts` lists allowed efforts. Missing
local values prevent running. `worker check NAME` resolves the argument vector
and checks the executable. No shell interprets the arguments. Embed `{job}`,
`{prompt}`, `{model}` and `{effort}` in arguments. Legacy `MODEL` and `EFFORT`
work only as whole arguments. Substitution proceeds in one pass. Unknown keys,
unknown fields, disabled tier members, nonascending size bounds and out-of-range
limits fail configuration loading. Time limits are integer seconds from 1 through
86400. Attempts range from 1 through 100 and batch sizes from 1 through 1024.

For an additional command, configure `argv`, `time_limit`, `enabled`, `efforts`
and optional `limit_pattern`. Set its local values and add its name to a tier's
`models` list. The dispatch helper selects round-robin within a tier and keeps
its cursor in `state/workers.json`. A nonempty `limit_pattern` is tested only
when the command exited with a positive status and the run is `completed` or
`failed`, with no engine failure. A JSON answer whose error member is true
counts like a positive status. Timeouts, interruptions, signal exits and
escaped runs never match. It searches the current run's last 1 MiB of stdout
and stderr, independent of the job log's remaining budget. Earlier runs,
older output and the truncation marker are excluded. A match pauses the model
for 60 seconds, doubling on each consecutive limit report up to 86400 seconds.
A text request which started before the last pause of its entry was set does
not lengthen it, also when it reports the limit after that pause ran out. A run
without a match resets the pause count. Other configured members of the
same tier can take the job. Expired pauses permit selection again.

## Text requests

A request includes all open functions in a job. Language rules, answer instructions,
shared declarations and any handoff from a previous tier remain stable across
retries. `create_job(..., shared_context=TEXT)` supplies shared context. Each
open section gets an equal share of the remaining bytes. A retry includes the
original real packet, the best measured candidate and its bounded diagnostics.
An unverified comparison cannot displace a measured mismatch by reporting
a high percentage. Without measured evidence the latest submission supplies
feedback. Placeholder trials omit the placeholder on retries.

Feedback is shortened first. If the candidate cannot fit, the section names
the omission and includes the feedback that fits. A packet that cannot fit
fails composition before sending. Closed functions leave the request. Only
placeholder trials ask for dummy bodies.

The following answer submits a body for one function and requests a declaration
for another.

````
## F1
```cpp
{ return count; }
```
## F2
```header
struct Item;
A pointer parameter needs a declaration of Item in the enclosing namespace.
```
````

Labels `F1` through `Fn` are assigned in job order and remain stable across
requests. Follow a label immediately with one fenced block. A body uses
`cpp`, `c++`, `c` or no language. A `header` block holds a nonempty request
of at most 8 KiB. The run records it under `header_requests` by function id.
The function leaves automatic retries pending review. A header request
produces no compilation, edit or exact result.

The parser ignores text outside sections and counts nonblank lines in
`outside_lines`. It ignores and counts unknown labels. A missing, unclosed or
repeated fence, oversized candidate or duplicate requested label invalidates
only that function. A missing or invalid reply consumes an attempt without
comparison. Valid sections still run. Lines split only at LF. Carriage returns
and other line separators within a candidate survive. If a requested section
is lost, the manifest keeps the answer's first 8 KiB as `answer_head`, ending
at a UTF-8 character boundary. A complete or unanswered request clears it.

`[chat]` configures UTF-8 byte bounds. Defaults are `request_bytes` (4 MiB),
`context_bytes` (256 KiB), `packet_bytes` (256 KiB per packet), `feedback_bytes`
(64 KiB per function) and `answer_bytes` (4 MiB). Each is an integer from 1
through 32 MiB. Candidate and verdict bounds remain 1 MiB. Feedback truncation
ends at a UTF-8 character boundary.

Chat command arguments support `{model}`, `{effort}`, `{work}`, `{answer}` and
optional `{request}` with one-pass substitution and no shell. Agent-only `{job}`
and `{prompt}` are refused. `stdin=true` feeds the entire request; `stdin=false`
uses the request file. `answer="file"` reads the answer path; `answer="stdout"`
collects bounded stdout independently of stderr; `answer="json"` reads one
[JSON object](#text-requests-through-a-command) from stdout. All streams feed the bounded
diagnostic tail used for limit patterns; token patterns search only stderr when
stdout is the answer. Each invocation runs in a fresh mode-0700 folder under
`state/requests/`, containing the request and
transport log. It receives no job folder, source tree or compare command. The
command supplies its sandbox. The engine removes the folder afterwards, including
on timeout or interruption, and sweeps stale request folders before another
invocation. A running request holds a lock on its own folder until the folder
is removed. A new request takes the lock of `state/requests/` and then removes
only folders whose lock nobody holds. The system releases the locks of a process
that ends, so such a folder belongs to no running request, in this process or
another one. `worker check` reports only these folders. Cleanup uses the same bounded, iterative directory-descriptor sweep
as `work/tmp`, with `run.tmp_entries` and `run.tmp_depth` limits (all request-folder
entries count, including transport files). Owned directories regain owner access
before removal. An entry or depth violation fails the request even if removal
finishes. Cleanup also has the separate 512-level depth and operation bounds
described below. A removal failure records `failed` with its reason; `worker check`
reports any leftover. Later requests use fresh folder names and can proceed even
if a stale entry still cannot be removed. Timeouts, process-group shutdown,
output bounds, limit detection and model pauses follow the agent rules below.
A separate guard process watches each text command. If the coordinator ends
without ending the command's process group, for example because it was
killed, the guard kills the group.

### Saved answers

Before sending, the engine saves a receipt id and attempt numbers in the
authoritative manifest. A complete answer and its reported usage are written
together by atomic rename under `state/answers/` before parsing. The manifest
records the answer's SHA-256. Command chat saves the receipt before removing
its private request directory. Recovery finishes any pending cleanup and
uses the saved receipt even when the
process stopped between its rename and the next manifest write. A pending
answer can finish comparison and usage recording without another request.
Pause and credential checks apply again before sending.

An interrupted request with no durable answer may already have reached the
service. The run records `delivery_uncertain`, preserves available counts and
leaves missing usage and cost unknown. Both capped and provider-managed keys
stop spending for the key's accounting period when cost is unknown. A limit, command timeout,
launch failure or nonzero command exit consumes no source attempt. For pilot and production
jobs, the tier attempt limit also caps the total number of chat requests,
including unsuccessful and interrupted requests. Resume finishes a saved
answer even at the limit. An escaped process cannot resume.

## Direct text requests

An HTTP entry selects `protocol="chat-completions"` or `protocol="messages"`.
`endpoint` is the HTTPS service root or its protocol's full request URL. Credentials,
queries, fragments and other paths in URLs are refused. Only literal loopback
addresses and `localhost` allow HTTP for local tests. Certificates and hostnames
are verified, redirects are refused, and environment proxy settings are not used.
The HTTP sender accepts an injectable opener for offline tests. Each job
sends its attempts in order. The [automatic supervisor](automatic.md)
can overlap independent jobs when every model selected by a tier is a guarded
HTTP entry or a [bounded command text route](#text-requests-through-a-command),
and every session entry of a tier is a bounded [session entry](#session-entries).

Each entry names `key`, `model`, `time_limit` and local `price_input`, `price_output`
and `price_cached` amounts per million tokens. Pilot and production tasks require
`max_output_tokens`, account prices and an explicit allowance for the key. The
`messages` protocol also requires an output bound for trials. Both protocols
send `temperature` and `effort` only when set. The first sends effort in the
reasoning field and the second in an output configuration. `headers` holds
fixed extra headers. Authentication, routing and framing headers cannot be
overridden. The second protocol requires its version header and accepts
`cache=true` for the fixed system text. The first protocol accepts a
[reduced-price service tier](#reduced-price-service-tier) with its fraction of
the prices, `service_tier` and `service_tier_price`. The system text carries rules, output
format and shared context. The user message holds the function sections.

For a file-backed credential, put the key under its configured name in the
ignored tree-root `keys.local.toml`.

```toml
[keys]
routine = "replace-with-secret"
```

If that name is absent, `key_env` names the fallback environment variable.
Keys in either configuration file are refused. Parser diagnostics omit key
file contents. The sender redacts configured credentials from returned text
and authentication headers before recording answers, errors or usage.

A limit response pauses the entry using the same exponential pause as commands.
`Retry-After` seconds or HTTP dates can extend it up to 86400 seconds. An overload
response from the second protocol also counts as a limit. A limit response which
refuses a reduced-price tier for its capacity is first repeated, see
[below](#reduced-price-service-tier). A request with
a local cost reservation permits a single send. Otherwise server failures
allow at most three sends with waits of one then two seconds within `time_limit`.
Protocol checks without a spending policy also allow those retries on network
failures. Capped and provider-managed requests stop immediately on a lost
response. Client errors and redirects are never retried. Records include HTTP
status when known, error class and a bounded, redacted message. In pilot and
production tasks a transport failure
produces no candidate. A length stop records `truncated`, usage and cost and
consumes one unusable attempt without parsing. Disposable protocol trials also
consume an attempt on an HTTP error response.

HTTP usage adds `input_tokens`, `output_tokens`, `cached_tokens`,
`cache_write_tokens`, `key_name`, UTC `day` and `cost` to each usage row.
Input counts include cache reads and writes. Cost is uncached input and cache
writes at `price_input`, cache reads at `price_cached` and output at
`price_output`. Unreported optional cache counts stay unknown and are omitted
from the cache pricing adjustment. Missing input or output counts leave tokens
and cost unknown. A row of an entry with a service tier adds `service_tier`, the
tier asked, and `service_tier_served`, the tier which the reply names or null.
Status includes per-model totals and per-key spending for the current period.

Connection setup has a short time limit and is repeated up to six times. No
request is sent over a connection that took more than two seconds to open. A
request whose connection never opened costs nothing and is retried within the
same three sends. A lost response has an unknown cost and
blocks its key. To count such a request with its whole reservation instead, list
the capped key in the ignored `recon.local.toml`:

```toml
[spending]
lost_at_maximum = ["routine"]
```

The usage row then carries `cost_basis`. The cap applies to these amounts too.

A model entry in `recon.local.toml` can name the network interface of its
requests, for example `interface = "en0"`. Without that interface no request is
sent. The default route is not used instead.

All entries sharing a key, including checks and trials, share its spending
policy. For a local daily ceiling set a positive amount for the key label in
`[spending.daily_limits]`. Zero disables requests. A key without a policy is
blocked for pilots and production. Explicit protocol checks and disposable
trials continue to allow unlisted keys.

For one allowance that persists through midnight and restarts, set a positive
amount in `[spending.daily_limits]` and add a start date for that key in
`[spending.cumulative_since]` in the ignored local file. Use a quoted
`YYYY-MM-DD` date no later than today in UTC. The same amount now covers
all charges and reservations from that UTC date onward, inclusive. The class
review allowance follows the same period. Status includes `since` for the key.
Other keys keep their own policies. Retain the usage ledger for the entire period.

To rely on the provider's allowance, list the label once in the ignored
`recon.local.toml` and remove that label from `[spending.daily_limits]`.

```toml
[spending]
provider_managed = ["routine"]
```

**Provider-managed keys have no local monetary ceiling.** Charges can continue
as long as the provider accepts requests. Status marks those keys with
`provider_managed=true` and keeps recording token counts and estimated costs.
The request, attempt, time and output bounds still apply.

For expiring credit, add a quoted ISO timestamp with a time zone offset
for the same key label under `[spending.stop_at]` in `recon.local.toml`.
For example, `routine = "2030-04-01T00:00:00+02:00"` stops new requests
for that key from that instant, even after a daily reset. Requests already
sent can finish. No [batch](#batch-requests) is sent in the last 25 hours
before it. Local comparisons can still run.

Before a request the engine replays usage, including paid answers pending
comparison. Uncertain delivery or unknown cost blocks further requests for
that key. Reaching a local limit also returns `budget`, unless another entry of
the tier takes requests, see the order of a tier under
[text requests through a command](#text-requests-through-a-command). Daily limits reset at
UTC midnight. A cumulative limit and any unresolved charges remain in force.
**The ledger uses configured prices and service-reported usage.** A final
charge can cross the local limit. Usage survives midnight.

Overlapping jobs reserve log capacity and record the request before
sending. For capped keys the parallel supervisor also reserves an estimated
cost under the accounting lock, including when a saved batch runs alone.
It prices the full output allowance and counts one input token per
JSON-escaped request byte plus 1,024 for message framing, using the higher
of the input and cached rates. It uses the normal prices, also for an entry
with a reduced-price tier. All models sharing the key share this limit.
If charges for the period plus outstanding reservations and the proposed request
exceed the limit, the request waits for a later resume without consuming
an attempt. The request of a job which has sent none yet goes to the next
entry of its tier by the same order. The reported cost replaces the
reservation on receipt.

A pending request can overlap another request
only while the same supervisor holds its matching in-memory reservation or
while it belongs to the recorded open batch.
An interrupted process loses that reservation. Uncertain delivery or a
missing cost then blocks new requests as usual. A peer's rate limit
survives a successful response from an earlier request.

```
python3 -m recon model check NAME
```

This paid probe sends the fixed request `answer with the word ready`, prints
reachability, bounded answer text, token counts, cost and elapsed seconds,
and records the check under `state/model-checks/` and `state/usage.jsonl`.
It accepts a disabled chat entry for explicit testing. A good response has
`status="completed"`, `reached=true`, answer `ready`, known input/output counts
and cost. This tests connectivity and framing only.

### Batch requests

An entry can opt into the batch endpoint of its service in the ignored
`recon.local.toml`:

```toml
[models.chat-example]
batch = true
batch_price = 0.5
```

The `messages` protocol takes the requests of a batch in the call which creates
it. The `chat-completions` protocol takes them as an uploaded file of lines for
one model and creates the batch from that file, so its entries share a batch
only with the same model. An entry with `batch` needs `max_output_tokens`,
because its reservation is computed from that bound.

`batch_price` is the fraction of the normal prices which the service charges
in a batch. It is required with `batch` and lies above 0 and at most at 1. Only
the [bulk comparison](bulk.md#batches) sends batches. Its reservations and
costs are scaled by the fraction. Every other request of the same entry uses an
open connection at the normal prices. The calls of a batch use the network
interface of the entry, and entries with different interfaces share no batch.

The requests of an open batch count as `reserved_cost` of their key, also after
the process ended, because their answers stay available. They never count as
unknown. The usage row of each request follows when its answer arrives. A
request which the service does not charge, because it ended with an error, was
canceled or expired, keeps its usage row but no job folder. A batch which the
service did not create, or of which it ran no request because the batch failed
its check, leaves no usage row and no job folder. An uploaded file without a
batch can stay at the service. Keep the entry,
its credential and its `batch_price` until an open batch has been received.
Another account or workspace does not list the batch.

The service can run and charge a batch until 24 hours after it was sent. A
batch is therefore sent only while the `stop_at` of its key lies more than 25
hours ahead. A batch can also go slightly over a spend limit which the provider
sets for its workspace.

### Reduced-price service tier

An entry of the `chat-completions` protocol can ask its service for a slower
tier at reduced prices in the ignored `recon.local.toml`:

```toml
[models.chat-example]
service_tier = "flex"
service_tier_price = 0.5
time_limit = 900
```

Every request of the entry, `model check` included, carries `service_tier` as
a top-level field. Only `"flex"` is accepted. A tier which can cost more than
the normal prices, or which the service chooses by itself, is refused, so that
the normal prices bound every charge. The `messages` protocol and an entry with
`batch` take no tier. `service_tier_price` is the fraction of the normal prices
which the service charges in that tier, above 0 and at most 1. It is required
with `service_tier` and changes nothing without it.

The reply names the tier which served the request. Only when that is the tier
asked is its cost, cached input included, scaled by `service_tier_price`.
Another tier, or none, costs the normal prices. Reservations, the checks of a
spending limit and the maximum of a request of unknown outcome use the normal
prices, since the tier which served a request is known only from its reply.
Requests of the tier can take longer. A `time_limit` of 900 seconds leaves room
for them. The [bulk stage](bulk.md#what-a-request-shows), which ends its other
requests over open connections after five minutes, keeps the `time_limit` of
such an entry for its requests, so a pass which asks such an entry can wait as
long as that time limit for an answer. There a request of the entry sends
nothing once the pause file is there or the supervisor stops, also not again
after a refusal for capacity, and it ends at no cost.

A limit response whose JSON body names the code `flex_unavailable` in its
`error` member refuses the tier for its capacity. Such a send costs nothing,
also under a cost reservation, and is repeated within `time_limit`: after the
milliseconds of `retry-after-ms`, else after `Retry-After`, else after one, two,
four and eight seconds, each lengthened by a random share of up to its own
length. At most five sends of a request are refused so. A further send is
opened only while half of `time_limit` remains after its delay, so that it has
time to be answered. The request stops sooner when the reply says
`x-should-retry: false`, when less than that half would remain after the next
delay, or when a wait ends with less left. It then ends as a limit: the entry
pauses, at least as long as the service said, and the other entries of its tier
take the work. Requests which opened before that pause was set do not lengthen
it. A limit response with another code, or with that code elsewhere in its
body, is an ordinary limit.

A request which the tier refused so, and whose other sends never opened a
connection, leaves no usage row and uses no attempt. `model check` records such
a check at cost 0. A bulk job leaves no job folder and stays for a later pass,
whose planner chooses among the entries which take a request then. A job of
`worker dispatch` or a protocol trial passes to the next entry of its tier. A
class request is asked again in a later review. In the file queue the refusal
is one before sending, see the order of a tier under
[text requests through a command](#text-requests-through-a-command): a job which
has sent no request goes to the next entry of its tier which takes one in the
same visit, a job with requests keeps its entry and its attempts and waits for
the end of the pause, and without another entry the step ends with `budget` as
on a paused route. An interruption between such sends costs nothing either. A request which also met another outcome, such as a server error or a
lost response, keeps the accounting of that outcome; connections which never
opened cost nothing, as they do alone.

## Text requests through a command

A `kind="chat"` entry with `transport="command"` can serve the requests of the
[bulk stage](bulk.md) and other parallel work instead of an HTTP entry. The
switch is made in the ignored `recon.local.toml` alone. `recon.toml` prepares
the disabled entries `chat-json-low`, `chat-json-medium`, `chat-json-high` and
`chat-json-xhigh`, one per effort. They start a client without tools, project
instructions, memory or saved session, feed the request on stdin and read one
JSON object from stdout. The bulk stage sends its instructions and its text as
one request text.

```toml
[models.chat-json-medium]
model = "replace-with-command-chat-model"
effort = "medium"
parallel = 4
daily_requests = 800
enabled = true

[tiers.medium]
models = ["chat-json-medium"]
```

`model`, `effort`, `parallel` and `daily_requests` are local values. The
committed table refuses all four.

- `parallel`, 1 through 12, bounds the open requests of the entry in one
  coordinator. It applies in addition to `run.parallel_jobs` and the six open
  requests of a bulk pass. A request waits for a free place.
- `daily_requests`, 1 through 100000, bounds the requests started per UTC day.
  It counts the usage rows of the entry with the current day and the requests
  open now, so it holds across restarts. At the bound the entry takes no
  request until the next UTC day. 100000 sets no practical bound. A
  `model check` of the entry is refused at the bound and does not count
  toward it. Each entry has its own bounds and its own pause, also when
  several entries run the same client sign-in.
- `environment` lists the variables of the coordinator's environment which the
  command receives, if they exist, plus `TMPDIR` set to its request folder.
  Without the list the command receives the whole environment. The prepared
  entries and `chat-low` pass `HOME`, `USER`, `LOGNAME`, `PATH` and `LANG`, so
  a coordinator started inside a session of a command-line client does not hand
  that session's control variables on. Agent commands accept the list too and
  receive their `work/tmp/` as `TMPDIR`. Up to 64 unique names of letters,
  digits and underscores are allowed. `TMPDIR` cannot be listed.
- `answer="json"` expects one JSON object on stdout. `answer_key` names the
  member which holds the answer text. Optional `error_key` names a boolean
  member which is true when the request failed: the request then fails whatever
  its exit status, and `limit_pattern` applies to its output. Optional
  `tokens_keys` lists up to 16 unique members, nested ones written with dots up
  to four levels such as `usage.output_tokens`. Their non-negative integers add
  up to the token count of the run. These three keys require `answer="json"`,
  and `tokens_keys` excludes `tokens_pattern`. Stdout is bounded like an HTTP
  response, to six times `chat.answer_bytes` plus 1 MiB, and the answer text to
  `chat.answer_bytes`. Output which is not one object, a missing member and a
  member of the wrong type fail the request. The reason of a reported error
  keeps the first 1 KiB of its text.

The supervisor overlaps independent requests when `run.parallel_jobs` is above
one, every model selected by a tier, `design` included, is an approved text
route, and every [session entry](#session-entries) of a tier is an approved
session entry. A text route is a guarded HTTP entry or a text command entry
with a `limit_pattern`, `parallel` and `daily_requests`. A session entry is a
command with an `environment` list, `parallel` and `daily_requests`, named
under `sessions` only. `run.http_only = true` refuses every command entry, and
with it the supervisor behaves as before. Other agent commands keep parallel
work off. `run.class_jobs` still requires `run.http_only`.

A tier lists its entries in order of preference. An entry takes a request now
while it is not paused, is below its daily bound and, for a guarded HTTP entry,
its key can still fund a request: before its cutoff, without unknown charges
and with room under its limit for the hold of the smallest request which the
entry sends, priced as its reservation: at the batch price where it sends
batches, else at the normal prices, also with a reduced-price tier. Where its requests hold
nothing, a limit not yet reached is enough. An entry which sends batches also
needs a cutoff of its key which comes after a batch could end. Both stages read
the order of a tier by this one rule:

- The file queue records the first entry of each tier in a function's route,
  as the near-match route, the instruction retry and the header request do.
  Each visit of a pair whose job has sent no request gives the pair the first
  entry of its tier, in this order, which takes a request now. A stand-in has
  the kind of the first entry, is an HTTP chat entry for the instruction retry,
  has complete settings and serves no other tier of the route, so that the
  route still escalates to distinct entries. The design pair keeps the entry
  which it holds while that one takes requests. The session keeps the choice.
- A job is bound to its entry by its first request. If the entry refuses a
  request before sending it while another entry of the tier takes requests, a
  job without a request goes to the next such entry in the same visit. A job
  with requests keeps its entry, its answers and the attempts it has left: it
  waits as the refusal left it, nothing of it is sent elsewhere, and the visit
  goes on with the next tier of the route, as it does for a pair whose only
  stand-in serves another tier. A later visit of the same session resumes the
  job when its entry takes requests again; the automatic queue counts a parked
  function as finished, so there the attempts left stay unused. An entry which
  refused stands back once in a visit.
- The bulk stage gives a job the entry which its planner chose among the
  entries which take a request now, see [entries](bulk.md#entries). A request
  over an open connection goes to that entry, else to the next text entry of
  its tier which takes it. If the key of a batch cannot fund its first request
  before anything is sent, the jobs of the batch whose tiers have an entry on
  another key which can fund them, as far as they share the route of the first
  of them, go on in the same pass with those entries; the others wait for a
  later pass.

If no other entry of a tier takes a request now, the pair keeps the first
entry, a job with requests its own, and the request stops as it would without
the others: in the file queue the job ends with `budget` and the supervisor
pauses, or the command ends with the error of a paused entry. In the bulk
stage a request ends with `model route paused` when an entry is only paused or
at its daily bound, so that the pass waits. Otherwise it ends with the reason
of the first entry. A full `parallel` bound is waited for and does not pass a
request on. A bulk job whose entry has
[batch settings](#batch-requests) is sent only in a batch. While every entry of
its tier is paused or at its daily bound, a bulk pass selects none of the
tier's jobs, and a spending limit or cutoff which refuses their batch on every
key of their tiers ends the pass `unfunded` with the reason of the first
refusal and stops the supervisor as `blocked`.

For the bulk stage an entry without prices may carry `weight_input` and
`weight_output` in the local file: what a million input and output tokens of
it weigh relative to the other entries, numbers of at least 0, 1 and 5 unless
set. How the planner weighs an entry with prices is described under
[entries](bulk.md#entries).

Each request whose command starts has the job folder
`state/auto-classes/jobs/bulk-HEX/` with `request.json` and one usage row:
entry, model id, tier, seconds, status, UTC `day` and tokens when the client
reports them. It has no key and no cost,
because command billing cannot be inferred from a token count. It reserves no
cost and uses no budget and no network slot of an HTTP key. The spending of a
key never counts it as a request of unknown cost, also not after the
coordinator was killed while it ran. `recon status` lists it among the runs of
its entry without a known cost, like every command run. The spending replay
reads at most 10000 records of jobs, checks and requests. Recorded command
requests are not among them. A request which waited for a free place and
started no command leaves nothing. The answer is saved in `answer.json` before the request folder is
removed. After a restart the bulk stage records a saved answer as completed and
a request without one as interrupted. A request without an answer consumes no
attempt of its job.

A failed request whose output matches `limit_pattern` pauses the entry as for
other commands. All open requests of a round which meet one limit lengthen the
pause once. While the pause runs or the daily bound is reached, no command
starts for the entry, also not for a request which waited for a free place. A
bulk pass selects no job of a tier whose entries are all paused or at their
daily bound, so the jobs of the other tiers take their places. A request of a
tier whose entries become paused or reach their bound during the round ends at
once with `model route paused`. It sends nothing, and the other requests go on.
Every other request that ends without an answer ends the round, and that reason
is the reason of the pass. A bulk pass without answers reports `waiting` and
sleeps for one minute. The file queues do not run in such a pass. The
supervisor repeats waiting passes with the reason `model route paused` for as
long as a selected command text entry or session entry is paused or at its
daily bound. Other waiting
passes end the supervisor after 20 repeats, as for HTTP.

A cancelled round and a signal to the coordinator end the open commands at
once: TERM and then KILL go to each process group. A request ended this way
records `interrupted`. The guard of a command ends its group when the
coordinator is killed.

### Session entries

A `kind="command"` entry serves [bulk sessions](bulk.md#sessions) when a tier
lists it under `sessions`. It needs an `environment` list and local `parallel`
and `daily_requests` values, which bound its sessions as they bound text
requests. The committed table refuses both values. The `models` of a tier keep
its text entries: a tier which names a session entry there as well keeps
parallel work off, because other stages would run the entry in the checkout. The
command runs in the session folder with `{prompt}` set to the instruction to
read `TASK.md`. It receives only the listed variables and `TMPDIR` set to
`work/tmp/`. Its output is kept in the session's record. It is read as one JSON
event per line: the last `result` event gives the turns, the tokens, the usage
per model, the cost figure and the permission denials. The session ends as
`limited` on a retry event whose `error` refuses the sign-in, its billing or its
rate, or which names a usage limit or status 429; on a rate limit event whose
status is neither `allowed` nor `allowed_warning`; and on a failed result with
status 401, 402, 403, 429 or 529. Free text in the output never decides it.
`time_limit` bounds the session, and a session beyond it keeps its best try. A
session which ends before it asks for a try consumes no attempt.

The tool permissions of the client belong in its arguments in the local file:
reading inside the folder, writing below `work/` and to `answer.md`, and
`./try.sh` without arguments as its only command. The checks of the stage cover
the session folder whatever the client allows. Reading and writing elsewhere
only these permissions prevent. Before an entry serves sessions, `python3 -m
recon.bulk_probe ENTRY` shows what the client allows.

## Protocol trial and token accounting

```
./recon.sh worker trial --tier small --model NAME --functions 2
./recon.sh status --json
```

`worker trial` uses placeholders by default. Its stand-in comparison returns
near for the first candidate and exact for the second. Even with
`--real-packets` these results measure only the exchange protocol. Both
adapters report request or run count, comparisons, elapsed seconds and tokens.
Explicit `--model NAME` accepts a configured entry with local values even if
disabled or absent from the tier. Omit `--model` to use normal tier selection
and limit fallback. Omit `--functions` to use the tier's batch size. Trials
keep disposable jobs and accounting under `state/` and never write `results/`.
The adapter tests use offline replies and command stand-ins.

A model's optional `tokens_pattern` is a regular expression of at most 1024
UTF-8 bytes with one capturing group. It takes the last match in the current
run's 1 MiB output tail, including on failures and interruptions. With
`answer="stdout"` or `answer="json"` only stderr is searched. Answer files are
also excluded. A JSON answer can name its counts with `tokens_keys` instead.
The capture must be decimal digits, optionally grouped in thousands with
commas, spaces or underscores. A missing or invalid count stays `null`.
Command output cannot establish a match.

Each run or request records its entry, model id, tier, adapter, open functions,
exact count, seconds, tokens and trial flag in append-only `state/usage.jsonl`.
Only the functions open at the start of the run count toward its exact total,
each at most once. The engine completes pending comparisons before appending
usage. Replay checks the run id for duplicates. Archive disposable state
before continuing when the file reaches its 64 MiB limit.

`recon status` summarizes runs, function appearances, exact results, known
tokens and cost, unknown counts and token ratios by model. Retries add new
function appearances. A ratio based on partial token data includes only known
tokens in the numerator. All-unknown sums and ratios without a denominator
are `null`. These usage totals include trials. Filter by `trial=false` for
production. Real pilot rows carry both `trial=true` and `pilot=true`.

## Job folder and comparison

Start a measured job with [`worker solve`](loop.md). It creates one
`state/jobs/ID/` per selected tier for a single original function. The
manifest binds the job to the task, model and comparison inputs. Measured
dispatch requires a complete indexed listing. The lower-level `create_job`
helper also supports protocol tests in batches up to the tier limit.

| Path | Owner and use |
| --- | --- |
| `AGENTS.md` | Engine: short reconstruction-worker rules; no engine plan. |
| `TASK.md` | Engine: language rules, functions, attempt limit and return protocol. |
| `packet/FUNCTION/packet.md` or `placeholder.md` | Engine packet. Only protocol tests can use placeholders. |
| `try.sh` | Engine: standalone script that submits a complete candidate, waits, prints the result. |
| `work/` | Worker: drafts, with the candidate byte bound and the same link, entry and total-folder rules. |
| `work/tmp/` | Engine-created command `TMPDIR`; exempt from entry-kind and per-file bounds; limited by `run.tmp_entries`, `run.tmp_depth` and total job bytes. |
| `try/FUNCTION/N/candidate.cpp` | Worker: one candidate per numbered attempt, starting at 1. |
| `try/FUNCTION/N/result.txt` | Engine verdict, percentage and diagnostics. |
| `answer.md` | Agent report of best attempt and measured percentage, or an explicit header request. |
| `log.txt` | Engine: command stdout and stderr. |
| `job.json` | Engine: read-only protocol copy for the worker; never an engine input. |

The authoritative manifest is `state/manifests/ID.json`, outside the writable
job folder. It contains functions, tier, attempt limit, protected hashes,
evaluated candidate hashes, verdicts, run records and the trial flag. Every save
writes the manifest first, then rewrites `job.json` from it. Resume never reads
that copy back. A failed copy write adds a one-line `job_copy_note` to the run
record; it cannot replace another error or prevent a later run. An empty
directory at `job.json` is tolerated as an unwritable output copy. A folder
without its manifest is refused. Recover the matching state before continuing
a measured job. There is no migration from an older writable manifest.

For an agent job, write one braced body inside `work/`. For a declaration
change, start `answer.md` with `HEADER REQUEST` followed by the requested
declaration and reason. No worker edits a shared header. Submit a body with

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

The engine copies each submitted body to a private mode-0700 directory
under `state/compare/`. It rereads both files after comparison and refuses
changes to either one. It removes the directory after use and cleans leftovers
on startup. Run only one coordinator per root.

For a measured task the engine compiles the replacement in the mapped unit
and saves the independent judge's evidence in `state/comparisons/`. It
records the candidate, context and report hashes in the external manifest
and publishes a UTF-8 verdict of at most 1 MiB to `result.txt`. Saved results
are checked byte for byte. Neither a successful command exit nor `answer.md`
can establish a match. The [loop guide](loop.md) describes ranking, escalation,
regression checks and publication.

For the two [Linux ia32 stream units](stream-units.md), a library mapping
at file record `33:34` requests independent startup evidence. The source
and library must use the selected options. The engine checks the kit path,
file record and object digest, then verifies the linked data and destructor
list with the unit judge. The runtime identity is part of the comparison
and the retained facts, so removing the mapping loses a verified fact.
With no mapping the startup references receive the ordinary unaided check.

An ordinary job with no measured task is refused. An injected text callback
such as `compare(function, candidate_path) -> verdict_text` exercises only
the disposable trial protocol. A trial with no comparator reports `unverified`.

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
python3 -m recon worker check NAME
python3 -m recon worker solve state/task.json --pilot
python3 -m recon worker run --tier TIER --model NAME --job state/jobs/ID
python3 -m recon worker run --trial --tier TIER --model NAME --job state/jobs/ID
python3 -m recon status
```

Prefer repeating the original `worker solve` command to resume a measured
task. `worker run` with the assigned model, tier and job folder also reenters
the saved task. It cannot change a production job to a pilot. The external
manifest controls the mode. Use the `--trial` form for protocol jobs only.

The coordinator takes the run lock. It checks the assignment, tier limits,
model configuration and pause state before launching a worker. Saved answers
can finish local comparison before another launch. Each worker runs under a
queue lease. A command starts in a fresh process group with the configured
time limit. The engine records exit status, seconds, run status, log truncation
and any matched limit message in the manifest and its `job.json` copy.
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
allowance. A measured task recovers submitted bodies before considering
another tier. It does not launch the same agent session a second time.
The separate `dispatch` helper selects a model and hands a limited protocol
run to another available tier member.
Shutdown sends TERM and KILL with bounded leader waits; wait timeouts do not
escape cleanup. After KILL, it waits up to one second for group membership to
disappear. A group still present records a cleanup failure and reason. Only
then does the engine start the pipe-drain deadline. It drains remaining bytes
for at most 0.25 seconds, independently of any final
comparison, then closes the pipe even if a descendant still holds
it open. Failure to reach EOF records `escaped`, even after an exit of zero,
and prints the reason. An escaped job can never be continued or dispatched
again. Inspect its process and state before further work. A log-write error
records `failed` and its reason without classifying the broken log drain as
an escape.
The command's configured sandbox must deny writes outside its job folder;
external manifests do not provide an operating-system sandbox.

`worker trial` uses a synthetic comparison even with `--real-packets`.
Programmatic protocol tests can use `create_job(..., trial=True)` or
`dispatch(..., trial=True)`. A taskless job can be marked `--trial` before
its first run. The mode persists in the external manifest.

`worker solve TASK --pilot` uses real compilation and comparison. Both
pilots and protocol trials use disposable queue state and write nothing
under `results/`, including queue definitions and attempt receipts. Their
SQLite job payloads and attempt results contain `trial: true`. Their CSV
attempt rows have `trial=true`.
Use `pilot: true` in `state/usage.jsonl` to distinguish measured pilot runs
from protocol trials. Deleting `state/` loses the job, its limits and its
usage history. Production jobs publish reviewable receipts.

`state/attempts.csv` is written from the first run. Its columns are `time`,
`function`, `tier`, `model`, `attempts`, `verdict`, `seconds`, `trial`, `job_attempt`.
`job_attempt` identifies a comparison as `JOB/FUNCTION/N`; process rows leave it empty. The `trial`
column is `true` or `false`. Existing logs without the trial or identity columns are atomically upgraded,
with earlier rows marked `false`. Always use the external manifest for resume.
Each comparison produces a row, preserving its multiline verdict as a quoted CSV field. Its
seconds value is elapsed time since that run started; process-only rows carry
the full run duration. A run that produces no comparison for a function records zero attempts and its process
status, including interruption. The comparison loop follows configured tiers.
It does not select a worker from historical cost estimates. Queue
definitions and process receipts under `results/` use the engine's existing
reviewable receipt protocol.


## Worker rule discovery

Every job has its own protected short `AGENTS.md`, containing only the
reconstruction-worker rules, and `TASK.md` begins with "Read nothing outside
this folder." Only tasks with placeholder packets request a small dummy body.
General tree rules still require reading the plan for people and engine work,
under a heading excluding reconstruction workers.

All four committed command entries (`agent-low`, `agent-medium`, `agent-high`,
`agent-xhigh`) pass `-c 'project_root_markers=["TASK.md"]'` and `-C {job}`.
The job's `TASK.md` therefore establishes the project root for rule discovery;
the parent checkout is not the worker's project root and its general rules and
plan are not loaded. No Git repository is created in the job. The configuration
keeps `--skip-git-repo-check` for this standalone project root. Custom command
adapters must provide an equivalent project-root boundary for their own command;
starting in a child directory alone does not establish that boundary.

## Real function packets

Measured jobs write a protected `packet/FUNCTION/packet.md`.
Both adapters use the same packet. The coordinator adds any task-supplied
declarations and pseudocode. Packet ids are in the generated difficulty
and work-item tables. The packet lookup helper also accepts unique plain
symbol names. Measured tasks require an original table and symbol index.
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
`worker solve` refuses shortened packets before sending. Raise the packet
bound only after checking the input and request sizes.

`worker trial` continues to use placeholders and its stand-in comparison. Add
`--real-packets` to select actual indexed functions in the requested size tier:

```
python3 -m recon worker trial --tier small --model NAME --functions 2 --real-packets
```

This changes only trial input. The stand-in comparison remains a protocol test
and cannot establish an original-byte match. Trials still write no reviewable
receipts. A missing listing or too few indexed functions for the tier gives an
explicit error instead of silently substituting placeholders.
