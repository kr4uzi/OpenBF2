# Toolchain kit

The i386 kits build scratch images from pinned downloads and, where required,
locally supplied compiler media. No package scripts or downloaded installers run.
Compiler media, extracted files and images stay outside Git;
locks, expectations and measured proof reports belong in Git. Python 3.11 or
newer and its standard library implement the kit.

## Setup and use

Configure `[container] engine = "podman"` or `"docker"` in `recon.local.toml`.
An executable path is also accepted. The host must already have its engine and
support Linux i386 execution. The kit installs no host software.

Run setup and proofs on the host that executes the compilers. A coordinator
can reuse an [existing Linux build host](remote.md) for ia32 GCC disassembly,
unit builds, calibration and worker comparisons. Configure `[build_host]`
only in the coordinator's ignored `recon.local.toml`. Both checkouts need
identical kit locks and expectations. The independent judge runs on the
coordinator with the pinned original and returned object.

```
./recon.sh setup --only toolchains --name gcc336-i386 --resolve
./recon.sh setup --only toolchains --name gcc424-i386 --resolve
# Review and commit the locks before continuing.
./recon.sh setup --only toolchains --name gcc336-i386
./recon.sh setup --only toolchains --name gcc424-i386
./recon.sh toolchain run --work cache/work/compiler-work gcc336-i386 -- g++-3.3 --version
./recon.sh toolchain prove gcc336-i386
./recon.sh toolchain prove gcc424-i386
```

For package-only kits, `--resolve` fills incomplete locks from their named
suite/component's i386
`Packages.gz`, writes the locks and stops with `review and commit the lock, then
run setup`. It never downloads packages or builds images, even if a lock was
already complete. Setup without `--resolve` refuses incomplete locks before
contacting the engine. The index is fetched over HTTPS but is **not signature-checked**.
Review is required: the lock's checksums, once committed, are the trust anchor.
A completed lock requires no index, and its stored URLs are authoritative:
resolution preserves completed entries and downloads do not rewrite addresses.
The supplied locks and index configuration use HTTPS.

Only setup downloads packages. Compiler containers have `--network=none` and
`--pull=never`. A local `toolchain run` mounts the checkout read-only at
`/checkout` and one work folder read-write at `/work`, using `/work` as its
working directory and the caller's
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
`cache/work/run-*`, `cache/work/proof-*` and `cache/work/extract-*` folders. Proof folders in
`cache/toolchains/*/proof-*` from earlier installations are collected too.
Live owners' resources and folders without a valid owner name are preserved.
Temporary folders include an owner digest. Cleanup is best effort:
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
`cache/downloads/<sha256>.deb`; this cache suffix also holds opaque direct-download
files and archives, whose entry kind determines their use. Each package's ar container must contain
`debian-binary` version 2.0 and exactly one `data.tar.gz` or `data.tar.xz`.
The latter uses standard-library lzma. Control archives and package scripts are
never extracted or executed. Extraction rejects unsafe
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

Package-only setup retains its existing `/bin/sh` link to static busybox.
Kits with a description add only the links declared there, without replacing
any package-provided entry. Both use the complete confined link walk. Setup builds for `linux/386`
with no build network, and tags the image
`recon-<name>:<first 12 hexadecimal digits of the lock SHA-256>` for
package-only kits. Described kits instead use the digest of the full input-hash
map (`lock`, `expect.toml`, and `media.lock` where present).
`cache/toolchains/<name>/built.json` binds the full lock hash to a hash of the
installed tree, including file bytes, permissions and symbolic links. Repeating
setup verifies the downloads and tree, checks that the image exists, and skips
extraction/build. Deleting the database does not trigger a rebuild. Deleting
cache or the image causes setup to reconstruct it. Setup records
`setup-toolchain:<name>` in the stage table, including failures.

The GCC rootfs regression check, after setting up both GCC kits, is:

```sh
python3 - <<'PYROOT'
from pathlib import Path
from recon.toolchains import root_hash
expected = {
    "gcc336-i386": "0d737996ad1977035e1020e9095b3a4dea158fd959b85808112428da94573bfa",
    "gcc424-i386": "bce46cdeab44384de77edef3f69ba06b87c583bb2f66699bdfbfde168154baed",
}
for name, want in expected.items():
    actual = root_hash(Path("cache/toolchains") / name / "rootfs")
    if actual != want:
        raise SystemExit(f"{name}: rootfs hash differs: {actual}")
print("GCC rootfs hashes: PASS")
PYROOT
```

