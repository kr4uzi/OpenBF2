# Editor and retail object counts

[The checked report](../targets/editor-units.json) compares 11 Windows retail
images with the corresponding `_r` images in the version 1.3 editor installer.
The retail program id is the key. The dashboard uses the editor images as
reference evidence only. Each retail program contributes once to production
totals. Interpreter and compression library builds are outside this comparison.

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

## Reproduction

Use a local copy of the installer and the configured Windows originals.
From the checkout root, run the first command to regenerate the report and
the second to compare a fresh measurement with the checked report.

```sh
python3 -m recon.editor_units --installer "$EDITOR_INSTALLER"
python3 -m recon.editor_units --installer "$EDITOR_INSTALLER" --check
```

The reader checks the installer size and SHA-256 against `recon.toml`, then
reads only matching members of the `Editor Root` cabinet group. Each expanded
member must pass the cabinet size and MD5 checks. The per-image limit is
32 MiB and the aggregate editor expansion limit is 64 MiB. Images stay in
memory. No installer runs and no program files are extracted to disk.

A retail image must match its size, SHA-256 and C/C++ object total in
`targets/inventory.csv`. A missing retail image gives null retail and overlap
fields. Reproducing a report with complete retail measurements requires all
paired originals. Offline dashboard reads check the report checksum, installer
pin, registered programs, retail identities, totals and overlap arithmetic.
Only a fresh measurement with the installer rechecks the cabinet contents.
