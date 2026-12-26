# Reading and refreshing reconstruction progress

The [project overview](../README.md#reconstruction-progress) covers every
reconstruction target in the [binary index](progress/README.md). The unit
of work is one executable byte in one original file. A function present in
three binaries needs three independent comparisons. Larger binaries therefore
contribute more to the project percentage.

The denominator comes from `code_section_bytes` in the checked inventory.
For ELF it sums the sizes of file-backed sections flagged `SHF_EXECINSTR`.
For PE it sums the virtual sizes of sections flagged `IMAGE_SCN_CNT_CODE`.
Linked-image comparisons use actual file lengths.

The project total includes 23 retail targets and 20 independent
[editor targets](engine.md#editor-installer). The summary table separates
their executable byte totals, verified shares and Windows object estimates.
Retail covers both clients and servers. The editor group includes the host,
its service DLLs and its plugins. Each target starts unmeasured until the
matcher verifies its own production inputs. The `_r` files in the installer
provide reference evidence only and contribute to neither denominator.

## Reading the project charts

- **Verified rebuild** divides exact source bytes plus independently verified
  library bytes by the combined size of all original executable sections.
  This is a lower bound. Unmeasured files stay in the denominator with their
  own color. Bytes outside function ranges, including any padding and linker
  output, receive no automatic credit. **Source compared** counts exact and
  inexact source ranges together. The function and unit counts beneath these
  bars cover the measured binaries only.
- **Translation units** counts complete file scopes across all binaries with
  known scopes. A second strip gives every binary equal width, including
  targets with only estimates or no known count. The project total remains
  unknown until all targets have reliable counts.
- **Progress over time** uses the latest result for each binary as of each
  recorded UTC date. It shows exact source and compared source as shares of
  the current executable inventory. A binary contributes no verified bytes
  before its first reading. The first date stands alone until another reading
  exists. Earlier snapshots lacking inexact counts leave that series unknown.
- **Executable map** shows each file at the same visual width. The code-byte
  column gives its actual weight. Each measured strip divides that file's
  executable sections into 128 equal-sized regions in address order, skipping
  address gaps between sections. Colors within a region represent the fraction
  of bytes in each category. A dash marks an unavailable measurement.
- **Linked images** compares entire files, including data sections. Its
  ratios sum the equal bytes and comparison lengths of submitted pairs only.
  A platform with no rebuilt file has no agreement percentage.

The [individual reports](progress/README.md) use each binary's unique function
bytes as the denominator for exact source coverage. They also show the matcher
and joint verdicts. This narrower measurement can reach 100% while executable
section bytes outside functions remain unverified.

The [Windows function judge](windows-match.md) can check individual procedures.
Production measurement still requires verified target boundaries and a unit
comparison. Provisional locations and isolated compiler controls contribute
no bytes, functions or units to these charts.

## Translation units

The [binary reports](progress/README.md#translation-units) separate three
kinds of evidence.

- **Known file scopes** come from ELF `STT_FILE` records. The identification
  reports count records by extension, including repeated filenames. Each
  record belongs to one linked binary. The same source built into another
  binary needs a separate comparison. The matcher must account for the same
  number of records when a measurement exists.
- **Estimates** use the retail and editor Windows Rich header counts of C and C++
  objects in `targets/inventory.csv`. These include library contributions
  and give no source assignment per object. They never enter the file scope
  denominator.
- **Unknown** means a binary has neither a checked file record count nor a
  usable object estimate. Its executable bytes still count in the project
  coverage bar.

Only a production `complete` verdict earns a completed unit. **Unresolved**
combines different, failed and unverified unit verdicts. **Library** counts
units designated as library inputs. **No source** means a measured file
scope has no assigned production source. **Unmeasured** means the file
record is known but the binary has no production measurement. The progress
bar shows confirmed completions among known scopes, a lower bound.

The third strip compares [Windows `_r` builds](editor-units.md) with
their retail counterparts. It counts distinct embedded C and C++ paths
under `Code/BF2` once per `_r` binary. Each path is shared with retail,
unique to the editor within that pair, or of unknown overlap when the
retail file was unavailable. A shared path cannot identify the object
that produced it or establish a retail unit match. The dashboard reports
these unresolved identities separately.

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
reports, [editor extraction lock](../targets/sources/editor.lock),
editor reference counts and [measurement snapshot](progress/data.json). Neither needs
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

### Parallel judging of the units

`match.all` judges the units of the manifest one after the other in one
process and then checks them jointly. With `run.measure_workers` above 1
(`recon.toml` or `recon.local.toml`, 1 to 16; default: the number of
processors less two, at most five), that many local judge processes judge
the units before, the biggest first. With a `judge_hosts` table in
`recon.local.toml` the [judge hosts](bulk.md#judge-hosts) take part as for
the corpus, with the same rules for hosts which fail, for objects which a
host holds long and for the audit. `measure_workers = 1` keeps the
measurement serial in the command's own process, as before, and uses no
host.

Each unit is judged with the same code and the same inputs as in the serial
measurement: the original, the unit's object, the symbols appended after
the last unit and the runtime provider of the manifest
(`recon/unit_results.py`). Its result travels as plain data
(`match/plain.py`): the report as it is, and the witness of the joint check
with the identities of the program symbols in place of the symbols. The
measurement binds the witness to its own object and symbols and enters both
into its tables; the serial loop then finds every unit there and judges
none again. A result which JSON cannot carry unchanged (a tuple, a key
which is no string, a number which is not finite, a container which occurs
twice) is not sent. The measurement judges such a unit itself, as it does
every unit whose judging failed elsewhere and every unit whose result from a
local process is no valid plain result of its object, so that a failure is
raised where the serial measurement raises it. A host which gives such a
result is dropped, and its units are judged elsewhere. When the manifest has
an object for the last file record, the measurement judges that unit itself
first, because the appended symbols come from it. The joint check, the
ledger and the unit table stay serial.

The check before a promotion (`progress_match.proposal`) measures serially.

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
- **Individual binary maps** divide unique function bytes into 256 regions in
  address order. Blue indicates symbol density even where nothing matches.
  The colored strips show coverage within each region.

## Type inventory and compiler calibration

The type inventory counts distinct addresses of defined, named virtual tables
in one original binary. Multiple slots and classes can share a method.
Counting tables therefore gives no denominator for virtual method coverage.
The matcher does not yet establish that denominator or a whole-program
count of proven layouts. [Individual class studies](types.md) stay outside
the dashboard, including its snapshot and history.

The binary detail page separately shows [compiler calibration](dice.md#component-lifetime-validation)
when evidence exists for the registered plan. Only the selected setting goes
through the holdout. The component study also requires the corrected
wrapper controls. The dashboard replays those checks, the original anchors
and the independent probes against the saved objects before reporting
successful validation. A refresh keeps the published calibration when local
validation evidence is unavailable and lists `compiler` in `retained_studies`.
Calibration probes contribute no production credit.

## Compare a linked file

```sh
python3 -m recon progress --image bf2-linux-ia32 "$rebuilt"
```

Supply a separate rebuilt linked file. This optional diagnostic works even
for programs without a function matcher. It compares all bytes at identical
offsets, including headers and padding, and divides equal bytes by the longer
file size. Extra or missing bytes count as differences. A binary report
breaks the comparison down by original file-backed section, with remaining
bytes grouped together. The dashboard stores counts, date and file digests.
Raw image agreement grants no function credit.
