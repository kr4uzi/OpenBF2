#!/usr/bin/env python3
"""Run the fixed dedicated-server scenario and write its normalised trace as JSON lines.

Retail reference (the retail Linux server 1.5.3153.0, 32-bit, in an i386 container built from
scenario/Containerfile: podman build -t localhost/bf2-retail-i386:1 tools/retail_reference/scenario):

    python3 tools/retail_reference/scenario_server.py retail \
        --install <retail server install root (holds bin/ia-32/bf2, mods/, python/, admin/)> \
        [--out Code/Tests/retail_reference/data/server_scenario.jsonl]

Our server (same content root, our binaries from a Linux x86-64 build, in any image that runs
that build and has python3, e.g. the image it was built in):

    python3 tools/retail_reference/scenario_server.py ours --image <image> \
        --install <same install root> --bin <build>/bin_linux --out <file>

then compare: python3 tools/retail_reference/compare_scenario.py <retail file> <our file>.

--variant selects the settings and the admin module: base (default) and coop run rr_scenario.py;
open1 and open1-collision1 run rr_open1.py, the console commands of the first server work batch
(data/server_scenario_open1*.jsonl; the retail server ends both with SIGSEGV in the collision
check, exit 139, which is part of the recorded trace).

The server runs in a podman container without a network (--network none: loopback only), on
game port 16890 and query port 29911, LAN mode, no PunkBuster, no VoIP, no sound. The install is
mounted as a throw-away overlay, so every run starts from the same files and nothing is written
into the install. Our own settings, map list and admin module (scenario/) are mounted over it;
the admin module drives the sequence from game status changes only (see scenario/rr_scenario.py)
and the query client (scenario/query.py) probes the query port while the server holds still.

The output holds no time stamps, addresses or other run-dependent values; the few values that
depend on the run are replaced by '*' and listed in the record's "normalised" field.
"""

import argparse
import ast
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SCENARIO = os.path.join(HERE, "scenario")
FORMAT_VERSION = 1
GAME_PORT = 16890
QUERY_PORT = 29911
RUN_LIMIT = 900        # seconds before the container is stopped
RETAIL_IMAGE = "localhost/bf2-retail-i386:1"   # scenario/Containerfile
SERVER_ARGS = ["+modPath", "mods/bf2", "+config", "rr_cfg/serversettings.con",
               "+mapList", "rr_cfg/maplist.con", "+noStatusMonitor", "1", "+multi", "1"]
