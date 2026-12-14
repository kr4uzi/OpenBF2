# Editor and retail object counts

[The checked report](../targets/editor-units.json) compares 11 Windows retail
images with the corresponding `_r` images in the version 1.3 editor installer.
The retail program id is the key. The dashboard uses the `_r` images as
reference evidence only. The [editor host and its DLLs](engine.md#editor-installer)
have their own reconstruction targets. Each retail program contributes once to
production totals. Extraction keeps all 13 `_r` files. The report excludes `dice_py_r.dll`
and `zlib121_r.dll` from the comparison.

## Diagnostic builds

The installer catalog has 911 entries and no PDB files. `BF2_r.exe`
references a PDB and uses the release runtime. It retains assertions
and source paths. The installer also supplies distinct `_d` and `_r`
versions of the Python and compression libraries.

Both client executables report 896 C++ object contributions. Executable
code accounts for 5,401,320 of the 6,022,656 additional file bytes in
`BF2_r.exe`. The builds come from different revisions. These figures
cannot separate changes in optimization, inlining, diagnostics or code
content. They do not establish a specific compiler switch.

## Reading the counts

| Retail program | Retail objects | Editor objects | Retail paths | Editor paths | Shared paths |
|---|---:|---:|---:|---:|---:|
| aidll-client | 431 | 429 | 40 | 209 | 40 |
| bf2-audio | 51 | 49 | 10 | 11 | 10 |
| bf2-client | 1,031 | 1,029 | 163 | 413 | 163 |
| core-dll | 8 | 8 | 0 | 0 | 0 |
| memory-client | 19 | 19 | 0 | 0 | 0 |
| pc-regexp | 21 | 19 | 0 | 0 | 0 |
| renddx9 | 237 | 247 | 91 | 159 | 91 |
| swiff-player | 123 | 83 | 2 | 20 | 2 |
| texture-atlas-builder | 22 | 22 | 0 | 0 | 0 |
| voip-server | 65 | 67 | 4 | 20 | 4 |
| voip-server-dll | 63 | 65 | 1 | 25 | 1 |
| **Sum across pairs** | **2,071** | **2,037** | **311** | **857** | **311** |

The PE Rich header supplies counts for the configured C and C++ compiler
tool ids. The counts include linked library contributions and can differ
between builds. The header provides no mapping from those counts to object
names. Consequently `unresolved_objects` equals the editor C/C++ object total
for each pair. Establishing individual translation unit identities requires
independent evidence.

A path hint is a NUL-terminated ASCII string ending in `.cpp` or `.c` under
the directory components `Code/BF2/`. The scanner accepts either slash
direction, folds ASCII case and retains the entire suffix below that root.
It limits suffixes to 512 characters, rejects empty or traversing components
and counts each spelling once per binary. This conservative rule omits
unrooted paths, wide strings and filenames outside its character set.
`shared_paths` counts the intersection within each pair. A given file can
appear in multiple binaries. The sums above count it separately in each.
Only counts, image names and digests enter the report.

All 311 retail hints in these pairs also occur in their editor counterparts.
The extra 546 hints can guide a source search. A path can come from a
diagnostic or a string literal and cannot establish that its translation
unit was linked. Neither object counts nor path overlap establish a match.

## Reconstruction evidence

The [automatic evidence command](automatic.md#private-evidence-index)
uses the same pinned extraction. Its private index covers all 13 `_r`
images and the 11 paired retail images. Source and header literals,
relocated code references, guarded assertion arguments, exports, type
descriptors, complete object locators and candidate virtual tables retain
their image identities and relative addresses.

A relocated run of executable addresses may contain adjacent tables,
switch data or shared targets. Only a consistent locator and hierarchy
support naming a table from runtime type information. In these images
the 18 such tables describe runtime `type_info`. The two voice server
executables lack the relocations required by the table reader.
The index records these limits and keeps anonymous runs separate.

Function links use the Linux ia32 executable, `BF2_r.exe`, the retail
client and, when available, the Windows dedicated server. The readers
cover recognized stream interfaces, event registrations and clock
wrappers. Each association identifies one Linux symbol and one editor
and retail observation. A symbol may have several associations. The
reader records their basis and any remaining ambiguity.

| Confidence | Support |
| --- | --- |
| High | A shared structural anchor and a separate agreeing body observation across the three images. |
| Medium | A unique projected virtual role or a recognized clock wrapper with an unresolved editor constructor. |
| Low | A Windows entry shared by multiple relocated slots. |

Low-confidence links, conflicting destinations and ambiguous source
ownership cannot raise priority. A weak emission can identify a function
without identifying its source owner. Windows offsets and table positions
are specific to that build. None of these associations establishes
function extent, byte equality or a production match.

## Reproduction

Set `[sources.editor].path` in `recon.local.toml` to the version 1.3 installer
and configure the Windows originals. From the checkout root, run the first
command to verify the report or the second to regenerate it.

```sh
python3 -m recon.editor_units --check
python3 -m recon.editor_units
```

Both commands automatically [extract and verify](engine.md#editor-installer)
the configured programs, reusing intact files. The reader checks each matching
`_r` image at the cache root against its extraction digest. The `--check` option
leaves the report unchanged even when the cache needs repair.

To read directly from the cabinet without writing any program files, pass
`--installer "$EDITOR_INSTALLER"` to either command. This mode checks the
installer size and SHA-256 against `recon.toml` and expands only matching
members of `Editor Root` in memory, verifying each member's size and MD5.
Both modes limit the images used for comparison to 32 MiB each and 64 MiB
in total. Neither runs the installer.

A retail image must match its size, SHA-256 and C/C++ object total in
`targets/inventory.csv`. A missing retail image gives null retail and overlap
fields. Reproducing a report with complete retail measurements requires all
paired originals. Offline dashboard reads check the report checksum, installer
pin, registered programs, retail identities, totals and overlap arithmetic.
Only a fresh measurement with the installer rechecks the cabinet contents.
