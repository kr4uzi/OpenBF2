#!/usr/bin/env python3
"""Produce the retail reference result set from the retail Battlefield 2 1.50 images.

    python3 tools/retail_reference/extract.py \
        --bf2-elf <retail Linux server>/bin/ia-32/bf2 \
        --renddx9 <retail game folder>/RendDX9.dll \
        --bf2-exe <retail game folder>/BF2.exe \
        [--out Code/Tests/retail_reference/data] [--suite NAME ...]

Every case runs one retail function under the Unicorn x86 emulator (pinned in requirements.txt)
with generated inputs, and the inputs and outputs are written as JSON lines, one file per suite.
The run needs no interaction and is deterministic: rerunning it over the same images writes
byte-identical files. The images are only read; the result files hold input and output values,
never image bytes.

Before any suite runs, the emulator must reproduce a set of x87 results measured on hardware
(precision control and square root); a different emulator build that fails them is refused.

The whole-server scenario trace (data/server_scenario*.jsonl) is not emulated: it runs the real
retail Linux server in a container, see scenario_server.py and compare_scenario.py.
"""

import argparse
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import unicorn  # noqa: E402  (pinned in requirements.txt)

from common import ResultWriter  # noqa: E402
from emu import Machine, CW_PC24, CW_PC53, CW_PC64  # noqa: E402
from images import load_elf, load_pe  # noqa: E402
import suite_menu  # noqa: E402
import suite_render  # noqa: E402
import suite_server  # noqa: E402
import suite_server_open  # noqa: E402
import suite_server_open2  # noqa: E402
import suite_server_arith  # noqa: E402

FORMAT_VERSION = 1
UNICORN_VERSION = "2.1.4"

# 1/3 and sqrt(2) under each precision control, stored as 80-bit values; measured on an x86 CPU.
CANARY = {
    CW_PC24: ("3ffdaaaaab0000000000", "3fffb504f30000000000"),
    CW_PC53: ("3ffdaaaaaaaaaaaaa800", "3fffb504f333f9de6800"),
    CW_PC64: ("3ffdaaaaaaaaaaaaaaab", "3fffb504f333f9de6484"),
}

SUITES = {
    # name: (image option, runner, output file)
    "otd": ("bf2_elf", suite_server.run_otd, "server_otd.jsonl"),
    "bitstream": ("bf2_elf", suite_server.run_bitstream, "server_bitstream.jsonl"),
    "rendmath": ("renddx9", suite_render.run_math, "render_math.jsonl"),
    "compass": ("bf2_exe", suite_menu.run_compass, "menu_compass.jsonl"),
    "device": ("renddx9", suite_render.run_device, "render_device.jsonl"),
    # Functions of the first server work batch the tree does not have yet; own emulator instance.
    "open1": ("bf2_elf", suite_server_open.run, "server_open_batch1.jsonl"),
    "open2": ("bf2_elf", suite_server_open2.run, "server_open_batch2.jsonl"),
    # Dedicated arithmetic whose x87 widths matter (suite_server_arith.py, suite_server_arith2.py).
    "arith": ("bf2_elf", suite_server_arith.run, "server_arith.jsonl"),
}


def check_emulator():
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_PROT_ALL
    # fninit; fldcw [cw]; fld1; fld dword [3.0]; fdivp; fstp tbyte [r0];
    # fld dword [2.0]; fsqrt; fstp tbyte [r1]; hlt
    code = bytes.fromhex("dbe3" "d92d00200000" "d9e8" "d90504200000" "def9" "db3d10200000"
                         "d90508200000" "d9fa" "db3d20200000" "f4")
    for cw, expected in sorted(CANARY.items()):
        uc = Uc(UC_ARCH_X86, UC_MODE_32)
        uc.mem_map(0x1000, 0x2000, UC_PROT_ALL)
        uc.mem_write(0x1000, code)
        uc.mem_write(0x2000, struct.pack("<Hxxff", cw, 3.0, 2.0))
        uc.emu_start(0x1000, 0x1000 + len(code) - 1)
        got = (bytes(uc.mem_read(0x2010, 10))[::-1].hex(), bytes(uc.mem_read(0x2020, 10))[::-1].hex())
        if got != expected:
            raise SystemExit("emulator x87 check failed for control word 0x%04x: %s != %s"
                             % (cw, got, expected))


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--bf2-elf", help="retail Linux dedicated server binary (bin/ia-32/bf2)")
    parser.add_argument("--renddx9", help="retail RendDX9.dll")
    parser.add_argument("--bf2-exe", help="retail BF2.exe")
    parser.add_argument("--out", default=os.path.join(HERE, "..", "..", "Code", "Tests",
                                                      "retail_reference", "data"))
    parser.add_argument("--suite", action="append", choices=sorted(SUITES),
                        help="run only these suites (default: all)")
    args = parser.parse_args()

    if unicorn.__version__ != UNICORN_VERSION:
        raise SystemExit("unicorn %s required, found %s" % (UNICORN_VERSION, unicorn.__version__))
    check_emulator()

    loaders = {"bf2_elf": load_elf, "renddx9": load_pe, "bf2_exe": load_pe}
    names = {"bf2_elf": "bf2", "renddx9": "RendDX9.dll", "bf2_exe": "BF2.exe"}
    machines = {}
    os.makedirs(args.out, exist_ok=True)
    for suite in args.suite or sorted(SUITES):
        option, runner, filename = SUITES[suite]
        path = getattr(args, option)
        if not path:
            raise SystemExit("suite %s needs --%s" % (suite, option.replace("_", "-")))
        if option not in machines:
            machines[option] = Machine(loaders[option](path))
        machine = machines[option]
        meta = {"format": FORMAT_VERSION, "suite": suite, "image": names[option],
                "image_sha256": machine.image.sha256, "emulator": "unicorn " + UNICORN_VERSION,
                "generator": "tools/retail_reference/extract.py"}
        writer = ResultWriter(os.path.join(args.out, filename), meta)
        runner(machine, writer)
        writer.close()
        print("%-10s %4d cases, %d skipped -> %s" % (suite, writer.count, writer.skipped, filename))
    return 0


if __name__ == "__main__":
    sys.exit(main())