## Tool images

`unpack-tools` is a kit of kind `tools`. Its lock pins 24 Debian i386 packages;
its scratch rootfs contains 7z, msiextract, cabextract and static busybox.
`expect.toml` declares, in `[kit.links]`, `lib -> usr/lib`, `bin -> usr/bin`, and
`usr/bin/sh -> busybox`. Setup adds a link only if no package supplied that path.
No package-manager commands or package scripts run, and the build has no network.

```
./recon.sh setup --only toolchains --name unpack-tools
./recon.sh toolchain prove unpack-tools
```

Proof checks every pinned download and the installed-tree hash, then the first
version lines of msiextract and cabextract and the first nonempty line of 7z.
The expected values live in `expect.toml`. A successful proof prints
`unpack-tools: identity PASS; compiler-owned code NOT APPLICABLE (tool image)`
and exits 0. A tool image has no compiler-owned-code claims or original inputs.

## Media-based compiler kits

`msvc1310` combines original Visual Studio .NET 2003 media, pinned i386 Wine
packages, the April 2005 DirectX 9 SDK archive, and static busybox. Configure the
following in `recon.local.toml`; each media value is an image file or a folder
holding that disc's contents. These local inputs are never committed.

```toml
[media]
vs2003_disc1 = ""
vs2003_disc2 = ""
```

Set the two values to the supplied media locations. Configure `[originals] windows`
for the later identity proof. Commands, in order:

```
./recon.sh setup --only toolchains --name unpack-tools
./recon.sh toolchain prove unpack-tools
./recon.sh setup --only toolchains --name msvc1310 --resolve
# Review and commit toolchains/msvc1310/media.lock before continuing.
./recon.sh setup --only toolchains --name msvc1310
./recon.sh toolchain prove msvc1310
```

Media resolution needs the helper image and the two media inputs. It verifies
cached downloads (fetching missing pinned downloads), extracts sources, applies
selection, writes `media.lock`, prints `review and commit the media.lock, then
run setup`, and stops without building the compiler image. The download lock is
already complete. A missing media lock refuses ordinary setup before extraction.

Each media-lock line contains five tab-separated fields:

```
sha256<TAB>size<TAB>source<TAB>member-path<TAB>destination
```

Lines are sorted by destination below the kit's installation prefix. The lock
is the reviewed trust anchor for the selected installed files. It proves their
bytes and size, source member names and destination mapping; it does not identify
unselected disc content or authenticate the provenance of the original media.
Setup re-extracts and checks the entire selection even when the image could be
reused. Missing, extra and different files refuse a build, with the first 20
paths and the total difference count. Different pressings can therefore be
compared without silently replacing the trusted file set. Multiple prefixes may
feed one destination directory. Duplicate destination files, destinations that
differ only in letter case (including every parent folder), and file/directory conflicts are refused. Original
file-name case and relative subdirectories are preserved.

`expect.toml` holds identity expectations and the setup description under
`[kit]`. `[kit.entries.<lock-name>]` selects
`kind = "package"`, `kind = "file"` with `path` and integer `mode`, or
`kind = "archive"`. Package entries are unpacked; file entries are installed
verbatim at the declared rootfs-relative location; archive entries supply
sources and are never installed or executed. For example:

```toml
[kit]
kind = "compiler"
install = "opt/example"

[kit.entries.runner]
kind = "file"
path = "usr/bin/runner"
mode = 0o755

[kit.sources.disc]
media = "compiler_disc"

[kit.sources.installer]
source = "disc"
member = "compiler.msi"
reader = "msiextract"

[[kit.select]]
source = "installer"
prefix = "Compiler/include/"
destination = "include/"
```

An archive source names `entry` and `reader = "7z"`; a nested archive source
names `source`, `member`, and `reader`. A media image uses 7z, while a disc
folder is read directly. Exact-file selections use `path` instead of `prefix`.
Folder prefixes and their destinations end in `/`. The msvc1310 description
keeps the MSI-created `:` and `|` folder names literally. Its sources comprise
the two discs, `vs_setup.msi`, the outer SDK download and its inner `dxsdk.exe`.
Adding another media kit uses these same declarations, a complete download lock,
expectations and the resolve/review/setup flow; it needs no new extraction code
when 7z or msiextract can read its sources.