# variant: (settings file, map list file, extra arguments, default output file, admin module,
# query windows the admin module opens, parameters for the admin module (rr_out/params))
VARIANTS = {
    "base": ("serversettings.con", "maplist.con", [], "server_scenario.jsonl", "rr_scenario.py", 3,
             {}),
    # Experimental: co-op with four bots (+ai 1). Not part of the reference set; see design notes.
    "coop": ("serversettings_coop.con", "maplist_coop.con", ["+ai", "1"],
             "server_scenario_coop.jsonl", "rr_scenario.py", 3, {}),
    # The console commands of the first server work batch, set and read back (rr_open1.py, which
    # is mounted where the settings' sv.adminScript expects rr_scenario.py). No query windows.
    # The collision check ends the run (the retail server crashes in it); the second variant only
    # tries another argument.
    "open1": ("serversettings.con", "maplist.con", [], "server_scenario_open1.jsonl", "rr_open1.py",
              0, {"collision": "0"}),
    "open1-collision1": ("serversettings.con", "maplist.con", [],
                         "server_scenario_open1_collision1.jsonl", "rr_open1.py", 0,
                         {"collision": "1", "main": "0"}),
    # The console helpers and python timer fields of the second server work batch (rr_open2.py).
    "open2": ("serversettings.con", "maplist.con", [], "server_scenario_open2.jsonl", "rr_open2.py",
              0, {"main": "1"}),
    # Console categories of a sample of bindings, read with Console.getCategory (rr_categories.py).
    # What the recorded retail file establishes for the block of 87 restored bindings: 34
    # requests answer a category, 53 answer the lookup error ("invalid": HUD component bindings
    # after createComponent, controlMap.* without a control map manager). That reply is a lookup
    # refusal in that context: it names no category and does not tell an inactive binding from an
    # unregistered one, so a matching reply there proves inactivity at most, not the binding's
    # category or registration. The 83 activity probes (31 active, 52 "Unknown object or method!")
    # likewise show activity only.
    "categories": ("serversettings.con", "maplist.con", [], "server_scenario_categories.jsonl",
                   "rr_categories.py", 0, {}),
    # Registration order and duplicate console names (Console.getActiveMethods per object, listings,
    # duplicated objectTemplate members per template class) and console while blocks (rr_registration.py).
    "registration": ("serversettings.con", "maplist.con", [], "server_scenario_registration.jsonl",
                     "rr_registration.py", 0, {}),
    # Console while blocks in scripts run with Console.run at boot (rr_while.py).
    "while": ("serversettings.con", "maplist.con", [], "server_scenario_while.jsonl", "rr_while.py", 0, {}),
    # Property reads of a particle-system template without a descriptor (rr_particle.py), from the read
    # index given with --param start=<n>; tools/retail_reference/particle_reads.py drives the runs.
    "particle": ("serversettings.con", "maplist.con", [], "server_scenario_particle_run.jsonl", "rr_particle.py",
                 0, {"start": "0"}),
}
# Run-dependent console replies, by command prefix: ObjectTemplate.create answers with the new
# template's address.
# A null pointer ("0x0") stays as it is; only nonzero addresses become "*".
ADDRESS_REPLIES = re.compile(r"^0x0*[1-9a-fA-F][0-9a-fA-F]*\n?$")
ADDRESS_COMMANDS = ("ObjectTemplate.create ", "objectTemplate.create ")


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def run_container(kind, install, bindir, image, work, variant, overrides=None):
    settings, maplist, extra, _, admin, windows, params = VARIANTS[variant]
    params = dict(params, **(overrides or {}))
    out = os.path.join(work, "rr_out")
    os.makedirs(out)
    if params:
        with open(os.path.join(out, "params"), "w", newline="\n") as f:
            for key in sorted(params):
                f.write("%s=%s\n" % (key, params[key]))
    name = "rr-scenario-%s-%d" % (kind, os.getpid())
    mounts = ["-v", "%s:/srv/bf2:O" % install, "-v", "%s:/srv/bf2/rr_out" % out,
              "-v", "%s:/srv/bf2/admin/rr_scenario.py:ro" % os.path.join(SCENARIO, admin),
              "-v", "%s:/srv/bf2/rr_cfg/serversettings.con:ro" % os.path.join(SCENARIO, settings),
              "-v", "%s:/srv/bf2/rr_cfg/maplist.con:ro" % os.path.join(SCENARIO, maplist),
              "-v", "%s:/rr/query.py:ro" % os.path.join(SCENARIO, "query.py")]
    if kind == "retail":
        server, libdir = "bin/ia-32/bf2", "/srv/bf2/bin/ia-32"
    else:
        mounts += ["-v", "%s:/srv/ours:ro" % bindir]
        server, libdir = "/srv/ours/bf2", "/srv/ours"
    # The query client only runs when the admin module opens query windows.
    script = "exec %s %s" % (server, " ".join(SERVER_ARGS + extra))
    if windows:
        script = "python3 /rr/query.py rr_out %d %d & %s" % (QUERY_PORT, windows, script)
    cmd = (["podman", "run", "--rm", "--name", name, "--network", "none", "-w", "/srv/bf2",
            "-e", "LD_LIBRARY_PATH=" + libdir] + mounts + [image, "/bin/sh", "-c", script])
    with open(os.path.join(work, "stdout.txt"), "wb") as log:
        proc = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT)
        try:
            status = proc.wait(RUN_LIMIT)
        except subprocess.TimeoutExpired:
            subprocess.run(["podman", "stop", "-t", "5", name], stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL)
            proc.wait()
            status = "timeout"
    open(os.path.join(out, "stop"), "w").close()
    return status


# ---- normalisation -------------------------------------------------------------------------

def to_json(value):
    if isinstance(value, tuple):
        return [to_json(v) for v in value]
    if isinstance(value, list):
        return [to_json(v) for v in value]
    return value


