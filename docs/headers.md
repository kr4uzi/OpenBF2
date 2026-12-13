# Reviewed header changes

Workers can ask for a declaration. Only the integration owner can apply a
reviewed edit, one header at a time, under the same coordinator lock as body
integration. No worker response invokes this command.

Put a complete UTF-8 header of at most 1 MiB in `state/proposal.h`. Write the
request in `state/header.json`. This example shows a new header for a checkout
with one mapped unit. Replace the example record and symbol with identities
from the pinned original.

```json
{
  "header": "include/Point.h",
  "before_sha256": null,
  "proposal": "state/proposal.h",
  "units": [
    {
      "program": "bf2-linux-ia32",
      "profile": "targets/bf2-linux-ia32/profile.json",
      "experiment": "1",
      "unit": "12:4",
      "symbol": "12:5"
    }
  ]
}
```

For an existing header, set `before_sha256` to the lowercase SHA-256 of its
current bytes. The target must be a regular `.h`, `.hh`, `.hpp`, `.hxx` or
`.inl` file under `src/` or `include/`. The source rules permit ordinary include
guards and includes. Keep compiler-specific tricks and pragmas out of headers.
Use frozen copies of calibration inputs. Changing a header pinned by the
selected calibration would immediately invalidate the profile and is refused.

```
python3 -m recon worker header state/header.json
```

Include **every** source record with a nonempty source mapping in all
`targets/*/build.json` files. An added header can take precedence over an
existing include. The command scans dependencies again for both trees, even
on cache hits. A selection needs a validated profile and a named function in
the file with an independently measurable result before and after the edit.
An incomplete unit can pass. The comparison covers all the unit's verified
function identities, bindings, data, order and layout. The baseline must still
support prior accepted function and header receipts. A lost fact in any unit blocks
publication. At least one compilation must use the proposed bytes.
Foreign changes to protected files, missing mappings or stale inputs also
block publication.

Review the changed header together with `results/headers/*.json`. Each receipt
records measurements for the proposed digest, including profile, original,
toolchain, dependencies, objects, verified facts and their digest. The
receipt is written first and marked applied after publication. Pending
publication blocks conflicting integrations. After interruption run the same command with the same
request. It repeats the comparison if the old bytes remain. If the new bytes
are already present, it checks all current measurements against the receipt
and leaves the file alone. No model is called and no commit is made.