Helpers run with no network or image pulls, a read-only root and source mount,
and a new, empty writable output folder for each invocation under `cache/work/`.
No checkout or shared extraction workspace is mounted. A reader sees only its
input file read-only; MSI readers receive its containing folder read-only so
adjacent cabinets are available. Earlier extraction folders cannot be written
or deleted by later helpers. Listings are checked
before extraction; paths containing `..` components, absolute paths, C0/DEL/C1 controls, U+2028/U+2029 or
backslashes are refused. Archive listing fields also use LF only; CRLF is refused. A listing member is refused as a link when its `Symbolic Link`
or `Hard Link` value is nonempty after stripping whitespace, or its `Mode` value starts with `l`.
Every helper-created tree is inspected, including
unselected entries. Host reads walk directory descriptors with no-follow and
accept regular files only; links, special files and unlisted output are refused.
The only writable host mount is the invocation's output folder; other work folders are not exposed. Every selected non-folder
listing member must appear in the extracted output, or setup names and refuses it. The helper invokes only its installed extraction tools. Programs from compiler
media or SDK archives never execute during setup; package install scripts are not run.
Helper containers and
extraction folders use the same owner, leftover-collection and signal cleanup
as compiler runs. Extracted trees are removed on success or failure; downloads
and the installed rootfs remain cached. The host filesystem must preserve the
media's case distinctions; the actual setup runs on Linux.

## Wine runner

Wine runs the Microsoft tools in the container: compiler, assembler, librarian
and linker, including `/Zi` and a debug link.
The compiler scratch image contains
selected compiler files under `/opt/msvc1310` (0644), the pinned Wine package
closure (including static busybox), declared links and `/tmp` (1777). The closure
contains 194 packages: 182,081,012 download bytes and about 854 MB unpacked.
The unpacked size is from one measurement run on one machine, given as
orientation and not checked by any test.
New directories use mode 0755 independently of the caller's umask. The image tag
and `built.json` bind the download lock, media lock and kit description; the
installed-tree hash includes modes, including the sticky bit. Package-only GCC
image hashes and tags retain their existing definition and content.

`[[kit.derived]]` declares `kind = "wine-builtin"`, a rootfs-relative `source`
and `destination`. Setup creates a regular file with source bytes 0..63,
the 16 bytes `Wine builtin DLL`, sixteen zero bytes, and source bytes 96..end.
The length is unchanged and the mode is 0644. Missing sources, sources shorter
than 96 bytes, sources without `MZ` or with `e_lfanew` below 96 or outside
the file, destination collisions, unknown kinds and unknown keys are
refused. For Wine this supplies `usr/lib/i386-linux-gnu/wine/i386-windows/zlib1.dll`
from `usr/i686-w64-mingw32/lib/zlib1.dll` (136,206 bytes). A symlink does not work;
without this file prefix creation fails on user32's missing zlib dependency.
Declared links supply `bin -> usr/bin`, `lib -> usr/lib`, `usr/bin/sh -> busybox`,
`usr/bin/wine -> wine-stable` and `usr/bin/wineserver -> ../lib/wine/wineserver`.

`[kit.runner]` declares `environment`, `prepare` (an array of command arrays),
`shutdown` (one command array) and `timeout` (positive seconds, at most 86400, default 60).
Unknown runner keys are refused. These declarations use no kit-name dispatch.
All prepare and tool commands, as well as start and shutdown, have a time limit;
exceeding it fails with the command and limit. Stdin is `/dev/null`.
A failed prepare prevents tool execution and is recorded in the failed proof.
The ordinary command runner uses `[container] timeout` in `recon.toml`
(positive integer seconds, at most 86400, default 600), overridden by an optional `[kit] timeout`
in the kit description. This covers ordinary tool commands and GCC proofs.
Media listing and extraction use their own `[container] extract_timeout`
(positive integer seconds, at most 86400, default 3600), independently of the ordinary limit.
The Wine runner uses `[kit.runner] timeout` for its lifecycle and tools.
A sibling `[kit] timeout` is refused when `[kit.runner]` is present; it cannot
silently compete with the runner limit. A failed removal raises an outputs-cannot-be-read
error only when no prepare/tool/shutdown failure or interrupt is unwinding.
During failure cleanup it is a cleanup note and the original outcome is preserved.
With podman, the read-only container root also gets writable tmpfs mounts on
`/run`, `/var/tmp` and `/dev/shm`.

