"""Renderer suites, run on the retail RendDX9.dll (PE32, image base 0x10000000).

RendDX9 code runs on the thread that owns the Direct3D 9 device. The device is created without
D3DCREATE_FPU_PRESERVE, so that thread runs the x87 at 24-bit precision; every case uses it.
The functions are MSVC thiscall methods: the receiver in ecx, the callee pops its arguments.
"""

import math
import struct

from common import Rng, SPECIAL_FLOATS, fbits, hex_words, words_bytes
from emu import CW_PC24, CallAborted

# Function address, receiver size, stack argument kinds, and the bytes the callee pops.
MATH = {
    "cross": 0x10077760,          # ecx = out Vec3, (a, b)
    "normalize": 0x100777A0,      # ecx = Vec3 in place, returns int
    "setInverse": 0x10077980,     # ecx = out Mat4, (in)
    "mult": 0x10077C50,           # ecx = out Mat4, (lhs, rhs)
    "setRotateZDeg": 0x10077EC0,  # ecx = Mat4, (float degrees)
    "transformPoint": 0x10079610,  # ecx = Mat4, (in, out)
    "frustumInside": 0x10079A60,  # ecx = Frustum (planes at +0), (point, float radius) -> bool
    "planeTransform": 0x1007C530,  # ecx = out Plane3, (plane, Mat4)
}


def _floats(rng, count, lo=-100.0, hi=100.0, special=8):
    out = []
    for _ in range(count):
        if special and rng.below(special) == 0:
            out.append(SPECIAL_FLOATS[rng.below(len(SPECIAL_FLOATS))])
        else:
            out.append(rng.uniform(lo, hi))
    return out


def _rigid(rng):
    """An approximately orthonormal matrix with a translation (row-vector convention)."""
    a, b, c = (rng.uniform(-3.2, 3.2) for _ in range(3))
    ca, sa, cb, sb, cc, sc = math.cos(a), math.sin(a), math.cos(b), math.sin(b), math.cos(c), math.sin(c)
    rot = [cb * cc, cb * sc, -sb,
           sa * sb * cc - ca * sc, sa * sb * sc + ca * cc, sa * cb,
           ca * sb * cc + sa * sc, ca * sb * sc - sa * cc, ca * cb]
    t = _floats(rng, 3, -1000.0, 1000.0, 0)
    return [rot[0], rot[1], rot[2], 0.0, rot[3], rot[4], rot[5], 0.0,
            rot[6], rot[7], rot[8], 0.0, t[0], t[1], t[2], 1.0]


def _hexes(values):
    return [fbits(v) for v in values]


def _blob(hexes):
    return words_bytes(hexes)


def run_math(machine, writer):
    rng = Rng(0x4E9D)
    count = 40

    def call(name, ecx_words, args, out_size, inputs, ret_words=None):
        machine.reset_heap()
        receiver = machine.alloc(max(out_size, 4 * len(ecx_words)), _blob(ecx_words))
        stack = []
        for arg in args:
            if isinstance(arg, list):
                stack.append(machine.alloc(4 * len(arg), _blob(arg)))
            else:
                stack.append(arg)
        try:
            result = machine.call(MATH[name], stack, ecx=receiver, cw=CW_PC24)
        except CallAborted as error:
            writer.skip("rendmath." + name, case_id, str(error))
            return
        outputs = {"receiver": hex_words(machine.read(receiver, out_size))}
        for index, arg in enumerate(args):
            if isinstance(arg, list):
                outputs["arg%d" % index] = hex_words(machine.read(stack[index], 4 * len(arg)))
        if ret_words == "eax":
            outputs["eax"] = "%08x" % result.eax
        elif ret_words == "al":
            outputs["al"] = result.eax & 0xFF
        writer.case("rendmath." + name, case_id, inputs, outputs, image="RendDX9.dll",
                    addr="0x%08x" % MATH[name], pc=24, transcendental=result.transcendental)

    for n in range(count):
        case_id = "%02d" % n
        a, b = _hexes(_floats(rng, 3)), _hexes(_floats(rng, 3))
        call("cross", ["00000000"] * 3, [a, b], 12, {"a": a, "b": b})
    vectors = [[1.0, 0.0, 0.0], [0.0, 0.0, 0.0], [1e-4, 0.0, 0.0], [3.0, 4.0, 12.0],
               [0.57735026, 0.57735026, 0.57735026], [1e20, 1e20, 0.0], [-0.0, 2.0, -0.0]]
    for n in range(count):
        case_id = "%02d" % n
        v = _hexes(vectors[n] if n < len(vectors) else _floats(rng, 3, -2.0, 2.0))
        call("normalize", v, [], 12, {"v": v}, "eax")
    for n in range(count):
        case_id = "%02d" % n
        m = _hexes(_rigid(rng) if n % 4 else _floats(rng, 16))
        call("setInverse", ["00000000"] * 16, [m], 64, {"m": m})
    for n in range(count):
        case_id = "%02d" % n
        lhs = _hexes(_rigid(rng) if n % 3 else _floats(rng, 16))
        rhs = _hexes(_rigid(rng) if n % 5 else _floats(rng, 16))
        call("mult", ["00000000"] * 16, [lhs, rhs], 64, {"lhs": lhs, "rhs": rhs})
    angles = [0.0, 90.0, 180.0, -45.0, 360.0, 1e-3, 720.5, 1e5]
    for n in range(count):
        case_id = "%02d" % n
        degrees = angles[n] if n < len(angles) else rng.uniform(-720.0, 720.0)
        prior = _hexes(_floats(rng, 16))
        call("setRotateZDeg", prior, [int(fbits(degrees), 16)], 64,
             {"prior": prior, "degrees": fbits(degrees)})
    for n in range(count):
        case_id = "%02d" % n
        m = _hexes(_rigid(rng) if n % 4 else _floats(rng, 16))
        p = _hexes(_floats(rng, 3, -1000.0, 1000.0))
        call("transformPoint", m, [p, ["00000000"] * 3], 64, {"m": m, "p": p})
    for n in range(count):
        case_id = "%02d" % n
        planes = []
        for _ in range(6):
            normal = _floats(rng, 3, -1.0, 1.0, 0)
            length = math.sqrt(sum(x * x for x in normal)) or 1.0
            planes += [x / length for x in normal] + [rng.uniform(-50.0, 50.0)]
        planes = _hexes(planes)
        p = _hexes(_floats(rng, 3, -60.0, 60.0, 0))
        radius = rng.uniform(0.0, 20.0) if n % 5 else 0.0
        call("frustumInside", planes, [p, int(fbits(radius), 16)], 96,
             {"planes": planes, "p": p, "radius": fbits(radius)}, "al")
    for n in range(count):
        case_id = "%02d" % n
        normal = _floats(rng, 3, -1.0, 1.0, 0)
        length = math.sqrt(sum(x * x for x in normal)) or 1.0
        plane = _hexes([x / length for x in normal] + [rng.uniform(-100.0, 100.0)])
        m = _hexes(_rigid(rng) if n % 4 else _floats(rng, 16, -2.0, 2.0))
        call("planeTransform", ["00000000"] * 4, [plane, m], 16, {"plane": plane, "m": m})