def scenario_records(path):
    """rr_out/scenario.log -> records keyed by phase/kind/name(#n)."""
    records, seen, phase = [], {}, "boot"
    with open(path, encoding="latin-1") as f:
        for line in f:
            number, kind, name, text = line.rstrip("\n").split("\t", 3)
            value = to_json(ast.literal_eval(text))
            if kind == "stage":
                phase = "%s.%s" % (name, value)
            elif kind == "action":
                phase = "after." + name
            key = "%s/%s/%s" % (phase, kind, name)
            seen[key] = seen.get(key, 0) + 1
            if seen[key] > 1:
                key += "#%d" % seen[key]
            record = {"suite": "scenario", "id": key, "kind": kind, "name": name, "value": value}
            if kind == "rcon" and name.startswith(ADDRESS_COMMANDS) and \
                    isinstance(value, str) and ADDRESS_REPLIES.match(value):
                record["value"] = "*"
                record["normalised"] = ["object address"]
            records.append(record)
    return records


LIST_PLAYERS = re.compile(r"Id:\s*\d+ - (.+?) is ")


def player_names(records):
    """Names admin.listPlayers reported. Bots pick random names, so every occurrence of a
    player name is replaced by '*' (longest first, so a name inside another is not split)."""
    names = set()
    for record in records:
        if record.get("kind") == "rcon" and record["name"] == "admin.listPlayers" \
                and isinstance(record["value"], str):
            names.update(LIST_PLAYERS.findall(record["value"]))
    return sorted(names, key=lambda n: (-len(n), n))


def scrub(value, names):
    if isinstance(value, str):
        for name in names:
            value = value.replace(name, "*")
        return value
    if isinstance(value, list):
        return [scrub(v, names) for v in value]
    return value


def scrub_records(records, names):
    if not names:
        return records
    out = []
    for record in records:
        new = scrub(record["value"], names)
        if new != record["value"]:
            record = dict(record, value=new, normalised=["player names"])
        out.append(record)
    return out


def split_fields(data):
    return data.split(b"\x00")


def normalise_reply(probe, reply, names=()):
    """Replace the run-dependent values in a query reply; returns (bytes, [what was replaced])."""
    replaced = []
    for name in names:
        if name.encode("latin-1") in reply:
            reply = reply.replace(name.encode("latin-1"), b"*")
            if "player names" not in replaced:
                replaced.append("player names")
    if b"\x00bf2_fps\x00" in reply:       # any reply that names its keys, whatever the probe
        fields = split_fields(reply[5:])
        for i in range(len(fields) - 1):
            if fields[i] == b"bf2_fps":
                fields[i + 1] = b"*"
                replaced.append("bf2_fps")
        reply = reply[:5] + b"\x00".join(fields)
    elif probe == "qr2-server-keys-all" and reply[:1] == b"\x00":
        fields = split_fields(reply[5:])
        at = 13 + 75 - 51                 # query.SERVER_KEYS: 13 standard keys, then 51..82
        if len(fields) > at:
            fields[at] = b"*"
            replaced.append("key 75 (bf2_fps)")
        reply = reply[:5] + b"\x00".join(fields)
    return reply, replaced


def decode_fields(reply):
    out = []
    for field in split_fields(reply[5:]):
        try:
            out.append(field.decode("ascii"))
        except UnicodeDecodeError:
            out.append("hex:" + field.hex())
    return out


def query_records(out, windows, names=()):
    records = []
    for n in range(1, windows + 1):
        path = os.path.join(out, "q%d.json" % n)
        if not os.path.exists(path):
            records.append({"suite": "query", "id": "q%d" % n, "missing": True})
            continue
        with open(path) as f:
            window = json.load(f)
        for probe in window["probes"]:
            replies = []
            for text in probe["replies"]:
                data, replaced = normalise_reply(probe["name"], bytes.fromhex(text), names)
                entry = {"hex": data.hex(), "type": data[:1].hex(), "fields": decode_fields(data)}
                if replaced:
                    entry["normalised"] = replaced
                replies.append(entry)
            records.append({"suite": "query", "id": "%s/%s" % (window["stage"], probe["name"]),
                            "request": probe["request"], "replies": replies})
    return records


