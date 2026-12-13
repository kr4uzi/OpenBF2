# TinyXML in the Linux ia32 executable

[The calibration declaration](../targets/bf2-linux-ia32/tinyxml.json) tests
two C++ settings on a fixed source candidate. It supplies **partial evidence**
only. The source identity remains uncertain, file ownership is incomplete
and this declaration contains no game probes. Neither experiment can validate
a production profile.

## Evidence and eligibility

The executable contains four consecutive TinyXML file records. The independent
layout analysis places all four in a gap between functions with local ownership
in `XMLParser.cpp` and `AntiHacks.cpp`. No local function anchors a boundary
inside that gap. A second, much wider candidate region also touches these files.

The declaration proposes owners for all 149 strong global TinyXML functions.
Their order agrees with the three groups of out-of-line definitions in the
pinned sources. `tinyxmlerror.cpp` defines the error string table. Scoped
`__PRETTY_FUNCTION__` objects at indices 2831–2833, 2835–2843 and 2846–2854
corroborate the grouping. Assignment entries list the matching member and
source locations, including overloads. For `TiXmlString::operator==` the
definition at line 263 supplies the string overload. Line 236 is commented
out and line 279 takes a character pointer. Each symbol still requires its
own independent name, byte and relocation checks.

| File record or status | File | Symbols | Distinct sized addresses | Unique code bytes |
| --- | --- | ---: | ---: | ---: |
| 33:2830 | `tinystr.cpp` | 12 | 12 | 1,843 |
| 33:2834 | `tinyxml.cpp` | 117 | 117 | 12,557 |
| 33:2844 | `tinyxmlerror.cpp` | 0 | 0 | 0 |
| 33:2845 | `tinyxmlparser.cpp` | 20 | 20 | 8,362 |
| Unresolved ownership | | 58 | 56 | 6,149 |
| **Total** | | **207** | **205** | **28,911** |

The 58 unresolved symbols include 16 weak TinyXML definitions and 42 other
names retained by the layout rules. `__stat` and `stat` share one address.
`__i686.get_pc_thunk.bx` has zero size and is ineligible. The denominator
keeps all 205 distinct sized addresses, including the 56 ambiguous ones.
The table measures the frozen corpus before compilation. It gives no match
rate for the whole library.

## Source and options

The six files come verbatim from the pinned reference commit. The three
version constants in `tinyxml.h` give 2.3.4. The candidate already differs
from the linked interface. Symbol `33:53458` ends in `6appendEPKci`, encoding
a signed `int` length. The pinned `tinystr.cpp` at line 128 takes `size_t`.
Build options alone cannot explain that signature difference. No patch is
applied. An exact upstream release and any historical patches remain open.

The original contains `TiXmlString`, `TiXmlOutStream`, type information and
assertion strings. Both experiments leave `TIXML_USE_STL` and `NDEBUG`
undefined and retain the kit's default RTTI and exception settings. Quoted
headers resolve beside the sources. System headers come from the pinned kit.
The compiler sees `/checkout/cache/calibration-inputs/TinyXML/` followed by
the filename. The executable carries relative `External/TinyXML/` paths.
That difference can affect assertion data and remains visible to the judge.

All 149 assigned functions start on 16-byte boundaries and begin with the
byte `55`. Of those, 121 start with `55 89 e5`. This motivates testing
`-falign-functions=16` and `-fno-omit-frame-pointer` on the non-PIC path.
Experiment 1 adds `-O2`, experiment 2 adds `-O3`. CPU tuning and other
settings stay at kit defaults. These observations cannot identify a unique
historical command line.

## Measured results

Both settings compiled all four translation units. The frozen denominator
contains 205 eligible addresses and 28,911 unique code bytes. The final
three columns below count symbol rows, so they include the alias.

| Setting | Exact addresses | Exact bytes | Different | Ambiguous | Unusable |
| --- | ---: | ---: | ---: | ---: | ---: |
| `-O2` | 53 | 4,486 | 93 | 57 | 3 |
| `-O3` | 2 | 88 | 144 | 57 | 3 |

Both builds lack the original definitions for `33:53458` and the two
const `IterateChildren` overloads at `33:18903` and `33:68184`. The
candidate's const overloads take pointers to const nodes. One additional
zero-sized symbol is ineligible. Neither setting passes the library gate.
These counts apply only to this corpus. No game probes enter the table.

The measured inputs have digest
`174840772d1d9a3dd2f00130824afaf9a19ed850a60b5c08e3184fdc3c891d25`.
The driver SHA-256 is
`d9e62517136674970f05ac6faab739966c76c64c909b83c021a083f43e3fecec`.
Check the local `inputs.json` for the full identity. A different image ID
or engine revision can change the evidence directory.

## Reproduction

Configure `originals.linux_ia32` and install the pinned `gcc336-i386` kit as
described in [toolchains.md](toolchains.md). With the reference commit
available locally, run the following from the checkout root. It reads Git
objects directly, checks every pin, and refuses to replace different files.

```sh
python3 - <<'PY'
from hashlib import sha256
from pathlib import Path
import subprocess
from match import ELF
from recon import calibration
from recon.config import Config

config = Config('.')
doc, axes = calibration.declaration(config, 'targets/bf2-linux-ia32/tinyxml.json')
commit = 'f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582'
folder = Path('cache/calibration-inputs/TinyXML')
folder.mkdir(parents=True, exist_ok=True)
for name, expected in doc['pins'].items():
    path = folder / Path(name).name
    data = subprocess.check_output(['git', 'show', commit+':Code/BF2/External/TinyXML/'+path.name])
    if sha256(data).hexdigest() != expected or path.is_symlink():
        raise SystemExit('Invalid input '+name)
    if path.exists():
        if path.read_bytes() != data:
            raise SystemExit('Different local file '+name)
    else:
        with path.open('xb') as out:
            out.write(data)

program = ELF.read(config.original(doc['program']))
if sha256(program.data).hexdigest() != doc['program_sha256']:
    raise SystemExit('Different executable')
records = calibration.records_for(program, doc)
rows, probes, units = calibration.corpus(program, doc, records)
sized = [r for r in rows.values() if r['size']]
print(len(rows), len({r['address'] for r in sized}),
      calibration.unique_bytes((r['address'], r['size']) for r in sized))
PY
```

The inventory prints `207 205 28911`. Run the [bounded search](calibration.md)
with the following command. Repeating it reuses saved experiments.

```sh
python3 -m recon flagsearch targets/bf2-linux-ia32/tinyxml.json --limit 2
```
