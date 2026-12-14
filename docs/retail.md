# Locating dedicated server methods without retail symbols

The `retail` command proposes addresses and lengths in the original
Windows dedicated server. It reads the two linked ia32 originals, the
existing Linux disassembly index and three headers at the pinned reference
commit. The program digests must match the checked identification records.
No candidate object, debug database or proposed Windows location enters
discovery. The earlier reconstruction supplies unverified declarations.

```sh
python3 -m recon retail bf2-w32ded
python3 -m recon retail bf2-w32ded --check-hints
```

The first command prints a summary and paths under
`state/retail/<report digest>/`. The second runs the same discovery,
then compares the results with the [previous manual ranges](../targets/bf2-w32ded/three-hints.json).
Both the proposed start and the size must agree. Prior-only and new-only
names are listed separately. No previous address fills a gap.

- `report.json` records both original digests, the reference revision,
  header digests, declarations, Linux symbol IDs, caller observations,
  competing addresses, virtual slots and unresolved cases.
- `ranges.json` contains only disjoint provisional ranges with evidence.
  The [function matcher](windows-match.md) accepts this as `--hints`.
  It cannot establish an exact match or a translation unit from a hint.
- Exit 0 means a provisional report with at least one range and no
  conflicts. Exit 1 indicates conflicting evidence or no available
  ranges. Invalid inputs, including a missing required index, give exit 2.

The command runs offline. If the Linux index has been removed, regenerate
it with `python3 -m recon disasm bf2-linux-ia32` using the configured
[build host](remote.md). The reference commit must be available in the
local Git object database.

## How the associations work

The [declaration reader](../recon/retail_symbols.py) recognizes a limited
set of nonvirtual method declarations and encodes their signatures for
both ABIs. It checks named Linux functions against indexed prototypes and
records weak emission separately from ownership. The 27 declarations
give 22 unique ordinary Linux definitions, four lifetime groups and one
missing definition. A constructor or destructor call can identify a
particular Linux entry within a group. It cannot establish cross-platform
equivalence of all variants.

The [call reader](../recon/retail_calls.py) checks Linux instruction
bytes against complete original function ranges. It follows supported
Windows control flow for up to 1,536 bytes per entry. Unsupported
instructions, conflicting return cleanup, overlapping instructions and
unexplained gaps stop a trace. One supported four-way switch requires
the bounds check and relocated table entries. Reachable spans can
include recognized alignment instructions. They are hypotheses about
linked code, with no proof that every byte belongs to one source function.

### Vote

The [event chain](../recon/retail_event.py) locates the unique event
registration, verifies the event ID and follows the installed virtual
table. The named Linux server handler occupies slot 10. The Windows
candidate occupies slot 9. Both call the singleton accessor and the
vote receiver. The Windows constructor calls a common member constructor
once and in two three-element loops with a 100-byte stride.

The [caller analysis](../recon/retail_graph.py) follows the vote receiver
and compares how many calls each method receives from four corresponding
manager methods. It compares the full set of direct targets in these
callers, regardless of address distance. A bounded search within 4 KiB of
manager construction identifies the five-call update loop and constrains
manager helpers. Parameter widths filter candidates when the declaration
supports them. Three collisions illustrate the remaining checks.

| Method | Possible callees after counts and widths | Additional observation |
| --- | ---: | --- |
| `update` | 3 | First manager update call forwards its vote and time arguments to an empty method. |
| `voteComplete` | 2 | The callee and the vote count getter call the same tally routine. Linux reaches it through the getter. |
| `issueVote` | 5 | A shared clock call and deadline write occur inside the proposed range. |

The [clock analysis](../recon/retail_dispatch.py) also locates the
`timeRemaining` and `voteInProgress` wrappers independently. It follows
initialization of the shared global to the constructor, table and getter.
Linux `System::getExactTime` uses slot 6 and reads a double at offset 12.
The corresponding Windows call uses slot 5 and reads a double at offset
16. The destructor entries differ across the two interfaces. The reader
does not apply a fixed slot shift to other classes.

### ActionBuffer and Mat3

The [buffer analysis](../recon/retail_buffer.py) follows the player
interface. It checks related getters, paired virtual table installations,
allocation and cleanup calls, and the calls using the returned buffer.
The proposed buffer getter is slot 37 on Windows and slot 38 on Linux.

The [matrix analysis](../recon/retail_math.py) compares x87 operation
counts, accessed offsets and local result stores. The Windows scan
encountered 15,661 frame prefixes, 1,107 supported straight-line returns
within 512 bytes and six arithmetic candidates. Field accesses distinguish
the extra candidate. Nine local stores distinguish the multiplication
operator from `fullMult`. All five signatures must be unique in the
supported population and form a single aligned family.

## Bounded comparison

These recognizers describe the three pilot classes and their callers.
They were developed with knowledge of the same originals and earlier
hypotheses. Agreement with the old ranges is a consistency check. It
provides no accuracy estimate on unseen classes.

| Class | Proposed / declared | Proposed Windows bytes | Different | Unverified at a location | No location |
| --- | ---: | ---: | ---: | ---: | ---: |
| Mat3 | 5 / 5 | 788 | 5 | 0 | 0 |
| Vote | 13 / 14 | 816 | 8 | 5 | 1 |
| ActionBuffer | 5 / 8 | 351 | 4 | 1 | 3 |
| **Total** | **23 / 27** | **1,955** | **17** | **6** | **4** |

All 23 proposed locations agreed with the previous starts and sizes.
`Vote::cancelVote`, `ActionBuffer::add` and
`ActionBuffer::removeOlderThanIndex` lack supported caller evidence.
`ActionBuffer::popFront` has no corresponding named Linux definition.
Their comparison percentages remain null.

Use the selected candidate directory from the
[three-unit pilot](three-units.md#reproduce-the-windows-comparison)
and its saved Windows objects to repeat the comparison.

```sh
PYTHONPATH=. python3 -B tests/windows_pilot.py --discovered "$tree" >state/retail-comparison.json
```

This mode recomputes discovery before reading candidate inputs. The
report links the comparison to the discovery and range digests. All 27
declarations remain in the report. The ten unverified rows include the
four without a score. Three short bodies agree in full across 11 bytes.
No exact Windows match, calibration result, unit completion or production
coverage follows from this evidence.

## Evaluation on other classes

The [event evaluation](retail-events.md) uses the vote registration as
its sole development sample. It tests projected virtual slots against
withheld event IDs and calls in eight additional classes. Its output
stays separate from the three-class range file.
The extended rules are reported separately after reviewing the missed
registrations and inheritance.

## Stream interfaces

The [stream study](retail-streams.md) tests a class family without
registration strings. It uses interface IDs and keeps return expressions,
shared implementations and secondary tables for separate checks.
