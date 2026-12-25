# Bulk comparison of the reference

The bulk corpus compiles every usable reference file at once and keeps each
exact function on its own. It is the first stage of a supervised pass. The
file queues described in [automatic function reconstruction](automatic.md)
run when it has no work left.

`python3 -m recon auto bulk` measures the corpus and prints the summary. It
sends no worker requests.

## Input

`targets/bf2-linux-ia32/bulk.json` lists the source and original file record
of each unit with one of two option sets. The corpus also contains the sources
which a listed source includes, directly or through other files, the files which
other stages landed under `src/`, and one generated console module per original
file with every binding the generator supports. The modules lie under
`console/` in the tree. The original file of a module also holds ordinary
source, which the module does not reproduce, so the reference source of the
same record stays a unit beside it.

Of the includes in a chain of preprocessor alternatives in which a branch
tests that a macro of the option sets is defined, only those of the first such
branch are followed, so the sources of other platforms stay out. Other
conditions are not decided. Another set of these macros renews the tree.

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
   Then give functions the [register place](#register-places) of the
   original: definitions take the order of the original, and marked stubs
   stand in for functions which are missing, unfinished or elsewhere.
3. Select jobs by expected bytes. A build job covers all files stopped by the
   same first error, as described [below](#build-jobs). A match job covers up
   to six close functions of one file.
4. Try each reply on its own files.
5. Combine the improvements and compile every affected file. An edit is
   rejected if an exact function would be lost or a compiling file would fail.
   A change can move the register place of later functions. A file may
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

## Build jobs

A unit which does not compile emits nothing. The bytes it holds back are those
of the original functions which no unit emits and which the layout of the
original binds to its file record or names among the candidate records of a
function between the code of several records. A candidate which has a
compiling unit and no failing one did not emit the function, so the other
candidates share it equally. So a record whose generated module compiles and
whose reference source fails still holds back the functions which no unit
emits. A unit which holds back less than one byte gets no job. The value of a
build job is a quarter of the bytes its units hold back.

Compiler messages start with `file:line:` or `file:line:column:`. Include
traces, warnings and instantiation notes are not errors. Messages and include
traces name a listed source by the file name of its record, as its first line
does. Jobs, requests and the progress rule use its corpus name. The request
groups equal messages in one line with their count and lines, up to 14 per
unit. It shows the file of the first error, one other file with an early
error, and up to two headers with the whole definitions of the macros which
the failing lines or the messages name and of the macros these use, the first
named first.

A reply progresses a unit which still fails when no error is left at or before
the old first error in the order in which the compiler reads the unit. The
compilers print the lines which include a file before the first message in it,
so an error in a header stands at the line which includes the header, and the
main source before that line comes earlier and after it later. A message in
another file which follows no include lines, such as one of a template instance
or one which names an earlier declaration, counts only in the file of the old
first error at or before its place. So does every error if the old first error
itself follows no include lines. Lines of changed files are counted in the new
text. The place moves with the lines which the reply adds or removes above
it. If the reply replaces text which ends on that line, the place moves to the
last line of the new text, so an error anywhere in the rewritten part counts.
If the reply moves the line unchanged, the place moves with it. The line is
known by the shortest run of up to eight lines ending at it which occurs once in
the old text. A reply also does not progress a unit if the unit no longer reads
the file of the old first error, or if it adds a `#line` directive with a file
name. A reply which progresses at least one unit is tried in the gate.

A reply which deletes or excludes code which the compiler would see is rejected
before its units are judged, also when they compile, because a file which does
not compile has no exact function to lose:

- Every function definition of a changed file stays in its file or moves to
  another changed file which a unit of the job reads with the reply. A lambda is
  no definition, and overloads are paired in their order.
- In its file a definition does not move under a new preprocessor condition. If
  every unit compiles and the original has no function of that name, it may, as
  for a function which the dedicated server lacks.
- No line of a body moves under a new condition in the body or into a new
  comment in it, and a body with statements outside its conditions keeps one
  which does more than return a constant.
- No changed file defines the include guard of another file which a unit reads.

A reply which removes or rewrites statements of a body is judged by its errors
and by the gate. So is a change of code outside function bodies.

The stamp of a build target contains the version of this rule, so replies
which an earlier rule judged do not count toward the three attempts of a state.
A target which an earlier rule closed is offered again, once for each version.
The rows of earlier rules count toward the twelve, and the request does not
show them.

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

## Register places

The C++ compiler hands out scratch registers in turn during its peephole pass.
The place of the next search in the register order is one number. It starts at
zero in each file and is never reset between functions. The code of a function
therefore depends on its own source and on the place which the function before
it left. The order is eax, edx, ecx, ebx, esi, edi. The unused end of the table
reads as eax five more times, which gives eleven places. A search which finds
no free register returns to zero.

A place is wrong if the original predecessor is missing, unfinished or
elsewhere in the file, or if a function which the original does not have
stands between them. `recon/bulk_context.py` corrects it in two ways and
prefers the first:

1. Definitions take the order of their original addresses. A definition moves
   with the comment lines directly above it, and only among neighbours which
   have nothing but blank lines and comments between them. A function stays
   where it is if it shares a line with other code, if a directive, an
   assertion or `__LINE__` stands in it, or if its header is not plainly one
   function. Includes, directives, declarations and objects keep their lines.
   So no line number which an assertion prints changes, and static objects
   are initialised in the same order.
2. A stub before a function leaves the place which the function needs. It
   stands only where the definition before it is not the exact original
   predecessor of the next function. Stubs are used only where they make more
   bytes exact than the order alone, and as few as possible.

The step measures each file once and searches in the results:

- A file is compiled eleven times. Each compilation sets one place before
  every definition and reads the place which the definition leaves from a
  second probe function. This gives the exact functions and the place left
  for every definition and every place before it. `state/bulk/context/` keeps
  these results for the text of the file without stubs. They are measured
  again when that text changes, or when a header changes and the object of
  the file with it. The random part of the names of anonymous namespaces,
  which each compilation without a seed draws anew, is no change. Results
  are also measured again when the options, the kit, the judge, the scoring
  rule, or the path or seed under which the file is compiled change.
- The results predict every choice of stubs, and the order of the original by
  moving the results with their definitions. The best choice keeps the exact
  functions which only this file has, then makes the most new bytes exact,
  then takes the fewest stubs. Of two equal choices the order of the original
  is offered.
- The offers of a pass are compiled once together. An offer which makes no
  function exact and removes no stub is dropped. The gate decides about the
  others as for any other edit. An offer without effect and one which the gate
  refused are kept in `state/bulk/attempts.json` and never made again. An
  offer which the gate could not try alone gets no note and comes again. Only
  the notes of the same offer count, so a changed file always gets offers.
  After a refused order the present order with its stubs is the next offer. A
  moved definition can change more than its place, so the results of a file
  are measured again after its order changed.
- A pass measures at most 16 files, which are 176 compilations, and offers at
  most 16, those with the most promising open functions first. A pass which
  finds nothing new to measure or to offer compiles nothing.

A stub is a function which nothing calls:
`static int stub_7(int*) /* RECON: stub 33:123 */ { ... }`. The number of
stores at its start is the place which it leaves, whatever the place before it.
The mark names the original function before the next one, whose effect on
the registers the stub stands for. `/* RECON: stub */` alone means that no
such function of the file is known: the next function comes first in the
original file, the symbol table does not tell to which file the function
before it belongs, or the original file has no other functions than inline
ones and templates. The stub takes the last blank line before the function or
shares its first line, so no line moves. Inline functions and templates are
compiled after the last definition. One stub at the end of the file sets the
place for all of them together. It has a line of its own after the last line,
and the file still ends with a complete line.

A stub is not source of the program and never counts as a match:

- It has no original function. So it has no score, no row in
  `results/bulk/functions.csv` and no part in any total.
- The unit judge reports it as an extra function. A file with a stub is
  therefore never complete, and its installed copy starts with the `partial`
  mark.
- A file with stubs stays in the step. A stub stays as long as the file needs
  it. When the results of the file show the same exact functions with fewer
  stubs, for example because the function which a stub stands for was
  reconstructed, the stub is removed through the gate.
- The open functions of the file stay tasks for the workers. A request which
  shows a stub ends with a note: a stub is a placeholder, and a reply leaves
  it as it is and never writes, copies or moves one.

Files of the C compiler are not treated, because it orders functions by their
calls.

## Console modules

The compiler names an anonymous namespace and the static constructor
`_GLOBAL__I_` of a file after the first global which the file defines. The
generator in `recon/auto_console*.py` writes a module for an original file
whose console classes lie in a namespace named so. `_ANCHORS` in
`recon/auto_console.py` holds the definition of each such global and
`_SOURCES` the reference source with its registrations. A file `Module*.cpp`
without such a global gets a module where its reference source has the same
file name and its namespace carries the path of that source and the six
characters of the original, as described [above](#input). The module takes
the folder of its source and the file name of its record. In the tree it lies
below `console/`.

- The corpus keeps the reference unit of the record beside the module. An
  installation takes the module in its place where the module has more exact
  bytes. The module reproduces no other function, so a global has an entry
  only where that unit is the source of the registrations or the record has
  no unit.
- The methods of the console classes are weak functions. The layout assigns
  most of them to the file between whose functions they lie. A method between
  several candidate files belongs to the candidate whose static constructor
  carries the name of its namespace. The unit judge assigns such a method to
  no record, so where the generator leaves its class out, the missing lines of
  the installed module do not name it.
- A module named by a global defines it first and opens the anonymous
  namespace after it. The reference collects several of these globals in
  `Core/Globals.cpp`. No original file has that name, so it is neither a unit
  of the corpus nor installed, and the module holds the only definition.
- `state/bulk/console.json` keeps the modules. They are generated again when
  the generator, the helpers through which it reads the reference and the
  listing, `recon/bulk_names.py`, the reference, the reference source of a
  record, the original, the judge, whose layout assigns the classes, or the
  indexed disassembly change. Without the indexed disassembly the inventory
  cannot run, so stored modules of the same other inputs stay in use.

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
  A [stub](#register-places) keeps its own mark and gets no other.
  Lines `/* RECON: missing 33:66062 ... */` at the end name original functions
  which the unit judge assigns to the file record and which the file does not
  define. Compiler-generated functions have no body and no mark. The marks
  state the results of the corpus, so they differ from the progress pages as
  its counts do.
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
