# Windows checks on shared production sources

The Windows diagnostic compiles the marked C++ sources from the Linux
production mapping and compares individual methods with the original
Windows dedicated server. All Windows locations and lengths are provisional.
Even a score of 100% gives **zero Windows match credit**.

## Run and replay

Use the configured build host with the installed `msvc1310` kit. The host
needs the repository's kit runner and matching kit locks. The coordinator
needs the Linux ia32 and Windows dedicated originals, the Linux disassembly
index and the pinned reference for the [retail study](retail.md).

```sh
python3 -m recon auto windows --compile
python3 -m recon auto windows
```

The first command requests a fresh build. The second replays the latest
comparison for the same source and compiler inputs locally. The JSON
`report` field points to the detailed observations beside `results.json`
and the saved objects under `state/windows/`. A replay rereads the originals,
regenerates the ranges, checks the recorded commands, kit pins, source and
object digests, and requires the same report. It cannot independently
inspect the original container or authenticate a private record.

The `measured` status means every compilation returned a usable object and
at least one method received a score. Individual differences still appear
in the report. A failed compilation or unusable object gives `partial` when
another method has a score. No scores gives `blocked`. Both exit with code 1.
The diagnostic leaves the Linux queue, sources, compiler profiles, match
ledgers and dashboard unchanged.

An automatic supervisor pass with `--windows` uses the same checks. For a
new set of source bytes, kit locks or commands it requests a build. A
saved compilation failure replays like any other result. An inconsistent
record blocks replay and cannot silently trigger a replacement build.

## Measured coverage

The seven shared sources compiled with 59 marked Linux methods. A fresh
Windows build and an offline replay both reported `measured` with identical
observations. All 37 unscored methods lack supported independent ranges.

| Source | Marked | Scored | Different | All bytes agree |
| --- | ---: | ---: | ---: | ---: |
| MemStream.cpp | 21 | 19 | 10 | 9 |
| ActionBuffer.cpp | 5 | 3 | 2 | 1 |
| StreamUtil.cpp | 1 | 0 | 0 | 0 |
| ClientInfo.cpp | 4 | 0 | 0 | 0 |
| DemoAvailableInfo.cpp | 9 | 0 | 0 | 0 |
| StatsMonitor.cpp | 2 | 0 | 0 | 0 |
| MapInfo.cpp | 17 | 0 | 0 | 0 |
| **Total** | **59** | **22** | **12** | **10** |

The ten full agreements cover just 45 bytes. All remain unverified.
Across the 22 scored methods, the original ranges cover 816 bytes and
the object functions cover 788 bytes. Eleven relocation fields remain
unresolved.

The Windows vector iterator lacks the `base()` extension. Using the
address of the first serialized byte in `MapInfo::getNetBuffer` preserves
the complete Linux object and all 17 marked method matches. The constructor
marks the buffer dirty. Only the writer clears the flag after serialization.

Calling conventions still limit range discovery. The sole call
in the proposed Windows `MemStream::seek` leads
to a callee that pops eight argument bytes. The Linux method calls
`calcSeek`, whose shared declaration uses caller cleanup under these
Windows settings. The caller relationship alone cannot establish a
compatible Windows identity.

## Scope and evidence

The runner accepts 1–16 source files with distinct object basenames,
up to 512 marked methods and 512 source and header files, at most 1 MiB
each and 16 MiB total. The only supported project include root is `src/`.
The reader rechecks each marked function against the Linux file record,
original symbol, indexed prototype and derived source markers. A shared
header change creates a new input set. The compiler receives the same
source bytes, including markers, in a read-only checkout in the disposable
runner. It uses `/c /O2 /MD /DDEDICATED=1`. These are comparison settings.
Historical options remain unknown.

The range selection runs before opening candidate objects. It uses two
independent sources of evidence.

* The original-to-original [retail study](retail.md) supplies uniquely
  declared methods with corroborated ranges. Constructors and destructors
  with multiple Linux ABI variants are excluded.
* The [stream reader](../recon/windows_streams.py) locates a single
  MemStream primary table by named interface IDs and requires both
  capability checks. It checks the secondary prefix through receiver
  adjustments, confirms the cleanup routine restores both table pointers
  and checks the extra Linux async slots against their named thunk targets.
  The shared header supplies the proposed Microsoft decorated names.
  This relies on projected virtual ordering and matching argument types.
  It cannot prove return types or recover a retail public name. Only
  unshared entries in the indexed runs with fully traversed, contiguous,
  forward-only control flow and consistent return cleanup receive ranges.

The [independent PE/COFF judge](windows-match.md) reports unmatched bytes,
size differences and unresolved relocation fields. Methods without an
independent range, with an unsupported signature or with a failed object
remain in the denominator with no percentage. A trusted retail database
with procedure lengths and function publics is still missing. Linked
translation unit ownership and complete Windows unit checks remain open.

## Independent image checks

The [additional comparisons](../recon/auto_windows.py) reuse those saved
dedicated-server objects. They leave the original 22-method replay intact.
These settings may differ from client, diagnostic and editor settings.
The following local check requires the saved compilation for the current
production sources. It invokes no compiler.

```sh
python3 -m recon auto windows --program bf2-w32ded
python3 -m recon auto windows --program bf2-client
python3 -m recon auto windows --program BF2_r.exe
python3 -m recon auto windows --program editor-engine
```

The program selects one registered 32-bit PE from the inventory or the
client's diagnostic counterpart from the editor extraction lock.
The report includes the image digest, source mapping, compilation digest,
judge digest and proposed locations. A changed input or result produces
a distinct report under `state/windows-identification/`. If a record for
the same result already exists it must agree byte for byte. Running the
same command again rechecks the same inputs. The editor engine has no
scored shared methods and returns `blocked` with exit code 1.

