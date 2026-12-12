# Rules for work in this tree

## For people and engine work (not reconstruction workers)

Read `PLAN.md` first. It says what is built here and why.

## For everyone

- The match tests are the only judge. Nothing is marked `exact` by hand; ledgers are written by tools.
- Never committed: the original programs, compiler media, `ref/`, `state/`, `cache/`, `recon.local.toml`,
  licence keys, passwords, account data.
- `ref/` is the earlier reconstruction at a pinned commit. It is a hint, read-only, and may be wrong.
  Nothing from it enters `src/` except through the compare loop.
- Tools are Python 3.11 or newer, standard library only. Tests use `unittest` under `tests/`;
  `python3 -m unittest discover -s tests` must pass before anything is handed over.
- Tools use no network, except the configured model endpoints and the pinned downloads of `recon setup`.
- Machine-specific paths and addresses live in `recon.local.toml`, never in committed files.
- Committed text describes the state of things. It names no work round, tool vendor, person or machine.
- Never report a check as passed that did not run. Say what ran, what it printed, and what did not run.

## For reconstruction workers

- You receive a packet for one function and return one function body. Header changes are requests, not
  edits: say which declaration you need and why.
- Work in the loop: write a candidate, run the given compare command, read the differing lines, repeat
  within the attempt limit. Hand back your best attempt and its percentage when you stop.
- Write the language the original compilers accept (C++98, C89). No inline assembler, no pragmas or
  attributes to steer code generation, no `#if` on the compiler.
- An `#if` on the platform or on the dedicated-server switch is allowed only where the originals differ in
  behaviour or calls.
