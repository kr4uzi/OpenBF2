# Matching methods from the reference

Run a bounded comparison on the Linux ia32 executable. The command uses
the earlier reconstruction twice. Its headers supply declarations to test
against the original, and its method definitions supply individual bodies
to try with those declarations. All output stays in ignored local storage.

## Run the study

Use the configured original, local reference commit, disassembly index
and pinned `gcc336-i386` kit. The [build host](remote.md) can be remote.
Prepare the [ordered study](abi.md#reproduce-the-comparison) first. The
parent preparation script extends it to nine translation units. When
the pinned inputs already exist, only the last command is needed.

```sh
python3 -m recon setup --only ref
PYTHONPATH=. python3 tests/prepare_parents.py
python3 -m recon seed targets/bf2-linux-ia32/reference-trials.json --headers 64 --trials 3 --functions 3
```

The [plan](../targets/bf2-linux-ia32/reference-trials.json) selects three
classes and two ancestors. It uses the [batch format](types.md#plan-and-bounds).
The command checks the worktree and refreshes the reference index if its
inputs have changed.

| Limit | Counts |
| --- | --- |
| `--headers` | Draft files written for the dependency closure, 1–256. Defaults to 64. |
| `--trials` | New header variants, 1–64. The batch can reuse prior trials with identical inputs. |
| `--functions` | Individual body attempts, 1–64. Blocked and unchanged attempts count. |

The process returns 0 for a completed run with measurements, including
inexact results, and 1 for a blocked study with no measured bodies.
Inspect the report for the actual comparison states.

## From declarations to method bodies

1. Follow literal includes and the union of declared and linked bases.
   Place dependencies first and keep cycles together. Preserve both
   versions of a disputed base list. Leave unsupported declarations,
   directives and ambiguous paths open. A generated C++98 draft can
   still have unresolved dependencies.
2. Compile the selected header variants in the pinned study. Only the
   named headers and imports replace study inputs. This keeps the
   platform and compatibility headers fixed. Layout diagnostics record
   the compiled sizes and offsets. Independent comparisons cover tables,
   type information, methods and callers in the study. Each base class
   retains its own evidence.
3. Use a unique shortlisted variant for each class. Check the emitted
   header hashes, reproduce its edits, verify the recorded object and
   dependency digests and rerun the probes. Keep tied choices and missing
   drafts in the report. A matching table does not prove every field or
   method.
4. Skip exact probes. Resolve ordinary methods by original file record,
   symbol, address, prototype, reference file and line range. Check the
   source bytes against the pinned Git blob. Require compatible parameter
   types and qualifiers, matching parameter spellings and a unique
   definition. Constructors, overloads and unsupported signatures stay
   out of the automatic comparison.
5. Give each class one turn before taking a second method. Prefer changed
   bodies within a class. Replace only the braces and their contents in
   the selected source or header. Rebuild the pinned units for a change
   and reuse the verified objects for identical text. Check the owning
   dependency, all probes and the previously verified facts in every
   changed object. Each attempt starts from the same measured variant.

## Read the output

The command prints paths to three reports under `state/types/`.

| Report | What to inspect |
| --- | --- |
| `drafts/<id>/report.json` | Ordered files, cycles, edits, source and draft hashes, open dependencies and conversion issues. The `tree/` directory contains only emitted drafts. |
| `batches/<id>/report.json` | Trial inputs, complete table checks, offset comparisons, ancestor evidence, regressions and the shortlist. |
| `seeds/<id>/report.json` | Each participant's type ledger and open properties, skipped probes, unresolved body locations and individual comparison results. |

Each selected method has a folder with `body.cpp` and its enclosing
`candidate.cpp` or `candidate.h`. A changed input has a separate build
measurement. Read `before_percentage`, `percentage` and `first_difference`
alongside the probe states. A matching probe can still have a pending
symbol binding. The settled count requires an exact probe, independent
unit support and no lost probes or facts. Any regression disqualifies
the attempt. The command calls no model, publishes no files into
`src/` or `include/` and gives no production progress credit.

## Linux ia32 results

The reference index covers nine programs. For the server it associates
45,229 distinct addresses with files and 14,313 with candidate body
locations. These are hints. The signature and ownership checks above
further narrow the selection.

The plan reached 18 classes and 37 headers. The converter emitted 21
drafts, five of which had complete project dependencies. It blocked 16
headers, including cases with conditional compilation and unsupported
member declarations. It also recorded an include cycle between
`CollisionGeometry.h` and `CollisionMeshTemplate.h`.

All three variants preserved 51 of 73 exact probes and 4,732 of 11,030
unique bytes across nine units. The independent comparisons supported
the complete virtual tables for the following five classes. The two
ancestor rows use the original emitting units. Base edges include the
ancestry visible from each class and can overlap between rows.

| Class | Compiled bytes | Corroborated base edges | Corroborated field ranges | Compiled offsets without witnesses |
| --- | ---: | ---: | ---: | ---: |
| MemStream | 32 | 7/7 | 6/6 | 0 |
| CollisionMeshTemplate | 56 | — | — | 13 |
| Camera | 816 | 0/12 | 3/5 | 45 |
| Object | 300 | 2/5 | — | 27 |
| RotationalBundle | 432 | 1/9 | — | 17 |

A dash means no observed edges or ranges. All five original sizes remain
open. The MemStream allocation agrees with the compiled size, but the
factory has a binding conflict. All five observed Camera field offsets
agree with the compiled layout. Only three also have independent support
from matching methods. Following [inherited dispatch](types.md#following-camera-dispatch-into-base-classes)
supports 38 of 38 adjustment thunks and 30 of 133 distinct normal targets.

Of 42 probes in the three owning units, 29 already matched and three
lacked an eligible body. The command selected three of the ten remaining
methods. Each body was already present in its variant. Replaying the
objects reproduced the same scores, with no lost checks or new matches.

| Method | Comparison | First different byte offset |
| --- | ---: | ---: |
| `MemStream::read` | 12.22% | 5 |
| `CollisionMeshTemplate::addFace` | 6.62% | 5 |
| `Camera::resetCameraView` | 4.63% | 4 |

Two separate control comparisons replaced matching bodies with earlier
reference versions. `CollisionMeshTemplate::getMaxBoundingRadius` fell
to 4.05% and `Camera::init` to 42.19%. Both lost their original probe
match and were rejected. This is why automatic selection skips exact
probes even when a reference body differs.

One additional isolated comparison changed the read count calculation
in `MemStream::read` to a conditional expression, keeping the same bounds
and copy operation. Rebuilding all nine units preserved the 51 matching
probes and the previously verified unit facts. The method still scored
12.22%. At offset 5 the original reserves 376 stack bytes and the candidate
reserves 24. The candidate has 87 bytes against 90 in the original. The
[release assertion study](stream-frames.md) also tests the conditional
expression with disabled diagnostics and matches the complete function.
