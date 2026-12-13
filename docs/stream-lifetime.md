# Stream destructors and factory registration

The [interface plan](../targets/bf2-linux-ia32/memstream-interfaces.json)
matches all **26 virtual targets** of `MemStream` on Linux ia32, all
15 adjustment thunks and all six observed field ranges. Both constructors
and all three destructor variants match. The separate registration build
reproduces the factory's weak binding and the code that takes its address.

## Reproduce

Use the [ordered snapshot](abi.md#reproduce-the-comparison), configured
original, pinned Linux compiler kit and disassembly index. The factory
comparison also reads six headers from the configured local reference
commit. Neither command submits model requests or publishes source.

```sh
python3 -m recon types check targets/bf2-linux-ia32/memstream-interfaces.json
python3 -m recon types factories targets/bf2-linux-ia32/memstream-interfaces.json
```

The first command builds the pinned seven units and their proposed changes.
Its proposal directory contains `proposal.h`, `definition.cpp`, `Ids.h` and
the three other revised headers at their relative paths. Its type ledger
describes that seven-unit build, where the factory still has a binding
conflict. The second command rebuilds the proposal and tests an eighth
unit. Its `factories/report.json` records both comparisons, the moved
definition, registration references and remaining ownership candidates.
The additional source changes are in `factories/candidate/`.

## Which declarations matter

The [assertion proposal](stream-frames.md) emits two extra stores of
the `IBase` table pointer in each `MemStream` destructor. The original
contains the `IBase` runtime type information (RTTI) and type name but
has no named `IBase` vtable definition.

The [interface transformation](../recon/stream_interfaces.py) removes
empty nonvirtual destructors from `IBase`, six stream interfaces and
`ICameraObject`. The implicit destructors are public. This changes access
from the protected declarations in the reference. The binary comparison
cannot recover the original access policy. The concrete virtual
`MemStream` destructor and its buffer deletion remain unchanged.

Changing the base and stream interfaces alone loses verified `IBase`
RTTI in Camera. The candidate also defines the six existing weak
`ICameraObject` defaults in the header. Camera then emits the interface
RTTI and retains both linked `IBase` records. The isolated snapshot
excludes the reference file containing the separate default definitions.

An order check over data with no paired original symbols compares no
positions. The [engine](../recon/assessment.py) omits that empty ordering
claim from the facts it preserves when the section name is unambiguous.
It retains paired singletons, mixed sections, duplicate labels, bindings,
contents and spans. This distinction matters for the extra `IBase` table.
The independent judge and its verdicts are unchanged.

| Matched definition | Original symbol | Bytes |
| --- | --- | ---: |
| MemStream base destructor | `33:41290` | 43 |
| MemStream complete destructor | `33:65617` | 43 |
| MemStream deleting destructor | `33:59974` | 58 |
| `DummySyncResult<unsigned int>::release` | `33:60300` | 42 |
| Camera complete destructor | `33:52525` | 178 |
| Camera deleting destructor | `33:28361` | 182 |
| ICameraObject::allowCameraModeCycle | `33:16449` | 10 |
| ICameraObject::isOverheadCamera | `33:65571` | 7 |

Rechecking the assertion and interface proposals with the same engine
retains every prior verified fact across the seven units. The eight
additional functions cover **563 unique bytes**. Only the complete
`MemStream` destructor belongs to the fixed probes. The stream subset
reaches **10/10 and 659/659 bytes**. The whole set moves from 50/67 to
**51/67** and from 5,003 to **5,046 of 9,350 bytes**. Compiler selection
and production totals are unchanged.

## Where the factory is emitted

An out-of-line definition in `MemStream.cpp` reproduces the 89-byte
body but emits a global symbol. Making that definition inline in the
same file leaves it unused. The [registration reader](../recon/stream_registration.py)
checks six original name, class identifier and function pointer stores
in `FileModule::getClassList`. It also checks allocation requests,
construction and dispatch in each original weak factory.

The [consumer build](../recon/stream_factory.py) moves the definition
to the registration context. It uses the recovered factory pattern for
all six classes in registration order. The consumer passes each class
identifier, name and factory address to a `ClassRegInfo` constructor.
The other classes use [reference declarations](../recon/stream_peers.py)
sufficient for this build. Their full layouts and virtual tables remain
unproved.

Emitting the stream factory first produced the correct weak binding but
two different register encodings in its outer-object check. Emitting
the four preceding factories first reproduced both bytes with the same
compiler options.

| Registered class | Factory symbol | Pointer offset in getClassList | Factory bytes |
| --- | --- | ---: | ---: |
| FileManager | `33:54886` | 68 | 89 |
| FileChangeManager | `33:41266` | 201 | 89 |
| UnixFileSystem | `33:39084` | 334 | 89 |
| ZipArchiveHandler | `33:62299` | 467 | 95 |
| MemStream | `33:36766` | 600 | 89 |
| BufferedStream | `33:56478` | 733 | 89 |

All six factories and the 1,438-byte consumer `33:64488` match across
**1,978 unique bytes and 67 relocation fields**. This is a separate
comparison. The fixed probe set stays at 51/67. The report records
the loss of the local body in `MemStream.cpp` and requires the same
original identity, exact body and correct binding in the consumer.
Any further local loss blocks the comparison.

## Limits

The selected candidate is `ModuleFile.cpp` (`33:5514`). The original
file records also permit `ModuleNetwork.cpp` and `ModuleInput.cpp`.
The registration reference establishes the caller. Distinguishing
the three file records needs additional evidence at their boundaries.

Both translation units remain incomplete. The stream object still has
differences in `calcSeek` placement, startup code, function and thunk
order, and `DummySyncResult<unsigned int>::addRef` and `queryInterface`.
The linked layout places the 114-byte `calcSeek` (`33:28427`) within
`StreamUtil.cpp` (`33:4509`). The snapshot defines it in `MemStream.cpp`.
The registration object has unresolved string coverage and a differing
vector insertion helper. These measurements establish no production
receipt or unique original compiler command.
