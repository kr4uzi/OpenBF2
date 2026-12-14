# OpenBF2 matching reconstruction: plan

## 1. Context and goal

The earlier reconstruction was checked by reading and review, which was slow and could be fooled by a
misread instruction. This tree replaces that method with a **matching reconstruction**: source code that, compiled with the original compilers and
options, reproduces the original machine code byte for byte. A compare tool decides, not a reader. That is what
makes cheap agents usable: a wrong answer cannot pass.

**Four deliverables**, each usable without the others:

1. **The source tree** (`src/`, `third_party/`): the result.
2. **The match tests** (`match`, section 8): a small stand-alone checker with three levels, function, unit
   and whole program. It needs only the originals and the toolchains, no model. It is the judge, so it is
   kept separate from the engine and workers cannot change it.
3. **The toolchain kit** (`toolchains/`, section 5): repeatable set-up of the old compilers, with proofs.
4. **The engine `recon`** (section 9): performs the reconstruction from the original binaries in one go,
   configured by one file, cancellable at any moment, continuing where it stopped when started again.

The plan is written for any agent or person; nothing in it depends on one model vendor. "Measured" means read from the original files on 2026-12-12.
"To verify" marks an assumption that a named step must prove before work builds on it.

## 2. Decisions taken (2026-12-12)

| | Decision |
|---|---|
| R1 | The content rules of the old project do not bind the new one. Whatever byte-exact output needs goes into the tree: original text constants, tables, anything read from the retail or debug programs. Licence keys, passwords and account data never enter the tree. |
| R2 | The Microsoft compiler comes from original Visual Studio .NET 2003 media, supplied locally; it is never committed. |
| R3 | Done = per function identical bytes (section 8). When all functions of a program are recovered, we aim for the identical program file; its feasibility is measured then. It is not a daily measure. |
| R4 | Workers get the present, non-matching reconstruction as a hint, as a sub-folder. Solution in section 7: same repository, new branch without shared history, present tree shown in `ref/` by git itself. The present tree stays as it is. |
| — | decomp.me may be used, public site included: the binaries are publicly available anyway. |
| R5 | Compilers run in containers on Linux build machines; any machine can run the engine. Machines, paths and sources sit in the configuration file, so the whole set-up can be repeated elsewhere. |
| — | Start fresh from the original binaries only. Decompiler dumps and analysis projects made earlier are not inputs; `recon` derives everything again. |

## 3. What the originals tell us (measured)

| Original | Built with | Notes |
|---|---|---|
| Linux ia-32 `bf2` | 720 units GCC 3.3.6 (Ubuntu 1:3.3.6-15ubuntu4); 63 units GCC 4.2.4 (4.2.4-1ubuntu4); 6 start-up units (4.2.4-1ubuntu1) | 718 `.cpp` and 68 `.c` file records. The counts fit **C++ with g++ 3.3.6, C with gcc 4.2.4** (to verify per unit; the stamps are not tied to file names yet). Full symbol names. 48,726 functions, 8.3 MB code. |
| Linux ia-32 `libaidll.so` | 481 units GCC 3.3.6, 2 start-up units 4.2.4 | Position-independent. 12,163 functions, 3.2 MB code. |
| Linux ia-32 `libdice_py.so` | GCC 4.2.4 | Python 2.3 interpreter. Calibration requires support for position-independent code (section 5). |
| Linux amd-64 `bf2`, `libaidll.so` | GCC 4.0.3 (Ubuntu 4.0.3-1ubuntu5), start-up units 3.4.6 | Built on a different, older system. Second witness, later. |
| `BF2.exe` (2009-08-20) | Microsoft C/C++ 13.10 build 3077 (Visual C++ .NET 2003, no service pack), linker 7.10 | 896 C++ objects, 131 C objects, 11 assembler objects. No whole-program optimisation. DLL run-time (MSVCR71 / MSVCP71). No RTTI. No symbols. |
| `Bf2_w32ded.exe` | same | 615 C++ objects, 48 C objects: a subset of the client. |
| `RendDX9.dll`, `AIDLL.dll`, `AIDLL_w32ded.dll`, `BF2Audio.dll`, `SwiffPlayer.dll`, `Memory.dll`, `BF2VoipServer.*`, `TextureAtlasBuilder.dll`, `BF2ServerLauncher.exe`, small helper DLLs | same compiler build 3077 | 227 / 425 / 423 / 21 / 74 / 13 / about 50 / 13 / 105 C++ objects. |
| Foreign objects inside the Windows files | compiler builds 2179 and 4035, Visual C++ 6 and 2002 / 2008 import libraries | Static libraries from SDKs. Linked as they are, never reconstructed. |

