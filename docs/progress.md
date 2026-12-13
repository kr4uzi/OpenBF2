# Reading and refreshing reconstruction progress

The [project overview](../README.md#reconstruction-progress) follows the Linux
IA-32 server. The [binary index](progress/README.md) lists every reconstruction
target in build order. Each file has its own denominator. A dash means the
measurement is unavailable. Combining executable section sizes across platforms
would mix code, padding and overlapping implementations of the same functions.

## Reproduce the published pages

Run these commands from the checkout with Python 3.11 or newer.

```sh
python3 -m recon progress --check
python3 -m recon progress
```

The first command compares the expected files with the checkout. It exits
with 0 for a clean result, 1 for differences and 2 for an invalid input.
The second command regenerates the pages and the marked block of the root
README. It leaves surrounding text in place. Both commands use the public
[inventory](../targets/inventory.csv), program mapping, identification
reports and [measurement snapshot](progress/data.json). Neither needs
original binaries, a reference tree, a compiler or a network connection.

The snapshot includes a checksum, aggregate counts, evidence digests and
daily samples. The renderer checks the original identity, denominators,
totals, map and last history point for agreement. These checks catch drift.
Reproducing the underlying measurement requires the local inputs below.

## Record a production measurement

```sh
python3 -m recon progress --measure bf2-linux-ia32
python3 -m recon progress --measure bf2-linux-ia32 --check
```

Use the configured original. With an empty source tree, no mapped inputs and
no build manifest, the independent matcher can measure an empty submission.
Once sources are mapped, run a full `python3 -m recon build bf2-linux-ia32`
before measuring. The default manifest is
`cache/build/bf2-linux-ia32/manifest.json`. Use `--manifest FILE` to select
a different manifest from a production build.

The reader checks mapped units, option sets, cached object receipts, recorded
dependencies and hashes. It rejects a partial manifest that omits any mapped
source or library. Only the build reruns include resolution and checks the
active compiler kit. The progress command reruns `match.all` on the original
and submitted objects. It does not compile, publish source or edit ledgers.

A refresh records one reading per UTC day for that program. A second refresh
on the same day replaces the sample. No readings are inferred for days
without measurements. Adding `--check` reuses the published date and compares
the results without updating the dashboard. Review changes to the root README
and `docs/progress/` together.

## What earns credit

- **Exact code bytes** count the union of original function ranges. Every
  symbol covering a byte must be exact for that byte to count. A missing
  alias, an inexact result or mixed library and source ownership prevents
  credit. Gaps between functions contribute nothing.
- **Function symbols** include aliases and zero-sized entries. The inventory
  also gives a separate count of distinct starts with nonzero size. An
  inexact comparison corresponds to the matcher's `near` state, which has
  no minimum similarity threshold.
- **Library** in the symbol table identifies the submitting object type.
  Library bytes require a complete independent object comparison. They have
  their own column and cannot increase source coverage.
- **Complete units** require the unit verdict `complete`. The joint check
  covers cross-unit constraints and lists how many units lack coverage.
  An exact function can occur in an incomplete unit.
- **Executable map** cells divide unique function bytes into 256 regions in
  address order. Blue indicates symbol density even where nothing matches.
  The colored strips show coverage within each region.

## Experimental results

To publish the [Camera parent study](types.md#following-camera-dispatch-into-base-classes),
pass the report path printed by the completed batch.

```sh
python3 -m recon progress --measure bf2-linux-ia32 --study "$report"
```

The reader checks the registered plan, inputs, comparison results, layout
probes and participant ledgers. An invalid explicit report stops the refresh.
A table can match while its target methods still differ. Layout sizes describe
the compiled candidates. The type checks count participants with no recorded
header failures. None of these figures proves a complete production class.

A measurement also looks for a single verifiable [compiler study](dice.md#measurements)
for the registered plan. Only the selected setting goes through the holdout.
The command keeps the last published type study when `--study` is omitted
and keeps the compiler results when local validation evidence is unavailable.
Its `retained_studies` list identifies any results carried forward during
measurement. Study counts are excluded from every production reading.

## Compare a linked file

```sh
python3 -m recon progress --image bf2-linux-ia32 "$rebuilt"
```

Supply a separate rebuilt linked file. This optional diagnostic works even
for programs without a function matcher. It compares all bytes at identical
offsets, including headers and padding, and divides equal bytes by the longer
file size. Extra or missing bytes count as differences. The dashboard stores
counts, date and file digests. Raw image agreement grants no function credit.
