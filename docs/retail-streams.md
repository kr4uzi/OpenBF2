# Testing a second virtual interface family

The named Linux primary table and the Windows registration study suggest
a common way to check relocated table entries. Streams have no event
registration. A stream can have several base subobjects. The comparison
therefore uses only the twelve primary slots from `IBase` and `IStream`,
in order, with no destructor displacement.

## Fixed evaluation

Use `ZStream` to develop the readers. Evaluate `ZipReadStream`,
`MemStream` and `BufferedStream` once on the two identified ia32
servers. These classes are new to Windows table discovery. Earlier
Linux studies include `MemStream`. Only the Windows table associations
are held out. All three classes stay in the denominator.

1. Check the named Linux prefix and its public primary path to
   `IStream`. Collect the named read-only interface IDs tested against
   the argument of `queryInterface` in slot 3. Check indexed instructions
   against the original bytes.
2. Enumerate aligned read-only Windows prefixes of twelve relocated
   executable pointers. Require a simple reference-count getter in
   slot 1 and the same set of interface ID comparisons in slot 3,
   including the stream ID. Only an independently recognizable Linux
   zero-returning write may further require the equivalent Windows
   stub in slot 5. Reject ambiguous or overlapping candidates. No
   hand-supplied Windows address, compiler output, comparison score or
   model answer contributes to discovery.
3. Save predictions before checking capability returns, shared methods
   or adjusted secondary calls. Check slots 9 and 10 against supported
   return expressions for `canRead` and `canWrite`. Repeat with the
   targets exchanged. Equal expressions may make this control
   indistinguishable. Compare slot 11's sharing with the development
   method across both images. Linker folding can cause disagreements.
4. Where Linux shows additional tables, check full twelve-entry secondary
   prefixes for the corresponding receiver adjustments and direct
   targets. Never use these checks to break a tie. Report omissions
   and disagreements separately. No outcome establishes function
   boundaries, source equality or production progress.

## Reproduce the blind comparison

```sh
python3 -m recon retail bf2-w32ded --stream-holdout
```

The command needs the pinned Linux and Windows originals and the Linux
disassembly index. It stores `predictions.json` and `evaluation.json`
under their content hashes in `state/retail/`. The evaluation identifies
its exact prediction file by SHA-256. No file from a previous pilot is
an input. Exit 0 means at least one provisional proposal without a
primary contradiction. Exit 1 indicates no proposal or a conflict.
Missing or invalid inputs give exit 2.

The scan considered 67,162 overlapping twelve-pointer windows. Many
start inside larger tables. They do not count classes or complete
tables. Two windows passed the reference getter and stream ID checks.
One belongs to the development example. No zero-write filter was
needed. The three evaluation classes gave the following results.

| Class | Proposed primary slots | Capability agreements | Shared flush check |
| --- | ---: | ---: | --- |
| ZipReadStream | 12 | 2 / 2 | Agrees |
| MemStream | 0 | 0 / 2 | Unresolved |
| BufferedStream | 0 | 0 / 2 | Unresolved |

The observed transfer rate is one of three classes. Both available
capability checks disagreed with the exchanged destinations. The two
unlocated classes had unsupported instructions in the Linux interface
query. All three of their secondary tables were untested. The field
`secondary_at_proposals` counts only groups for classes with a primary
proposal. Its denominator is zero here.

A window can overlap another window's withheld slots. The scan only
uses the specified roles as selection criteria. No capability result,
shared flush address or secondary adjustment selects a primary table.
A unique proposal within this supported subset can still be wrong.

## Results after examining the missed cases

```sh
python3 -m recon retail bf2-w32ded --stream-review
```

The extended reader follows one additional Linux return sequence,
including an alignment instruction, and allows the Windows implementation
to test the original receiver before adjusting it. The receiver test
contributes no interface ID. The capability checker also recognizes a
framed Linux call that forwards the member object as the receiver and
zero-extends the result. These changes use the previously missed cases.
The summary and both evidence files carry the label `post-hoc`.

| Class | IDs compared | Primary capability returns | Secondary prefixes |
| --- | ---: | --- | --- |
| ZipReadStream | 3 | True, false | None |
| MemStream | 6 | True, true | One at offset 4 |
| BufferedStream | 5 | Two calls through the member at offset 16, slots 9 and 10 | Two at offsets 4 and 8 |

All three primary tables have a single supported location. The 36
projected slots refer to 35 distinct Windows entries. All three flush
sharing checks agree. All six capability expressions agree. Only four
of the six exchanged controls disagree. Both `MemStream` capabilities
return true, so exchanging them preserves both results.

The three secondary prefixes each agree at all twelve positions.
Linux supplies named adjustment thunks and their receiver deltas.
The Windows check follows the corresponding receiver adjustments and
direct jumps to the proposed primary entries. It found 35 adjusted
targets and one direct inherited flush method. No secondary table
was used to rename a primary entry.

These results concern three classes and the shared prefix. A match for
an adjustment, a return expression or an alias relationship cannot
prove every method, recover a class layout, or verify a Windows
function extent. The [Windows judge](windows-match.md) still lacks
the retail debug database.