Measurements with the same seven sources and 59 marked methods gave the
following per-image results. The same method can appear on several rows.

| Image | Scored | Proposed original bytes | Full byte agreements | Exact |
| --- | ---: | ---: | ---: | ---: |
| Dedicated server | 28 | 1,836 | 10 | 0 |
| Retail client | 15 | 1,549 | 2 | 0 |
| Diagnostic client | 17 | 788 | 9 | 0 |
| Editor engine | 0 | 0 | 0 | 0 |

The [buffer reader](../recon/windows_buffers.py) extends dedicated coverage
by six methods and finds the same six in the retail client. It pairs the
pointer and size getters for MapInfo and DemoAvailableInfo with their
writers. Each pair must test the same dirty flag and call one writer.
Two occurrences of a resize constant and the relative dirty-flag offset
come from the named Linux methods. Both PE writers must agree on three
helper destinations. The reader checks reachable instructions and return
flow, allowing one recognized alignment instruction between blocks.
The six scores range from 0.38% to 20%. The diagnostic client lacks the
same MapInfo discriminator, so the buffer reader withholds both pairs.
Its 17 ranges come exclusively from the stream reader.

The [export reader](../recon/windows_exports.py) also runs without
objects or Linux input through `windows_exports.identify(config, program)`.
It records executable entries, excludes forwarded exports and keeps
data separate. Aliases, overlapping ordinal entries, unsupported flow and
gaps prevent a proposed range. A direct call records a destination only.
The editor engine has 131 named code entries and 32 data exports. The
bounded decoder finds 114 provisional extents. None yielded a comparison
against the seven shared units. Even for a named export, inferred length
leaves the procedure boundary unverified.

## Independent placement checks for stripped images

`summary.validation` on each `--program` result links a separate report
to the original comparison digest. The supervisor retains that summary.
The [checker](../recon/windows_validation.py) runs after the unchanged
matcher. It never feeds candidate-derived addresses back into scoring.

The [second search](../recon/windows_witness.py) receives the PE and
shared COFF objects without the Linux names, proposed RVAs or lengths.
It uses two types of evidence.

* A read-only COFF virtual table supplies decorated method names through
  DIR32 relocations. The search examines aligned HIGHLOW pointer runs in
  the original. It withholds the selected slot and other slots with its
  body. A single window must agree on four or more distinct remaining
  relocation-free bodies totalling at least 16 bytes. Aliased entries and
  competing windows block corroboration.
* The two getter objects must each have a single external procedure
  REL32 with zero addend. Each getter must occur once when allowing its
  original byte test or one equivalent test and following the relative
  call. Two different getters must reach the same writer. Multiple
  targets or a shared target across names invalidate the association.

The checker compares those predictions with the original range hints.
It checks qualified ownership and constness, unique candidate definitions,
and return flow from the entry without a supplied length. Both traversals
use the same basic IA32 instruction-length helper. Unsupported jumps,
interior entry references and base relocations overlapping a direct call
displacement block the check. **High** means independent placement with
consistent decoded return cleanup on both sides. **Medium** has independent
placement with unsupported candidate flow. **Low** has a reproduced
boundary only. These labels describe address evidence. They imply no
agreement on bytes, calling convention beyond the observed cleanup,
linker binding or method semantics.

| Image | High | Medium | Boundary only | Rejected | Negative controls rejected |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dedicated server | 20 | 1 | 7 | 0 | 35 |
| Retail client | 12 | 1 | 2 | 0 | 21 |
| Diagnostic client | 13 | 0 | 4 | 0 | 17 |

Across the three images the checker rejected 60 one-byte length
extensions and 13 address substitutions using another method with
the same short name. These controls test rejection rules on the measured
ranges. They cannot estimate the rate of wrong identifications in the
unmeasured code. EditorEngine had no proposed shared ranges to check.

## Scheduling editor and shared exports

`auto schedule` includes the registered PE programs in `windows.programs`.
It lists unavailable inputs separately. A diagnostic build can supply
evidence but cannot enter the target queue. The scheduler counts shared
decorated names only among independently bounded exports. An unqualified
name such as `LoadPlugin` can refer to a different implementation in each
plugin.

Use `auto targets` for isolated source hypotheses that do not require a
shared production unit. It accepts a registered PE program. Omitting the
program considers all registered PE targets with the editor engine first.
The default is one probe. A command can request up to 16.

```sh
python3 -m recon auto targets --program editor-engine --units 3 --compile
python3 -m recon auto targets --program editor-engine --units 3
```

The first command can compile missing probes with the checked Windows kit
using `/O2 /MD` without the dedicated-server definition. The second replays
the saved object, source and comparison offline. A matching source and
compile command can share one compilation across images. Each original
image, entry and range still needs an independent comparison. The source
and report stay under `state/auto-targets/`. Partial classes never supply
production headers or proof of a full class layout.

The editor engine has 32 candidate copy assignments. The initial three
five-byte bodies return the destination object. All 15 bytes agreed on
build and replay. The four-byte stack adjustment and decorated method
names support this hypothesis. Other operations, field layout and
original source ownership remain unresolved. The original extents are
provisional. No probe updates a ledger.

For `CBF2VoipServer::IsRunning`, the editor and retail DLLs shared one
compiled object. Both three-byte ranges agreed in separate measurements
and replayed offline. This checks a getter hypothesis, including its
assumed member location. The remaining class layout is unknown.