# -- fake Direct3D 9 device ---------------------------------------------------------------------

# StateManager entry points (ID3DXEffectStateManager, stdcall with `this` first) that forward to
# the device held at StateManager+0x0C. The device slot each one calls is read from its own
# `call [reg+disp32]` instruction, so no hand-written vtable layout is involved.
STATE_MANAGER_DEVICE = 0x0C
PASS_THROUGH = {
    # name: (entry, data element size per register or None, elements per register)
    "SetTextureStageState": (0x10026600, None, 0),
    "SetVertexShaderConstantI": (0x10026730, 4, 4),
    "SetVertexShaderConstantB": (0x10026760, 4, 1),
    "SetPixelShaderConstantI": (0x10026790, 4, 4),
    "SetPixelShaderConstantB": (0x100267C0, 4, 1),
}


def _device_slot(machine, entry):
    code = machine.read(entry, 0x40)
    for i in range(len(code) - 6):
        if code[i] == 0xFF and code[i + 1] in (0x90, 0x91, 0x92, 0x93, 0x96, 0x97):
            return struct.unpack_from("<I", code, i + 2)[0]
    raise ValueError("no device call in 0x%08x" % entry)


def run_device(machine, writer):
    calls = []
    slot_names = {}
    for name, (entry, size, per) in sorted(PASS_THROUGH.items()):
        slot_names[_device_slot(machine, entry)] = (name, size, per)

    def device_call(slot):
        name, size, per = slot_names[slot]

        def handler(machine, esp):
            this, a, b, c = struct.unpack("<IIII", machine.read(esp + 4, 16))
            entry = {"method": name, "args": [a, c] if size else [a, b, c]}
            if size:
                entry["data"] = hex_words(machine.read(b, size * per * c)) if c else []
            calls.append(entry)
            return 0
        return handler

    stubs = {}
    for slot in range(0, 119 * 4, 4):
        stubs[slot] = machine.logging_stub(device_call(slot), pop_bytes=16) if slot in slot_names \
            else machine.stopping_stub("IDirect3DDevice9 vtable +0x%03x" % slot)
    rng = Rng(0xD3D9)
    methods = sorted(PASS_THROUGH)
    for n in range(24):
        machine.reset_heap()
        del calls[:]
        vtable = machine.alloc(119 * 4)
        for slot, stub in stubs.items():
            machine.put_u32(vtable + slot, stub)
        device = machine.alloc(16)
        machine.put_u32(device, vtable)
        manager = machine.alloc(0x40)
        machine.put_u32(manager + STATE_MANAGER_DEVICE, device)
        script = []
        try:
            for _ in range(1 + rng.below(5)):
                name = methods[rng.below(len(methods))]
                entry, size, per = PASS_THROUGH[name]
                if size is None:
                    stage, kind = rng.below(8), [1, 2, 3, 4, 5, 6, 11, 22, 26][rng.below(9)]
                    value = rng.below(1 << 16)
                    script.append([name, stage, kind, value])
                    args = [manager, stage, kind, value]
                else:
                    register, count = rng.below(16), rng.below(4)
                    values = [rng.below(1 << 31) if per == 4 else rng.below(2)
                              for _ in range(per * count)]
                    script.append([name, register, ["%08x" % v for v in values], count])
                    data = machine.alloc(4 * len(values) + 4,
                                         b"".join(struct.pack("<I", v) for v in values))
                    args = [manager, register, data, count]
                r = machine.call(entry, args, cw=CW_PC24)
                if r.eax != 0 or r.popped != 16:
                    raise CallAborted("unexpected return %08x / %d bytes popped" % (r.eax, r.popped))
        except CallAborted as error:
            writer.skip("render.stateManagerDevice", "%02d" % n, str(error))
            continue
        writer.case("render.stateManagerDevice", "%02d" % n, {"script": script},
                    {"device_calls": list(calls)}, image="RendDX9.dll", pc=24,
                    transcendental=False)
