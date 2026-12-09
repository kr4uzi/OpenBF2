# Work tracks after the AI subproject: shared rules

Owner decision (2026-11-03): the AI subproject is closed. The remaining work against retail 1.50 is split into
tracks. Each track runs as its own session in its own worktree, organised like the AI subproject. A main
coordinating session merges green track states into `mac-metal` and runs the owner's hand-play sessions on request.

| Track | Session name | Branch / worktree | Owns (edits only here) | Start |
|---|---|---|---|---|
| rend: renderer + Apple silicon | `rend-track` | `rend-track` | `Code/BF2/RendDX9`, `RendMisc`, `Geom`, `GeomMisc` (after the PR #60 sync; decided 2026-11-03), `Scene`, `Platform/Gfx`, Metal bridge, `tools/macos/nativefx`, `Code/Tests/macos_c_arm64`, `Code/StaticPlugins` (the `__APPLE__` exit-time deinit, 2026-11-04) | now (priority) |
| srv: server, network, stability | `srv-track` | `srv-track` | `Game/GameServer`, `IO`, `Platform` net/thread/process code, `Core/Thread*`, `Core/Mutex`, `Core/SystemInfo`, `Core/Timer`, `Core/PluginDll`, `Core/Module`, `Core/ModuleRegistry` (decided 2026-11-03) | second |
| game: gameplay and UI frontiers | `game-track` | `game-track` | `Game` (except GameServer, DemoRecorder, MatchMaking, Persistence), `Menu` (except HudVoip), `Physics`, `Sound`, `Animation`, `Core` (except the srv files), `External/BFMeme`, `External/gameswf` (except VoIP natives) | third |
| feat: demo, VoIP, PunkBuster | `feat-track` | `feat-track` | `Game/DemoRecorder`, `VoipServer`, `Menu/HudVoip`, Swiff VoIP natives, PunkBuster interface | after the owner's decisions (see its START) |
| online: ranked, stats, GameSpy | `online-track` | `online-track` | `Game/MatchMaking`, `Game/Persistence`, GameSpy SDK glue | last |
| swf: SwiffPlayer gameswf full recovery | `swf-track` | `swf-track` | `External/gameswf` (except the `SwiffPlayer/` natives and VoIP natives), `External/base` (taken from game while it runs, owner 2026-11-05) | after rend reports 100% |

Not a goal for now: the matching (byte-identical) builds. The owner dropped that goal on 2026-11-05 and may take
it up later; the AI subproject's matching-build plan (kept outside the repository) stays as the model. Exact behaviour (rule 3) still applies.

## Rules for every track

1. **Branches.** Work on your track branch; agents use sub-worktrees `<track>-<tag>` on
   branches `<track>/<tag>`, merged into the track branch by the track session. Never commit to `main`,
   `mac-metal` or `mac/c-asan-heap`. **Never push anything** (owner, 2026-11-02: no pushes to origin until the
   owner says so).
2. **Stay current.** After the main session reports a new `mac-metal` head, merge `mac-metal` into your track
   branch before the next agent starts (agent worktrees branched from an old head showed already-fixed bugs
   to the owner).
3. **Fidelity.** As close to retail as possible; change only for processor-architecture or platform reasons.
   Keep the original TU/function structure where it costs nothing (a matching build may come back later). Platform
   code goes behind `#if` with a `[CHOSEN, not recovered]` label. AGENTS.md evidence rules apply. Never copy
   from other reconstructions (inspiration only). Never commit game-derived content.
4. **Ownership.** Edit only the paths your track owns (table above). Need a change elsewhere: message the
   owning track session (and copy the main session), and record it in your `HANDOFF.md`. Shared headers that
   several tracks touch: the main session decides. `Game/Common/GhostManager.cpp` stays game-owned; srv changes to
   its weak `io::NetworkManager` members go through game-track (decided 2026-11-03).
5. **Ledger and progress (recoverability).** Each track keeps `docs/tracks/<track>/ledger.csv` (one row per
   binary function it owns: `image,address,size,symbol,file,status,commit`, status
   `todo|done|stop|skip|chosen`), generated with a script under `tools/tracks/` (model:
   `tools/ai-reconstruct/build_ledger.py`), and a progress log (a dated line per merge, running agents, next
   items) with the track's other notes outside the repository (rule 11). On resume: read this README and the
   track's start brief, progress log and hand-off notes; check `git worktree list` for unmerged
   `<track>-*` worktrees; continue. The [client review ledger](client/ledger.csv) records client-behaviour
   verdicts, and the generated [progress page](../progress.md) combines all five function ledgers.
6. **Gates before you report a state green:**
   - Build in your worktree: `cmake --build out/build/<track> --target bf2_client bf2 bf2_aidll bf2_vtable_audit`
     (configure like the integration build, incl. `-DBF2_FX_NATIVE_DEPS=<nativefx build>` (see
     `docs/building.md`) and `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`). **Required:** `-DCMAKE_OSX_ARCHITECTURES=x86_64`;
     without the renderer the client crashes at login in `HudInformationAdapter::setMapStatic` (this=0), seen 2026-11-04. The vtable audit stays at 0 failures.
     Optional for new build dirs: ccache (`-DCMAKE_C_COMPILER_LAUNCHER=ccache
     -DCMAKE_CXX_COMPILER_LAUNCHER=ccache`). Adding it to an existing dir rebuilds it once. Cached
     objects can carry another worktree's path in debug info and `__FILE__`, so don't use a path in a log as evidence
     of which worktree built it. Don't install or upgrade anything through brew (it broke cmake once, 2026-11-03).
   - Smoke: `python3 tools/macos/loopback/loopback.py --build <track> --ai --bots 16 --ai-spawn-only
     --input-script play-combat --client-seconds 200`: client runs to its timeout, no new `[FRONTIER]`.
   - Demo: `python3 tools/macos/loopback/demo_cycle.py --build-dir out/build/<track>`: records 60 s with 8 bots
     on the server, plays the file back on the client; must print `demo_cycle: PASS`.
   - Your track's own test (in its START).
7. **Runs.** Only through `tools/macos/loopback/` (sandboxed, offline, port 16890/29911, never 16567; the
   machine-wide lock serialises runs, queueing is normal). The game installation is read-only.
   Judge scripted runs from logs. **Non-trivial mechanics are tested by the owner by hand** (vehicles,
   flying, revive, capture, chat, menus): prepare the session and a short numbered checklist; ask the main
   session to start it, or ask the owner directly in your session.
8. **Shared tools are serialised (owner, 2026-11-03).** The rea MCP/Ghidra session and `tools/tracks/` are shared
   by all tracks: only one track works on shared tooling or runs Ghidra analysis at a time. A track that needs another
   track's tool or export waits until that track has committed it to mac-metal, then imports the committed version.
9. **Budget.** Shared account limits. At most 2 track sessions active at the same time besides the main
   session, and each track runs at most 1 agent at a time. Filter logs, never dump them.

10. **Cleanup after merge (owner, 2026-11-04).** The disk filled at 06:06 on 2026-11-04 (ENOSPC for every session)
   from ~20 finished agent worktrees with ~1.5 GB build dirs each. Right after a track merges an agent branch into
   its track branch: (1) check the branch is merged (`git merge-base --is-ancestor <branch> HEAD`) and the worktree
   has nothing uncommitted outside `out/`; (2) copy what the notes cite (run directories they name:
   client.log, client.result, client.command.txt, a few key present PNGs, any bundle artifact) into the track
   worktree's `out/evidence-runs/`; (3) `git worktree remove --force <track>-<tag>` (the
   branch stays). Check `df -h ~` before starting a batch of agents and keep at least ~20 GB free; never let
   finished agent worktrees accumulate. Build dirs and worktrees fill the disk; loopback run folders are mostly
   APFS clones and free little. Remove only your own track's merged, clean worktrees.
