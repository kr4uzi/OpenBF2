# Automatic function reconstruction

`python3 -m recon auto run` starts or resumes a bounded queue for the
Linux ia32 dedicated executable. It uses the real compilers, independent
unit judge and [function workers](loop.md). The queue can spend against
the configured model endpoints. Its initial working tree is
`state/auto/current/src/`. It never writes production source or progress.

## Inputs and commands

Use the configured original, [build host](remote.md), pinned reference,
reference index and complete disassembly. Prepare the [stream study](dice.md)
and measure its first discovery experiment. It supplies eight C++98
translation units, the header closure and one candidate setting. The
[independent property study](dice.md#independent-property-checks) describes
the current limits of the compiler evidence.

| Command | Effect |
| --- | --- |
| `python3 -m recon auto prepare` | Freeze the source and selection, compile eight units and measure all mapped bodies. Repeating this checks the frozen results. |
| `python3 -m recon auto verify` | Rebuild the working tree, applying the initial file-order and runtime checks if needed. No model calls. |
| `python3 -m recon auto run --pilot --limit 4` | Process up to four outstanding differences within the 100-function pilot. |
| `python3 -m recon auto run` | Prepare missing inputs from the study, process the pilot, recheck it, then process the reserved group and recheck the combined tree. |
| `python3 -m recon auto continue --limit 6` | Continue from a completed queue. Dispatch up to six outstanding functions, including local candidate replays. |
| `python3 -m recon auto recheck` | Prepare or recheck all continuation owners without model calls. |
| `python3 -m recon auto status` | Read coverage, pending differences, tier use, known cost and unknown counts for both trees without the run lock. |

Create `state/auto/pause` to pause between functions. Remove that file and
repeat the run command to resume. An interrupted worker retains its job
identity and attempts. The last dispatch describes the recorded process and
its job manifests. A stale dispatch after interruption can be resumed with
the same command. While a job runs, its costs appear separately from the
group totals. A budget pause includes completed attempts in the group
totals. Unknown delivery or cost can block further requests under the
configured spending policy.

## Reading the measurements

The queue checks the listing against original ownership, ignores aliases
and weak definitions, and maps ordinary definitions by scope, parameter
types and qualifiers. Unsupported constructs and ambiguous overloads stay
outside the selection. The coordinator marks existing bodies without
adding lines. The source hashes, slots and two ordered populations live in
`state/auto/plan.json`. Selection takes one function per file in turn,
ordered by original address within each file. It does not use scores.
Within a population, shorter outstanding functions run first.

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

The coordinator persists up to three eligible differences at a time,
alternating old and new owners. It replays their translation units before
selecting more. It stops at the requested limit, a pause, a budget stop
or exhaustion of the frozen inputs. Without a limit, each eligible
difference can consume one bounded routing sequence. Repeating the
command resumes a partial batch and skips completed jobs. The continuation
does not train a new compiler profile or authorize production publication.

The large and design tiers can use local decompiler observations. Set
`rea.command` to the local executable argument list in `recon.local.toml`
and put the required runtime paths in `rea.env`. The coordinator invokes
the command directly. Workers receive only a fenced excerpt and evidence
identifier. No worker needs its own analysis connection. The optional
`rea.startup_seconds` bounds a cold import. Set `rea.on_demand = false`
to read only the cache. The engine checks the provider, operation,
binary digest, address and original function identity. It freezes the
first eligible tier's observations for any design review. Pseudocode can
suggest declarations or call structure but cannot support a match verdict.

Use `python3 -B -m recon.auto_math` to compare matrix settings and the
separate zero-store proposal. `python3 -B -m recon.auto_data` replays
external storage references from the original queue's cached objects.
Ambiguous ownership remains unverified until defining objects provide
the required evidence.

## Windows comparison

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
