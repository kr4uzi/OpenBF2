# Toolchain kit

The two i386 kits build scratch images from pinned Ubuntu packages. No package
scripts run. Compiler media, extracted files and images stay outside Git;
locks, expectations and measured proof reports belong in Git. Python 3.11 or
newer and its standard library implement the kit.

## Setup and use

Configure `[container] engine = "podman"` or `"docker"` in `recon.local.toml`.
An executable path is also accepted. The host must already have its engine and
support Linux i386 execution. The kit installs no host software.

```
./recon.sh setup --only toolchains --resolve
./recon.sh setup --only toolchains --name gcc336-i386
./recon.sh toolchain run gcc336-i386 -- g++-3.3 --version
./recon.sh toolchain prove gcc336-i386
./recon.sh toolchain prove gcc424-i386
```

`--resolve` fills incomplete locks from their named suite/component's i386
`Packages.gz`. Review and commit the rewritten locks before relying on them
elsewhere. Completed locks require no package indexes. Only setup downloads;
compiler runs have `--network=none` and `--pull=never`. A run mounts the checkout
at `/work`, uses that working directory and the caller's UID/GID, and returns
the command's exit status. Podman additionally uses `--userns=keep-id`.
All later compiler invocations use `recon.toolchains.run`.

Setup verifies every package's size (when supplied) and SHA-256, reuses correct
cached downloads, and refuses existing corrupt files without replacing them.
Remove a corrupt cache entry explicitly before retrying. Downloads are named
`cache/downloads/<sha256>.deb`. Each package's ar container must contain
`debian-binary` version 2.0 and one `data.tar.gz`. Extraction rejects traversal
and special files, confines links to the rootfs, preserves executable modes,
and converts absolute symbolic links to equivalent relative links.

The build context contains only an extracted `rootfs/` and this definition:

```
FROM scratch
COPY rootfs/ /
WORKDIR /work
```

Setup links `/bin/sh` to the package's static busybox, builds for `linux/386`
with no build network, and tags the image
`recon-<name>:<first 12 hexadecimal digits of the lock SHA-256>`.
`cache/toolchains/<name>/built.json` binds the full lock hash to a hash of the
installed tree, including file bytes, permissions and symbolic links. Repeating
setup verifies the downloads and tree, checks that the image exists, and skips
extraction/build. Deleting the database does not trigger a rebuild. Deleting
cache or the image causes setup to reconstruct it. Setup records
`setup-toolchain:<name>` in the stage table, including failures.

## Lock format and adding a kit

Create `toolchains/<name>/lock` and `expect.toml`. Names contain lowercase
letters, digits and hyphens. Locks are UTF-8 text, one whitespace-separated
entry per line, with optional `#` comment lines:

```
sha256 size url package version suite component
```

Use a lowercase 64-digit SHA-256; size is a positive byte count or `-` when
unknown. Versions include epochs. The final two fields select the package index
for resolution, or are `- -` for an already pinned direct download. Supported
indexes are `hardy` / `hardy-updates` and `main` / `universe`. Incomplete entries
use `TODO-sha256` and/or `TODO-url`; setup refuses them without `--resolve`.
Resolution requires one record with the exact package, version and i386/all
architecture. It validates the entire replacement before rewriting the lock.

Both supplied kits pin `libc6` and `libc6-dev` to `2.7-10ubuntu4` from the direct
archive URLs. The development package provides the start-up objects stamped
`4.2.4-1ubuntu1`. GCC 3.3 packages use `1:3.3.6-15ubuntu4` from hardy universe;
the later `-15ubuntu6` packages are excluded. GCC 4.2 packages use
`4.2.4-1ubuntu4` from hardy-updates main. The GCC 3.3 kit pins `libgcc1` to
`1:4.2.3-2ubuntu7`; its role is the compiler's runtime dependency, not an assertion
about which shared runtime was installed when the originals were linked.

`expect.toml` specifies `compiler`, `language` (`c` or `c++`), the exact first
`compiler_version` line, the exact object `comment`, the first
`assembler_version` line, original program names from `recon.toml`, and installed
`pieces` by basename. An installed piece must resolve to exactly one file.
Add package-index support in `recon/packages.py` when a new kit needs another
suite; never loosen exact version/checksum matching.

## Proof reports

`prove` first validates the lock's cached packages and the rootfs hash. Identity
runs the compiler and assembler in the image and compiles a fresh object; the
ELF reader checks its `.comment`. Compiler-owned-code proof reads installed
objects and static archives directly and compares same-named defined functions
with each configured original. It never executes an original. The ELF section,
symbol and relocation reader is shared with `identify`.

The report records lock, rootfs and original hashes, the image tag, observed and
expected identity strings, and per-piece counts of found, equal, different,
ambiguous and absent functions. Different and ambiguous names are listed.
i386 relocation fields are masked on both sides. Unknown relocation widths
fail comparison. Multiple installed candidates of the same name permit any
matching variant; multiple definitions in an original are reported ambiguous.
Zero-sized symbols use the next symbol or section end; inferred extents are
listed so padding can be reviewed. The `_init` / `_fini` contributions from
relocatable `.init` / `.fini` sections compare only their installed prefix of the
linked function, because the linker concatenates these sections; the report
labels these fragments explicitly. Pieces with no named
functions provide no positive evidence. Missing functions are never counted
as equal. Compiler-owned proof passes only with some positive evidence, no
observed differences/ambiguities, and resolved C++ linkage evidence.

Matching out-of-line C++ runtime functions from `libstdc++.a` / `libsupc++.a`
establish static runtime code. A `DT_NEEDED` C++ runtime establishes a dynamic
dependency; both can be present. Defined mangled functions without either kind
of evidence leave linkage indeterminate and fail the proof. A pure C image with
no such symbols or dependencies reports no C++ runtime detected.

`toolchains/<name>/proof.md` is a measured, generated file to review and commit.
A normal completed proof prints `<name>: identity PASS; compiler-owned code PASS`
and returns 0; measured differences produce a FAIL report and exit 1. Missing
inputs or invalid setup return 2. No placeholder proof is supplied: reports must
come from real measurements. Passing these two proofs does not satisfy proofs
3 and 4 (known-source calibration and DICE code probes) in `PLAN.md`.

## Checks

`python3 -m unittest discover -s tests` builds synthetic packages, archives and
ELF fixtures, and uses an executable fake engine to verify arguments, setup
reuse, proof results and exit status. It needs neither network nor containers.
Actual archive resolution, image construction, identity and original-code
proofs must run on a host with an engine. Repeatability across two build hosts
remains a separate check from `PLAN.md` section 12.
