# Bulk comparison of the reference

The bulk corpus compiles every usable reference file at once and keeps each
exact function on its own. It is the first stage of a supervised pass. The
file queues described in [automatic function reconstruction](automatic.md)
run when it has no work left.

`python3 -m recon auto bulk` measures the corpus and prints the summary. It
sends no worker requests.

## Input

`targets/bf2-linux-ia32/bulk.json` lists the source and original file record
of each unit with one of two option sets. The corpus also contains files which
other stages landed under `src/`, and one generated console module per original
file with every binding the generator supports. The modules lie under
`console/` in the tree. The original file of a module also holds ordinary
source, which the module does not reproduce, so the reference source of the
same record stays a unit beside it.

The compiler receives each translation unit under the file name of its
original record, for example `Game/Objects/Game/supplydepot.cpp` for the
reference source `SupplyDepot.cpp`. The object then carries the record name,
which the judge requires for local functions. Edits, closures and the ledger
keep the corpus name. Only the main source is sent under the record name; the
build host distinguishes case, and included headers keep their spelling. The
first line of each translation unit, a `#line` directive, names the folder of
the reference and the file name of the record; assertions print this path. The
original kept six of these files in another folder. Their reference text spells
that folder where it prints a path.

An anonymous namespace without a preceding global definition is named after
the path given to the compiler and six characters which the compiler draws at
random. Where the original name shows both, the compiler runs in `src/`,
receives the path below `src/` and the `-frandom-seed` which gives the same
six characters (`recon/bulk_names.py`). An installation writes this seed into
`build.json`, and the production build uses the same command.

`recon/bulk_convert.py` turns the reference into C++98 with text rules. It
keeps line numbers and does not change third-party sources. Header constants
which are global objects in the original become external declarations, because
the original reads them from memory. Accepted
replacements are stored under `results/bulk/edits/` and applied after the
conversion. Each one must match exactly once. The summary counts those which
no longer do. The resulting tree lives in `state/bulk/tree/`.

Its options add `-msse -mfpmath=387` to the C++ settings of the registered
study. The production build description and the study keep their own options.

## Results

Every object is compared function by function with the match judge, including
weak functions, constructors and destructors. Results are cached by the hashes
of all inputs, options, seed, kit, original, judge and scoring rule.

The function judge leaves a function `unverified` when every byte and every
compared target agrees but a target has no identity it can establish alone:
uninitialised data, anonymous writable data or a local name of several files.
For such a function the unit judge compares the whole object. It pairs the
functions and data objects with the original, checks size, alignment and
section of each uninitialised object and locates each data contribution, and
then compares every function again with the same rules. The function counts
as exact if the unit judge finds it exact against the same original function.
These are the function rows which the measurement of installed source counts.

`results/bulk/functions.csv` has one row for each exact original address.
Landed source is preferred over the reference, and the reference over generated
code. `results/bulk/summary.json` holds the totals. Both are rewritten from
measurements in each pass. `functions_total` and `code_bytes_total` count the
sized functions which the original defines, each address once. Imported
functions have no code in the program and are left out.

These counts are not the verified progress in `README.md`. A row here says
that some object contains a function with the code of the original. The
progress pages count a function only in the object of one file, the file
which emits it in the original where the original settles that, and they
compare each file as a whole after installation. For the same source the two
results differ in both directions:

- The corpus counts functions which the progress pages do not. A header
  function is exact here if any file compiles an equal copy. There it needs
  the copy of the emitting file, which can have no object, lack the function
  or compile it differently. Any other function is exact here in whichever
  object defines it. There the functions which an object defines between the
  local symbols of two files must be one run without a hole which adjoins its
  own symbols. If the object lacks a function inside the run or at the
  adjoining end, none of them is compared. A landed file is compiled here
  with the C++ options of the corpus and there with the option set of its
  build description, so its functions can be exact here and differ there.
  A record with a generated module and a reference source counts the exact
  functions of both. An installation takes one of them.
- The progress pages count functions which the corpus does not. The unit
  judge is asked here only about a function which the function judge leaves
  `unverified`. A function which the function judge finds different, or does
  not find under a name of the original, is not exact here, also where the
  comparison of the whole file proves it.
  `functions_equal_unverified` counts functions which neither judge proves
  although every byte and every relocation target agrees. Most refer to
  uninitialised data which another file defines, which no comparison of this
  object can place.

## One pass

1. Refresh the tree, compile what changed and score the new objects.
2. Restore assertion line numbers. An assertion compiles its line into the
   code. A function which differs only by one constant shift receives a
   `#line` directive.
   Then restore volatile reference counters. A class qualifies if its original
   `addRef` loads, increments and stores the counter in separate instructions.
3. Select jobs by expected bytes. A build job covers all files stopped by the
   same first error. A match job covers up to six close functions of one file.
4. Try each reply on its own files.
5. Combine the improvements and compile every affected file. An edit is
   rejected if an exact function would be lost or a compiling file would fail.
   The compiler carries scratch register choices between functions. A file may
   therefore lose a function which stays at least 80% equal, if the file gains
   more exact bytes than it loses. A failing combination is divided until the
   guilty edits are alone, within 24 attempts.

A target has three attempts for one state of its source and twelve in total.
Rejected replies are kept in `state/bulk/attempts.json` and shown in the next
request. Functions with equal instructions and instances of library templates
are never sent. A request over an open connection ends after five minutes. It
goes to the first entry of its tier which can take it now. Requests to HTTP
entries use the reservations, receipts, cutoffs and limits of the
[worker accounting](workers.md). If every entry of a tier is paused or at its
daily bound, the pass selects no job of that tier, and the jobs of the other
tiers take their places. A request of a tier whose entries become paused or
reach their bound after the selection sends nothing, and the other requests go
on. Every other request without an answer stops the remaining requests of the
pass. A rate limit makes the supervisor wait. If a spending limit or an unknown
charge blocks all requests while work remains, the supervisor stops as
`blocked` and states the reason.

