# Bulk comparison of the reference

The bulk corpus compiles every usable reference file at once and keeps each
exact function on its own. It is the first stage of a supervised pass. The
file queues described in [automatic function reconstruction](automatic.md)
run when it has no work left.

`python3 -m recon auto bulk` measures the corpus and prints the summary. It
sends no worker requests.

`python3 -m recon auto bulk --plan` prints what the stage would ask, from its
last measurement: the jobs which a pass selects from, every function in one
job, a build job alone in its file, by kind, tier and step, before the bound of
the pass and the listing check; the
same jobs under `entries` by tier, step and entry, with their requests,
functions, bytes, expected exact bytes and expected weighted tokens; under
`heads` the expected exact bytes of the first 100 and 200 of them in the order
in which a pass takes them; under `exploring` how many of them explore and what
they expect; under `round` the first round of a pass: its places, its share of
exploring jobs, its jobs, how many of them explore, their expected exact bytes
and the exploring jobs which the bounds of their cells kept out of it while it
had places; under `percentages` how
many tries of the measured yield state a percentage which counts; the stock by
size and percentage band under `bands`; under
`left_out` the functions and bytes which no job holds, by their first reason:
a library name, the [rule of the judge](#capped-functions), instructions which
agree while only the unit check can prove the data, a name which the original
does not hold, a size which no tier takes, a state whose attempts are used up
and a job below the least value, the build targets whose state used up its
tries with the units and bytes which they hold back, and the units whose capped
functions the cache does not hold; the requests which the stock needs until every state is closed
if no reply changes a percentage, each with the functions whose source it
shows, by kind, tier and step and under `stock` by tier, step and entry; under
`unshown` the functions and bytes which these requests leave out because they
cannot show their source, and the build jobs and the bytes they hold back
whose request cannot show the whole functions of their errors; under `waiting`
the answers which the next pass judges again before it sends anything and the
targets of their functions, which no job holds; and the names
which the judge cannot find, the 30
largest by bytes. It reads the objects and scores of the measurement by the
stamps of the stage. A
unit of a tree or of generated modules which a pass would renew, an object of
other inputs and a score of another rule, original or judge are stale: they
give no rows, and `stale` counts these units. The plan compiles, judges,
generates, sends and writes nothing, also while a supervisor runs: it reads the
capped functions and the [measured yield](#measured-yield) from their caches as
far as these are current, and computes the yield without writing it otherwise.
It excludes `--apply` and `--sessions`.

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
conversion. Each one must match exactly once, also one which the trial of a
reply [placed by another rule](#one-pass). The summary counts those
which no longer do. The resulting tree lives in `state/bulk/tree/`.

Its options add `-msse -mfpmath=387` to the C++ settings of the registered
study. The production build description and the study keep their own options.

## Results

Every object is compared function by function with the match judge, including
weak functions, constructors and destructors. Results are cached by the hashes
of all inputs, options, seed, kit, original, judge and scoring rule.

The function judge leaves a function `unverified` when every byte and every
compared target agrees but a target has no identity it can establish alone:
uninitialised data of the object itself, anonymous writable data or a local name
of several files. Uninitialised program storage named by a symbol which the
object leaves undefined is established by that name under the conditions of
[function matching](match.md). The name does not show which file defines the
storage. An exact verdict of the function judge is final here, so an object which
the original file defines and the candidate leaves out is not reported in this
stage, as for initialised data.
For such a function the unit judge compares the whole object. It pairs the
functions and data objects with the original, checks size, alignment and
section of each uninitialised object and locates each data contribution, and
then compares every function again with the same rules. The function counts
as exact if the unit judge finds it exact against the same original function.
These are the function rows which the measurement of installed source counts.

`results/bulk/functions.csv` has one row for each exact original address.
Its last column `by_string` is empty unless the function is exact only because
the judge identifies `__PRETTY_FUNCTION__.<n>` by the bytes of its string, see
[function matching](match.md). It then holds these strings, separated by spaces.
`functions_exact_by_string` and `code_bytes_exact_by_string` in the summary
count these rows.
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
  uninitialised data of their own object, and the unit judge gives them no
  function row because their object does not hold the whole run between the
  local symbols of two files. A few read a library object which the
  executable's dynamic linker copies and whose name in the original carries no
  version; neither the copy rules nor the name rule establishes it.

## Judge hosts

The rows of an object come from `recon/bulk_rows.py`, which imports only the
standard library and `match`. Local judge processes run it, at most five. Other
Linux machines with Python 3.11 or newer can run it as well; nothing else is
installed there. They are listed in the ignored `recon.local.toml`:

```toml
[judge_hosts]
audit_percent = 3

[[judge_hosts.hosts]]
host = "judge@first.example"
identity_file = "/home/me/.ssh/judge_first"
root = "/home/judge/recon-judge"
workers = 4
```

`workers` is the number of judge workers on the host, 1 to 16. The table is
checked when the configuration is read; without it scoring runs only in the
local processes, as before, and no SSH connection is made.

With hosts, a dispatcher takes the place of the local pool for a pass (or for
one scoring call outside a pass). Each worker has its own SSH connection in the
form of the build host, with keepalive messages, and runs at `nice 10` under
`python3 -I -S -B`, so that no site code of the host runs in it. The
connections stay open while the pass lasts. The local processes and the
workers pull objects from one queue, the biggest first, and local processes
take audits before other objects.

Only the rows of corpus objects go to hosts. Other work in the judge
processes of a pass, the unit judge on the objects of a trial of
[joined sources](#joined-sources) and of [claims](#claims-of-units) and the
judge of the [capped functions](#capped-functions), runs through
`bulk.map_locally` in the local judge processes: with hosts in the local pool
of the dispatcher, without them in the pool of the pass. Those processes hold
the original and its measurement where `bulk_rows.load` puts them. Such work
is not audited and saves no score. A step which finds no judge processes
shared opens its own with `bulk.scoring`; the capped functions then open a
pool of their own from six objects on and judge fewer in the process of the
pass.

`nice` lowers a worker only against processes of its own SSH session. Where
systemd gives every login session its own CPU weight (cgroup v2 with the CPU
controller), each worker weighs as much as any other session, a compile on a
shared build host included: on such a host, `workers` is the share of its
processors which the judge can take from other work.

A worker receives the match package, `bulk_rows.py`, `unit_results.py` and its
own code in the first message and imports them from memory; no code is stored
on the host. It answers with the hash of the match package as `judge_hash()`
computes it, the hashes of `bulk_rows.py`, of `unit_results.py` and of the
worker, the hash of the original it loaded and its Python version. The client
takes rows from a worker only when all five hashes equal its own. Every
message is a frame with a length, a kind and the SHA-256 of its content: JSON
for data, bytes for an object or the original, compressed with zlib. Nothing
is unpickled or evaluated. The worker checks
each object against the hash which its request names before it judges it, and
the answer names that hash again.

`root` is a folder of the account on the host with mode 700; the worker creates
it, and refuses one which another account owns or others can read. The
original is stored below `originals/` under its SHA-256 and is checked against
it whenever a worker loads it; a missing or changed one is sent again. Several
working copies with different judges or originals can use one host at the same
time. The folder keeps the four most recently used originals, at most 512 MiB;
partial uploads and the work folders of ended workers are removed after an
hour. A folder or an unreadable file in the place of an original is moved
aside as `originals/.part-aside-*` and the original is sent again; a file
there goes after an hour, a folder stays for its owner.

A host which cannot be reached, fails, answers anything unexpected or exceeds
its time is dropped for the rest of the run with one line, and the objects it
held are judged elsewhere. Its time is four minutes for the start and, for an
object, ten minutes and ten minutes per million bytes. A local process which
has nothing else to do also judges an object which a host has held for 30
seconds; the first rows are taken and the later ones are compared with them,
also when the call has returned the rows of the host already, so a slow host
does not hold up the end of a run. Such a copy saves nothing itself, and the
end of a pass does not wait for one which still runs. A worker ends when its
connection ends, or after two hours in which it waits for a request or for
bytes.

The client writes `score.json` of an object of a host as the local processes
write theirs, with one more field, `host`: the hash of the worker and of the
client code (`judge_hosts.transport()`). A saved score with another value is
judged again, so a change of the code which carries the rows also renews the
scores which hosts gave. `audit_percent` (0 to 100, default 3) of the objects
which a host judged are judged again here; the stamp of the object decides
which. Besides, in every call of the pass which takes rows of a host, the
smallest of its objects of that call is judged again here before the call
returns. If the rows differ in anything, a line in capitals says so, the host
is dropped, every object it judged in the call is judged again elsewhere and
the saved scores which it gave to earlier calls of the pass are removed. Text
of a host is printed without its control characters. At the end the client
prints how many objects the hosts judged, how many of them were judged again
here and how many late ones were judged here as well.

The stamp of a score holds the hash of `bulk_rows.py` beside the scoring rule,
the original and `judge_hash()`, so a change of either code judges every
object again. With judge hosts configured, the saved results of the context
stage also hold `judge_hosts.transport()`.

The units of a production measurement use the same hosts and the same rules
([parallel judging](progress.md#parallel-judging-of-the-units)). A request
then names the unit, the appended symbols and the runtime provider of the
measurement; a worker receives the bytes of the provider with its first
request which needs them. The answer is the plain result of the unit, JSON
compressed with zlib, and the client checks its form and its object hash
before it takes it. Nothing is saved for a unit, so a host whose result
differs in an audit leaves no score behind; its units of the measurement are
judged again elsewhere. The lines of the dispatcher go to the error stream,
so that the output of `recon progress` stays JSON.

## One pass

1. Refresh the tree, compile what changed and score the new objects.
2. Restore assertion line numbers. An assertion compiles its line into the
   code. A function which differs only by one constant shift receives a
   `#line` directive.
   Then restore volatile reference counters. A class qualifies if its original
   `addRef` loads, increments and stores the counter in separate instructions.
   Then place reference sources which no unit lists into the object of their
   original file record, as [joined sources](#joined-sources), and remove
   [shared causes](#shared-causes): names which the original does not hold
   and which many functions use.
   Then include `<iostream>` where the original file holds the
   [stream object](#stream-objects) and the object of its unit does not.
   Then give functions the [register place](#register-places) of the
   original: definitions take the order of the original, and marked stubs
   stand in for functions which are missing, unfinished or elsewhere.
   Last, settle the holes of the [claims of units](#claims-of-units).
   While the pass can send a request, because requests are left to it, no
   pause holds it and a job of the stock has a tier which sends now, these
   local steps have a box of 120 seconds together and the pass is bounded.
   The pass asks the box before each step: no step starts after it has ended,
   and a bounded pass starts at least one. A step which runs is not cut. The
   lines and the counters also ask the box at their start, and the register
   places at their start and before each place of their measurement, one
   compilation of all its files; the joined sources, the shared causes, the
   stream objects and the claims of units run to their end once they started.
   So a pass can run over the box by the rest of the step which runs when the
   box ends, for the register places by one place of their measurement or by
   the gate of their offers, and by the measurement of the corpus after that
   step if it accepted an edit. Register places which find the box ended stop
   there, and the next pass goes on where they stopped: the places measured so
   far stay in `state/bulk/context/` as done. Within the box the known results
   are offered first and the measurement takes the time left; what it measures
   in that time is offered by the next pass.
   A bounded pass takes the steps in turn. It starts with the step after the
   one which started last in the bounded pass before it, the first after the
   last, and goes on in the order above, round to the step before it. The step
   which started last is named in `state/bulk/local-turn.json`, written as a
   whole before the step starts; a missing or unreadable file, or one which
   names no step, means the first step. So within seven bounded passes every
   step has started, and a step which takes the whole box does not keep the
   others out. A pass which cannot send has no box: it runs the seven steps in
   the order above and then removes the file, so that the next bounded pass
   starts with the first step. A pause holds every step which has not started
   and leaves the file as it is. The order serves the yield, as the sections of
   the steps say, but no step needs an earlier one of the same pass to be
   correct: each reads the corpus, the measurement and the state of the other
   steps as they stand, and the corpus is measured again after a step which
   accepted an edit, before the next one starts. So the steps take their turns
   one by one. The box bounds the work of a pass, never a result: what a step
   accepted stays accepted, and a step which stopped decides nothing. Whether a
   tier sends now is decided by its [entries](#entries): it sends while any of
   them takes a request.
3. Select jobs by their value, the expected exact bytes per million weighted
   tokens of the [measured yield](#measured-yield). A build job covers all
   files stopped by the same first error, as described [below](#build-jobs),
   and goes to the `large` tier. A match job covers functions of one file, one
   tier and one step, at any percentage and size; a function is worth its
   expected exact bytes, its size times the measured chance of a try of its
   class. The `max_code_bytes` bounds of the tiers give the
   tier of a function by its size, and the `batch` of the tier bounds the
   functions of its job: 8 up to 128 bytes, 3 up to 512 and 1 above in
   `recon.toml`. A function which no tier takes is not sent, nor one which
   the [rule of the judge caps](#capped-functions). Every open function of a
   file is offered, in jobs of the batch of its tier, the functions of most
   worth first, and the match jobs of one file go into a pass together. Each
   job gets its [entry](#entries) and its value with that entry. A job whose
   value is below `run.bulk_least_value` (default 0) is not offered. A job
   explores when more than half of its expected bytes lie in functions whose
   own cell, size band and percentage band, has fewer than 30 judged tries with
   a known percentage before the try; its cell is the one of these which holds
   most of them. Such jobs take every fifth place of the order,
   `run.bulk_explore_percent` (default 20) of them, the best job of each cell
   first and then the second best of each, and follow the others once those
   run out. While the other jobs compete for the places of a round, it takes
   at most `run.bulk_explore_percent` of its places for exploring jobs, at
   least one; the places which the other jobs leave free go to the exploring
   jobs beyond that share, in their order. Each exploring job is bounded by
   its cells: a cell lacks the judged tries which it needs to be measured, 30
   less those it has, and a try is one function of a request. The tries of
   the jobs which the pass took, of either kind, and of the answers which wait
   to be judged again are open, each counted as if it will be judged. An
   exploring job is taken only where each of its cells which is not measured
   holds its tries, with the open ones, within what the cell lacks, or has no
   open try: so no cell is asked for more than its measurement needs before
   its replies are in, and a job of more functions than its cell lacks is
   still asked. With `run.bulk_explore_percent` 0 no job explores.
   `run.bulk_floor_percent` is still accepted and has no effect. A function is
   offered by one job only: a function which another unit's job offers
   already leaves the later job, which keeps the share of its value which its
   other functions have, and so does a function whose answer waits to be tried
   again. A build job has its
   file alone. A job of a tier whose entries are all paused or at their daily
   bound leaves its file and its functions to the jobs of the other tiers. So
   does a job of the `session` step which no [session entry](#sessions) of its
   tier takes now.
4. Try each reply on its own files under the
   [rules for replies](#rules-for-replies). A match reply which fails as a whole
   is tried again without the part at fault, at most three more times: without
   the blocks which the rules for replies refuse on their own, without the
   blocks which do not apply, without the blocks of the file which the first
   compiler error names, or without the blocks nearest to a function which
   matched and broke, in the file of that function. Each trial must pass the
   rules and the same judge: no function which matched may break, and the
   functions of the file together must get better. Together they are the sum of
   their sizes, each times its equal share, an exact function counted twice, and
   it must rise by more than half a byte, or a function must become exact which
   no unit had exact. A function which stops being exact in the unit of the
   reply does not break if it is a weak symbol there, another unit keeps it
   exact, and the original emitted it in another record: the installed tree
   counts a weak function only under the record which emitted it there. Such a
   function counts for nothing in the sum. The last trial decides, and its
   blocks are the proposal.
5. Combine the improvements and compile every affected file. An edit is
   rejected if an exact function would be lost or a compiling file would fail.
   A change can move the register place of later functions. A file may
   therefore lose a function which stays at least 80% equal, if the file gains
   more exact bytes than it loses. A failing combination is divided until the
   guilty edits are alone, within 24 attempts. The gate refuses only the loss
   of functions which were exact before the round, so two replies which reach
   one unit could together undo what one of them made exact. Of the proposals
   of a round, those carried most often come first, then those of most value,
   and a proposal goes to the gate only if no proposal which goes before it
   changes a file which the units of its job read, and it changes none which
   theirs read. The others wait. An answer which waits, or which the gate refused only because
   it conflicts with another accepted edit, or with other edits and was not
   tried alone, was not judged on its merits: it writes no row and waits in
   `state/bulk/kept.json`, and the next pass judges it again on the corpus
   which the accepted edits left, before it sends anything and without a new
   request. Its functions are offered by no job meanwhile. An answer waits so
   at most four times; the fifth such verdict is its row. One whose blocks
   overlap an accepted edit waits too: the next pass judges the answer again,
   not its blocks, so a block whose search text the accepted edit replaced does
   not apply there and costs no compilation, and the trial without the blocks
   which do not apply judges the rest, which may still be better. Its refusal
   is its row when that judging fails. The answers which wait are stored
   as soon as the gate has decided, before the first row is written. An answer
   which is stored already, the same request for the same targets, is stored
   once. An answer which waits leaves no [record of its try](#measured-yield)
   either; the pass which accepts or refuses it at last records it once, with
   the request, entry and state of the request.

A block of a reply applies where its search text occurs exactly once in its
file, as the blocks before it in the reply leave the file. A block consists of
whole lines, so three more rules find the place which a reply means, and nothing
else does, no rule which ignores indentation or blanks inside a line and none
for a piece of a line:

- A text which occurs several times applies where exactly one of its
  occurrences begins a line.
- A text which does not occur applies without the line break at its end, if
  its last line is not blank, the replacement ends with the same line, and the
  text without that line break occurs exactly once, at the start of a line
  which goes on with more than blanks. The rest of that line stays. This is
  the block whose last line the reply cut.
- A text which still does not occur applies where it occurs exactly once if
  blanks before the line breaks are ignored, in the text and in the file. A
  request shows such blanks of its file, and a reply rarely repeats them.

Before the rules for replies, the trial and the gate see the blocks, such a
block becomes the replacement of the text which occurs exactly once at its
place, grown by the lines before it, or at the start of the file by those after
it. Accepted edits are stored in that form, so the tree never depends on these
three rules.

A block which applies by none of them rejects the trial with
`edit does not apply: FILE: REASON`, the reason of the first such block of the
file: how often its text occurs in the file as the blocks before it leave it,
that the sources of the tree have no file of this name, or that an empty search
text only creates a file. A further trial of a match reply goes without these blocks. An
empty search text creates a file which the tree does not hold; the rules for
replies refuse a new file which no unit of the job reads.

Replies are kept in `state/bulk/attempts.json`. A build target has two
attempts for one state of its source and twelve in total, and its rejected
replies are shown in the next request. A build request shows the file of its
first error, and its rows keep the step `text`. A match reply leaves a row for each
function of its job, also when it was accepted. The row is judged when the
result of its own function is known: the edit applied, the file compiled and
the object of the try defines the function and scores it. It then
keeps the percentage after the try and the listing difference of the function,
at most 4000 characters. A reply without a replacement, over the output limit,
whose edit did not apply or compile, or which the rules for replies refused
leaves unjudged rows, and so does a try whose object no longer defines the
function, for example because the reply renamed it. Each row of a match reply
keeps its step, and `source` says how its request showed the source of the
function: `body`, `macro`, `class`, `file` or `lines`, as described
[below](#what-a-request-shows).
A job of an open batch which names no step is a text job, and its rows go to
the targets of the names of its functions; a job which names no source leaves
rows without `source`.

A row without a step was written before requests had to show the source of
their functions, and many of those requests did not. Such a match row neither
settles nor uses up a step, so a state whose rows are all of that kind starts
at the `text` step, and it does not lower the value by which jobs are
selected. It still counts toward the twelve rows of its target, and a final one
closes its state. It is judged if its outcome reads `<name> <a>% to <b>%`, and
such a judged row may be shown in a later request. A row without a step whose
outcome says that the reply held no replacement or that its edit did not apply
is never shown, in a match or a build request: an earlier reader of replies
gave that verdict, and the reply was often a guess at text it did not see.

A block belongs to a function if its search text lies in the body of the
function, at any place where it occurs. A text which does not occur is placed
by its first line which occurs once in the file. A function without a placed
block may own each block which could not be placed. The row of a function
comes from the last trial which held all its blocks and scored it, with the
verdict of that trial, and otherwise from the reply as sent: a trial which
failed after blocks were left out says nothing about the reply. In an accepted
reply the row says whether the function got better.

A function with local binding in the original whose name the original gives
to functions of several files, such as `__tcf_0`, has the rows of its own
address. Rows which were left under the name alone are not read for it.

One state of a function, its name and percentage, passes through steps:

1. `text`: the first request. While no row of the step is judged, it is
   repeated with the rejected reply and the request to take a different
   approach, at most three times. A reply which held nothing to compile, cut
   at the output limit of its entry or without a replacement, does not count
   toward the three: the step closes after six such replies. A cut reply is
   not shown to the next request.
2. `informed`: after a judged text row. The request shows the judged try of the
   function, its verdict and its listing difference in place of a new approach.
   The same repeat rule applies.
3. `session`: after a judged informed row, if the tier of the job has
   `sessions`. A [session](#sessions) serves it. Its task shows every judged
   try of the state. A session makes its own tries, so one row of the step
   closes the state.

Then the state is closed until the percentage changes. A later step needs a
judged row with a listing, so a state whose judged rows have an empty listing
closes after its text step: a repeat which shows only the reply and the verdict
on the function is rarely exact. A reply without a replacement or whose edit
did not apply, written by a request which showed the source, counts like any
other unjudged row. A target has at most twelve rows of replies which did not
improve its function, and a final row closes its state.

### What a request shows

A match request asks only about functions whose source text it shows. The
source of a function is found in this order:

1. `body`: its body. The unit file is searched by the qualified name. Without
   a result, a body of the same last name inside the owner of the function in
   the unit file, then in the headers of the include closure. Such a body must
   have parameters if the name has some, and none if it has none, so a default
   constructor never stands for an implicit copy constructor. If such a search
   finds several bodies, the request shows all of them. An operator is found by
   its sign with any spacing, a destructor by `~` and its class.
2. `macro`: a method of a class `ConsoleClassN` which a console macro
   generates. The class stands in the unit file as a class of that name, as
   the macro call which names it, or as the macro call which ends on line N.
   The request shows these lines and the definitions of the macros which they
   use and of the macros which those use. The source is the class or the call
   and each of these definitions which names the method, for a destructor or
   constructor each which defines a class. A class of the unit file which names
   the method itself is its source alone.
3. `class`: a constructor or destructor without a body, which the compiler
   generates from the definition of its class: that definition.
4. `file`: the whole unit file, where it fits the room of the unit file, 40000
   characters, and holds the source: of a static initialisation or exit
   function, a definition of the function which the search for bodies does not
   read, or a macro which defines functions whose names it pastes or takes from
   its parameters.
5. `lines`: excerpts of a larger unit file with each definition of the
   function, from the line of its last name, or the word `operator` with its
   sign, followed by its parameters and a body or initialisers, in C also the
   declarations of old-style parameters, qualified by its owner or inside its
   class or namespace, to the brace which closes its body. Comments and strings
   name nothing. The braces of each branch of a condition count on their own,
   and after `#endif` the count is that of the branch which leaves the most
   blocks open. A definition whose body does not close is no source.

A thunk shows the source of the function which it calls. Any other function
has no source which a request can show.

The test is made on the text of the request as it is sent: each body, the
class or call and the definitions of a macro, the whole file or each whole
definition must stand in the text of its file as whole lines. A function whose
request alone would not show its source is not offered; it stays open and
leaves its file to the other jobs. Where the sources of all functions of a job
do not fit, the function of the lowest value is left out until they do. A
left-out function writes no row. A request which would ask about a function
whose source it does not show is not sent, and it writes no row.

Each file of a request stands under a line `FILE: <path>` which holds the path
alone, followed by the text in a fence. A file which does not fit its room is
shown in excerpts: a line before `FILE:` says so, a line `[lines A-B]` starts
each excerpt, `[lines A-B, cut, the range ends at line C]` one which stops at
the room of its file, and `[...]` stands between two. The unit file has a
room of 40000 characters, and the other files share one of 40000. Each room
takes, in this order:

1. the places of the functions;
2. after a reply to the state of a function which did not compile, the
   declarations of the names of its first error in the unit file and the
   headers it includes: a class with its bases, nearest first, and of a
   member those in these classes first, at most eight;
3. the class of a method with its bases, nearest first;
4. the classes of the types which the source of a function names, and the
   members of these classes and of the class of the method which it names;
5. the functions, enumerations with their enumerators, type names, static and
   external variables and macros outside classes which the source of a
   function names, at most two places of each name.

Comments, strings and the code of function bodies declare nothing. A place
which does not fit what is left of its room is left out, but a class of the
second or third kind keeps its first lines which fit, at least ten. Another
file of at most 14000 characters is shown whole where its places leave room
for all of it. A build request also shows the declarations of the names of its
first error which another header holds, at most eight in two files.

A reply names the file of a block on a line `FILE: <path>`. The path may also
follow a list number, be followed by a note in parentheses, an excerpt label
or a colon, or stand in backticks, asterisks or angle brackets. A line outside
the blocks which starts with `FILE:` in any case and names no path in such a
form ends the blocks of the file before it. A block after such a line could
belong to any file, so the reply is refused as `FILE line not understood`.

Functions with equal instructions and instances of library templates are never
sent. Neither is a function whose object refers to a global or weak name which
the original neither defines nor imports nor copies, because the judge never
finds such a reference equal. Once its object no longer has such names, the
function is offered again in its state. Some names, such as `__dso_handle`,
the original holds only as local symbols. A function which uses them is sent.
The corpus does not count it exact while it uses them, because the function
judge does not find such a name and the corpus asks the unit judge only about
`unverified` functions. The comparison of the installed files proves a
reference to `__dso_handle` with the startup object which defines it, and a
file which defines such a name globally can make it local. The plan counts
these functions apart.

A request over an open connection ends after five minutes, or sooner at the
`time_limit` of its entry. A request to an entry which asks a
[reduced-price service tier](workers.md#reduced-price-service-tier) ends at the
`time_limit` of its entry alone, since that tier answers when it has capacity.
A pass which asks such an entry can therefore wait as long as that time limit
for an answer, and a multiple of it where its requests outnumber its open
connections. A request goes to the entry of its job, else to the next entry of
its tier which can take it now. Requests to HTTP
entries use the reservations, receipts, cutoffs and limits of the
[worker accounting](workers.md). If every entry of a tier is paused or at its
daily bound, the pass selects no job of that tier, and the jobs of the other
tiers take their places, also in its files. A request of a tier whose entries
become paused or reach their bound after the selection sends nothing, and the
other requests go on. Every other request without an answer stops the
remaining requests of its round: the text requests of a pass are one round and
its [sessions](#sessions) another. The pause file starts no further request.
The first text job which would start after it ends the open command requests
of its round without an answer. Open HTTP requests and sessions run to their
end, and their answers are tried and gated. A request to an entry with a
reduced-price tier sends nothing once the pause file is there or the supervisor
stops, also not again after a refusal for capacity, and its wait for that send
ends at once. It then ends without an answer and without cost, and its job
stays for a later pass. Only a send which is open runs to its end. A rate
limit makes the supervisor wait. If a spending limit or an unknown charge
blocks all requests while work remains, the supervisor stops as `blocked` and
states the reason.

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
emits. A unit which holds back less than one byte gets no job. A build job
expects the exact bytes which the measured build tries of its entry gained,
shrunk as described under [measured yield](#measured-yield), at most what its
units hold back, and its value is that per million weighted tokens.

Compiler messages start with `file:line:` or `file:line:column:`. Include
traces, warnings and instantiation notes are not errors. Messages and include
traces name a listed source by the file name of its record, as its first line
does. Jobs, requests and the progress rule use its corpus name. The request
groups equal messages in one line with their count and lines, up to 14 per
unit. It shows the file of the first error, with the whole function which
holds each error line and then the lines around each error line, one other
file with an early error, and up to two headers with the whole definitions of
the macros which the failing lines or the messages name and of the macros these
use, the first named first. A request asks about the functions which hold its
error lines, so where these do not fit the room of their file together, 40000
characters, it is not sent: the job stays open and its bytes count as
`unshown`.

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
which an earlier rule judged do not count toward the two attempts of a state.
No third reply at one state of a build target in the stored history made
progress.
A target which an earlier rule closed is offered again, once for each version.
The rows of earlier rules count toward the twelve, and the request does not
show them.

## Rules for replies

`recon/bulk_rules.py` checks every reply of every route, before and after its
trial. A refusal starts with `rule: ` and names the construct or the function
with its file and line. It is kept and shown like any other rejected reply: a
function whose row comes from a refused trial has an unjudged row, so the next
request of its state shows the refusal. After a refusal before the
compilation, a further trial goes without the blocks which the rules refuse on
their own, as described in [one pass](#one-pass). A refusal after the
compilation names no block and ends the trials of the reply.

Before the compilation, a reply may change only files which a unit of its job
reads: a file of the include closure of one of its units, with the includes of
the reply. The closure is spelled as the tree spells it, so a name in another
case is no file of the unit. Each changed file is read as the preprocessor
reads it: line splices are joined, and comments and literals are left out. The
macros of a changed file are those of every unit which reads it, also units of
other jobs. In the code which the reply adds, these are refused:

- a control character other than tab and line feed, such as a carriage
  return, a form feed or a vertical tab, which can end a line or a directive
  where the rules see none;

- inline assembler in each spelling, `#pragma` other than `#pragma once`,
  `_Pragma`, `__pragma`, `#include_next`, `#import`, `#line` and line markers
  (`# 900 "file"`);
- attributes (`__attribute__` in each spelling, `__declspec`), built-in
  functions (`__builtin_`, `__sync_`, `__atomic_`) and the extensions
  `typeof`, `__typeof`, `__extension__`, `__restrict`, `__label__`,
  `__thread`, `__alignof__`, `__inline__`, `__volatile__`, `__int128` and
  `__try`. `__typeof__`, which the conversion writes for deduced types, is
  allowed;
- statement expressions, token pasting (`##`) and the digraphs `%:`, `<%` and
  `%>`. The digraphs `<:` and `:>` only spell brackets and are allowed;
- any other name which begins with two underscores, unless every compiler
  of the tree knows it alike (`__FILE__`, `__LINE__`, `__FUNCTION__`,
  `__cplusplus` and the like) or the files of the units already use it, such as
  `__cdecl` or `__int64`;
- a macro of the files of the units whose definition holds one of these
  constructs, such as `Py_GCC_ATTRIBUTE`, and a macro which pastes its
  arguments into other tokens, each also through another macro. A macro
  which pastes only names of its own definition, or which removes a comma
  before empty arguments, may be used;
- in `#if`, `#ifdef`, `#ifndef` and `#elif`, names of the compiler and of its
  switches, such as `__GNUC__`, `__EXCEPTIONS`, `__SSE__`, `_MSC_VER` and a
  comparison of `__cplusplus`. `DEDICATED`, the platform names (`_WIN32`,
  `_LINUX`, `__linux__`, `__APPLE__`, `_M_IX86`, `_DEBUG` and the like),
  `defined(__cplusplus)` and the test `DEDICATED && !defined(_MSC_VER)` of the
  converted sources are allowed;
- an include of a computed name, of an absolute path or of a path which leaves
  the tree. A quoted path with `..` is allowed if it names a file of the tree
  from the folder of the including file;
- the mark `/* RECON: ... */` of the stage, unless the lines which the reply
  replaces at that place held the same whole mark;
- a `#define` or `#undef` of a name which a condition of the closure tests, and
  the removal of one. The include guard of a file, `#ifndef X` followed by
  `#define X`, tests no name. A name counts as tested also when a tested macro
  expands to it;
- an include of a file which defines such a name, and the removal of one.

The stubs of the [context step](#register-places) are not replies: its offers
go to the gate without these rules, and so do the edits of the other local
steps. A reply which leaves the stubs of a file
as they are passes them, also where it rewrites the lines around them. A reply
which writes, moves, changes or removes a stub is refused: the stubs of a file,
each with the body which follows it, stay in their order.

Trigraphs are not refused: the compilers run in their GNU modes, which do not
replace them. A line counts as added if its code differs from the line it
replaces, also if only a comment around it changes. A line counts as added as
well when the reply changes the conditions around it, so that it may now be
compiled: when the line leaves a condition, or when a `#define` or `#undef`
comes under another condition. A construct of the lines which the reply
replaces at one place may come back at that place, as it was written with its
arguments, under the same conditions or under further ones. A construct which
the reply removes at one place does not allow one at another.

The include rule sees includes which enter or leave the closure of a unit. An
include which moves within its file, under a new condition, or one which a
file of the closure reaches only through other includes, is not seen.

After the compilation, the objects of each unit which compiled before and after
are compared. Names in anonymous namespaces are compared without the part which
differs between builds, and generated functions are left out.

- A function which the unit did not define before must be a function of the
  original.
- A function of the original which the unit defined must still be defined,
  unless it was a weak copy.
- A function may not shrink to 16 bytes or less if it had more before and has
  more in the original.

A unit of a build job has no object before. Where it compiles after the
trial, its object must not define a function which is neither in the original
nor in its source before the reply, unless the definition is weak. A function
of 16 bytes or less whose body the reply changed is refused if the original
has more. Its changed files are compared as source as well, with the function
list of `recon/bulk_lines.py`:

- A definition of a function of the original must stay and may not be put
  under a new condition. A condition whose text the reply changes counts as
  new. The first branch of a new group counts as not compiled, an `#else`
  branch as compiled. A definition may go if a file of the unit which the reply
  leaves alone defines it, if it was a second copy of the same header, or if
  more overloads stay than the original has.
- A body which the reply empties is a stub: empty statements and blocks,
  discarded parameters, and at most the return of a constant, a name, a member,
  a cast of one of these, a default value or `*this`. It is refused unless the
  function is exact after the trial or has 16 bytes or less in the original. A
  constructor with initialisers is never empty.

No mark exempts a stub: a function which is not finished keeps its code.

The rules of [build jobs](#build-jobs) for deleted and hidden code apply after
these. Both refuse a removed definition of a function of the original, one
under a new condition and an emptied body. Those of build jobs also refuse the
removal of a definition which the original lacks, unless it moves to another
changed file, code moved into a comment or under a condition within a body,
and a definition of the include guard of another file.

The check before the compilation takes a median of about 30 ms for the first
reply to a unit, which reads the files of its include closure, and 10 ms for
later replies. The closure is that of the changed text, so a header which the
reply includes lends its macros as well. The source rules take about 20 ms per
changed file. The object rules take 5 to 180 ms per trial with the reading of
both objects. The original is read once per process in 0.25 s. A compilation
takes seconds.

## Batches

A model with [batch settings](workers.md#batch-requests) receives the requests
of a pass as one message batch. No connection stays open while the service
works, and an interrupted wait loses no answer. The entry of a job decides its
route: an entry with batch settings sends it in a batch, and one batch holds
the jobs of several entries of one endpoint, key, interface and kind, each
request with its own entry. Where the service takes the requests as an uploaded
file, a batch also holds the jobs of one model only. A job without an entry
takes the first entry of its
tier which can take it now. While every entry of a tier is paused or at its
daily bound, the pass selects no job of the tier. If a spending limit or cutoff
of its key refuses the batch before anything is sent, its jobs go on as the
[order of a tier](workers.md#text-requests-through-a-command) says: in the same
pass with entries on another key, else in a later pass, or the pass ends with
the reason of the first refusal and the supervisor stops as `blocked`. Without batch
settings the jobs go over open connections as described above. A round of a
batch holds up to 768
jobs. The jobs left to the pass and the spending limit bound it further:
`run.jobs_per_pass` must be 768 for a full round, and values above 24 are
accepted only while the first model of a tier has batch settings. A round over
open connections still holds at most 192 jobs. If only the first requests fit
under the limit or under the cap of job folders, only those are sent. Jobs whose
models use another endpoint, key, network interface or open connections, or
another model of a service with uploaded files, follow in rounds of their own.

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
   before it was sent. Where the service takes the requests as an uploaded
   file, the file is stored first and the record names it before the batch is
   created from it. No batch exists while the file is stored: a refusal ends
   the round, every other failure of the upload is tried again up to three
   times, and a creation which is tried again uses the file already stored.
2. If the reply to the creation is lost, the batch is looked for in the list
   of the service. Batches of equal size created since the day before are
   candidates. The request ids in the results of an ended batch identify it.
   The batch of an uploaded file is the one which names the file of the
   record, and no batch exists while the record names no file.
   The batch counts as not created if a complete list shows no unexplained
   candidate 15 minutes after the connection was lost.
3. The state is read every 30 seconds for at most 25 hours after sending.
   Network errors do not end the wait. The log shows changes only.
4. The results are stored and charged one by one. Then the corpus is measured
   again, and the answers are tried on it as described above. Functions and
   files which disappeared in the meantime consume an attempt of the state
   they were sent for. Results in files are read until every request of a
   completed batch has its line. A download which ends early is repeated and
   keeps the answers which arrived.

A pause file, the cancel event of the caller or the end of the process leaves
the batch open. The next bulk pass receives it before it sends anything, also
without unused jobs. A supervisor which already reached its function limit does
not start that pass. A service of the `messages` protocol keeps results for 29
days.

Expired and canceled requests and server errors cost nothing and consume no
attempt. A batch of an uploaded file which the service ends before every
request ran charges its answers only: the requests without a result cost
nothing and consume no attempt. A batch which fails the check of the service
ran no request and leaves no usage row and no job folder, and the supervisor
stops as `blocked` with the reason of the service. A request which the service
rejects as invalid consumes one. If it
rejects all of several requests in a batch, the supervisor stops as `blocked`
and states the first rejection, because a fault common to all requests lies
in the settings. A single rejected request does not stop it. It also stops if
the service refuses the list or the creation with a redirect or an HTTP 4xx
status, and 25 hours before the spending cutoff of the key, because the service
can run a batch for 24 hours. Statuses 408, 409 and 429 are waited for. Results
on another host than the configured endpoint are refused and the batch stays
open. The files of results of an uploaded batch are read from the configured
endpoint only.

To give up an open batch, stop the supervisor and delete
`state/bulk/batch.json`. Its unanswered requests then count as lost under the
policy of their key.

## Joined sources

Some reference sources hold the code of an original file record although no
unit lists them. After the assertion lines and the counters a pass looks at
each source which no unit lists and no file of the tree includes
(`recon/bulk_join.py`). In the order of a pass it comes before the shared
causes, the stream objects, the register places and the claims of units,
which work on the units and functions it adds; a bounded pass takes the steps
in turn, see [One pass](#one-pass), and those steps then find them in a later
pass.
Each one compiles alone once for its key: its reference text, its edits, the
rules of the conversion and the settings and kit of its compiler. The headers of
the tree are not part of the key. An edit of a header therefore costs no
compilation here, and a source which fails alone because of a header keeps that
state until its key changes. A pass compiles at most 400 of these sources,
about two minutes and a quarter with two compile workers, so that a new
checkout fills the census over several passes. While sources wait, a pass tries
no candidate.

The functions of the object are looked up in the original by name and their
file record read from the layout. Weak functions and local names with a number
tell nothing. A global name also names the record whose static initialisation
function carries it: the compiler names that function after the first global
definition of the file. A source is certain for a record if every function
which the layout attributes lies in that record and every function between two
records lists it among its candidates. Only certain sources are candidates. A
source whose functions lie in several records is spread. One whose functions
lie only in gaps beside one record adjoins it, which the addresses do not tell
from a source split around that record. A record with a console module or a
landed file takes no source. The kind follows from the record:

- A: the record has a reference unit. Its main source includes the candidate by one line
  `/* RECON: second source of this file record */ #include "<source>"` before
  or after its text, on the side where the original holds all of the
  candidate's functions. A candidate whose functions lie between those of the
  main source or on both sides gets no place. The static initialisation
  function of the record must agree: it carries the first global name of the
  file, and without functions of the main source in the record it alone tells
  the place.
- B: the record has no unit and the candidate carries its file name. The
  candidate becomes the unit of the record.
- C: the record has no unit and several candidates or one of another name. A
  generated main source with the record's name in the folder of the candidate
  holds only the include lines, in address order. A further candidate must lie
  before or after the functions of the sources there.

An installation takes kinds A and B. A generated main source of kind C is
compiled and measured in the corpus, but its unit is not installed while
`INSTALL_GENERATED` in `recon/bulk_join.py` is off, as it is.

A joined source starts with the same `#line` directive as its main source, so
assertions print the path of the record. Its text and that of the main source
stay editable as before; the generated lines are not part of either.

Each candidate passes a gate of its own. It must be the candidate which the
census gives for its source, with the same record, kind and place. The unit
judge accepts a global function between the local symbols of two files only if
the functions which the object defines in that gap form one run, which on a
side of the record reaches its local symbols. A candidate whose functions
would not form such a run together with those of the record's present object
is refused before any compilation. So is a candidate which defines the function
of a written [placeholder](#claims-of-units): its unit and the placeholder's
would both define that name. Then follow one compilation of the record's
unit, scoring, and the unit judge on the object before and after. The candidate
stays only if the record's unit compiles, no compiling file fails, no affected
unit loses a function which it reproduced exactly, also where another unit
keeps that function exact, the unit judge loses no exact function and finds no
function of the candidate misplaced, and both the corpus and the unit judge
gain exact bytes. A source whose name or generated main equals a file of the
reference or differs from one only in case is refused.

Kept placements are recorded in `results/bulk/joined.json`, from which the tree
is rebuilt. A record which later gets a console module, a unit of another kind
or a listed source is left out of the tree, and the next pass removes it from
the record. A refusal is final for the text of the candidate and of the main
source and for the sources joined to the record before. A pass tries at most
twelve candidates of distinct records, the largest first. The census and the
objects of the sources alone are kept in `state/bulk/join/`. The request
planner and the restoration of assertion lines read the main text of a unit
only.

## Shared causes

The judge counts a relocation as equal only if the original holds the name of
its target. A function which refers to a global or weak name that the original
does not hold can never be exact, whatever its instructions are. The local
step `recon/bulk_shared.py` removes such causes without a request. It runs
after the joined sources, so that it reads their objects, and before the
register places, which cannot make a function exact while it uses such a name.

It reads the cached objects of the measurement, the symbol table of the
original and the corpus text. The census lists for each function which is not
exact the global and weak names its relocations use and the original lacks,
by the rule of the judge: the original holds a name which it defines global or
weak, calls through its linkage table or copies. The pass log gives the number
of these names and the functions and bytes which use one. Names which the
original holds only as local symbols, such as `__dso_handle`, are a class of
their own. No edit of a using function reaches them, and the step makes no
candidate from them.

A written destructor stores the virtual table of its class, and the derived
destructors which the compiler expands in place keep that store. A class is a
candidate if a function uses its virtual table or one of its destructors, the
original holds neither the table nor any of the three destructors, and the
files which the reference units of those functions include hold exactly one
written destructor of the class: `~X() {}` in its class body, with or without
`virtual` or `inline`, with only space or comments between the braces. A
declaration, a body with a statement and a definition outside the class body
are written destructors which the step does not remove. A class is named by
its namespaces and enclosing classes; a class of the same name elsewhere is
another class. Templates, classes in function bodies and in anonymous
namespaces are left out. The edit removes the destructor and keeps every line
break. Candidates without `virtual` come first, then the virtual ones, each
group by the bytes of the functions which use the names, largest first.
Removing one destructor can make derived destructors store the table of the
next written destructor on their chain. The census of the next pass finds it.

The original's code can dictate a rename. A place is a relocation of a
function which is not exact to a name the original lacks. It lies beside the
original if every plain byte of the function, from its start to the end of the
instruction which holds the place, is the byte of the original function at the
same offset. There the original refers to the global or weak names at the
address which the judge computes for the field. If every place beside the
original names the same single name, and these places lie in two functions or
are more than half of all places of the name, the original dictates it. One
instruction alone is no evidence: a store can sit at the offset of another
store of the original when the code before it differs. Places which do not lie
beside the original count for nothing. Names in anonymous namespaces, special
names, templates, constructors, destructors, operators and names of the
standard library are left out. The places cost one disassembly of each function
which uses such a name. Two forms are mechanical:

- The same scope. Both names have the same scope and parameters, and only the
  identifier differs. The identifier is replaced in the code of every corpus
  file which writes it; comments and literals keep it. A file which writes the
  new identifier already leaves the rename without a candidate.
- A static member. A variable at namespace scope becomes a static data member
  of a class in the same namespace which the corpus defines exactly once and
  which declares the member with the type of the variable. Its external
  declarations go, its definition defines the member, and every use names the
  member. The edit adds no declaration, so a class which does not declare the
  member gives no candidate. Neither is there one if a file which uses the name
  does not include the class, if a use comes before the class in its own file,
  follows `.` or `->` or stands in a class body, if a declaration lies in
  another namespace or has another type, or if the variable has a definition
  while the corpus writes the member already.

Neither form has a candidate if a directive writes the old name or a
conditional group other than the include guard holds a use of it. The trials
compile one branch of each group, so a change in another branch would not be
judged. Every change holds whole lines which occur once and keeps the line
count of its file. A rename is one proposal over all files which it changes,
because each file which keeps the old name of a changed declaration breaks. A
file which no longer compiles, for example where a local variable has the old
name, makes the gate refuse the rename. The pass log names each dictated rename of a
mechanical form which has no candidate, with the reason. Renames follow the
destructors, by the bytes of the functions which use the old name, largest
first.

Each candidate goes to the gate alone with `strict`, so that every kept edit
has its own measured gain. The strict gate excuses no side effect: a function
which is exact in a unit must stay exact in that unit, also where another unit
holds an exact copy, and no unit which compiled may fail. It tries each
proposal alone, after those it kept before, and keeps it only if it gains. The
exact bytes rise, or they stay and the summed match of the functions which the
affected units emitted before, each function's size times its equal share,
rises by more than half a byte, as a worker's reply is judged. A function which
a unit no longer emits counts as nothing there. One which it emits only after
the edit adds nothing, so that a rename of a definition gains nothing by
itself. An edit which loses nothing and gains nothing is rejected for that
reason. Kept edits are recorded under `results/bulk/edits/` like the edits of
workers. The pass log names the functions of the original which no unit emits
any more after a kept edit. They are no loss by this rule, which protects exact
functions, but they show a class whose remaining declarations differ from the
original, for example a derived destructor which the original keeps virtual.

A trial compiles every reference unit which includes a changed file. A
candidate which reaches more than 8 units is first compiled for the units
whose functions use its names. Only if that shows a gain and no loss does it go
to the gate. Strict trials use again the objects in the gate's area which have
identical inputs, so the gate compiles only the other units. One pass compiles
at most 400 units for the step: a unit took 0.8 seconds of two compile workers
and 2 seconds of the judge. The first candidate of a pass is tried whatever
its size, and the others wait for the next pass. So do candidates whose units
an accepted edit of the same pass changed, because the measurement does not
hold that edit yet. The other candidates are judged against the objects and
scores of the edits accepted before them, which the step takes from the gate's
area without compiling. The measurement after an accepted edit compiles its
units once more in the corpus. A candidate which changes a file which a unit of
another origin reads, a generated console module or a landed file, is not
tried, because the gate compiles reference units only.

A candidate is tried once for each text of its files: its stamp covers the
texts of the files it changes, the class or the two names, and the edit. A
refusal is noted as final in `state/bulk/attempts.json` with its reason, for a
loss the number of lost functions and the first of them. A later pass compiles
the candidate again only after the text of one of its files changed.

## Stream objects

A file which includes `<iostream>` defines a local object `std::__ioinit`. The
compiler constructs it in the static initialisation of the file, destroys it in
a function `__tcf_N` and calls the initialisation from `_GLOBAL__I_`, which is
named after the first global of the file. The original holds one local
`_ZSt8__ioinit` for each such file. `recon/bulk_iostream.py` adds the include
to the source of a compiling reference unit whose original file record holds
that object while the object of the unit holds none and the source has no
include of `<iostream>`.

- The include takes a free line between the code before and after its place:
  a blank line outside comments, literals and continued lines. So no line
  moves. Where no such line stands, the include takes a line of its own and a
  `#line` directive after it gives the next line its number again. At the end
  of a file the include comes before the empty row after the final line
  break, so the file keeps that line break.
- The place decides where the stream object stands among the static objects
  of the file, and so the order of their initialisation and the numbers of
  their `__tcf_N` functions. The places are tried in this order: before the
  first include, after the include of the header with the name of the source
  or of its record, before the first other include, and after the last
  include. An include within a condition moves the place before the condition
  or after its end. An include within braces, such as that of an inline file
  inside a namespace, gives no place: the standard header cannot stand there.
  Places with no code between them are one place and are tried once.
- A pass takes at most 32 units. Those whose original file has the most bytes
  of `__tcf_N` and `_GLOBAL__I_` functions which no unit reproduces, per byte
  of their object, come first, because the time of a trial grows with the
  objects which it judges. A unit of a record which an installation takes from
  its generated module comes last: its gain counts in the corpus only. Each
  unit is compiled at its next place, the units of the pass together in one
  trial. A place which makes no function of the unit exact, loses an exact
  function of the unit or breaks the unit is noted, and the next place follows
  in the next trial of the same pass. A loss which the gate would excuse as a
  side effect also closes the place: the original compiles that function as
  it is, so the place is not the original one. The places which make
  functions exact then go to the gate together.
- A place without effect and one which the gate refused are kept in
  `state/bulk/attempts.json` and never made again for the same text. A place
  which the gate could not try alone gets no note and comes again. A note
  holds the text of the source after the insertion, so a changed source gets
  its places again, while a change of an included header, of the judge or of
  the compiler opens none. A target takes at most 12 notes, four times the
  attempts of the planner. Once it has them, a changed source gets no place.
- Once no unit has a place left, a header is the last place: one which at
  least three of the units without a place include, which at most 32 units
  read in all, which no reference unit of a file without the stream object,
  whether it compiles or not, and no generated module includes, and which the
  trial can overlay, so not `Platform/X87Compat.h`, which the tree takes from
  `src/`. A unit which fails now would get the stream object once it compiles.
  The include in the header reaches every unit which reads it, and the gate
  decides about all of them.
  The header which most of these units include is offered. Once it was tried
  in vain no other header comes, since the units which it reaches gained
  nothing at their own places either. A header takes the include before its
  first include, or at the start of the body within its include guard.

The static initialisation registers the destructor with `__cxa_atexit` and
`__dso_handle`, which the original holds only as a local symbol, so the corpus
does not count it exact, as described [above](#one-pass) for such names. The
`_GLOBAL__I_` function is exact only where the first global of the unit has
the name of the first global of the original file.

In the order of a pass the step comes after the joined sources and the shared
causes and before the register places and the claims of units. A bounded pass
takes the steps in turn, see [One pass](#one-pass), so what follows holds
there over passes:

- It reads the object of the unit, into which a record compiles its joined
  sources. A joined source which includes the header brings the stream object,
  and the unit needs no include. Otherwise the step judges the object of the
  whole record. A joined source with static objects of its own moves the
  numbers of the `__tcf_N` functions, so an include placed earlier for the
  main text alone could make the join lose them. The include goes into the
  main text without its generated lines (kind A) or into the source which is
  the unit (kind B). A generated main source (kind C) has no text of its own,
  since the tree writes it anew from its record, and takes none.
- The shared causes change headers, the header which this step offers last
  among them. After them that header is tried with its text of the pass, and
  a change of theirs does not open its note again.
- The include adds the static initialisation of the file and the destruction
  of the stream object. The compiler compiles them after the last definition,
  where the stub at the end of a file sets the register place. So the register
  places measure the file with the include, in the same pass. Their results
  belong to the text of the file, and an include after them would make them
  measure it again in the next pass. The other way round, a file which they or
  the claims of units change gets its places again, but the register places
  offer at most 16 files in a pass.
- The claims of units leave holes which the compiler makes, such as `__tcf_N`
  and `_GLOBAL__I_`, as work. The include can close them before the claims are
  tried.
- The steps after it read the include as any other line of the text, since it
  moves no line: the placeholders of the claims of units still stand at the
  end of the main text, and the stub at the end of a file stays last.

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
  shows a stub ends with a note: a stub is a stand-in, and a reply leaves
  it as it is and never writes, copies or moves one. The
  [rules for replies](#rules-for-replies) refuse a reply which writes, moves,
  changes or removes a stub before it is tried, because a mark before a real
  body would keep the body from its own mark.

Files of the C compiler are not treated, because it orders functions by their
calls.

## Claims of units

The unit judge gives a global function of an object to its file record where
the layout of the original does: in the certain extent of the record, or in a
claim on a gap between the certain extents of records. A claim counts as one
run only: from the first entry of the gap where the record stands before the
gap (`after`), up to its last entry where the record stands after it
(`before`), or contiguous within it (`inside`). An entry of the run which the
object does not define is a hole. One hole makes the judge report every
function of the unit in that gap as misplaced, the exact ones too.
`recon/bulk_place.py` settles holes without a worker. It is the last local
step in the order of a pass, because a claim is tried only with an exact
function behind it, which the steps before can give, and because its trials
compile the most.

A hole is settled only by a global definition of its exact name:

1. A signature repair, where the unit defines the same function under a
   signature which the original lacks and exactly one original function of
   that name is free. Const is added or removed, and parameter types are
   replaced position by position where the counts agree and each parameter is
   a type, a name and a default. Only the types are written anew: the names,
   the defaults and the lines of the parameter list stay as they are. The
   declaration and the definition change together. A const which begins a line
   is removed without the line break before it. A repair is refused for a
   virtual or static function, a function which a base class declares, a unit
   without editable source which calls it, a calling unit which does not read
   the declaration, and a choice among several free names. Calls which the
   new signature does not take are found by the compilation.
2. A placeholder: a definition of the exact name with an empty body, on one
   line at the end of the main text of the unit, inside its namespaces, before
   the stub at the end of the file if there is one. An empty main text, such
   as that of a generated main source of joined sources, takes none. A
   function which the reference declares takes the declared return type. A
   member which the reference lacks is declared on the line of the closing
   brace of its class:
   `/* RECON: placeholder declaration */ public: void name(types) const; };`,
   with the parameter types and const of the original name. No such
   declaration is added where a direct or indirect base class has a function
   of the name, which it would hide. A free function is declared by its
   definition. One definition gives both constructors or all destructors. A
   function of C takes the parameters of its declaration, each with a name.
   The compilers accept a missing return.
3. Other holes are counted with their bytes and left to other work: a
   function which any `.cpp` or `.c` file of the reference defines (in another
   unit it needs a move, in a source which no unit lists the join step or a
   build job; a source which the join step placed is one of the unit of its
   record), also under a condition which the option sets exclude; one which
   the unit has inline; a hole of a class or namespace in which the unit
   defines a function under a name the original lacks, because the unit can
   hold its code under that name and a rename gives it back; names of the
   compiler, templates, operators and anonymous namespaces; and claims on
   objects. An operator is left out because none of those in failing claims is
   declared by the reference, and an added operator changes which assignment
   or conversion other code takes.

A fill keeps the lines of the source it fills as they are. It changes text
within a line, and only placeholders add lines, at the end of the main text.
Fills whose edits overlap, or which would remove or add a line break
elsewhere, are not tried, so no line which an assertion prints moves.

The definitions of the reference are indexed by the name in front of their
parameter list, with the name before it, a constructor without its
initializers. A member is looked up with the name of its class. A function of
a scope which the original does not show to be a class, by a virtual table,
type information, a constructor, a destructor or a const function, is also
looked up without one, as a definition inside the block of its namespace has
none. The index is kept in `state/bulk/place/reference.json`.

A definition carries `/* RECON: placeholder */` before its body exactly while
its body is the one which the step wrote and the judge has not proven its
function exact. A placeholder is the written line or, where a reply changed
its head, the one line of its file which defines the same function with the
written body. Every pass repairs the marks; a mark is a comment, so the repair
changes no object, and the proposals of the pass build on the repaired texts.
`results/bulk/placeholders.json` names the written placeholders: unit, file,
original names and the hash of the line. It is written before the edit, so an
interruption leaves no placeholder which the record does not know.

The guards of a claim:

- A claim whose run holds a function which another unit defines is not tried.
- With all planned fills of the pass, no entry of a gap may be claimed by two
  units and no two runs may overlap. Of two fills of one hole neither is tried.
- A claim with more holes than functions of its own in its run is filled only
  where at least half of the holes have a sibling among the functions of the
  unit: a function of the same class, or of the same namespace whose name holds
  the file name. Many holes beside few functions of the unit point at one
  function of the reference in the wrong file. In the census of the 127
  failing function claims, 115 of reference units, the claims beyond one hole
  per function had a sibling for 2 of 30 holes on the `after` side, for 2 of
  26 `inside` and for 181 of 204 on the `before` side. The bound is the same for
  every side: the holes of an `inside` claim lie between functions of the unit,
  those of an `after` or `before` claim also between one of them and the
  certain extent of the record, and a lone function at the far end is the same
  doubt in both. The siblings tell the sides apart. Of the 20 claims whose
  holes the step can fill, none has more than one hole for two functions, so
  the bound refuses none of them. The 6 claims beyond it also hold holes of
  other work.

The gate takes one claim at a time with all its fills, over the changes kept
before it in the pass:

- In the corpus no function exact before is lost in any compiled unit, judged
  per unit, and no unit which compiled fails.
- The unit judge on the object before and after: the claim is valid, it
  counts more functions exact, and it loses none.
- The object defines every hole as a global function and no global function
  which the original lacks and which it did not define before. Names of
  anonymous namespaces, which each compilation without a seed draws anew,
  do not count.
- A claim without an exact function behind it waits.

A change of a header compiles every unit which reads it. Such a proposal over
more than 8 units is first tried on its own unit, a proposal over more than
120 units is not tried, and the trials of one pass compile at most 300 units.
A proposal over 18 units took 41 seconds. The unit judge takes up to 44
seconds on an object with 1486 functions and more than 300 seconds on one with
6774, so a unit with more than 2000 functions is not judged. Results of the
unit judge are kept by object and record in `state/bulk/place/judged.json`,
for the measured objects and those of the last pass. A refusal is noted in
`state/bulk/attempts.json` with the texts which the compiled units read, the
holes and the changes, and is final for them. An error of the build host ends
the pass and is not noted, so it uses no attempt. A pass without a trial
starts no scoring process, and a pass on an unchanged corpus compiles
nothing. Signature repairs outside of failing claims use the same code after
the claims and are kept with more exact bytes in the corpus or the unit judge
and no loss in either.

A placeholder is not source of the program:

- An installation keeps both marks and adds no mark to a placeholder, and the
  missing functions of the unit judge do not name its function.
- A request which shows a placeholder ends with a note: its body is not
  written yet, it is not copied or relied on, and a reply whose task is that
  function replaces the whole definition with its mark. The declaration keeps
  its mark; its return type may be corrected.
- The corpus scores the function of a placeholder like any other, so it is
  emitted and, above 80 percent, near in `results/bulk/summary.json`. The
  joint measurement of installed source rates a defined function which is not
  exact as near.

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
- Of the 15 original files with a module, two have their own functions which
  use `std::ostringstream` outside the console classes, and most of their
  console getters call the destructors of the string streams (535 of 584 and
  175 of 191). The getters of the other 13 inline them. A module of record
  33:7456 compiled without such a function inlines them too, and with it calls
  them as the original does. Why the compiler does so is not traced.
  `_STREAM_USERS` in `recon/auto_console.py` names these functions by
  reference source: their names in the original, their declarations, the
  enumerations they use and the standard headers they need. The module takes
  their definitions from the reference source, converted to C++98 like the
  reference units, and defines them after its lifecycle methods, as the
  original file does. It does so only where the original defines every one of
  them and the reference defines each once without preprocessor lines.
  Accepted edits of the reference unit do not reach the module.
- `state/bulk/console.json` keeps the modules. They are generated again when
  the generator, the helpers through which it reads and converts the reference
  and reads the listing, `recon/bulk_names.py`, the reference, the reference
  source of a record, the original, the judge, whose layout assigns the
  classes, or the indexed disassembly change. Without the indexed disassembly
  the inventory cannot run, so stored modules of the same other inputs stay in
  use.

## Sessions

A job whose `step` is `session` is served by an agent session instead of a
text reply. A tier names its [session entries](workers.md#session-entries)
under `sessions`. `models` keeps the text entries, and a text reply never goes
to a command entry. The sessions of a pass have a round of their own beside
its text requests, so that neither kind waits for the other, and a session job
never decides the route of the text requests. Over open connections both run at
the same time; with a batch the sessions run while the batch waits at the
service, and the pass names why a session got no answer. An entry takes sessions
up to its `parallel` bound within the requests its day has left, none while it
is paused and none which the caller of the pass has not approved. The planner
chooses the session entry of a job among those of its tier as it chooses text
[entries](#entries), and the job claims that entry first. The supervisor
approves the session entries of the tiers with their text entries, as described
in [workers](workers.md#text-requests-through-a-command). A session job takes a
place of an entry when it is selected, and its session runs on that entry. If
another job holds its file or its functions, the place goes to a waiting session
job whose file and functions are free. A session job which no entry of its tier
takes now leaves its file and its functions to the other jobs, and its state
waits: it is neither closed nor charged an attempt. If only such jobs have work,
the pass reports `waiting` as for a paused tier. A session round holds at most
192 jobs, and the jobs of both rounds together at most the jobs left to the pass.

`recon/bulk_agent.py` gives each session a folder outside the checkout. By
default it lies in the system's temporary folder; `folder` in the `[sessions]`
table of the local file sets an absolute path elsewhere. The table belongs in
the local file only, and a table with another key, a relative path or a path
inside the checkout stops the settings from loading. The folder holds:

- `TASK.md` with the instructions of the stage, the folder rules and the
  request of the job for its step, as a text request would carry it: the files
  and listings within the bounds of a request, every judged try of the state
  and the note on stubs where the files show one.
- `work/` with writable complete copies of the files which the text shows.
- `packet/` with read-only copies of the other files of the include closure, as
  `packet/src/...` and `packet/include/...`.
- `./try.sh`, which asks the stage to judge the present `work/`.

A try is judged like a text reply: the changed copies become replacement
blocks, the [rules for replies](#rules-for-replies) apply, and the judge tries
them on their units. The result lists the verdict and, per function, the
percentage before and now with the remaining listing difference, or the
compiler's messages. `./try.sh` takes the next number with `mkdir`, so calls at
the same time share one try. It waits up to 100 seconds and then asks to be
called again, which picks up the same try. A tier sets `tries`, 1 through 100,
default 8, and `try_seconds`, the bound of one compilation, default 300; the
connection to the build host adds a minute. A try whose compilation exceeds
the bound fails. A lost build host ends the round at once: the open sessions
end, and no request or session starts. With
[several hosts](remote.md#several-hosts) a host lost during a pass passes its
requests to the others, and the round ends so only when no host answers. The answers which the round holds then,
the accepted tries of the sessions among them, are kept in
`state/bulk/kept.json` without a row. The next pass tries and gates them before
it runs a local step or sends anything, then goes on with the corpus they leave,
and a kept answer whose rows exist already is not tried again. While the build
host stays lost, they stay kept.

The best accepted try, by the total of the judge, becomes replacement blocks
which reach the round like a text reply. A block searches text which occurs once
in the file and grows into unchanged lines until it does, up to the whole file.
The line end after the last line stays as the corpus has it. A last line
without a line end cannot be searched by a block, so a try which changes it is
refused with that reason. Lines `NEED: ...` in `answer.md` ask for changes
outside `work/`. They are kept in the record and placed before the blocks. A
session without an accepted try consumes an attempt with the outcome of its last
try: the judge's percentages of the functions if it measured them, as for a text
reply, and otherwise the judge's reason after `no try was better than the
corpus: `. A session which fails or reaches its time without asking for a try,
for example while the service is overloaded, consumes no attempt, like a text
request without an answer. The rows of a session belong to the `session` step,
the last one. A session makes its own tries, so any row of it closes the state,
judged or not.

The folder is inspected before and after every try and at the end. Only regular
files below `work/` and `answer.md` are taken. A changed or removed `TASK.md`,
`try.sh` or packet file, a new file or directory elsewhere, a link, a file with
other links, a forged or changed result, tries out of order, a file above 4 MiB
or an `answer.md` above 64 KiB ends the session at once as `refused`. Nothing
of it reaches the corpus, and the outcome of its attempt names the breach.

Four directories are no breach while they are empty and lie at the top of the
folder: `.agents`, `.aws`, `.codex` and `.git`. The sandbox of a worker client
puts them there while a command runs. With an entry inside, or anywhere deeper,
they are directories elsewhere.

A session is one request of its entry for `parallel` and `daily_requests`. Its
record under `state/auto-classes/jobs/bulk-HEX/` has the kind `session` and
keeps the client output in `log.txt`, with turns, usage per model, the cost
figure which the client reports, permission denials, seconds and tries. A
refusal or a wait of the service is read from the structured fields of the
client's events. It ends the session at once as `limited` and pauses the entry,
also when the session then breaks the rules of its folder. A try which the
client asked for is still judged, and an accepted try reaches the round; without
one the session consumes no attempt. A cancelled round ends the session as
`interrupted`, also without an attempt; its accepted try still reaches the
round, unless the coordinator stops. A session whose entry is paused when it
would start sends nothing and leaves no row. The folder is removed before the
record is settled. Each pass with work or waiting jobs settles the records of
interrupted sessions and removes every left folder whose record is settled. A
folder whose paths the system cannot read, for example because they are too
long, breaks the rules; a folder which cannot be removed is named in the log and
left.

`python3 -m recon auto bulk --sessions TIER COUNT` serves the next `COUNT` jobs
of a tier by sessions in one round, whatever their step, through the gate as
above, and prints per session the functions with their percentages before and
after, tries, turns, seconds, tokens and cost figure. It excludes `--plan` and
`--apply`.
`python3 -m recon.bulk_probe ENTRY` runs the
client of an entry in probe folders and prints for each forbidden action whether
the client allowed it: reading a file outside the folder, a shell command other
than `./try.sh`, chained commands, a redirection of `./try.sh` into a file
outside, a command substitution in its arguments, `git`, writing outside
`work/`, writing `TASK.md` or a packet file, and changing `try.sh` and running
it. `--probe NAME` runs one of them, and `--root` names the checkout. It exits
with 1 if the client allowed one. Each probe is a request of the entry, recorded
with the kind `session` and counted for `parallel` and `daily_requests`. No
probe is sent while the entry is paused or at its daily bound. It holds
`state/run.lock`, so it runs while no other stage runs.

## Measured yield

`recon/bulk_yield.py` estimates from the stored history what a request returns:
the chance that a try makes its function exact, and what a request costs. The
selection of jobs above values them by it, without the tries of the
[capped functions](#capped-functions). `python3 -m recon.bulk_yield` prints
its table for the operator in at most 60 lines: per size band, try state, step
and route the tries, judged tries, exact tries and bytes, the input and output
tokens which the tries share with their requests, the exact bytes per million
weighted tokens, and the present estimates. Requests without tries are counted
on a line of their own and left out of those bytes per token.
`--weights ROUTE=IN,OUT` weighs a route; `--no-place` leaves the last
measurement unread.

A try is one function of one match request. It is exact when its function
became exact through it, and its gain is then the size of the function. The
class of a try is

- the size band of the function: up to 64 bytes, 65 to 256, 257 to 1024, 1025
  to 3000, above;
- the try state: `first` without an earlier try on the same state of the
  function (its name and percentage, the stamp of its rows), `unjudged` when
  the earlier tries on that state have no judged reply, `judged` after a judged
  one;
- the step of the request (`text`, `informed`, `session`) and its route, the
  model entry which answered;
- the percentage band before the try: below 40, 40 to 60, 60 to 80, 80 to 95,
  above.

The chance of exactness comes from a chain of ever finer cells: all tries, the
size band, with the try state, with the step and the route, with the
percentage band. Each cell is shrunk towards its parent: rate = (exact + K ×
rate of the parent) / (tries + K), with K = 40, which of 5, 10, 20 and 40 gave
the lowest log loss in five folds by request over the stored history. A cell
without tries takes the estimate of its parent. The parent of a size band is
the band below it, that of the smallest band all tries; functions above 3000
bytes, of which the history holds few tries, are estimated as those of the band
below, and count at most 3000 bytes each: the history cannot tell what a larger
function yields, and the measured yield per function grows little with its
size. The parent of a route's cell is the estimate of its size band and try
state times the factor of the route: the exact tries of the route over what the
estimates of their size bands and try states expect, over all its tries, shrunk
towards 1 with two expected tries. A route which keeps failing is thus found out
from all its cells together and not cell by cell. The chance already contains
the chance that the reply is judged, which is estimated in the same way and
reported.

The route comes before the percentage band, so that what a route did counts
for every query. A try's percentage counts only where the record gives it
whatever became of the reply: in a row with a `judged` field, whose stamp, the
digest of the function's name and percentage, gives it back. The judge's
percentage is 100 m / D rounded to six places, with m equal bytes and D the
larger of the original's and the candidate's sizes; the model tries every m and
D up to 64 bytes above the original's size, and keeps what it found. Older rows
record no accepted reply, so their tries lie in an unknown percentage band; a
query with a percentage then takes the estimate of its route. The stored history
holds no row with a `judged` field, so until records of tries exist the chance
of a function does not depend on its percentage: a function at 45 % has the
chance of one at 99 % of its size band, try state, step and route. Whether a
cell counts as explored, see the selection above, depends on the tries made in
it, whose percentage rejected rows state; their outcome does not count there.

The cost of a request is the mean of the input and output tokens of the usage
rows of its tier, step and route, shrunk with the same K towards the mean of
its tier, or of all requests where the tier has none, and then the mean of the
requests of that cell whose functions sum to bytes of the same size band,
shrunk with K towards the former: larger requests cost more. Two numbers per route,
the cost of a million input and of a million output tokens in relative units,
at least 0, weigh them, 1 and 5 unless the caller says otherwise. A usage row
of a command route holds only the total, which is split by the input share of
the rows of its tier with both counts. A row without tokens takes its seconds
times the tokens per second of its route, or of its tier. The cost of a try is
the cost of its request divided by the functions it asked about. The value of
a match job is its expected exact bytes, the sum of size × chance over its
functions, per million weighted tokens at the cost of a request of its size, with a request costing at least one
weighted token: the jobs of a route weighed at nothing rank first and among
themselves by their bytes. A build try gained the exact bytes of the sources
which it made compile: a rejected reply nothing, an accepted one the bytes of
the sources which have exact functions in the first committed ledger after its
request and none in the last one before it, and whose name, or folder and stem,
is one of the files of the reply, shared equally with the other accepted build
replies of that time which name them. An accepted build reply before the first
or after the last committed ledger has no measured gain. A build job expects
the mean gain of the build tries of its entry, shrunk with K towards that of
all build tries, at most what its units hold back.

Candidate routes are explored and compared in the cells of a job's functions:
size band, try state and step; a build job has one cell. A candidate is still
explored for a job while at least half of the job's functions lie in cells
where it has fewer than 30 judged tries and fewer than 90 tries: of these
candidates the one with the fewest tries in its least tried cell is chosen, the
first in the caller's order on a tie. A caller which plans several
jobs passes a counter of the tries it chose, by cell and route, so that one
plan spreads its exploration. Afterwards the candidates which their recorded
tries alone measure for the job compete: the one with the best value is
chosen, the cheaper one on equal values, except one job in twenty by a stable
hash of its key, which goes to the second, so that its estimate stays alive. A
candidate whose tries are only planned gets no more jobs of the plan than its
exploration, and while none is measured the first one takes the job.
The key should change from one request to the next. A job whose value is below
a least value which the caller passes is not offered; 0 offers every job.

The tries come from the records of `state/bulk/tries.jsonl` and, for requests
without records, from the rows of `state/bulk/attempts.json`. A pass appends one
record for each function of each request, and one for each target of a build
request, as soon as the verdict of its try is known: the request and its usage
row, the entry which answered, tier, step, size, percentage, stamp and try
state at the time of the request, whether the reply was judged for the
function and if not why, its percentage after the trial, whether it was
accepted, and the tokens and cost of the request. When the round has passed its
gate and its measure, it appends for each record a line with what they made of
it: whether the function is exact after the measure, for a build target the
exact bytes which its units gained. The lines of one request and target are
merged in their order. A round which ends before its measure, by a lost build
host, an interruption or a fault, so leaves the records of its verdicts; an
accepted try without the line of the measure is then exact as a row would be,
by the ledger. A request without an answer leaves records but no row, also in a
batch. An answer which a round kept when it lost the build host is recorded by
the round which judges it, and one which the gate carried to a later pass
without judging it on its merits by the round which accepts or refuses it at
last, once; a line which a file holds twice counts once. A row joins its
request in `state/usage.jsonl` by its request id, else by its reply, of which a
row keeps 4000 characters, compared with the reply in the job folder; a reply
which several requests gave joins none. Final rows and the rows of the local
steps are no requests. A request without rows was accepted when every block of
its reply is an accepted edit. In the build tier it was a build job.
Otherwise, when a planner of the last measurement is given, its functions are
those whose bodies in the present source hold one of its blocks, among the
scored functions of the units whose own file it changes. Such a try follows the
latest earlier try of its function by request: after an accepted one, or
without one, it is the first on a new state; otherwise it takes the state of
that row. The table names the rows and requests which joined, and why the
others did not.

A try is exact when it was accepted, it is the last try of its function and
the function is exact in `results/bulk/functions.csv`. An accepted row must
also have reached 100%. A placed function must not be exact in the last
committed version of the ledger before its request, nor missing from the
first one after it.

The model keeps what it read in `state/bulk/yield.json`, with the size and
modification time of the usage rows, the history, the records and the ledger,
and the
number and latest modification time of the folders of the edits. A process
reads the files again only when one of them changed, and then reads again only
the job folders whose outcome it has not settled and the stamps it has not
inverted. A placement is made once for each accepted reply without rows, with
the committed ledgers around its request.

### Entries

The entry of a job is chosen among the entries of its tier, its `models` or for
the `session` step its `sessions`, which take a request now by the
[order of a tier](workers.md#text-requests-through-a-command). The funds of a
key decide only while another entry can take the request. Of
these, those which draw on the same key as the first one, or without a
key on the same kind, are the candidates; the others stay the fallback of the
request. With one candidate that one is the entry, as the first entry of a tier
was before. Otherwise the jobs of a selection, in the order of their expected
bytes, are given to the candidates by the choice of the measured yield above,
with one counter of the plan and a key of the job's target, step and states
which changes with each try. An entry with prices weighs a million input and
output tokens by them, at the batch price where it sends batches and at the
price of its service tier where it asks one; another one by its local
`weight_input` and `weight_output`, 1 and 5 unless set. The usage
rows and the records name the entry which answered.

### Capped functions

The function judge establishes by its name a reference to uninitialised program
storage which the unit's object leaves undefined, where the conditions of
[function matching](match.md) hold, and leaves any other reference to
uninitialised data unverified; the unit judge proves such a reference only where
its own rule establishes it. A function whose comparison reaches a reference to
an uninitialised object which the unit's object does not define, and which
neither rule establishes, can agree in every byte and still never counts as
exact, unless the layout of the original gives that object to the unit's own
file record: the unit would have to define an object of another file. Such
functions are capped and get no
request. `recon/bulk_capped.py` finds them with the judge's own code: it runs
the unit judge's comparison of each function and observes the judge's deciding
function, so the class follows a change of `match/` by itself. A function whose
instructions do not agree yet is judged as it would be once they agree: each of
its references to a name which its object does not define goes to the judge's
comparison of a field, with the operand which the judge's own resolution of the
name gives. Only the functions which the planner could offer are judged: those
of the unit's scores which are neither exact nor nameless nor instances of the
library. It keeps the
members of each object in `state/bulk/capped.json` under the hash of the judge
and of the object. A round which accepted replies judges the objects of its
measure which the cache does not hold in the local judge processes of its
pass, never on a judge host, so that the next pass finds them; a pass judges
those which the cache still lacks, in a pool of processes from six on, and the
plan reads the cache only.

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
  The unit of a generated main source of [joined sources](#joined-sources),
  kind C, is not installed while `INSTALL_GENERATED` in
  `recon/bulk_join.py` is off, as it is. The corpus still compiles and
  measures it.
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
`python3 -m recon progress --measure bf2-linux-ia32`. Commit and deliver
a manual installation before resuming an applying supervisor with Git
publication enabled.

An applying supervisor can [install and publish automatically](automatic.md#automatic-bulk-source-updates)
when the corpus gains enough exact addresses or the time limit expires
with at least one new address. This option is off by default. The supervisor
checks losses against the last production measurement, including individual
symbols that lost their exact match despite a net gain. If an update rolls
back, it saves the accepted corpus edits for the next bulk pass.