11. **Keep slice notes out of the repository (owner, 2026-11-14).** Slice reports, progress logs, hand-off
   notes, agent task prompts and progress files, audit tables and run logs are working material: keep them
   outside the repository, never under `docs/`. `docs/` holds only the guides listed in `docs/README.md` and the
   data tables that committed tools and tests read or write. Anything a developer needs later goes into a
   source comment beside the code (with its retail evidence) or into one of those guides; never cite a note
   from code. Before you report, check that `git status` shows no new files under `docs/`.

## Communication (same as the AI subproject)

- **Live:** a message to the session name (main session, or the track names in the table).
- **Durable:** the track's hand-off note, two sections: "Requests from main / other tracks" (R1, R2, ...,
  appended by the sender) and "Reports to main" (the track's merge-ready states and findings). It lives with
  the track's notes outside the repository (rule 11) and is never committed.
- **Merge request to main:** message the main session: track branch, commit hash, what changed, gate results
  (build, audit, smoke, track test, run directories). The main session merges via `mac/c-asan-heap`, reruns
  build + audit + smoke, fast-forwards `mac-metal` (local only), and replies with the new head.
- **Hold:** if you find a regression in something you reported green, message the main session at once
  ("hold <hash>"), as the AI session did with e2.

## Constructor defaults

`python3 tools/tracks/constructor_stores.py --binary "$BF2_ELF" 0x082a3ce0`
lists the original x86 constructor's own stores and calls as JSON. It reads the
ELF section/symbol tables and local `objdump` instructions without running the
image. Object-pointer provenance is intersected at control-flow joins; unrelated
register bases are never assumed to be the receiver. Immediate and read-only
constant stores retain their exact widths and bit patterns. Vtable and data
symbols are identified where available. Computed values, conditional stores,
indexed loops and callee boundaries remain explicit. One level of call-free,
branch-free member constructors containing only constant stores is expanded with
its subobject offset. An unattributed store means destination provenance was not
established; it is not claimed as an object member.

`python3 tools/tracks/constructor_defaults.py --binary "$BF2_ELF"` generates
[`bf2/template-defaults.csv`](bf2/template-defaults.csv); add `--check` to reject a
stale table. The generator pins the original ELF identity. It inventories
out-of-line constructors of classes ending in `Template` and the particle template
bases. It also examines vtable-only classes through their single-allocation factories;
a missing constructor or ambiguous factory remains an open boundary. RTTI-only template
interface names are included with that boundary instead of inventing constructors for them.
Optional `--cache DIR`
writes extracted analysis into an existing scratch directory; generation and
checking still read the original image. Run the tools tests with
`python3 -m unittest discover -s tools/tracks -p 'test_*.py'`.

`--opaque-ranges` generates [`bf2/constructor-opaque-ranges.csv`](bf2/constructor-opaque-ranges.csv)
for both template and instance inventories; add `--check` to verify it. This lists original
stores intersecting padding, unnamed scalar/array declarations and character arrays, including
partial overlaps. Unbounded writes and declarations without an established offset or extent
remain explicit. The inventory does not assign semantic names, identify readers, establish a
final default or prove the absence of writes through callees or other receiver aliases.

Add `--instances` to generate [`bf2/instance-defaults.csv`](bf2/instance-defaults.csv)
from non-template constructors under `dice::hfe::world`. This mode retains distinct
constructor overloads while merging C1/C2 variants; use `--instances --check` to
check its table. Soldiers, projectiles, weapons and vehicle bases are inspected
before specialized effects and service classes. That ordering is an audit priority,
not an allocation-frequency measurement.

`--factory` on the store extractor traces a factory with exactly one
symbol-proven scalar `operator new` call. Its returned pointer becomes the
object root; factory arguments never become object pointers. Store conditionality
then refers to paths after allocation, so refusing to create an object is distinct
from conditionally initializing an existing object. The table uses this mode for
inlined template constructors and labels their writes `factory store`.

Each CSV row is a store, a call boundary, or an unmapped source member. An
`equal` or `differs` result compares a source initializer with an original store
at a documented header offset or a validated original i386 declaration layout.
`constructor_layouts.py` derives selected member blocks using original type widths,
base extents, documented offsets and recorded ELF accessor anchors. A conflicting
offset, unsupported type or wrong extent rejects the augmentation. Client-only
offset comments never establish server offsets. The table records unresolved layout
conflicts separately; native `sizeof` never supplies an original offset.

The source reader handles scalar literals, unambiguous enumerators, selected
binary32 expressions and aggregate components. It preserves constructor overload
ambiguity. Vector and string emptiness are compared semantically, without comparing
native STL representations. Selected call-free setters can forward a proven
constant argument to a store; the current source setter and its actual argument
must both be identified. These rows are labeled `setter store`. A few manually
inspected untouched members are recorded as `untouched`, never a numeric default or an
`equal` result. An absent constructor store does not establish the allocation's contents.
Follow the allocator and all writes before the first read separately. Keep deterministic
source initialization when a later writer makes it unobservable; a deliberate correction
of an original indeterminate read belongs in [Retail fixes](../retail-fixes.md).
For a source member without an own-body store, a readable constructor initializer
remains visible in `source_value` without establishing the original value.

Earlier stores overwritten in the same body
are identified separately, including partial byte-range overlaps. A later conditional
write, unbounded object-range write or unexpanded call that may reach the member
prevents an equality verdict. Call-free callees can provide bounded write ranges;
other calls remain boundaries. Unexpanded source helpers also prevent assuming that
a visible initializer survives. A definite original store into untouched source
padding or a scalar is reported as `differs` with an uninitialized source value.
Missing explicit scalar writes are also highlighted when later image effects or
source helpers require inspection; these remain `not established` until those
effects are resolved.
The source comparison selects the Linux dedicated
arm of supported image predicates. `not established` records missing offsets,
computed or conditional values, calls, array loops, unsupported source expressions
and missing constructor symbols. These outcomes establish neither callee behavior
nor runtime gameplay. In particular, an `equal` row does not certify a whole class.
Differences require direct confirmation in both Windows images before changing
production defaults; the CSV's ELF comparison alone is insufficient.