One container serves a complete proof run: the prefix is created once and one
Wine server stays up for all tool commands. Measured in the kit image on an
eight-thread machine, 48 compiles of a C++ file that includes `windows.h` and two
standard headers:

| at a time | total | per compile |
|---|---|---|
| 1 | 74.4 s | 1,550 ms |
| 4 | 19.3 s | 401 ms |
| 8 | 12.3 s | 255 ms |
| 16 | 8.9 s | 185 ms |

These figures are from one measurement run on one machine, given as orientation,
and are not checked by any test.

With the server running, one compiler call costs 57 ms without a file and 61 to
85 ms for a three-line C file; the rest is the compiler's own work. Twelve files
in one compiler call take as long as twelve calls. Prefix creation takes about
8 seconds and about 636 MB. A prefix kept in a folder on disk gives the same
compile times as one in the tmpfs and starts in about 2 seconds when reused.

The engine's compile step is designed on these numbers: one long-lived container
per machine with one Wine server, compiles in parallel inside it, and the prefix
on disk under `cache/` as a disposable cache that is never part of an
image. The compiler writes the object's absolute path into the object's
`.debug$S` section, so objects built in different folders differ in that
section only; comparisons use a fixed work path or leave that section out.

The environment is `WINEPREFIX=/tmp/home/wp`, `HOME=/tmp/home`, `WINEDEBUG=-all`, and
`WINEDLLOVERRIDES=mscoree,mshtml=;winewayland.drv,winex11.drv=d`.
The display-driver overrides avoid the XDG runtime-directory diagnostic.
Preparation runs `busybox mkdir /tmp/home`, `wine wineboot -i`, `wineserver -w`
and `wineserver -p`, once before any tool in that container. The prefix sits in
a folder the container user creates, because Wine refuses a prefix whose parent
folder belongs to another user, and the `/tmp` mount belongs to root. Shutdown runs `wineserver -k`.
Containers have no network, a read-only root, a writable `/tmp` tmpfs and the
proof work folder at `/work`; no checkout is mounted for a proof. The prefix
is created fresh at most once per container, discarded with it, and never
stored in an image. Setup creates no time-dependent prefix content, and
rootfs hashes remain checked on setup reuse and before proofs.

Identity proof verifies all download entries and media-lock lines, the four
compiler-tool banners (captured as bytes with CR removed in either stream mode), and freshly
compiled C, C++ and assembler objects. `expect.toml` gives the commands, tool ids
and builds. Each `[[version]]` entry may select `stream = "stdout"` or `stream = "stderr"`;
omitting it keeps stdout and stderr merged, and a declared stream is named in the proof line.
`exits` is required and contains a nonempty list of integer exit statuses.
`prefix` and `first_nonempty`, when present, are booleans. Unknown version or
probe keys are configuration errors. A lone CR never creates a new banner line.
The COFF reader requires a unique absolute `@comp.id` symbol: C is
95/3077, C++ is 96/3077, assembler is 15/3077. Each configured Windows original
must contain build-tool records 95, 96, 15 and linker 90, all with build 3077 and
positive counts. Originals are only read, never executed. The generated report
is `toolchains/msvc1310/proof.md`; it records observed values, input hashes and
verified file counts. The reviewed media lock and measured identity report are committed;
setup and prove reproduce and verify them from the supplied inputs.

## Runtime-library proof for Windows originals

Each `[[original]]` declares `library`, a canonical path below the kit's install
folder, `entry`, a function name, and `pieces`, a name-to-object-member table:

```toml
[[original]]
name = "example-program"
library = "lib/msvcrt.lib"
import_libraries = ["lib/kernel32.lib"]
entry = "_WinMainCRTStartup"
pieces = { "_WinMainCRTStartup" = "crtexew.obj", "__alldiv" = "lldiv.obj" }
records = [{ tool_id = 90, build = 3077 }]
```