Three facts shape the plan:

1. **The Linux files name everything.** Every function has its full C++ name with parameter types, and the
   786 file records give the original source file list. 65 % of the functions in `bf2` (31,916) are "weak":
   code from headers (inline functions, templates). So the Linux files tell us what lives in a header.
2. **Small functions are many, big functions are the bulk.** In `bf2`, 84 % of the functions are at most
   256 bytes but hold only 26 % of the code; the 5 % above 512 bytes hold half of it.
3. **No whole-program optimisation anywhere.** A function's machine code depends only on its own source file
   and the headers it includes. Source files are independent units of work.

## 4. Inputs and tools

**Inputs (nothing else)**
1. The retail programs: Linux ia-32 and amd-64, Windows 1.50.
2. The editor installer supplies the editor programs and diagnostic builds.
   The latter provide names, source paths and assertion texts. The suffix
   alone establishes neither the optimization settings nor symbol availability.
3. Public upstream source of the third-party libraries, at the exact versions.
4. The present reconstruction, as an unverified hint (section 7).

**Analysis** (all run by `recon`, headless, results written as plain files)
- **Ghidra 12.1.4** headless with our scripts `FixGccThisCalls.java`, `FixPlaceholderEnums.java`,
  `ExportBF2.java`: import, analysis, export of disassembly, decompiler output, data references and types
  per function. Projects are created anew from the binaries.
- **REA** (a reverse-engineering MCP server): interactive questions about a
  binary. Offered to the capable tier and to people. Cheap workers never need it.
- Our own ELF and PE readers for compiler stamps, symbols, file records, build-tool records. The useful
  parts of the present `tools/tracks` (`pe_ledger.py`, `pe_ties.py`, `name_map.py`, `server_twins.py`) are
  reused as code for tying Windows functions to Linux names.

**Comparing** (open source; each checked before we rely on it)
- **objdiff** (`objdiff-cli`): per-function object comparison that understands relocations. First choice
  for ELF and Windows objects.
- **asm-differ**: readable difference of one function, the text a worker sees.
- **decomp-permuter**: random harmless rewrites of a nearly matching function until the bytes match. No
  model needed.
- **reccmp**: compares a rebuilt Windows program with the original by address. Fallback for the Windows side.
- Our **splitter** (to write): cuts each original function with its relocations out of the linked file into
  a comparison object, keyed by name (Linux) or address (Windows).

**Compiling**
- Container images (Podman), one per toolchain, built from the configuration file.
- **Wine** in the container runs the Microsoft compiler on Linux, so one kind of machine serves
  all targets. `recon setup` installs it from pinned packages. One long-lived container per machine
  keeps one Wine server; compiles run in parallel inside it. To verify against real Windows (section 12).
- Python 3.11 or newer with its standard library for `recon`. Compiler containers run offline.
  The coordinator can reach an explicitly configured [Linux build host](docs/remote.md) over SSH
  and send requests to configured models. Setup downloads pinned inputs.

**decomp.me** (public site): one function, its context and a compiler in a web page, editable by anyone.
Two uses: parked functions are posted there so that people can help, and its compiler builds serve as an
independent cross-check of ours. The automatic loop stays local (speed, no dependence on a site). To
verify: which of our four compilers the site offers.

## 5. Identifying a toolchain, and proving it is the right one

