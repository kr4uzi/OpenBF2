#!/usr/bin/env python3
"""Compare a server scenario trace with the retail reference, entry by entry.

    python3 tools/retail_reference/compare_scenario.py \
        Code/Tests/retail_reference/data/server_scenario.jsonl <our trace> [--verbose] [--json OUT]

Entries are matched by suite and id (scenario: phase/kind/name; query: stage/probe; console: the
line text), so one extra or missing entry does not shift the rest. Prints one line per mismatch
and per entry present on only one side, then the counts per suite. Exit status 0 only when every
entry matches.
"""

import argparse
import json
import sys


def load(path):
    meta, entries, order = None, {}, []
    with open(path) as f:
        for line in f:
            record = json.loads(line)
            if "meta" in record:
                meta = record["meta"]
                continue
            key = (record["suite"], record["id"])
            entries[key] = record
            order.append(key)
    return meta, entries, order


def payload(record):
    return {k: v for k, v in record.items() if k not in ("suite", "id")}


def short(value, limit=160):
    text = json.dumps(value, sort_keys=True)
    return text if len(text) <= limit else text[:limit] + "..."


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("retail")
    parser.add_argument("ours")
    parser.add_argument("--verbose", action="store_true", help="also list the matching entries")
    parser.add_argument("--json", help="write the per-entry result here")
    args = parser.parse_args()

    _, retail, retail_order = load(args.retail)
    _, ours, ours_order = load(args.ours)
    counts, rows = {}, []
    for key in retail_order + [k for k in ours_order if k not in retail]:
        suite = key[0]
        c = counts.setdefault(suite, {"match": 0, "mismatch": 0, "retail_only": 0, "ours_only": 0})
        if key not in ours:
            state, detail = "retail_only", short(payload(retail[key]))
        elif key not in retail:
            state, detail = "ours_only", short(payload(ours[key]))
        elif payload(retail[key]) == payload(ours[key]):
            state, detail = "match", ""
        else:
            state = "mismatch"
            detail = "retail %s | ours %s" % (short(payload(retail[key])), short(payload(ours[key])))
        c[state] += 1
        rows.append({"suite": suite, "id": key[1], "result": state,
                     "retail": payload(retail[key]) if key in retail else None,
                     "ours": payload(ours[key]) if key in ours else None})
        if state != "match" or args.verbose:
            print("%-11s %-8s %s  %s" % (state, suite, key[1], detail))
    print()
    total = {"match": 0, "mismatch": 0, "retail_only": 0, "ours_only": 0}
    for suite in sorted(counts):
        c = counts[suite]
        print("%-9s match %4d  mismatch %4d  retail only %4d  ours only %4d"
              % (suite, c["match"], c["mismatch"], c["retail_only"], c["ours_only"]))
        for k in total:
            total[k] += c[k]
    print("%-9s match %4d  mismatch %4d  retail only %4d  ours only %4d"
          % ("total", total["match"], total["mismatch"], total["retail_only"], total["ours_only"]))
    if args.json:
        with open(args.json, "w") as f:
            json.dump({"counts": counts, "entries": rows}, f, sort_keys=True, indent=1)
    return 0 if total["mismatch"] == total["retail_only"] == total["ours_only"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
