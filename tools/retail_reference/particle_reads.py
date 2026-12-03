#!/usr/bin/env python3
"""Particle-template property reads on the dedicated server (scenario variant "particle").

Retail (records Code/Tests/retail_reference/data/server_scenario_particle.jsonl):

    python3 tools/retail_reference/particle_reads.py retail --install <retail server install root> \
        --work <folder for the raw runs> [--class ParticleSystemEmitter]

runs the retail server repeatedly: each run creates the template at boot and reads the class's
properties one by one from a start index; a read that ends the process is recorded as a crash and the
next run starts after it. A last run writes every property whose read answered with a value derived
from that answer and reads it back. One record per property: the read answer or "crash" (with the
exit status), and for the written properties the answer after the write.

Ours (no output file; prints the comparison, exit 1 on a difference):

    python3 tools/retail_reference/particle_reads.py ours --install <same root> --image <image> \
        --bin <build>/bin_linux --work <folder>

runs our server once over all properties and once for the writes, and requires: both runs and their
wrapper end with exit 0; where retail answers, the same answer; where retail crashes, exactly
"Method is not active!" (docs/retail-fixes.md).
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "..", "..", "Code", "Tests", "retail_reference", "data", "server_scenario_particle.jsonl")
# The refusal as the rcon reply carries it: the console answer plus the line end every rcon reply
# ends with (retail's answers are "1\n", "Standard\n").
INACTIVE = "Method is not active!\n"


def run(args, kind, start, extra, name):
    out = os.path.join(args.work, name + ".jsonl")
    cmd = [sys.executable, os.path.join(HERE, "scenario_server.py"), kind, "--install", args.install,
           "--variant", "particle", "--out", out, "--param", "start=%d" % start, "--param", "class=" + args.cls]
    for item in extra:
        cmd += ["--param", item]
    if kind == "ours":
        cmd += ["--image", args.image, "--bin", args.bin]
    elif args.image:
        cmd += ["--image", args.image]
    if os.path.exists(out):
        os.remove(out)              # a run that writes nothing must not leave an earlier file in place
    wrapper = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
    if not os.path.exists(out):
        raise SystemExit("%s: scenario_server.py exited %s without a result file" % (name, wrapper))
    records = [json.loads(line) for line in open(out)]
    return records, wrapper


def parse(records):
    """-> (property list, [(name, answer or None)] in order, exit status, records)"""
    names, reads, status, pending = None, [], None, None
    for r in records:
        if r.get("suite") == "run":
            status = r["value"]
        if r.get("suite") != "scenario":
            continue
        if r["kind"] == "list" and r["name"] == "properties":
            names = r["value"]
        elif r["kind"] == "try":
            if pending is not None:
                reads.append((pending, None))
            pending = r["name"]
        elif r["kind"] == "rcon" and pending is not None and r["name"].startswith("objectTemplate."):
            reads.append((pending, r["value"]))
            pending = None
    if pending is not None:
        reads.append((pending, None))
    return names, reads, status


def retail(args):
    os.makedirs(args.work, exist_ok=True)
    start, n, names, result, runs = 0, 0, None, {}, []
    while True:
        records, _ = run(args, "retail", start, [], "retail-%02d" % n)
        got, reads, status = parse(records)
        names = names or got
        runs.append({"start": start, "exit": status, "reads": len(reads)})
        if not names:
            raise SystemExit("no property list in run %d (exit %s)" % (n, status))
        last = None
        for name, answer in reads:
            if answer is None:
                result[name] = {"read": "crash", "exit": status}
            else:
                result[name] = {"read": answer}
            last = name
        n += 1
        if status == 0 or last is None:
            break
        if result[last]["read"] != "crash":
            raise SystemExit("run %d ended with exit %s after an answered read" % (n - 1, status))
        start = names.index(last) + 1
        if start >= len(names):
            break
    writable = [p for p in names if p in result and result[p]["read"] != "crash"]
    records, _ = run(args, "retail", len(names), ["set=" + ",".join(writable)], "retail-set")
    _, sets, status = parse(records)
    runs.append({"start": len(names), "set": len(writable), "exit": status})
    apply_sets(result, sets)
    meta = {"generator": "tools/retail_reference/particle_reads.py", "format": 1, "suite": "server_particle",
            "class": args.cls, "runs": runs, "properties": names}
    with open(args.out or DATA, "w", newline="\n") as f:
        f.write(json.dumps({"meta": meta}, sort_keys=True, separators=(",", ":")) + "\n")
        for name in names:
            record = dict(result.get(name, {"read": "not reached"}), suite="particle", id=name)
            f.write(json.dumps(record, sort_keys=True, separators=(",", ":")) + "\n")
    crashes = sum(1 for v in result.values() if v["read"] == "crash")
    print("retail: %d properties, %d answered, %d crash, %d runs" % (len(names), len(names) - crashes, crashes, len(runs)))


def apply_sets(result, sets):
    # "try set <name>" announces the write; its two answers are the write's reply and the read back.
    i = 0
    while i < len(sets):
        name, answer = sets[i]
        if name.startswith("set "):
            prop = name[4:]
            entry = result.setdefault(prop, {})
            entry["set_reply"] = answer if answer is not None else "crash"
            if i + 1 < len(sets) and sets[i + 1][0] == name:
                entry["after_set"] = sets[i + 1][1] if sets[i + 1][1] is not None else "crash"
                i += 1
        i += 1


def ours(args):
    os.makedirs(args.work, exist_ok=True)
    lines = [json.loads(line) for line in open(args.data or DATA)]
    meta = lines[0]["meta"]
    retail_rows = dict((r["id"], r) for r in lines[1:])
    names = meta["properties"]
    records, wrapper = run(args, "ours", 0, [], "ours-reads")
    got, reads, status = parse(records)
    result = {}
    for name, answer in reads:
        result[name] = {"read": answer if answer is not None else "crash"}
    writable = [p for p in names if retail_rows.get(p, {}).get("read") not in ("crash", None)]
    records, set_wrapper = run(args, "ours", len(names), ["set=" + ",".join(writable)], "ours-set")
    _, sets, set_status = parse(records)
    apply_sets(result, sets)
    bad = 0
    # Our server answers every read (no crash replaces a retail crash), so both runs must end
    # with exit 0 (a crash, a time-out or a missing run record is a failure), and so must the
    # wrapper that started them.
    for label, run_status, run_wrapper in (("reads", status, wrapper), ("writes", set_status, set_wrapper)):
        if run_status != 0 or run_wrapper != 0:
            print("run %-6s server exit %r, scenario_server.py exit %r (both must be 0)"
                  % (label, run_status, run_wrapper))
            bad += 1
    if got != names:
        print("property list differs: retail %d names, ours %s" % (len(names), got and len(got)))
        bad += 1
    for name in names:
        want = retail_rows[name]
        have = result.get(name, {"read": "not reached"})
        expect = INACTIVE if want["read"] == "crash" else want["read"]
        if have["read"] != expect:          # exact, also for the refusal text
            print("read %-32s retail %-24r ours %r" % (name, want["read"], have["read"]))
            bad += 1
        for key in ("set_reply", "after_set"):
            if key in want and want[key] != have.get(key):
                print("%-9s %-28s retail %-24r ours %r" % (key, name, want[key], have.get(key)))
                bad += 1
    answered = sum(1 for n in names if retail_rows[n]["read"] != "crash")
    print("ours: exit %s / %s; %d properties (%d answered by retail, %d crash retail); %d differences"
          % (status, set_status, len(names), answered, len(names) - answered, bad))
    return 1 if bad else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("server", choices=("retail", "ours"))
    parser.add_argument("--install", required=True)
    parser.add_argument("--work", required=True, help="folder for the per-run scenario files")
    parser.add_argument("--class", dest="cls", default="ParticleSystemEmitter")
    parser.add_argument("--image")
    parser.add_argument("--bin")
    parser.add_argument("--out", help="retail: result file (default: the data folder's file)")
    parser.add_argument("--data", help="ours: the retail file (default: the data folder's file)")
    args = parser.parse_args()
    if args.server == "ours":
        if not (args.image and args.bin):
            parser.error("ours needs --image and --bin")
        return ours(args)
    retail(args)
    return 0


if __name__ == "__main__":
    sys.exit(main())
