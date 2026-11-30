"""Menu/HUD suites, run on the retail BF2.exe (PE32, image base 0x400000).

HUD painting runs on the device thread, so the cases use 24-bit x87 precision.
"""

import struct

from common import Rng, fbits, hex_words
from emu import CW_PC24, CallAborted

COMPASS_PAINT = 0x007D0230       # Bf2CompassNode::paintSelf, thiscall (system, state, bounds, clip, context)
COMPASS_SIZE = 0xC4
SYSTEM_DRAW_TEXTURE = 0x88       # System vtable slot reached through drawContextTexture (0x82D790)
FAKE_TEXTURE, FAKE_SNAP_PRIMARY, FAKE_SNAP_SECONDARY = 0x101, 0x202, 0x303


def _compass_cases(rng):
    cases = []
    for direction in (0, 3, 1):
        for snap in (False, True):
            for wrap in (False, True):
                for n in range(6 if direction != 1 else 1):
                    width = float([256, 512, 1024, 300][rng.below(4)])
                    height = float([64, 256, 128, 512][rng.below(4)])
                    value = rng.uniform(-7.0, 7.0) if n else 0.0
                    cases.append({
                        "direction": direction, "snap": snap, "wrap": wrap,
                        "width": width, "height": height, "value": value,
                        "offset": int(rng.below(400)) - 200,
                        "fill_bottom": int(rng.below(32)), "fill_right": int(rng.below(64)),
                        "snap_offsets": [int(rng.below(200)) - 50 for _ in range(4)],
                        "snap_textures": [FAKE_SNAP_PRIMARY if rng.below(3) else 0,
                                          FAKE_SNAP_SECONDARY if rng.below(3) else 0],
                        "bounds": [rng.uniform(0.0, 800.0), rng.uniform(0.0, 600.0),
                                   float(32 + rng.below(400)), float(16 + rng.below(200)), 0.0],
                    })
    return cases


def run_compass(machine, writer):
    draws = []

    def draw_texture(machine, esp):
        texture, quad = struct.unpack("<II", machine.read(esp + 4, 8))
        corners = []
        for i in range(4):
            corners += hex_words(machine.read(quad + 0x40 + 0x20 * i, 12))
        draws.append({"texture": texture, "corners": corners})
        return 1

    slots = [machine.logging_stub(draw_texture, pop_bytes=8) if slot == SYSTEM_DRAW_TEXTURE
             else machine.stopping_stub("System vtable +0x%02x" % slot)
             for slot in range(0, 0x100, 4)]
    rng = Rng(0xC0A55)
    for index, case in enumerate(_compass_cases(rng)):
        case_id = "%03d" % index
        machine.reset_heap()
        del draws[:]
        vtable = machine.alloc(0x100)
        for i, stub in enumerate(slots):
            machine.put_u32(vtable + 4 * i, stub)
        system = machine.alloc(0x40)
        machine.put_u32(system, vtable)
        value = machine.alloc(4, struct.pack("<f", case["value"]))
        node = machine.alloc(COMPASS_SIZE)
        machine.put_u32(node + 0x08, FAKE_TEXTURE)
        machine.write(node + 0x68, struct.pack("<i", case["fill_bottom"]))
        machine.write(node + 0x70, struct.pack("<i", case["fill_right"]))
        machine.put_u32(node + 0x88, value)
        machine.put_u32(node + 0x8C, case["direction"])
        machine.write(node + 0x90, struct.pack("<5f", 0.0, 0.0, case["width"], case["height"], 0.0))
        machine.write(node + 0xA4, struct.pack("<II", *case["snap_textures"]))
        machine.write(node + 0xAC, struct.pack("<i4i", case["offset"], *case["snap_offsets"]))
        machine.write(node + 0xC0, struct.pack("<BB", case["snap"], case["wrap"]))
        bounds = machine.alloc(20, struct.pack("<5f", *case["bounds"]))
        inputs = dict(case)
        for key in ("width", "height", "value"):
            inputs[key] = fbits(case[key])
        inputs["bounds"] = [fbits(v) for v in case["bounds"]]
        try:
            result = machine.call(COMPASS_PAINT, [system, 0, bounds, bounds, 0], ecx=node, cw=CW_PC24)
        except CallAborted as error:
            writer.skip("menu.compassPaint", case_id, str(error))
            continue
        writer.case("menu.compassPaint", case_id, inputs, {"draws": list(draws)},
                    image="BF2.exe", addr="0x%08x" % COMPASS_PAINT, pc=24,
                    transcendental=result.transcendental)
