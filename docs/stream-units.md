# Stream translation units on Linux ia32

The [stream comparison](../recon/stream_units.py) checks two complete
function populations against the configured executable. It retains the
[factory build](stream-lifetime.md) as an eight-unit control. The ninth
unit separates the seek helper from the memory stream. Both builds use
the same compiler, options and fixed probes.

| Original file record | Supported functions | Supported function bytes | Unit verdict |
| --- | ---: | ---: | --- |
| `MemStream.cpp` (`33:4677`) | 54/55 | 1,574/1,640 | Incomplete |
| `StreamUtil.cpp` (`33:4509`) | 3/4 | 161/227 | Incomplete |
| **Combined** | **57/59** | **1,735/1,867** | **0/2 complete** |

The control supported 52 of these identities, covering 1,527 bytes.
The five gains are `calcSeek`, the utility's cleanup and startup wrapper,
and `DummySyncResult<unsigned int>::addRef` and `queryInterface`.
Together they account for 208 additional bytes.

The linked layout determines the population before compilation. Weak
definitions count at their identified emission site. The comparison
checks each symbol identity, address, size and name, and rejects duplicate
or missing rows. Function bytes exclude padding and data. The two pending
functions contribute no supported bytes even though their plain bytes
agree. The independent unit reports also cover data, types and ordering.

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
full unit verdicts. A study status of `measured` means its controls held.
Check each unit's `state` for completion. No model, production receipts
or progress updates are involved.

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

## Why both units remain incomplete

Each object has a matching 16-byte cleanup and 31-byte wrapper. The
66-byte initializer in each (`33:4679` and `33:4511`) has one differing
`R_386_32` field at offset 45. Across all 59 functions, 62 of 64 relocation
fields agree and there are zero differing plain bytes. Each initializer
also prevents exact coverage of its enclosing `.text` contribution.

The [startup diagnostic](../tests/stream_startup.py) checks the actual
objects, measurement, kit and original. Each object refers to an undefined
global `__dso_handle`. The linked field contains the address of a hidden
local symbol with that name (`33:10368`). Its definition in `crtbegin.o`
has size zero. [The judge](match.md) requires an exact containing
contribution to establish its location.

The first four bytes of that eight-byte data contribution are zero.
The pointer at `p.0` in the second word refers to `.dtors + 4`, one past
the verified four-byte destructor list contribution. Its linked value
equals `__DTOR_END__`. The judge leaves the target and the enclosing
data unverified. The diagnostic checks this arithmetic without changing
the verdict.

For a joint check, select `crtstuff.c` file record `34` for `crtbegin.o`.
The name alone is ambiguous. Supplying the object and its unit report
alongside the two streams to `match boundaries` still leaves all three
unit comparisons open.

Both reports also contain the same 21 unverified `extent` rows. These
are 16 courier functions and five runtime functions in the final code
gap between `BFConsole.cpp` (`33:10349`) and `crtstuff.c` (`33:42`).
Their file records run in reverse order across that gap. The
[ownership check](../match/ownership.py) cannot assign those globals
to a reliable range of files. Each unit reports them once. They add
no stream functions to the denominator.
