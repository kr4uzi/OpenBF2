# Durable execution records

This directory is versioned. Commit queue definitions and completed attempt
receipts with the reviewed result. They contain the complete returned result,
including unsuccessful attempts and costs; an accepted result must not depend
on a file in `state/` or `cache/`.

`queue/*.json` is immutable by job kind/key. `attempts/*.json` is immutable by
lease token. The engine reports new files as `to be committed`; it does not
commit them. Pending files belong to the current working tree until review.
Deleting them before committing discards that pending work. A committed checkout
alone is sufficient to reconstruct the queue, failure counts, parked reasons,
and accepted results. See `docs/engine.md` for recovery and ownership rules.