**Identify** (`recon identify`, prints section 3's table for any binary):
- Linux records compiler stamps from `.comment`, file records and the ELF type.
  Stamp counts cannot assign compilers to individual source files.
- Windows: the build-tool record in the file header (tool kind, build number, object count), linker version,
  imported run-time DLLs, presence of RTTI and of stack-check code.
- Options are recorded nowhere. They are found by trial (below).

**Prove.** The first two checks concern the installation and are recorded in
`toolchains/<name>/proof.md`. The other two concern build settings for a specific
program, toolchain and language. A game profile requires independent game validation.
Combined profiles also require the known-source gate.

1. **Identity.** The compiler prints the exact version of the stamp; every package or media file is
   recorded with its checksum in `toolchains/<name>/lock`.
2. **Compiler-owned code.** Each original contains pieces from the compiler's own libraries (start-up
   code, 64-bit division helpers, exception helpers, stack probes). Those bytes must equal the bytes in our
   installation's libraries. This shows these installation pieces are present; identical pieces in other releases
   are not excluded. The build-tool records carry the release.
3. **Known-source calibration.** Candidate components include Python 2.3, TinyXML, expat,
   minizip, gameswf, zlib and the GameSpy SDK. Establish that the component occurs in the original.
   Pin its version, applied patches, full sources, headers, assumptions, linked file records
   and expected eligible function count before scoring. At least 95% of the whole library's
   eligible functions must be exact. Explain each remaining difference. Count sized aliases
   once per address and measure code bytes by the union of ranges. Unresolved ownership,
   unsupported comparisons, a partial survey or uncertain source identity prevent validation.
   The [TinyXML study](docs/tinyxml.md) uses a 2.3.4 candidate with a known signature
   difference. Compiler flags alone cannot explain that discrepancy.
4. **DICE code probes.** [Game discovery](docs/dice.md) ranks settings on at least 50
   functions across three or more units. Freeze the ranking rule, option order and separate
   validation units in advance. Under the selected option set, all twelve required functions
   and every held-out function must match. Include accessors, calls, loops or containers,
   floating-point operations and, for C++, constructors and destructors. Verify a call relocation
   and include a function beyond the trivial size range. Game profiles are limited to the measured
   file records. Library settings may differ and the library's independent result is supplementary.
   Combined profiles retain both gates. A translation-unit override needs evidence from its file.

The [bounded option search](docs/calibration.md) enumerates declared combinations of
optimisation level, processor target, frame pointer, inlining, floating-point behaviour,
exceptions, pooling, function-level linking, stack checks, alignment and packing.
`recon flagsearch` currently supports Linux ia-32 non-PIC executables. PIC and Windows
calibration require additional independent comparison support. Several combinations can
fit the same evidence, so a passing profile does not establish a unique historical command.