def console_records(path):
    """Server stdout and stderr, line by line (the server prints no time stamps there)."""
    records, seen = [], {}
    with open(path, "rb") as f:
        for raw in f.read().split(b"\n"):
            line = raw.rstrip(b"\r ").decode("latin-1")
            if not line:
                continue
            seen[line] = seen.get(line, 0) + 1
            key = line if seen[line] == 1 else "%s#%d" % (line, seen[line])
            records.append({"suite": "console", "id": key, "value": line})
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("server", choices=("retail", "ours"))
    parser.add_argument("--install", required=True, help="retail Linux server install root")
    parser.add_argument("--bin", help="ours: directory with our bf2, libdice_py.so, libaidll.so")
    parser.add_argument("--image", help="container image (retail default: " + RETAIL_IMAGE + ")")
    parser.add_argument("--out", help="result file (default: the retail file in the data folder)")
    parser.add_argument("--keep", help="copy the raw run folder here")
    parser.add_argument("--variant", choices=sorted(VARIANTS), default="base")
    parser.add_argument("--param", action="append", default=[], metavar="KEY=VALUE",
                        help="admin module parameter (rr_out/params), overriding the variant's default")
    args = parser.parse_args()
    overrides = {}
    for item in args.param:
        if "=" not in item:
            parser.error("--param needs KEY=VALUE")
        key, value = item.split("=", 1)
        overrides[key] = value

    install = os.path.realpath(args.install)
    if args.server == "ours" and not (args.bin and args.image):
        parser.error("ours needs --bin and --image")
    out_path = args.out or os.path.join(HERE, "..", "..", "Code", "Tests", "retail_reference",
                                        "data", VARIANTS[args.variant][3])
    image = args.image or RETAIL_IMAGE
    binary = (os.path.join(install, "bin", "ia-32", "bf2") if args.server == "retail"
              else os.path.join(args.bin, "bf2"))
    meta = {"generator": "tools/retail_reference/scenario_server.py", "format": FORMAT_VERSION,
            "suite": "server_scenario", "server": args.server, "container": image,
            "ports": [GAME_PORT, QUERY_PORT], "network": "none",
            "variant": args.variant,
            "scenario_sha256": {n: sha256(os.path.join(SCENARIO, n)) for n in
                                (VARIANTS[args.variant][4], "query.py") +
                                tuple(VARIANTS[args.variant][:2])}}
    if overrides:
        meta["params"] = dict(VARIANTS[args.variant][6], **overrides)
    if args.server == "retail":
        meta["image"] = "bf2"
        meta["image_sha256"] = sha256(binary)
        meta["dice_py_sha256"] = sha256(os.path.join(install, "bin", "ia-32", "libdice_py.so"))

    work = tempfile.mkdtemp(prefix="rr-scenario-")
    try:
        status = run_container(args.server, install, args.bin and os.path.realpath(args.bin),
                               image, work, args.variant, overrides)
        out = os.path.join(work, "rr_out")
        records = []
        log = os.path.join(out, "scenario.log")
        scenario = scenario_records(log) if os.path.exists(log) else []
        names = player_names(scenario)
        records += scrub_records(scenario, names)
        records += query_records(out, VARIANTS[args.variant][5], names)
        records += console_records(os.path.join(work, "stdout.txt"))
        records.append({"suite": "run", "id": "exit", "value": status})
        if args.keep:
            if os.path.exists(args.keep):
                shutil.rmtree(args.keep)
            shutil.copytree(work, args.keep)
    finally:
        shutil.rmtree(work, ignore_errors=True)

    with open(out_path, "w", newline="\n") as f:
        f.write(json.dumps({"meta": meta}, sort_keys=True, separators=(",", ":")) + "\n")
        for record in records:
            f.write(json.dumps(record, sort_keys=True, separators=(",", ":")) + "\n")
    counts = {}
    for record in records:
        counts[record["suite"]] = counts.get(record["suite"], 0) + 1
    print("%s: %s, exit %s -> %s" % (args.server, counts, status, out_path))
    return 0 if status == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
