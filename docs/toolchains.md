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
# Review and commit the locks before continuing.
./recon.sh setup --only toolchains --name gcc336-i386
./recon.sh toolchain run --work cache/work/compiler-work gcc336-i386 -- g++-3.3 --version
./recon.sh toolchain prove gcc336-i386
./recon.sh toolchain prove gcc424-i386
```

`--resolve` fills incomplete locks from their named suite/component's i386
`Packages.gz`, writes the locks and stops with `review and commit the lock, then
run setup`. It never downloads packages or builds images, even if a lock was
already complete. Setup without `--resolve` refuses incomplete locks before
contacting the engine. The index is fetched over HTTPS but is **not signature-checked**.
Review is required: the lock's checksums, once committed, are the trust anchor.
A completed lock requires no index, and its stored URLs are authoritative:
resolution preserves completed entries and downloads do not rewrite addresses.
The supplied locks and index configuration use HTTPS.

Only setup downloads; compiler runs have `--network=none` and `--pull=never`.
A run mounts the checkout read-only at `/checkout`, and one work folder
read-write at `/work`, using `/work` as its working directory and the caller's
UID/GID. Podman additionally uses `--userns=keep-id`. The `--work FOLDER` option
comes before the kit name; relative paths resolve in the checkout. Without it,
the command uses a fresh folder under `cache/work/`, removed on normal return.
An explicit folder persists. A folder inside the checkout must be below
`cache/work/`; neither the checkout itself nor an ancestor is allowed. Boundaries
are checked by device/inode while walking ancestors, including alternate case
and volume spellings, against the checkout, Git directories and protected caches. `.git`,
`state/`, `recon.local.toml` and cache files outside the chosen work folder
remain on the read-only mount. All later compiler invocations use
`recon.toolchains.run`.

The identity check and the later container mount both use the work-folder path.
A container running at the same time with an ancestor of an explicitly given
work folder mounted writable could swap that folder between the check and the
mount. A single proof cannot do this: its own temporary folder's parent is
read-only to containers.

Each runtime container has a name of the form
`recon-<checkout digest>-<owner digest>-<unique suffix>`. A kernel lock records
its owner's lifetime, preventing PID reuse from reviving an owner. Normal
return removes the named container explicitly as well as using `--rm`.
Coordinator interruption removes containers after ending their owning children.
Startup of setup, proofs, compiler runs and the coordinator removes leftover
containers for this checkout whose owner lock is gone, and stale
`cache/work/run-*` and `cache/work/proof-*` folders. Proof folders in
`cache/toolchains/*/proof-*` from earlier installations are collected too.
Live owners' resources and folders without a valid owner name are preserved.
Both kinds of temporary folders include an owner digest. Cleanup is best effort:
an unavailable or failing engine produces one note per command and preserves the
command's outcome; operations requiring containers still report engine failures.
Failure to remove the command's own container is always reported, even after a
general cleanup note. Temporary work folders are removed before releasing their
owner records.
Stand-alone `toolchain run` and `toolchain prove` handle interrupt, termination
and hangup signals by unwinding, removing the named container and returning 130.
A second signal ends a blocked removal wait and still returns 130. Host sources
are created exclusively with no-follow before the first container run; host
output reads require a regular file by lstat and a no-follow open relative to a
held work-directory descriptor. Outputs above 64 MiB are refused using fstat on
the opened descriptor before reading. Proof reports are written before temporary
folder removal; cleanup and owner-release errors are noted without replacing the
command outcome.
Scratch-image builds only copy files; they execute no build steps or original programs.

Setup verifies every package's size (when supplied) and SHA-256, reuses correct
cached downloads, and refuses existing corrupt files without replacing them.
Remove a corrupt cache entry explicitly before retrying. Downloads are named
`cache/downloads/<sha256>.deb`. Each package's ar container must contain
`debian-binary` version 2.0 and one `data.tar.gz`. Extraction rejects unsafe
paths and special files and preserves executable modes. Every member destination and both ends of every hard link are resolved
component by component against the installed entries before any parent is
created or entry is replaced. Deferred hard links retain both resolved paths
from the time their member is read. Later changes to aliases cannot move them;
a changed resolved path is refused. Replacing a directory with either kind of
link is refused with a package error. A symlink target is also walked before
the link or its parent is created. Walking above the rootfs or through a link loop is refused;
absolute symlink targets start at the rootfs root, as inside the container.
Directories retain owner read/write/search throughout unpacking and validation;
package directory modes are applied afterwards. A `./` directory member cannot
change the rootfs top folder's mode. Rootfs hashing refuses any folder it cannot
list. Setup retains the previous rootfs until the replacement rename succeeds
and restores it if that rename fails. After all packages are unpacked,
every symlink is walked again against the complete installed tree using lstat;
any escape, loop or traversal error refuses the build. Entry type conflicts and
filesystem errors are reported as package errors.
Absolute and relative symlink text is preserved unchanged, including dangling
links whose resolved location stays inside. Host filesystem symlink resolution
is never used for these walks. Thus a package cannot make extraction create,
replace or link an entry outside the rootfs, including through aliases changed
by later members. The rootfs is a private extraction directory: simultaneous
external filesystem modification is outside this guarantee. A rejected package
may leave earlier safe members installed inside that private directory.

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
`assembler_version` line, and per-original claims in `[[original]]` tables.
Each table has `name` (a program
from `recon.toml`) and a `pieces` list of exact rootfs-relative paths. No basename
search is performed, so copies under directories such as `usr/lib/xen/` are
irrelevant. An `optional` table maps a claimed path to a nonempty reason why no
non-trivial evidence is acceptable. It cannot excuse unequal local functions
(in an object or an archive), global differences or ambiguity. Keys of `pieces`,
`optional` and `absent` must be canonical relative paths (no leading `./` or
`/`, no `.` or `..` components, no doubled or trailing slashes); other spellings
are refused before any comparison, and conflicts between the tables are judged
without regard to letter case. An `absent` table maps
exact rootfs paths to reasons: each claim passes only when no non-trivial
function from that piece is equal and no name is ambiguous in the original.
Absence is judged by symbol name. A path cannot be claimed both present and
absent, or optional and absent. For `libgcc.a`, the report also lists any
64-bit helpers imported as undefined symbols in `.dynsym`.

```toml
[[original]]
name = "bf2-linux-ia32"
pieces = ["usr/lib/crti.o", "usr/lib/crtn.o"]
optional = { "usr/lib/crtn.o" = "Section tail has no named function contribution." }
absent = { "usr/lib/gcc/i486-linux-gnu/4.2/libgcc.a" = "No linked archive code." }
```

The GCC 3.3 kit claims its startup objects for all three ia-32 originals, with
`libgcc.a` absent. Shared-object `libc_nonshared.a` claims are optional when only
trivial functions match. The GCC 4.2 kit retains the system pieces of `bf2` and
the Python library and claims its executable `crtbegin.o` / `crtend.o` variants
absent for `bf2`, its shared `crtbeginS.o` / `crtendS.o` variants absent for the
Python library, and `libgcc.a` absent for both. All five claims allow `crti.o`
without evidence because it contributes only `_init` / `_fini` prefix fragments.
The GCC 4.2 kit's top-level declaration is
`compiler_owned = { result = "not applicable", reason = "..." }`: all ia-32
originals were linked by the 3.3.6 driver. Proof prints **compiler-owned code
NOT APPLICABLE**, records the reason and still checks every system/absence claim.
This stage passes when those checks and identity pass. Such a declaration
refuses any presence claim under `usr/lib/gcc-lib/` or `usr/lib/gcc/`.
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
expected identity strings, per-piece pass/fail, optional reasons, and counts of
found, equal, different, local-not-equal, ambiguous and absent functions, with
evidence names listed per piece. Optional reasons are printed only when a piece
passes without evidence.
A function with fewer than 16 bytes after relocation masks from either side, a
trailing run of recognized padding and a trailing all-zero remainder are
excluded is **trivial**. Padding inside a function counts as ordinary bytes. This rule covers every register form of `8b 1c 24 c3` regardless of
name. Equal trivial functions are listed as **equal, trivial** and
never count as evidence. Objects are linked whole: every non-trivial function
must be found equal, including local helpers. Archives need a non-trivial equal
function and no global difference or ambiguity; unequal local candidates remain
listed. Local names require a unique original function definition. Only the
listed i386 relocation fields are masked; unknown types fail comparison.

For a sizeless original symbol, the next symbol or section end bounds its
inferred extent. Comparison uses the installed piece's contribution length and
requires the rest of the original extent to consist entirely of these padding
encodings: `90`, `89 f6`, `8d bf 00 00 00 00`, `8d 76 00`, `8d 74 26 00`,
`8d b6 00 00 00 00`,
`8d b4 26 00 00 00 00`, `8d bc 27 00 00 00 00`, `66 90`, `0f 1f`
no-operation forms, `eb xx` followed by exactly `xx` bytes of `90`, or zero bytes.
Zero bytes are accepted only as an entirely zero remainder, including a zero
suffix after recognized padding; a zero run between other instructions is
refused. These matches are listed as **equal (padded)**. Sized functions still
require identical lengths. The `_init` / `_fini` contributions from relocatable `.init`
/ `.fini` sections retain their bounded prefix comparison and fragment labels;
prefix fragments alone are not evidence.
ET_DYN originals with an interpreter and a nonzero entry point are executables
(position independent). Shared libraries omit `crt1.o` and select `crtbeginS.o` /
`crtendS.o` in the claimed directory; executables select the ordinary forms.

Without the not-applicable declaration, every original needs evidence from at
least one presence claim under `usr/lib/gcc-lib/` or `usr/lib/gcc/`. System
library evidence alone and absence-only claims cannot establish compiler
ownership. Absence-only claims are accepted only under the declaration. Optional claims
never turn trivial equality into evidence. Unresolved C++ linkage also fails.

A `DT_NEEDED` C++ runtime establishes dynamic linkage, recorded in the report.
In that case `libstdc++.a` and `libsupc++.a` are omitted from comparisons: matching
template or inline functions compiled from headers do not establish ownership
by the runtime. Without a shared dependency, matching out-of-line runtime
functions from these archives establish static runtime code. Defined mangled
functions without either kind of evidence leave linkage indeterminate; a pure
C image reports no C++ runtime detected.

`toolchains/<name>/proof.md` is a measured, generated file to review and commit.
A normal completed proof prints `<name>: identity PASS; compiler-owned code PASS`
and returns 0 (or prints NOT APPLICABLE with passing system checks for a kit
with that declaration); measured differences produce a FAIL report and exit 1. Missing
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