**Source paths belong to the options.** The originals carry the path of a source file exactly as the
compiler was given it, next to the line number of each assertion (measured: full paths under
`C:\dice\Projects\BF2Branches\Patch_1_50\Code\BF2\` on Windows, 163 source files in `BF2.exe`; paths relative
to the build folder on Linux, 199 in `bf2`). Matching that spelling is the goal. The current GCC
build records the path passed under `/checkout/` and leaves any difference visible to the judge.
The line number pins where the assertion stands in the source file. Where functions have no
names (Windows), a reference to a `.cpp` path ties the function to that file and the line numbers order
the functions in it; a header path proves nothing about ownership.

## 6. Which toolchain builds what

| Toolchain | Source | Builds |
|---|---|---|
| `gcc336-i386` (g++ 3.3.6, 1:3.3.6-15ubuntu4, with its own C++ library headers) | old-releases.ubuntu.com, pool `universe/g/gcc-3.3`, packages `*_3.3.6-15ubuntu4_i386.deb` (present 2026-12-12); base system Ubuntu 8.04 i386 (to verify) | All C++ of ia-32 `bf2` and `libaidll.so`. **First and main target.** |
| `gcc424-i386` (gcc 4.2.4-1ubuntu4) | old-releases.ubuntu.com, pool `main/g/gcc-4.2`, packages `*_4.2.4-1ubuntu4_i386.deb` (present 2026-12-12); base system Ubuntu 8.04 i386 with updates (to verify) | The C units of ia-32 `bf2`; calibration with Python. |
| `gcc403-amd64` (4.0.3-1ubuntu5) | Ubuntu 6.06 amd64 archive (to verify) | amd-64 `bf2` and `libaidll.so`, second witness in phase 8. |
| `msvc1310` (13.10.3077 with the 2003 headers; DirectX SDK of early 2005 and Platform SDK for client files) | original Visual Studio .NET 2003 media | Everything on Windows. |

Each source file is compiled by exactly one toolchain per target; the assignment sits in the target's unit
list. Third-party code keeps its upstream source in `third_party/` at the exact version plus a patch file; it
is matched like everything else but never rewritten by hand.

## 7. One source tree, and the present tree as a hint

**One `src/` for all programs:**

- The originals were built from one code base. A function shared by the Linux server, the Windows server and
  the client must match in all three from the same text. That is a second and third check on the same
  source, and it removes the freedom to write odd code that happens to satisfy one compiler.
- Platform differences are written as the original had them: `#if` on the platform and on the
  dedicated-server switch. An `#if` is allowed only where the originals really differ in behaviour or calls,
  never as a device to make two compilers match. A function that cannot match everywhere from one text is
  recorded as open for that program, with the reason.
- Two folders would double the work, let the copies drift, and hide exactly the differences we want to see.

**Parallel work does not need separate folders. It needs three things:**
1. **The source file is the lock unit.** One file, one owner at a time. `bf2` alone has 718 of them.
2. **Workers do not edit the tree.** A worker returns one function body. The integrator places it at the
   position the original order dictates, rebuilds, compares, commits. Two bodies for one file never conflict.
3. **Headers have one writer.** Class layouts and inline functions affect many files. Header changes go
   through one serialised queue; after each, every dependent file is recompared, and a change that
   un-matches anything is rejected.

**Where the tree lives.** In the same repository, on a new branch `matching` that shares no history with
`main`. The present reconstruction is not copied in; git shows it beside the new tree:

- `git show main:<path>` prints one file of another branch without switching.
  `git worktree add ref <commit>` puts a whole other commit into a sub-folder while the current branch
  stays checked out. Both use the one clone; nothing is duplicated in history.
- The configuration names one pinned commit of `main` (today `f8cd6928`). `recon setup` creates `ref/`
  from it as a worktree, read-only, ignored by the `matching` branch. On another machine the same clone
  and the same command give the same folder.
- `main` stays as it is. The `matching` branch carries no build workflows, so pushing it starts nothing.
- `recon` builds a **reference index**: original function → place in `ref/`. It uses the present tree's own
  ledgers, which already tie originals to source (`docs/tracks/srv/ledger.csv`: address, symbol, file;
  `docs/tracks/client/bodies.csv`: 39,197 client rows; `docs/tracks/rend/attribution.csv`), and a name
  search for the rest.
- A work packet carries the fitting excerpt, labelled "hint, unverified". The capable tier may read all of
  `ref/`. Nothing enters `src/` except through the compare loop, so a wrong hint costs attempts, never
  correctness.

```
recon.toml      the one configuration file
recon/          the engine (Python)
match/          the match tests (Python, stand-alone; the engine calls them)
src/            one tree, original folder and file names (from the Linux file records)
third_party/    upstream sources at exact versions, with patches
targets/<program>/   units.csv (file, toolchain, options, order), symbols.csv (name, address, size, unit),
                     ledger.csv (state per function), near/ (best unfinished attempts)
toolchains/<name>/   lock, container definition, proof.md
agents/         adapters, a few lines each; AGENTS.md holds the worker rules
ref/            present reconstruction at the pinned commit (ignored, read-only)
state/, cache/  run state and build cache (ignored, disposable)
```

Addresses stay in `targets/`, not in source comments: one function can belong to several programs.

## 8. What "match" means

- **Function exact (the daily measure):** same bytes; every address field compared by its target (same
  callee, same data symbol, same constant bytes). Padding between functions ignored.
- **File exact:** all functions of the file exact, in the original order, and its constant data, tables of
  virtual functions and start-up code equal.
- **Program exact (the aim once all functions of a program are recovered):** the linked file equals the
  original except time stamps and checksums. Needs the original linker and libraries; feasibility is
  measured when we get there.

**The match tests** (three commands, because each answers a different question):

| Command | Question | Used as |
|---|---|---|
| `match function <name>` | Does this one function match? Prints percentage and differing lines. | The worker's loop; the daily count. |
| `match unit <file>` | Is this source file complete: all functions, their order, constant data, virtual tables, start-up code? | **The gate for every commit** (no unit may get worse). The function test alone cannot see data and order. |
| `match program <program>` | Is the linked file identical? Before that: which sections and address ranges differ, traced back to units. | The milestone per program; run regularly as a measure once most units are exact. |

Each command returns pass or fail for scripts and writes a report file; `match all` produces the progress
page. Anyone with the originals and the toolchain kit can run them without the engine and without a model.

Ledger states per function and program: `todo`, `exact`, `near` (percentage, best attempt kept), `blocked`
(reason), `library`, `generated` (compiler-made, follows from the class). Progress is counted in functions and
in code bytes, per program. No other state counts as done.

A style gate keeps the source honest: no inline assembler, no compiler-specific tricks to steer code
generation, no `#if` on the compiler. What the gate refuses stays `near`.

## 9. The program `recon`: one go, cancellable, resumable

```
recon setup      build containers and toolchains, fetch pinned inputs, check out ref/   (repeatable)
recon run        do everything that is left, in stage order
recon status     progress per program, stage and tier; spend; what is parked and why
recon verify     clean rebuild, `match all`, rebuild the run state from the tree
```

The engine never judges. It calls `match` and records what `match` says.

**Configuration (`recon.toml`)**: paths of the originals and the media; machines and how to reach them;
container engine; toolchain sources and checksums; reference repository and commit; which programs are in
scope; number of parallel workers per machine; per tier the adapter, model name, attempt limit and spending
limit per day; whether to stop at the gates of section 11 or run through. A second machine or a different
model is a changed line, not changed code.

**Stages** (`run` walks them; each is skipped when its recorded inputs are unchanged):
`identify → analyse (Ghidra export, split, symbols, ties, difficulty) → prove toolchains → find options →
skeleton (classes, headers) → match → link`.

**Why stopping is always safe**
- The truth is the git tree plus the originals. `exact` is recomputed, never believed. `state/` and
  `cache/` can be deleted; `recon verify` rebuilds them.
- Every accepted function is one step: place, rebuild the file, compare on all its programs, commit. A stop
  before the commit leaves the tree untouched; at start the work tree is reset to the last commit.
- Jobs are held by leases with a heartbeat. At start, leases without a live holder return to the queue.
- Best unfinished attempts are saved in `targets/<program>/near/`, so a later run or a dearer tier starts
  from them.
- First Ctrl-C: hand out no new jobs, let running ones finish. Second: end them. Both are safe.

**Why it does not get stuck**
- A function that fails all tiers is parked with its reason and best attempt; the run goes on.
- A model that reports a usage or rate limit is paused with a growing wait; other tiers keep working. Spent
  daily limits end the run cleanly; the next start continues.
- Nothing waits for a person unless the configuration asks for gate stops.

Honest limit: "one go" holds for the mechanical bulk. Parked functions and some header design will need a
capable model's or a person's look afterwards; `status` lists them.

## 10. Work protocol: any model, cheap first

**The packet** (plain text, built by `recon`): the original's disassembly with named call and data targets;
decompiler output; the full prototype (from the Linux name); the class definitions and callee declarations
needed; referenced constants; the hint from `ref/`; one already matched similar function; the rules.

**The loop.** A candidate is compiled inside its real source file with the real compiler and options, compared,
and answered with the percentage and the differing lines, in seconds (objects are cached by content).
Two adapter kinds, both vendor-neutral:
- **Chat adapter** (cheap tiers): `recon` itself runs the loop. It sends the packet, receives code, sends back
  the difference, up to the attempt limit. Any service or local model that takes text and returns text fits.
- **Agent adapter** (capable tier): `recon` starts an agent program in a sandbox folder holding the packet
  and one command, `recon try`. Any agent product that can read files and run a command fits.

**Acceptance is never the worker's claim.** The integrator reruns the comparison on a clean build of the
whole file and checks that no other function got worse.

**Tiers** (routing by a difficulty number computed from the original: size, branches, loops, floating-point
instructions, exception regions, signs of inlined code):

| Tier | Who | Takes | Share in `bf2` (measured sizes; routing to be tuned) |
|---|---|---|---|
| 0 | No model: generators and the compiler itself | accessors, forwarding functions, compiler-made constructors, destructors and thunks, container code that falls out of the headers | large part of the 65 % header functions |
| 1 | Cheapest model | up to about 128 bytes, straight-line or one branch | about 70 % of functions, 14 % of code |
| 2 | Mid model | up to about 512 bytes | to 95 % of functions, 50 % of code |
| 3 | Capable model, with REA and all of `ref/` | above that; exception-heavy code; inlined helpers to discover; header design | 5 % of functions, half the code |
| P | decomp-permuter, no model | anything stuck above about 90 % with only register or order differences | |
| — | Parked | `near` after tier 3 and P | |

A failed tier hands its best attempt upward, so the dearer model starts from 80 % instead of from nothing.
Every attempt is logged (tier, attempts, result, cost); the routing limits are tuned from that log.

**Choosing the model (owner decision 2026-12-12).** The tiers above are the starting guess. From the pilot on,
`recon` chooses per function among a list of candidate models in `recon.toml`:
- For each difficulty class it keeps, from its own attempt log, the expected cost per exact function of every
  candidate (cost of all attempts divided by exact results), and sends a function to the cheapest.
- A candidate that fails hands its best attempt to the next cheapest by that measure, as above.
- A small fixed share of the work goes to the other candidates, so the numbers stay current and a new
  candidate gets measured.
- Each model has a direct configuration entry. Entries sharing a key share its spending policy.
  A key can use a daily limit or explicitly rely on its provider's allowance in local configuration.
  The coordinator tracks costs under either policy so it can compare the cost of an exact function.
Built and measured in the pilot (phase 4); the pilot report shows the saving against the fixed tiers.

**Keeping the cost per function low.** Measured: one agent job for a trivial function costs about 37,000
tokens, nearly all of it the agent program's own overhead. So:
- *No model where the bytes follow from something else.* A third of the functions in ia-32 `bf2` (15,823)
  and 18 % in `libaidll.so` have a body byte-identical to another function's: one solution is tried on all
  of them. 16,427 functions in `bf2` are at most 16 bytes: a generator writes them from the prototype.
  Header code (65 % of `bf2`) is solved once per header function, not per copy. Near misses go to the
  permuter first.
- *The chat adapter for small functions.* One packet in, code out, then only the differing lines. The agent
  adapter is for large functions and header design.
- *One class or source file per request.* Rules and class definitions stand first and unchanged, so they
  are sent once per group and a provider's prompt cache applies to every retry.
- *Small packets.* Only the declarations the function uses, compact disassembly, one matched example.
- *Tokens per exact function* are logged per difficulty class and model; routing follows that number.
The pilot reports the figures per measure.

**Order:** leaves first. A function whose callees were inlined cannot match before those callees exist. The
Linux files show which callees stayed real calls, so the order is computed.

## 11. Build order

`recon` is built stage by stage; each phase delivers working stages and ends with a short report and a gate.

- **0. Empty tree.** New branch `matching`, `PLAN.md`, `AGENTS.md`, `recon.toml`, the run-state core
  of `recon` (stages, leases, resume), `ref/` checkout and reference index.
- **1. Toolchains.** `setup` builds the containers; proofs 1 and 2. objdiff, asm-differ, decomp-permuter
  installed and checked. *Gate: both ia-32 GCC toolchains and the Microsoft compiler pass identity and
  compiler-owned-code proofs.*
- **2. Analysis and match tests.** `match function` and `match unit`; `identify`, Ghidra export, splitter, unit and symbol lists for ia-32 `bf2`,
  `libaidll.so`, `Bf2_w32ded.exe`, `BF2.exe`; difficulty numbers; ties of Windows functions to Linux names.
  *Gate: every original function compares with itself as exact, and a changed constant, a swapped callee
  and a reordered instruction are each detected.*
- **3. Options.** Apply the section 5 gates for the declared profile. A game profile requires
  **all 12** declared DICE probes and the separate held-out units' selected functions to match
  under one setting. The known-source gate requires 95% exact with all residual differences
  explained. It applies to library evidence and combined profiles.
- **4. Pilot.** Three source files (one math, one game-logic class, one container-heavy) through the whole
  program on Linux, then on `Bf2_w32ded.exe`, including a deliberate stop and restart. Measures: exact
  rate per tier, attempts, time and cost per function, how often one text matches both compilers. *Gate: at
  least 70 % of the pilot's functions exact on Linux and half of those also on Windows; otherwise the plan
  is revised before mass work. The pilot's numbers replace the estimates in section 10.*
- **5. Skeleton.** Class definitions and header functions for the Linux server and the AI library, in
  dependency order, by tier 3 through the header queue. Tier 0 then closes what follows automatically.
  Headers start from `ref/` as drafts, rewritten for the old compilers. The size and member-position
  assertions of `ref/` (1,436 measured) are carried over as a first mechanical test of each header,
  before any function is tried against it.
- **6. Mass matching, Linux.** `bf2` and `libaidll.so`. Each function with a Windows twin is compared there
  in the same step.
- **7. Windows.** The rest of `Bf2_w32ded.exe`, then `BF2.exe`, `RendDX9.dll`, the other DLLs. Client-only
  code has no Linux names; names come from the debug builds and from use.
- **8. Whole programs.** Use `match program` to measure complete units and then
  whole images where feasible. The amd-64 server provides a further check.
  The editor executable, its engine libraries and its plugins have their own
  reconstruction targets. Prioritize sources shared with the game. Keep the
  installer’s `_r` builds as supporting evidence outside progress totals.

The playable macOS, Linux and 64-bit Windows clients are a later consumer of this tree through a separate
platform layer. This plan makes no choice that blocks them and decides nothing about them.

## 12. Verification

- Splitter and compare tool: the self-tests of phase 2, rerun in every gate.
- Toolchains: the four proofs of section 5, rerun whenever a container is rebuilt.
- Tree: `recon verify` rebuilds everything from a clean checkout in the containers, recompares every function
  of every target, and fails if any ledger row claims more than the comparison shows or any function is
  worse than in the last commit. This is the only gate for a commit.
- Resume: stop `recon run` at random points (also by killing it) in the pilot; after restart, `verify` must
  pass and no accepted function may be lost or repeated.
- Repeatability: `recon setup` on a second machine from the same `recon.toml` must yield the same proofs
  and the same objects for twenty sample files. The same test compares Wine with real Windows.
- End to end, per program: when its files are exact, link it and compare with the original.

## 13. Risks

- **One text for two compilers** may fail more often than hoped. The pilot measures it; if it is common,
  the plan is revised with the numbers on the table.
- **Inlined helpers** are the expensive part: they must be invented with the right shape before their
  callers match. That is why the skeleton phase exists and why it is tier 3 work.
- **The exact Ubuntu packages** must still be obtainable from the old archives. Phase 1 finds out first.
- **Windows client code has no names.** It will be slower per function than the Linux files.
- **The hint can mislead.** The present tree was not written for these compilers. The compare loop bounds
  the damage to wasted attempts; the pilot measures whether hints help or hurt per tier.
