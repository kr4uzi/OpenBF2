# DICE compiler discovery and independent validation

The Linux ia32 C++ study measures one executable. The [preparation script](../tests/prepare_dice.py)
freezes both groups, the twelve required game probes and the option order
before any comparison. The discovery manifest SHA-256 is
`5164ab3de72d777f3aa61ae507f5d88f77ab4317ba60e4b7b865abeceb713e93`.
The holdout manifest SHA-256 is
`6b29139db405fe8bea61e95379aa337f832d88d011620de74b4e043146860ee1`.

- Discovery uses 55 functions and 8,415 bytes from Camera, CollisionMeshTemplate,
  ActionBuffer, Vote and Mat3. This includes the twelve previously studied
  functions and five known matrix mismatches.
- Selection compares the count of exact discovery addresses, then their
  unique code bytes. Include every completed build with all units. Retain
  failures. Use declaration order to break ties and report all tied settings.
- Validation uses the selected flags once on 12 previously unused functions
  and 935 bytes in BoneManager and MemStream. Both complete units come from
  the pinned reconstruction without edits. Their selection uses original
  symbol ownership and source signatures. No held-out score participates in
  selection, including tie breaking.
- The selected setting must match all twelve required probes with the
  original diversity and relocation checks, and every held-out function.
  Discovery beyond the twelve ranks options. Its mismatches remain visible.
  A validated profile applies only to the measured game file records.
  Library studies have separate evidence and cannot validate a game profile.
