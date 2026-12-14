# TinyXML in the Linux ia32 executable

[The reference study](../targets/bf2-linux-ia32/tinyxml.json), the
[API study](#api-study), the [string conversion study](#string-conversion-study)
and the [fixed game setting](#fixed-game-setting) use the same frozen inventory.
They supply partial evidence.
Source identity remains uncertain and file ownership is incomplete.
These declarations contain no game probes and cannot validate a production profile.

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

## Unmodified reference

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

### Measured results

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
The judge digest was
`c30316a91659766a70957b51c8b7c239dba52fe3efada0984aec42c8f186a494`.
The driver SHA-256 is
`d9e62517136674970f05ac6faab739966c76c64c909b83c021a083f43e3fecec`.
Check the local `inputs.json` for the full identity. A different image ID
or engine revision can change the evidence directory.

### Reproduction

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

## API study

The pinned reference's `Code/BF2/External/TinyXML/changes.txt` records a
change in 2.3.3 from mutable pointers returned by const members to paired
const and non-const accessors. It lists more const and type changes in
2.3.4. Its generated `docs/tinystr_8h-source.html` and
`docs/tinyxml_8h-source.html` agree with the reference headers. The local
history for this directory has a single import. The executable is consistent
with an earlier interface, but these clues cannot distinguish an earlier
release from a modified copy or identify a particular patch level.

The [API patch](../targets/bf2-linux-ia32/tinyxml-api.patch) tests a narrow
hypothesis about the three missing definitions.

* `33:53458` is `_ZN11TiXmlString6appendEPKci`. Use `int` for the length in
  the declaration and definition, leaving the loop's unsigned comparison
  in place.
* `33:18903` and `33:68184` are const members ending in `EPS_` and
  `EPKcPS_`. Both accept a mutable `TiXmlNode*`. Their scoped assertion
  strings at `33:2839` and `33:2840` also show a mutable `TiXmlNode*`
  return type, a detail omitted from the mangled names.
* The named overload transfers control to the const members
  `NextSibling(const char*)` at `33:52383` and `FirstChild(const char*)`
  at `33:26543`. The original has no corresponding non-const definitions.
  The patch uses one const member returning a mutable pointer for each of
  these accessors and their inline forms. This keeps the direct returns
  in `IterateChildren` type-correct. The forwarding overload for STL uses
  the same pointer type. STL remains disabled.

The patch leaves the two other translation units unchanged. All assignment
line numbers still refer to the unmodified reference. The file records, 149
proposed assignments and 58 unresolved symbols are identical in both studies.
The source path changes to `/checkout/cache/calibration-inputs/TinyXML-api/`.
The fixed flags, macros and include settings stay the same. Both settings
use `-O2`, which yielded more exact functions in the reference study.
The second adds `-march=i686`. Neither setting establishes the original
command line.

### Measured results

Both settings built all four units. The same 205 eligible addresses span
28,911 bytes. The last three columns count symbol rows. The zero-sized
symbol remains ineligible.

| Setting | Exact addresses | Exact bytes | Different | Ambiguous | Unusable |
| --- | ---: | ---: | ---: | ---: | ---: |
| `-O2` | 56 | 4,908 | 93 | 57 | 0 |
| `-O2 -march=i686` | 68 | 6,403 | 81 | 57 | 0 |

All three missing names now resolve. The 249-byte `append` is exact in both
builds. With `-march=i686`, both `IterateChildren` functions match in size
(76 and 85 bytes) and their assertion signatures match. Each still differs
in one plain byte and one data relocation. The line arguments to
`__assert_fail` are 344 and 357 in the original, 359 and 372 in the candidate.
The path relocation targets `External/TinyXML/tinyxml.cpp` in the original
and `/checkout/cache/calibration-inputs/TinyXML-api/tinyxml.cpp` in the
candidate. Both remain **different**.

Other differences extend beyond assertion metadata. For example, the
two named child and sibling accessors each measure 125 bytes in the
executable and 71 bytes in both builds. The exact upstream version,
the remaining API differences and the unresolved file boundaries need
independent evidence. The best setting reaches 33.2% of eligible addresses,
below the 95% gate even before considering those uncertainties.

The measured input digest is
`21c64a28563fbfc56e97f935d59a116edfdca9067074381ae84bcf8440d3f82d`.
The judge digest is
`de85c089d5cffdd20c9d182bf78bde68729c4cff4ce0d8a13ad02b3885d1140f`.
The driver digest matches the reference study. A repeat with identical
compiler inputs across the two judge revisions produced the same object
hashes and all 207 symbol results for each setting.

### Reproduction

With the same prerequisites as the reference study and a local `patch`
command, run these commands from the checkout root. The
[preparation script](../tests/prepare_tinyxml.py) checks the original
declaration, six unmodified Git blobs, patch and six final file hashes.
It refuses differing local files. It writes separate inputs and a manifest
that pins the patch alongside the compiler inputs. The manifest SHA-256 is
`3ceaaf0a759e9a781e9a972542c2cefcc58b5443749876c2ba4e9a80a7aaf136`.

```sh
python3 tests/prepare_tinyxml.py
python3 - <<'PY'
import json
from pathlib import Path
from recon import calibration
from recon.config import Config
print(json.dumps(calibration.flagsearch(Config('.'), Path('cache/tinyxml-api.json'), 2), indent=2))
PY
```

## String conversion study

The linked `FirstChild` and `NextSibling` methods at symbol records
`33:26543` and `33:52383` both construct a temporary string and call the
string comparison overload. The API candidate calls a direct comparison
with a character pointer. The [second patch](../targets/bf2-linux-ia32/tinyxml-implicit.patch)
allows implicit string construction and removes the direct overload.
The preparation script checks both intermediate and final file digests.

```sh
python3 tests/prepare_tinyxml.py --implicit
python3 -m recon flagsearch cache/tinyxml-implicit.json --limit 2
```

Both options emitted the expected constructor and comparison calls.
Each method also contains unwinding code and occupies 176 bytes against
125 in the executable. Totals remained 56 of 205 addresses and 4,908 of
28,911 bytes at `-O2`, and 68 addresses and 6,403 bytes at `-O2 -march=i686`.
Both settings use the same base flags and default exception handling as
the API study. The manifest SHA-256 is
`40bb33834e211ed9ddd7b1b696d72a91535e809e000e3a11a826d4b8e679793b`.
The measured study digest is
`082cd4642a2876057110f02fdc37e07ed1e5efc598b29b3745bf1946de26984f`.

## Fixed game setting

The [supplementary declaration](../tests/prepare_tinyxml_game.py) applies
one game candidate to the string conversion study. It verifies the parent
manifest's digest and preserves the six file hashes, both patches, compiler
paths, ownership proposals and eligibility rules. The axes are empty.
The entire option list is
`-fno-pic -fno-omit-frame-pointer -fno-strict-aliasing -march=i686 -fno-exceptions -O2 -DDEDICATED=1`.
RTTI stays at the kit default, assertions remain enabled and the STL switch
remains undefined. The explicit function alignment option is absent.

All four units compiled. The judge found **113 of 205 eligible addresses
exact** (55.1%), covering **11,903 of 28,911 unique code bytes** (41.2%).
There were 36 different symbols, 57 ambiguous symbols at 56 addresses and
one zero-sized ineligible symbol. Compared with the previous i686 setting,
45 more addresses matched and all 68 previous matches held.
Both `FirstChild` and `NextSibling` now match all 125 bytes and their
relocation targets. The two `IterateChildren` overloads still differ.
Several flags changed together, so this comparison cannot identify the
effect of any single switch. The result is **measured**. It falls short
of the library gate, and the declaration includes no game probes.

Reproduce the single comparison with the same local prerequisites.

```sh
python3 tests/prepare_tinyxml_game.py
python3 - <<'PY'
import json
from pathlib import Path
from recon import calibration
from recon.config import Config
print(json.dumps(calibration.flagsearch(Config('.'), Path('cache/tinyxml-game.json'), 1), indent=2))
PY
```

The manifest SHA-256 is
`5a4759f7c90e5b2c74b3f0251211d58c8aaec9454833d4fa4297cc36b0933c61`.
The measured input digest is
`4935294eff5085643f1f3c17b2596ac068507ce31a0d324adcac01a18cc1eabb`.
The string conversion study and this comparison used the same judge digest
`740f0d4651072f22547561206018c6464254beeb777e70bd102472203bd64bf3`.
