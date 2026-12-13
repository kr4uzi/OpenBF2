# Windows function matching

The [independent judge](match.md) compares i386 COFF procedures to code
in a linked PE32 image. It reads local files and never loads a binary.
Use the exact decorated name from the object, or select all its named
function definitions.

```sh
python3 -m match function --program IMAGE --object OBJECT --pdb DATABASE --name SYMBOL
python3 -m match function --program IMAGE --object OBJECT --pdb DATABASE --all --json
```

## Evidence for an exact match

1. The PE must have a unique RSDS record. The supplied MSF 7 database
   must match its GUID and age. Its debug information must describe an
   i386 link with the same age. The reader checks section addresses and
   backed sizes against the image when the database supplies section
   headers. It rejects incremental links, stripped debug records and
   address remapping through OMAP.
2. A unique function public (`S_PUB32`) supplies the decorated name.
   A global procedure (`S_GPROC32`) at the same section and offset
   supplies its length. The entire range must be backed by executable
   bytes in one section. Public aliases, interior entries, duplicate
   names and overlapping procedures block identification. A nearby
   symbol or a run of alignment bytes cannot supply a length.
3. The object must define a unique external procedure. The supported
   size records are an auxiliary function `TotalSize` or one complete
   code COMDAT containing only that definition. The reader checks the
   section definition and, where present, the supported group of line
   numbers and function markers. It preserves trailing bytes.
4. Both lengths and every ordinary byte must agree. Every relocation
   must also resolve independently to its named procedure. This is
   a function verdict. It gives no unit ownership or compiler profile
   verdict.

The caller supplies the original image and the corresponding trusted
database. A GUID and age check detects mismatched pairs. Authenticity
of the files is a separate input requirement.

## Relocation fields

The judge reconstructs a target RVA from the four original bytes at the
candidate field offset. Arithmetic is modulo 2³².

| COFF kind | Original target RVA |
| --- | --- |
| `REL32` | Field value plus the RVA immediately after the field |
| `DIR32` | Field value minus the preferred image base |
| `DIR32NB` | Field value |

The result must equal the verified target procedure's RVA plus the
object addend, within that procedure. The candidate reference must be
external and compatible with a procedure. Local references, data symbols,
unproven imports and out-of-range addends remain unresolved. When an
`__imp_` reference lands on a named import slot, `original_import`
reports the DLL and imported symbol. The object alone cannot prove
which import library would supply the reference. Unrecognized
relocations, overlapping fields and fields straddling candidate boundaries
make that definition unusable.

A relocation earns all four bytes only when its target check succeeds.
The score divides the number of equal bytes by the larger function
length. A concrete difference takes precedence over an unresolved target.
Use JSON for the first differing offset, plain difference count, candidate
size evidence, relocation offsets, candidate symbols, addends, original
target RVAs and individual reasons. A field beyond the proposed original
end reports a size conflict without reading past it.

## Diagnostics without symbols

For the three dedicated server pilot classes,
`python3 -m recon retail bf2-w32ded` produces a provisional range file
from the [original call relationships and types](retail.md). Pass the
reported `ranges.json` path to the command below.

```sh
python3 -m match function --program IMAGE --object OBJECT --hints RANGES --name SYMBOL --json
```

A [version 1 range file](../targets/bf2-w32ded/three-hints.json) pins the
full PE SHA-256. Each decorated name has an integer `rva`, positive
`size` and an `evidence` description. Ranges must be disjoint and backed
by executable bytes. The CLI accepts either `--hints` or `--pdb`.
A hint cannot establish identity, length or relocation equality.
`verified_boundary` stays false. Even full byte agreement yields
`unverified`. With no location evidence the score is null.

The command exits with 0 for all exact results, 1 for differences or
unverified results, and 2 for unusable inputs or definitions. See the
[three-unit comparison](three-units.md#windows-retail-comparison) for
the limits of the retail evidence.

## Linked control

Build the [four-function control](../tests/windows_control.py) on the
configured kit host with the pinned `msvc1310` installation. The generator
uses a disposable offline runner, separate code sections, embedded debug
information and a non-incremental link with folding disabled. It writes
only the local control files under `state/windows-control/`. The generated
executable is never run.

```sh
PYTHONPATH=. python3 -B tests/windows_control.py
```

The following checks run offline wherever the three saved files are
available at that relative path.

```sh
PYTHONPATH=. python3 -B tests/windows_control.py --check
python3 -m match function --program state/windows-control/control.exe \
  --object state/windows-control/control.obj --pdb state/windows-control/control.pdb --all
```

All four functions matched across 73 bytes, including three named
`REL32` calls. In-memory changes to the object exposed a constant
difference at offset 8 and a changed callee at offset 7 with all plain
bytes unchanged. The judge rejected the mismatched database identity.
These checks exercise the comparison rules independently of game code.
