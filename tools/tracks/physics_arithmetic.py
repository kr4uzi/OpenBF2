#!/usr/bin/env python3
"""Inventory dedicated movement arithmetic from original ELF instructions.

[CHOSEN, not recovered] Selection/bookkeeping only. The ledger supplies source
attribution, never instruction counts or function sizes. Run with --binary pointing
to the original ia-32 server. Zero-count functions remain visible in the table.
Priority is an inspection order, not an equivalence or gameplay claim.
"""
import argparse
import csv
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
OBJECT_FILES = {
    "Game/" + name + ".cpp" for name in (
        "CarEngine", "Engine", "EngineBase", "FloatingBundle", "ForceObject",
        "LandingGear", "RotationalBundle", "Rotor", "Soldier", "SoldierAnimation",
        "SoldierTemplate", "Spring", "Wing", "DynamicBundle", "Parachute",
        "PlayerControlObject", "PlayerControlObjectHelpers", "PlayerControlObjectUtils",
        "AntennaObject", "DropVehicle", "GrapplingHookRope", "GrapplingHookRopeContainer",
        "RopeLink", "Zipline", "ZiplineContainer", "ZiplineRope",
        "RemoteControlledObject", "TurnableRemoteControlledObject", "UAVVehicle", "UAVVehicleManager")
} | {name + ".cpp" for name in (
    "EngineTemplate", "LandingGearTemplate", "RotationalBundleLeaves",
    "RotationalBundleTemplate", "TemplateLeaves", "Base/SimpleObjectTemplate")}
OBJECT_FILES |= {"Game/SoldierTemplate.h", "Game/PlayerControlObject.h",
                 "RotationalBundleTemplate.h", "TemplateLeaves.h",
                 "Base/SimpleObjectTemplate.h", "Game/GrapplingHookRope.h"}
ARITHMETIC = re.compile(r"^fi?(?:add|subr?|mul|divr?)(?:p|s|l)?$")
SPECIAL = {"fsqrt", "fpatan", "fsin", "fcos", "frndint"}
CONVERSION = re.compile(r"^(?:cvtt?|vcvtt?)(?:ss|sd|si|usi)2(?:ss|sd|si|usi)(?:l|q)?$")
INSTRUCTION = re.compile(r"^\s*([0-9a-fA-F]+):\s+(?:(?:[0-9a-fA-F]{2})\s+)+([a-z][a-z0-9]*)\b")


def in_scope(file):
    return file.startswith("Code/BF2/Physics/") or (
        file.startswith("Code/BF2/Game/Objects/") and
        file.removeprefix("Code/BF2/Game/Objects/") in OBJECT_FILES)


def counts(mnemonics):
    result = dict(x87_arithmetic=0, x87_special=0, x87_integer_store=0,
                  sse_scalar_conversion=0)
    for mnemonic in mnemonics:
        if ARITHMETIC.fullmatch(mnemonic): result["x87_arithmetic"] += 1
        if mnemonic in SPECIAL: result["x87_special"] += 1
        if mnemonic.startswith("fistp"): result["x87_integer_store"] += 1
        if CONVERSION.fullmatch(mnemonic): result["sse_scalar_conversion"] += 1
    return result


def priority(function, file):
    method = function.split("(",1)[0].rsplit("::",1)[-1].lower()
    area = file + " " + function.split("(",1)[0]
    if "Soldier" in area: return 8
    if "ForceObject" in area: return 2
    if any(x in area for x in ("PhysicsNode", "PhysicsNodeManager")):
        if method in ("updatephysics", "updatepositionalphysics", "updaterotationalphysics", "postframeupdate"):
            return 1
        if any(x in method for x in ("gravity", "drag", "force", "acceleration", "velocity", "speed")): return 2
        if any(x in method for x in ("impulse", "friction", "inertia")): return 3
    if any(x in area for x in ("Response", "CollisionManager")): return 3
    if "Spring" in area or "LandingGear" in area: return 4
    if "Engine" in area or "Rotor" in area: return 5
    if "Wing" in area: return 6
    if "Floating" in area: return 7
    if "Parachute" in area or "PlayerControlObject" in area: return 8
    if "RotationalBundle" in area: return 9
    return 10


def inventory(binary, ledger):
    # A complete local disassembly avoids per-function subprocess overhead. Match
    # instructions to symbol-table ranges, including aliases at the same address.
    symbols = subprocess.check_output(["objdump", "-t", str(binary)], text=True)
    sizes = {}
    for line in symbols.splitlines():
        parts = line.split()
        if len(parts) >= 6 and parts[2] == "F" and parts[3] == ".text":
            sizes[(int(parts[0], 16), parts[-1])] = int(parts[4], 16)
    disassembly = subprocess.check_output(["objdump", "-d", str(binary)], text=True)
    instructions = []
    for line in disassembly.splitlines():
        match = INSTRUCTION.match(line)
        if match: instructions.append((int(match[1], 16), match[2]))
    import bisect
    addresses = [address for address, _ in instructions]
    sizes_by_address = {}
    for (address, _), size in sizes.items():
        sizes_by_address.setdefault(address, set()).add(size)
    rows = []
    for entry in ledger:
        if entry["image"] != "bf2" or not in_scope(entry["file"]): continue
        address = int(entry["address"], 16)
        available = sizes_by_address.get(address, set())
        if len(available) != 1:
            raise ValueError(f"missing or ambiguous ELF function size at {entry['address']}")
        size = next(iter(available))
        begin, end = bisect.bisect_left(addresses, address), bisect.bisect_left(addresses, address + size)
        count = counts(mnemonic for _, mnemonic in instructions[begin:end])
        rows.append(dict(function=entry["symbol"], elf_address=f"0x{address:08x}",
                         file=entry["file"], **count, size=size,
                         candidate=int(sum(count.values()) > 0),
                         priority=priority(entry["symbol"], entry["file"])))
    return sorted(rows, key=lambda row: (row["priority"], int(row["elf_address"], 16), row["function"]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", required=True, type=Path)
    parser.add_argument("--ledger", type=Path, default=ROOT / "docs/tracks/bf2/ledger.csv")
    parser.add_argument("--output", type=Path, default=ROOT / "docs/tracks/bf2/physics-arithmetic-selection.csv")
    parser.add_argument("--files-output", type=Path, default=ROOT / "docs/tracks/bf2/physics-arithmetic-files.csv")
    args = parser.parse_args()
    with args.ledger.open(newline="") as stream: rows = inventory(args.binary, csv.DictReader(stream))
    with args.output.open("w", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    with args.files_output.open("w", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=["file","functions","candidates"],lineterminator="\n")
        writer.writeheader()
        for file in sorted(set(row["file"] for row in rows)):
            attributed = [row for row in rows if row["file"] == file]
            writer.writerow(dict(file=file,functions=len(attributed),
                                 candidates=sum(row["candidate"] for row in attributed)))
    print(f"{len(rows)} functions; {sum(row['candidate'] for row in rows)} candidates; "
          f"{len(set(row['file'] for row in rows))} files")


if __name__ == "__main__":
    main()
