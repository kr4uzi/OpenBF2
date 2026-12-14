# Stream translation units on Linux ia32

The [stream comparison](../recon/stream_units.py) checks two complete
function populations against the configured executable. It retains the
[factory build](stream-lifetime.md) as an eight-unit control. The ninth
unit separates the seek helper from the memory stream. Both builds use
the same compiler, options and fixed probes.

Both stream units reach the conditional `complete` verdict with the
pinned startup object. The two comparisons below use identical stream
objects. The extra input establishes the target of a runtime relocation.

| Original file record | Functions without runtime | Functions with runtime | Function bytes with runtime |
| --- | ---: | ---: | ---: |
| `MemStream.cpp` (`33:4677`) | 54/55 | 55/55 | 1,640/1,640 |
| `StreamUtil.cpp` (`33:4509`) | 3/4 | 4/4 | 227/227 |
| **Combined** | **57/59** | **59/59** | **1,867/1,867** |

Without runtime evidence the eight-unit control supports 52 of these
identities, covering 1,527 bytes. The source changes add `calcSeek`,
the utility's cleanup and startup wrapper, and
`DummySyncResult<unsigned int>::addRef` and `queryInterface`. Those
five gains cover 208 bytes. Supplying the runtime object establishes
the remaining two initializers, another 132 bytes. It also settles the
initializer in the eight-unit control, which remains incomplete.

The linked layout determines the population before compilation. Weak
definitions count at their identified emission site. The comparison
checks each symbol identity, address, size and name, and rejects duplicate
or missing rows. Function bytes exclude padding and data. The independent
unit reports also cover data, types and ordering.

## Reproduce