The committed claims name all 18 measured unique pieces for the client and 17
for the dedicated server. Names and paths must be canonical relative keys:
no empty, dot or parent components, doubled/trailing slashes, backslashes or
control characters. Conflicting case spellings are refused. The entry piece
must be among the claims. The library is read from the installed rootfs and must
be verified by the media lock. No media archive is read by this proof.
An optional `import_libraries` list names additional canonical paths below the
same install folder. Each must be a regular file inside the kit, without any
symbolic-link path components, and its size and SHA-256 must match `media.lock`.
The same bounded archive reader reads these libraries. The supplied originals
declare only `lib/kernel32.lib`, needed by their claimed pieces.

The bounded COFF archive reader handles both linker members and long names,
reads import members for DLL/name checks, excludes them from code evidence,
skips other machines, and refuses duplicate object basenames.
Code pieces start at function symbols and end at the next function symbol in
the section or the section end. A duplicate claimed definition fails. DIR32
(6), DIR32NB (7) and REL32 (20) fields mask four bytes; any other relocation
inside a claimed piece fails it. Trailing 0xCC and 0x90 padding is excluded,
but interior padding remains. Fewer than 16 unmasked bytes, or a longest unmasked run shorter than four
bytes, is trivial and cannot be claimed as evidence. All archive, object, symbol, section, relocation and
import ranges are checked before reading.

Search uses only file-backed bytes in sections marked executable, bounded by
`min(VirtualSize, SizeOfRawData)`, including a zero VirtualSize. Each claimed
piece must match exactly once, counting overlapping matches. The PE entry RVA
must equal the declared entry piece's found RVA. Search ignores relocation
fields, then the proof independently checks their targets. Fields referring to
another claimed, uniquely found piece must resolve to its found RVA. REL32
uses place + 4 + field - object addend; DIR32 uses field - image base - object
addend; DIR32NB uses field - object addend, in the 32-bit address space. Targets
starting with `__imp_` use the full symbol to look up the library import member.
That member's name rule selects the exported name: unchanged, with one leading
`_`, `@` or `?` removed, with that prefix and the first `@` suffix removed, or
from an explicit export-name field. The target must resolve to an
import slot whose imported name is exactly the name from the library import
member and whose DLL equals that member's DLL without regard to letter case.
Expectations come first from the piece's own library, then from the declared
import libraries in list order. Every library is checked for conflicts: the same
import symbol with different DLLs (ignoring case) or different names fails the
proof with the symbol and both libraries named. Matching declarations retain
the first library as their source. A symbol absent from all declared libraries
is different, and the report says that no declared library has it. Omitting
`import_libraries` keeps the piece's own library as the only source.
Under each original the report names its import libraries with their SHA-256;
each import line gives the expectation's source and expected and observed DLLs
and names. The cross-reference summary remains. Ordinal imports are
skipped. A lookup or address-table position already walked by another
descriptor is refused, and total walking steps are bounded by the file size.
COFF relocation offsets subtract their section's VirtualAddress. Other targets
are counted as not checked. One wrong field fails its source piece.

Every original needs all claimed non-trivial pieces unique, an equal entry
point, no different cross-references, and at least one checked cross-reference.
A missing original fails. The report gives each original's SHA-256, entry
result, each piece's member/size/unmasked count/RVA/result, cross-reference
counts, and unclaimed unique/ambiguous/absent/trivial counts with unique names.
This proof shows that these pieces of this installation's library are present
in the originals; identical pieces in other releases are not excluded. The
build-tool records carry the release. It does not identify the compiler code
generator; known-source calibration checks that.