A [command text entry](workers.md#text-requests-through-a-command) receives the
instructions and the text as one request on stdin. Its requests have no key and
no cost. The usage row keeps the status, the UTC day and the reported tokens.
Its limit pauses the entry once per round. Its `parallel` value bounds its open
requests and `daily_requests` the requests started per UTC day. While it is
paused or at its daily bound, no command starts. A pass without answers then
reports `waiting`, and the supervisor waits as long as that lasts.

## Batches

A model with [batch settings](workers.md#batch-requests) receives the requests
of a pass as one message batch. No connection stays open while the service
works, and an interrupted wait loses no answer. The first entry of a tier
decides for the jobs of the tier: with batch settings they go into a batch of
that entry and no later entry takes them. While that entry is paused, the pass
selects no job of the tier. If a spending limit or cutoff of its key refuses the
batch, the supervisor stops as `blocked`. Without batch settings the jobs go
over open connections as described above. A round of a batch holds up to 96
jobs. The jobs left to the pass and the spending limit bound it further:
`run.jobs_per_pass` must be 96 for a full round, and values above 24 are
accepted only while the first model of a tier has batch settings. A round over
open connections still holds at most 24 jobs. If only the first requests fit
under the limit or under the cap of job folders, only those are sent. Jobs whose
models use another endpoint, key, network interface or open connections follow
in rounds of their own.

`state/bulk/batch.json` records the open batch from its reservation until the
last answer was used: the jobs, request ids, receipts and reservations, and
the batch id once it is known. Every request of a batch which the service
created has one usage row with its reported cost. Its job folder under
`state/auto-classes/jobs/` stays unless the service did not charge it. A batch
which was not created leaves no job folder and no usage row. Its requests cost
nothing and consume no attempt, and a later pass sends new ones.

1. The list of batches is read first. If the service does not answer, nothing
   is reserved. Then the record and the job folders are written, and the batch
   is sent. It was not created if its connection never opened, if the service
   refused it with a redirect or an HTTP 4xx status, or if the process ended
   before it was sent.
2. If the reply to the creation is lost, the batch is looked for in the list
   of the service. Batches of equal size created since the day before are
   candidates. The request ids in the results of an ended batch identify it.
   The batch counts as not created if a complete list shows no unexplained
   candidate 15 minutes after the connection was lost.
3. The state is read every 30 seconds for at most 25 hours after sending.
   Network errors do not end the wait. The log shows changes only.
4. The results are stored and charged one by one. Then the corpus is measured
   again, and the answers are tried on it as described above. Functions and
   files which disappeared in the meantime consume an attempt of the state
   they were sent for.

A pause file, the cancel event of the caller or the end of the process leaves
the batch open. The next bulk pass receives it before it sends anything, also
without unused jobs. A supervisor which already reached its function limit does
not start that pass. The service keeps results for 29 days.

Expired and canceled requests and server errors cost nothing and consume no
attempt. A request which the service rejects as invalid consumes one. If it
rejects all of several requests in a batch, the supervisor stops as `blocked`
and states the first rejection, because a fault common to all requests lies
in the settings. A single rejected request does not stop it. It also stops if
the service refuses the list or the creation with a redirect or an HTTP 4xx
status, and 25 hours before the spending cutoff of the key, because the service
can run a batch for 24 hours. Statuses 408, 409 and 429 are waited for. Results
on another host than the configured endpoint are refused and the batch stays
open.

To give up an open batch, stop the supervisor and delete
`state/bulk/batch.json`. Its unanswered requests then count as lost under the
policy of their key.

## Installation

`python3 -m recon auto bulk --apply` measures the corpus and installs it. A
file is installed if it is a translation unit with at least one exact function
or one of its headers. Support headers go to `include/`. Then all mapped files
are built in the ordinary way, and the objects are compared with the measured
ones. The comparison ignores the six random characters of anonymous namespace
names only in an object compiled without a seed.

- A translation unit takes the file name of its original record and keeps its
  first line, the path which its assertions print.
  A record whose generated module has more exact bytes than its reference
  source installs the module in its place.
- An installed file can be unfinished. It then starts with
  `/* RECON: partial 33:1670 */` and its original file record. Every function
  body which is not proven exact has a mark before its opening brace:
  `/* RECON: different 33:18834 */` or `/* RECON: unverified 33:27614 */` with
  its original symbols. `/* RECON: unverified */` alone means that no code of
  the body was compared. A body without a mark is exact in every compared copy.
  Lines `/* RECON: missing 33:66062 ... */` at the end name original functions
  which the file does not define. Compiler-generated functions have no body and
  no mark. The marks state the results of the corpus, so they differ from the
  progress pages as its counts do.
- A second private compilation with debug information gives the source line of
  each function. The marks share existing lines. The objects of the marked files
  must equal the measured ones.
- `results/bulk/installed.json` lists the installed files and their hashes. An
  installed file which was edited since stops the command. Files of an earlier
  installation which are no longer needed are removed. Other files stay.
- The unit judge bounds its work per file. A file above the bound is installed
  but not mapped in `build.json`, because it would stop the joint measurement.
  `unmeasured` in the record names these files with the reason.

The command does not commit. The progress pages follow from
`python3 -m recon progress --measure bf2-linux-ia32`. Supervised passes do not
install. Automatic publication requires committed and pushed source, so commit
an installation before the supervisor resumes with `--apply`.
