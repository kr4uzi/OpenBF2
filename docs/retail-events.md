# Testing virtual method discovery on unseen event classes

The development sample is `VoteEvent` from the vote caller study. The
evaluation set contains eight previously unused class names chosen in
pairs from the pinned header inventory, covering round boundaries, name
changes, team checks and squad membership. No class can drop out of the
denominator. The sample tests transfer within this interface family only.

| Pair | First class | Second class |
| --- | --- | --- |
| Round | BeginRoundEvent | EndOfRoundEvent |
| Name | ChangePlayerNameEvent | ChangeSquadNameEvent |
| Team | FixPlayerTeamEvent | VerifyPlayerTeamEvent |
| Squad | JoinSquadEvent | LeaveSquadEvent |

## Fixed protocol

1. Check the two identified ia32 server images. Read class declarations
   at the pinned reference commit. Exclude comment values, source bodies,
   prior ranges and object files from prediction.
2. Project named Linux virtual slots for single primary tables with one
   adjacent complete and deleting destructor pair. Collapse that pair
   to one Windows slot. Require the development class's immediate base
   and at least four identical inherited targets at common projected
   slots, checked against its Windows table.
3. Find one relocated class name push and imported string constructor.
   Look for a matching table via the registration arguments or a
   relocated immediate store in the straight-line registration or its
   event constructor. Inspect at most 96 bytes in either block. Check
   the relocated executable entries of the proposed prefix. Do not
   choose among competing tables or overlapping assignments.
4. Save all proposed tables, slot targets, failure reasons, and the
   input and prediction digests before scoring. Keep the event numbers,
   getter bodies and serializer calls out of selection and tie breaking.
5. For the primary check, compare the named Linux getter's event number
   with a relocated Windows load and return at the predicted slot. When
   the registration identifies the number's address, the getter must
   load that same word. Require a unique event number in the cohort.
   Report agreements, differences, unresolved cases and all cross-class
   wrong-number agreements. Missing checks are never successes.
6. Separately compare direct calls to the read and write helpers in the
   two predicted serialization methods per class. Infer the Windows
   helpers on the development class alone. Require positive equal counts
   for the expected helper and no opposing calls. Repeat with the two
   destinations exchanged. Unsupported traces and absent roles remain
   visible in the sixteen-method denominator.

Neither check proves full function boundaries, an ABI, source identity
or byte equality. Shared targets count once in unique entry totals.
No range file, match receipt, compiler setting, source or progress entry
is produced.

## Reproduce the evaluation

```sh
python3 -m recon retail bf2-w32ded --event-holdout
```

The command writes two content-addressed files below `state/retail/`.
`predictions.json` captures inputs, header observations, Linux symbol
names and slots, Windows candidates and competing stores. It is written
before the disassembly index is opened. `evaluation.json` binds the
checks to that file's SHA-256. Regenerate a missing or stale Linux
index with `python3 -m recon disasm bf2-linux-ia32`. The getter check
works without that index. The serializer check records the gap.

Exit 0 indicates provisional evidence for at least one getter without
conflicts. Exit 1 indicates no such evidence, a collision, a disagreement
or an agreeing negative control. Invalid inputs give exit 2. These modes
are mutually exclusive with the earlier manual range comparison.

## First evaluation on the original servers

| Class | Proposed own slots | Getter | Direct reads | Direct writes |
| --- | ---: | --- | ---: | ---: |
| BeginRoundEvent | 5 | Agrees | 2 | 3 |
| EndOfRoundEvent | 5 | Agrees | 3 | 4 |
| ChangePlayerNameEvent | 0 | Unresolved | — | — |
| ChangeSquadNameEvent | 0 | Unresolved | — | — |
| FixPlayerTeamEvent | 6 | Agrees | 4 | 5 |
| VerifyPlayerTeamEvent | 6 | Agrees | 4 | 5 |
| JoinSquadEvent | 5 | Agrees | 3 | 4 |
| LeaveSquadEvent | 0 | Unresolved | — | — |

All five proposed tables have full registration evidence. They predict
27 distinct method entries, none shared with the development sample.
Five of eight getter IDs and ten of sixteen direct helper counts agreed.
No tested value differed. No wrong-class ID agreed in 35 directed
comparisons. All ten testable exchanges of serialization destinations
disagreed. The remaining three getters and six serialization slots were
unresolved. The other twelve predicted slots have no body check here.

Two name events pass their string to a separate registration helper.
The direct-registration rule cannot follow it. The remaining class
inherits through another event class. Some classes share identical
read and write counts, so those counts alone cannot distinguish their
identities. The study establishes no accuracy estimate outside this
family or against an independently labelled Windows symbol database.

## After inspecting the three gaps

```sh
python3 -m recon retail bf2-w32ded --event-review
```

This command labels the predictions, evaluation and summary
`cohort_use: post-hoc`. The original command retains the original rules.
Two additional patterns apply to the same eight classes.

- A registration helper takes the constructed string in ECX and saves it
  in ESI across the event constructor. The caller destroys the same
  string. The helper must use the shared constructor, the same stack
  local for construction and table installation, and the same inherited
  virtual targets as the development class.
- One intervening public base is allowed when the declared base agrees
  with Linux type information. Inherited anchors must agree in name and
  projected slot across all three tables.

| Additional class | Proposed own slots | Getter | Direct reads | Direct writes |
| --- | ---: | --- | ---: | ---: |
| ChangePlayerNameEvent | 6 | Agrees | 2 | 3 |
| ChangeSquadNameEvent | 6 | Agrees | 5 | 6 |
| LeaveSquadEvent | 5 | Agrees | 4 | 5 |

The five earlier tables and all their targets remained unchanged.
Across all eight classes the extended rules proposed 44 distinct
method entries. Eight getter IDs and sixteen serialization call counts
agreed. No wrong-class ID agreed in 56 comparisons. All sixteen swapped
destinations disagreed. The other twenty entries remain untested
projections. The additional patterns were derived from failures on these
same classes. Only the first evaluation measures transfer to new classes.

The header reader also reports an unsupported member declaration in
`ChangeSquadNameEvent`. Only the class, immediate base and getter
declarations are used here. The object layout remains unverified.

For the independent Windows judge, the [retail debug database](three-units.md#windows-retail-comparison)
is still missing. A [function comparison](windows-match.md) also needs
the candidate object, matching function boundaries and verified
relocation targets.
