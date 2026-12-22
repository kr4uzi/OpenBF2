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
file with every binding the generator supports.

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
of all inputs, options, kit, original and judge.

`results/bulk/functions.csv` has one row for each exact original address.
Landed source is preferred over the reference, and the reference over generated
code. `results/bulk/summary.json` holds the totals. Both are rewritten from
measurements in each pass.

These counts are separate from the verified progress in `README.md`:

- An exact function here belongs to the corpus. The progress pages count it
  after installation and a production measurement.
- `functions_equal_unverified` counts functions with equal instructions which
  refer to uninitialised data. The judge accepts them only in a complete unit
  comparison, so they are not exact.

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
are never sent. A request ends after five minutes. Requests use the
reservations, receipts, cutoffs and limits of the
[worker accounting](workers.md). A rate limit makes the supervisor wait. If a
spending limit or an unknown charge blocks all requests while work remains,
the supervisor stops as `blocked` and states the reason.

## Installation

`python3 -m recon auto bulk --apply` measures the corpus and installs it. A
file is installed if it is a translation unit with at least one exact function
or one of its headers. Support headers go to `include/`. Then all mapped files
are built in the ordinary way, and the objects are compared with the measured
ones.

- A translation unit takes the file name of its original record. Its first
  line keeps the path printed by the original assertions.
- An installed file can be unfinished. It then starts with
  `/* RECON: partial 33:1670 */` and its original file record. Every function
  body which is not proven exact has a mark before its opening brace:
  `/* RECON: different 33:18834 */` or `/* RECON: unverified 33:27614 */` with
  its original symbols. `/* RECON: unverified */` alone means that no code of
  the body was compared. A body without a mark is exact in every compared copy.
  Lines `/* RECON: missing 33:66062 ... */` at the end name original functions
  which the file does not define. Compiler-generated functions have no body and
  no mark.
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
