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