Use the [ordered snapshot](abi.md#reproduce-the-comparison), disassembly
index, pinned reference headers, Linux ia32 executable and configured
compiler kit. The diagnostic uses the same [build host](remote.md) to
read the kit's startup object.

```sh
plan=targets/bf2-linux-ia32/memstream-interfaces.json
python3 -m recon types stream-units "$plan" >state/stream-units.json
report=$(python3 -c 'import json; print(json.load(open("state/stream-units.json"))["report"])')
python3 -B tests/stream_startup.py --measurement "$(dirname "$report")/after/measurement.json"
```

The printed report path locates the isolated study. Its directory holds
`candidate/` with the changed sources, `before/` and `after/` with build
measurements, and `MemStream.cpp.json` and `StreamUtil.cpp.json` with the
full unit verdicts. The `unaided/` subdirectory holds the same comparisons
without the startup input. The replay verifies both pairs of reports,
the measurement, matcher digest, objects and current compiler kit. The
isolated study leaves production receipts and progress unchanged.

The [unit command](match.md#runtime-data-supplied-by-a-separate-object)
also accepts these objects directly. With the original executable in
`$program`, the candidate object in `$object` and the report path above,
the following command compares the memory stream.

```sh
python3 -m match unit --program "$program" --object "$object" --file-record 4677 \
  --runtime "34=$(dirname "$report")/runtime/crtbegin.o" --json
```

For the utility object use file record `4509`. The runtime file record
`34` is selected by its local `__DTOR_LIST__` label. Two records share
the filename `crtstuff.c` in this comparison.

## What changed in the candidate

The [source transformation](../recon/stream_source.py) checks the input
hashes and the original file records. It places `calcSeek` (`33:28427`)
beside the file-local initializer named for it. The separate build of
the old body produced 112 bytes. Testing end-relative seeks before
current-relative seeks and combining the two end-offset checks reproduces
all 114 bytes. The subtraction of the converted negative offset is retained.

The implementation order follows the linked strong definitions. Virtual
declaration order stays fixed. All 25 order checks in `MemStream.cpp` and
five in `StreamUtil.cpp` pass. A volatile counter in
`DummySyncResult<unsigned int>` reproduces the 15-byte `addRef`. An
explicit read, decrement and store preserves the 42-byte `release`.
The 32-byte `queryInterface` uses two direct returns and an external
declaration of `IID_IAsyncResult`. Its value agrees with the original
four-byte read-only object. These are source choices that reproduce the
output. The original spelling and any thread-safety guarantees are unknown.

All 53 non-startup functions match, including the 26 emitted header
functions. The fixed probes remain at **51/67** and **5,046/9,350 bytes**.
The separate six factories and their registration caller retain **7/7**
and **1,978/1,978 bytes**. The comparison loses no previously verified
unit facts. The three possible registration file records remain ambiguous.

## What the runtime object establishes

Both objects contain a 16-byte cleanup and 31-byte wrapper. In the
66-byte initializers (`33:4679` and `33:4511`), an `R_386_32` field at
offset 45 refers to an undefined global `__dso_handle`. The executable
contains a hidden local symbol with that name (`33:10368`). With only
the stream objects the judge rejects both fields, leaving 62 of 64
relocations verified. Each initializer prevents exact coverage of its
enclosing code contribution.

The [startup input](../match/runtime.py) defines the handle at the
start of an eight-byte data contribution. A second local label, `p.0`,
independently locates its second word. That pointer targets `.dtors + 4`,
one past the input sentinel. The matcher checks the sentinel and its
linked terminator, then verifies the pointer, the full data contribution
and the hidden marker's location. All 64 relocation fields now agree.
The separate runtime unit remains incomplete. Its zero-size `p.0` label
has no independently comparable extent.

## What remains open

The final code gap between `BFConsole.cpp` (`33:10349`) and `crtstuff.c`
(`33:42`) contains 16 courier functions and five runtime functions.
The file records run in reverse order there. The [ownership check](../match/ownership.py)
places the two stream code contributions, each with three local anchors,
before a separate private code range intervenes. Each unit reports 21
conditional exclusions for the distant globals and claims none of them.

| File | Exact checks | Ordinary boundaries | Distant globals | Failed checks |
| --- | ---: | ---: | ---: | ---: |
| `MemStream.cpp` | 224 | 57 | 21 | 0 |
| `StreamUtil.cpp` | 22 | 94 | 21 | 0 |

The object-backed joint check with these two files and the startup
object remains open. Both stream reports replay successfully. All 21
global identities still require owners under `--all-units`. The runtime
unit and unsupplied neighbours also prevent whole-program closure.

An isolated `match all` manifest with file records 4509 and 4677 as
source inputs and 34 as a library independently reports 59 exact
functions, 1,867 exact function bytes, two complete units and a
`partial` joint state. The general compiler profile and production
totals stay unchanged.

## Inspect the isolated source tree

With the [stream compiler profile](dice.md#stream-compiler-profile)
measured, run the following command.

```sh
python3 -B -m recon types stream-stage --pilot
```

Open the printed `folder` under `state/stream-stage/`. The directory name
binds the profile, file hashes and build description. It contains
`build.json`, `report.json` and seven reconstructed files.

```text
src/Core/Debug.h
src/Core/IBase.h
src/Core/Ids.h
src/IO/Stream/IStream.h
src/IO/Stream/MemStream.h
src/IO/Stream/MemStream.cpp
src/IO/Stream/StreamUtil.cpp
```

The [generator](../recon/stream_tree.py) checks every input digest, removes
unused declarations and replaces seven expanded diagnostic expressions
with `BF_ASSERT(condition)`. The macro captures the call location and
stringizes the condition in `Core/Debug.h`. Its false release switch
keeps the [diagnostic temporaries](stream-frames.md) visible during
compilation. The name and definition are reconstruction choices. The
generator supplies this fixed definition after checking variable content.
Workers can call the macro. The header itself requires separate review
because ordinary header proposals cannot define macros.

The [staging check](../recon/stream_stage.py) replays the selected study
for each record, then performs a fresh build in a private tree using
`src` and `include` search paths. It verifies project dependencies, compiler
identity and the runtime input. Both complete objects have the same hashes
as the discovery builds with expanded diagnostics. Both pass the conditional
unit comparisons above.

The staging command uses the historical stream study. Without `--pilot`
it requires that study to pass independent validation. Both staging modes
are isolated and use a whole-unit build description without body slots.

## Production comparison

The [component lifetime study](dice.md#component-lifetime-validation)
validated the settings for these two file records. The automatic installation
replayed both complete objects and their runtime provider, then generated
[the production mapping](../targets/bf2-linux-ia32/build.json) and the
[installation receipt](../results/headers/stream-bootstrap.json).
The source files live under [src/IO/Stream](../src/IO/Stream).
The production matcher credits 59 functions and 1,867 unique bytes.
The 22 marked worker bodies are a subset of those functions.

Rebuild the production measurement and check it against the dashboard with
the original and compiler kit available.

```sh
python3 -B -m recon build bf2-linux-ia32
python3 -B -m recon progress --measure bf2-linux-ia32 --check
```
