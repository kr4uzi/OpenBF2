# Three translation units on the dedicated server

The pilot compares one math file, one game-logic file and one file using
a container. These files have existing C++98 adaptations and identifiable
Linux file records. They were used in compiler discovery, so this is a
source reconstruction experiment. The independent [compiler evaluation](dice.md#measurements)
remains at 5 of 12 held-out probes.

## What counts

The [input recipe](../tests/three_inputs.py) pins the earlier reconstruction,
the Linux ia32 original and the source digest. It rebuilds three complete
sources and ten project headers using the [ordered study](abi.md) edits.
All 13 files must occur in the compiler dependency lists. The option set
is fixed at the previously selected setting, with no search over flags.

The denominator comes from the original executable. The runner checks
each file record against the independent ownership analysis before
compilation. It counts all 45 assigned, sized function addresses, including
distinct constructor and destructor entry points. For weak symbols it
requires the emitting unit. A list of possible owners cannot establish
membership. The 45 addresses occupy 5,067 unique bytes. This population
includes functions outside the 23 original discovery probes in these files.

A function needs both an exact probe and support from the unit comparison,
including its binding and referenced data. A candidate that loses any prior
matching probe, settled function or verified unit fact is rejected. Body
changes also have to recover their target. All three original units still
have open checks.

| Linux file record | Role | Baseline | Selected | Selected bytes |
| --- | --- | ---: | ---: | ---: |
| `33:3809` Mat3.cpp | Math | 5/8 | 5/8 | 533/1,099 |
| `33:992` Vote.cpp | Game logic | 14/22 | 16/22 | 1,864/2,505 |
| `33:571` ActionBuffer.cpp | Container | 11/15 | 14/15 | 1,397/1,463 |
| **Total** | | **30/45** | **35/45** | **3,794/5,067** |

The selected candidate matches 77.78% of attributed functions and 74.88%
of their bytes. The 28 global definitions in these files are class methods,
including constructor and destructor variants. Of those, 21 match
(2,647/3,722 bytes), the same as the baseline. The other matches are
six of nine local startup and cleanup routines and all eight emitted
template functions.

## What changed

- The original has a local standard stream initializer in each file.
  Mat3 already included `<iostream>`. Including it in both other files
  recovers two cleanup functions and two startup wrappers, adding
  94 exact bytes. The three initialization bodies still have unresolved
  storage references and differing `__dso_handle` relocations.
- The original list insertion calls the out-of-line copy constructor
  of `PlayerAction`. The candidate header previously allowed an implicit
  memberwise copy. Declaring the constructor recovered the entire
  100-byte insertion function. Its comparison rose from 5.93% to 100%.
  The constructor body belongs to a different file and earns no credit
  here.
- Two [matrix alternatives](../tests/three_math.py) and two
  [vote alternatives](../tests/three_vote.py) were compared independently.
  Each began with the selected declarations. No alternative recovered
  its target, and all existing checks survived.

| Method | Starting score | Alternative | Score |
| --- | ---: | --- | ---: |
| `Mat3::operator*` | 4.68% | Separate rows and copy loop | 5.91% |
| `Mat3::operator*` | 4.68% | Construct and copy row values | 8.62% |
| `Vote::voteComplete` | 97.62% | Running tally | 94.05% |
| `Vote::voteComplete` | 97.62% | Single predicate | 27.59% |

The vote baseline differs by two operand bytes at offsets 28 and 31.
`voteInProgress` and `timeRemaining` each show 100% byte similarity,
but their `g_system` references remain unverified. Other open methods
are `Vote::getPlayerVote`, `Vote::issueVote` and `Mat3::setInverse`.

## Reproduce the Linux comparison

Use the original executable, pinned local Git objects, indexed disassembly
and configured ia32 compiler kit. [Build host settings](remote.md) apply.
The first command below deliberately stops after saving the baseline
with exit code 130. The second can also run by itself.

```sh
python3 tests/three_units.py --stop-after-baseline
python3 tests/three_units.py
```

The [runner](../tests/three_units.py) prints the path to
`state/three-units/<id>/report.json`. It records the selected candidate
tree, original identities, source checksums through the measurement files,
individual comparison outcomes, lost facts and timings. On resume the
runner checks the inputs, objects, compiler settings and dependencies,
then repeats the independent comparisons. Each attempt starts from the
best retained snapshot. The original generation and measurements stay
in ignored storage. No files enter the production tree or dashboard.

After the deliberate stop, all eight measurements replayed. The two
reports agreed after excluding replay flags and elapsed times. The selected
source tree has digest
`b370501c3af9ce10a192fe18b6c974dd7affde78c914375ae5f0489ce70b9c6f`.

The eight initial Linux builds and function comparisons took a combined
207.161 seconds. This excludes setup, replay and follow-up unit checks.
Each measurement covers the entire three-file group. Dividing the time
by 45 would misstate the cost of changing a single body.

| Input | Build and probe seconds |
| --- | ---: |
| Adapted baseline | 21.116 |
| Standard stream includes | 25.042 |
| Copy constructor declaration | 24.777 |
| Matrix copy loop | 26.510 |
| Matrix row values | 25.387 |
| Vote running tally | 27.320 |
| Vote single predicate | 29.997 |
| Shared arithmetic declarations | 27.012 |

The runner uses deterministic source transformations. It issued zero
model requests and incurred no model charges. There are no measured
worker-tier success rates or costs.

## Windows compile check

The initial Windows build compiled Mat3. Both other files stopped at a
missing `<fenv.h>` include in the arithmetic compatibility header. These
three files use the arithmetic types without calling the quantization
helpers. A smaller shared header set keeps those declarations and leaves
out unused helper definitions. This subset is specific to these consumers.
Other files may require the original definitions. All three Linux object
digests stayed identical after this change. The Windows and Linux inputs
had identical SHA-256 values for every file.

The [compile check](../tests/three_windows.py) uses the installed
`msvc1310` kit on the kit host. Place the selected candidate tree at the
same relative path there. Set `study` to the report's `inputs` field and
`candidate` to the last component of its `tree` field. The checker verifies
all 13 input files before starting the isolated compiler.

```sh
PYTHONPATH=. python3 -B tests/three_windows.py "state/three-units/$study/candidates/$candidate"
```

The compiler used `/c /O2 /MD /DDEDICATED=1`. These options test
compilability. Their use does not establish the historical Windows flags.
All three objects reported compiler ID 96 and build 3077. Each compilation
emitted warning C4530 about exception unwinding in the standard library.
The recorded Windows compiler run took 21.596 seconds including startup
and shutdown of the kit runner.

| Source | Compiler exit | Object bytes |
| --- | ---: | ---: |
| Mat3.cpp | 0 | 8,356 |
| Vote.cpp | 0 | 95,719 |
| ActionBuffer.cpp | 0 | 62,998 |

## Windows retail comparison

The [PE32 function judge](windows-match.md) compared the saved objects
against 27 [provisional ranges](../targets/bf2-w32ded/three-hints.json)
in the dedicated server. The ranges use call sites, object offsets,
control flow and surrounding alignment. The evidence for each range is
recorded with its proposed decorated name and the original image digest.
This is a diagnostic selection of class methods. The Linux population
also counts startup functions, template instances and separate lifetime
entry points. The denominators differ.

| Class | Methods | Different | Unverified | All bytes agree | Original bytes | Candidate bytes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Mat3 | 5 | 5 | 0 | 0 | 788 | 825 |
| Vote | 14 | 9 | 5 | 2 | 858 | 847 |
| ActionBuffer | 8 | 7 | 1 | 1 | 623 | 623 |
| **Total** | **27** | **21** | **6** | **3** | **2,269** | **2,295** |

The three full agreements cover just 11 bytes. They are
`ActionBuffer::size` (4), `Vote::getMajority` (4) and `Vote::update` (3).
All three were settled in the Linux comparison. Such short bodies
could be shared by unrelated functions. **No Windows match is verified.**

Three longer methods agree in size and all plain bytes. The 111-byte
`Vote` constructor has 103 equal plain bytes and two unverified fields.
One points to a named string constructor in `MSVCP71.dll` at import
slot RVA `0x383344`. Its decorated name agrees with the object after
removing the import prefix. The candidate's library binding remains
unknown. The other points to an unidentified procedure at RVA `0x5add0`.
`Vote::timeRemaining` and `Vote::voteInProgress` each refer to the same
unidentified location at RVA `0x43b120`. Their candidate references name
`g_system`. Across all 27 methods, 33 relocation fields remain unresolved
and four extend beyond a shorter proposed original. No field earned credit.
The byte comparison uses corresponding offsets, so a changed instruction
length can shift the remaining bytes out of alignment.

The retail `Bf2_w32ded.exe` has no COFF symbol table, exported function
list or exception directory. Its RSDS record identifies a missing PDB
with GUID `d4576886-9cbf-47c4-8695-742899f7c68a` and age 98.
The function judge needs matching public and procedure records.
Production measurement also needs retail unit ownership and a PE unit
comparison. These observations award no dashboard credit.

### Reproduce the Windows comparison

The [original-to-original analysis](retail.md#bounded-comparison)
independently proposes 23 of the 27 locations. Add `--discovered` to
the offline comparison below to use only those proposals. Four methods
then remain unscored. The default comparison retains all 27 manual ranges.

With the selected 13-file candidate on the kit host, save the three
objects and the compilation record together. The save step requires an
unused output directory. Existing complete output can be replayed directly.

```sh
tree="state/three-units/$study/candidates/$candidate"
PYTHONPATH=. python3 -B tests/three_windows.py --save "$tree"
```

Keep `state/win-three/$candidate/` alongside the selected tree in the
local checkout with the configured retail image. Run the offline
[comparison](../tests/windows_pilot.py) there.

```sh
PYTHONPATH=. python3 -B tests/windows_pilot.py "$tree" >state/windows-comparison.json
```

The replay checks the recorded source hashes, kit inputs, root filesystem
digest, commands, compiler IDs, object sizes and hashes. The saved image
ID records the build environment. Replay cannot independently inspect
that environment. A fresh build of the same sources reproduced all three
objects apart from their COFF timestamps and yielded identical comparison
rows. Exit 0 from this script means all diagnostics ran. Inspect the
individual verdicts in the JSON report.

The Linux rate exceeds 70%. The second part of the pilot threshold needs
at least 18 of those 35 functions to match on Windows from the same text.
The combined threshold remains open. The compiler holdout, Windows
evidence and incomplete units prevent a production conclusion.