The optional `[link_check]` declares `compile` and `link` command arrays, an
`object` filename with its expected integer `tool_id` and `build` (0..65535),
`output` filename, `pdb` filename, `pdb_folder` as seen by the tool (for example
`Z:\work\`), `linker_version` and required `records` (`tool_id`, `build`).
Object, output and PDB names must be plain filenames; a rejection names its key.
The object identity and filename come entirely from this declaration. All output
files are read only after the runner container has ended and been removed, using the held-directory
regular-file, no-follow and size guards.
The Microsoft check compiles a small C source with `/MD /Zi`, links it with
`/debug` and kit library paths in `Z:\...` form, and requires both exits 0.
Each condition has its own report line: a PE output, linker version 7.10,
linker 90/3077 and C compiler 95/3077 build-tool records (the same reader as
originals), and C compiler 95/3077 on `link-check.obj` itself. The CodeView
debug record must be RSDS, have exactly 24 plus path-byte-length plus one bytes,
and name exactly `pdb_folder` plus `pdb`, ignoring
letter case. The PDB must be a regular file with the PDB 7 signature
`Microsoft C/C++ MSF 7.00`; its MSF information stream (stream 1) must have
at least 28 bytes, version at least 20000404, and the same GUID and age as the
program's RSDS record. MSF block sizes must be powers of two in 512..65536;
file size equals block count times block size. The directory must fit within the
file and its page map within one block. There must be at least two streams, no
more size entries than fit in the directory, and each non-nil stream must fit
within the file with its page list inside the directory. All block indices are
checked. Nil streams consume no page-list entries. `pdb_folder` refuses NUL bytes.
This shows that a complete compile, debug-information and link chain exists. It does not show that an
original can be linked identically. Kits without this declaration retain their
existing report lines and verdict.

With identity, ownership and the link check passing, `./recon.sh toolchain prove msvc1310`
returns 0 and prints this last line:

```
msvc1310: identity PASS; compiler-owned code PASS; link check PASS
```

With no pieces declared anywhere, ownership stays `PENDING`, the last line
includes `compiler-owned code pending`, and prove returns 1 even when the
link check passes. Calibration and DICE code probes remain outstanding.

## Lock format and adding a kit

Create `toolchains/<name>/lock` and `expect.toml`. Names contain lowercase
letters, digits and hyphens. Locks are UTF-8 text with LF line endings (CRLF is refused), one whitespace-separated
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
`assembler_version` line, `compiler_exits = [0]` and `assembler_exits = [0]`,
and per-original claims in `[[original]]` tables.
Each table has `name` (a program
from `recon.toml`) and a `pieces` list of exact rootfs-relative paths. No basename
search is performed, so copies under directories such as `usr/lib/xen/` are
irrelevant. An `optional` table maps a claimed path to a nonempty reason why no
non-trivial evidence is acceptable. It cannot excuse unequal local functions
(in an object or an archive), global differences or ambiguity. Keys of `pieces`,
`optional` and `absent` must be canonical relative paths (no leading `./` or
`/`, no `.` or `..` components, no doubled or trailing slashes); other spellings
are refused before any comparison, and conflicts between the tables are judged
without regard to letter case. Any claim path through a rootfs symbolic link is refused, including
`pieces`, `optional`, `absent` and shared-object variant paths. The error gives
the real rootfs-relative path so an alias cannot supply a second claim. An `absent` table maps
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
inputs or invalid setup return 2. Reports must come from real measurements.

## Compiler settings for game code

An installation proof, a successful link and a passing `matchcheck` fixture
leave the production settings open. The [calibration command](calibration.md)
measures a profile scoped to one original, kit and language. It uses the
dependency-aware build cache and the [independent function judge](match.md).
The `--limit` argument bounds new option combinations on each invocation.
Reusing the same pinned inputs resumes the experiment.

The [TinyXML study](tinyxml.md) includes input preparation and its eligibility
inventory. Once those inputs are in place, run

```
python3 -m recon flagsearch targets/bf2-linux-ia32/tinyxml.json --limit 2
```

The study tests a source candidate with a known signature difference. Its
partial coverage and uncertain source identity preclude whole-library
validation. It contains no DICE probes. Combined profiles require both settings
gates in [the plan](../PLAN.md#5-identifying-a-toolchain-and-proving-it-is-the-right-one).
At least 95% of the eligible functions of the whole calibration component
must match with every other difference explained. All twelve declared DICE
probes must independently match one option set.

[Game profiles](dice.md) use those same twelve required checks plus a
separate held-out evaluation on the winning discovery setting. The library
score remains supplementary for that scope. Profile selection repeats the
required measurements against current inputs. Evidence stays under
`state/calibration/`.

This path supports Linux ia32 non-PIC executables. Compiler-owned library
comparisons may mask known relocation fields when finding runtime pieces.
Calibration instead checks relocation targets. PIC relocations remain
unsupported. The Windows COFF reader used by the runtime proof cannot judge
a reconstructed game function against its linked PE image.

## Checks

`python3 -m unittest discover -s tests` builds synthetic packages, archives and
ELF fixtures, and uses an executable fake engine to verify arguments, setup
reuse, proof results and exit status. It needs neither network nor containers.
Actual archive resolution, image construction, identity and original-code
proofs must run on a host with an engine. Repeatability across two build hosts
remains a separate check from `PLAN.md` section 12.
