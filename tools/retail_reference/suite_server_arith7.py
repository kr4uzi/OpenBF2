"""Retail cases for the physics nodes' rotational integration (suite "arith", appended after
suite_server_arith6). Inputs chosen with the exact models in tools/retail_reference/arith7_models.py so that
plausible wrong variants differ (that file reproduces every record and counts the variants' errors).

- arith.rotationalPhysics: PhysicsNode::updateRotationalPhysics (ELF 0x0835FFA0), whole function. this (fake,
  0x240 bytes, 0xA5 filler): +0x0C enabled 1, +0x215 platform 0, +0x5C under-water depth 0, +0x94 rotational
  speed, +0xA0 rotational acceleration, +0xAC local angular speed, +0xD0 rotational friction, +0x110 inertia
  modifier, +0xF4 counter 0x55; vtable +0x15C answers a pointer to the inverse inertia, +0x3C a pointer to the
  node's matrix (rows m0..m10 as given, translation 100/200/300), +0x74 (addRotationalSpeed) records its
  vector (at its second call also the acceleration and friction fields) and adds it to +0x94 lane by lane at
  binary32, +0x40 is recorded. Globals 0x08ABA4C0 -> inertia scale, 0x08ABA490 -> rotational damping,
  0x08ABA4A0 -> water damping (not reached: depth 0). setRotateAboutLine (0x083B6C30) and Mat4::rotMult
  (0x083B75D0) run from the image; code hooks at their entries record their arguments.
- arith.pointPositional: PointPhysicsNode::updatePositionalPhysics (ELF 0x08362990), whole function. this (fake,
  0x90 bytes, 0xA5 filler): +0x0C enabled 1, +0x10 object fake, +0x20 speed, +0x2C acceleration, +0x38 local
  linear speed; node vtable +0x70 (addPositionalSpeed) records its vector and adds it to +0x20 lane by lane at
  binary32; object +0x6C answers a pointer to the position, +0x70 (setAbsolutePosition) records its vector.
- arith.rotationTransform: the same cases; outputs setRotateAboutLine's angle and axis, the node's rotMult
  inputs (the matrix before and the rotation) and the node's matrix after the call. Flagged transcendental
  when the image's setRotateZDeg reached sinf/cosf (answered by FSIN/FCOS in the emulator).
"""
import struct
from fractions import Fraction as F

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP

from suite_server_open2 import case
from arith4_models import bitsf, f32r, f32_of

ISCALE_PTR = 0x08ABA4C0
DAMP_PTR = 0x08ABA490
WATER_DAMP_PTR = 0x08ABA4A0
SET_ROTATE_ABOUT_LINE = 0x083B6C30
ROT_MULT = 0x083B75D0
TRANSLATION = (0x42C80000, 0x43480000, 0x43960000)     # 100, 200, 300


def _w(x):
    return int(x, 16)


def _vec(m, addr):
    return ["%08x" % m.u32(addr + 4 * i) for i in range(3)]


def _mat(m, addr):
    return ["%08x" % m.u32(addr + 4 * i) for i in range(16)]


def run_rotational(host, writer):
    from arith7_models import rp_cases
    m = host.m
    sym = "_ZN4dice3hfe5world11PhysicsNode23updateRotationalPhysicsEf"
    hooked = {"rot": [], "mult": []}

    def on_rotate(uc, address, size, user):
        esp = uc.reg_read(UC_X86_REG_ESP)
        deg = m.u32(esp + 8)
        axis = m.u32(esp + 12)
        hooked["rot"].append(["%08x" % deg] + _vec(m, axis))

    def on_mult(uc, address, size, user):
        esp = uc.reg_read(UC_X86_REG_ESP)
        hooked["mult"].append((m.u32(esp + 4), _mat(m, m.u32(esp + 8)), _mat(m, m.u32(esp + 12))))
    m.uc.hook_add(UC_HOOK_CODE, on_rotate, begin=SET_ROTATE_ABOUT_LINE, end=SET_ROTATE_ABOUT_LINE)
    m.uc.hook_add(UC_HOOK_CODE, on_mult, begin=ROT_MULT, end=ROT_MULT)
    for c in rp_cases():
        host.reset()
        hooked["rot"], hooked["mult"] = [], []
        inputs = dict((k, val) for k, val in c.items() if k != "id")
        for k in (3, 7, 11):
            inputs["m%d" % k] = "00000000"
        for k, b in zip((12, 13, 14), TRANSLATION):
            inputs["m%d" % k] = "%08x" % b
        inputs["m15"] = "3f800000"
        m.put_u32(ISCALE_PTR, m.alloc(16, struct.pack("<I", _w(c["iscale"])) + b"\xa5" * 12))
        m.put_u32(DAMP_PTR, m.alloc(16, struct.pack("<I", _w(c["damping"])) + b"\xa5" * 12))
        m.put_u32(WATER_DAMP_PTR, m.alloc(16, struct.pack("<I", 0x3E800000) + b"\xa5" * 12))
        inv = m.alloc(16, b"".join(struct.pack("<I", _w(c["inv_" + a])) for a in "xyz") + b"\xa5" * 4)
        mat = m.alloc(64, b"".join(struct.pack("<I", _w(inputs["m%d" % k])) for k in range(16)))
        cur = {"adds": [], "fields": None}

        def add(args, cur=cur):
            vec = _vec(m, args[0])
            cur["adds"].append(vec)
            if len(cur["adds"]) == 2:
                cur["fields"] = (_vec(m, this + 0xA0), _vec(m, this + 0xD0))
            for i in range(3):
                s = f32r(F(bitsf(m.u32(this + 0x94 + 4 * i))) + F(bitsf(int(vec[i], 16))))
                m.put_u32(this + 0x94 + 4 * i, f32_of(s))    # one binary32 rounding of the exact sum
            return 0
        this = host.fake("node", {0x15C: inv, 0x3C: mat, 0x74: add, 0x40: 0}, size=0x240)
        m.write(this + 4, b"\xa5" * 0x23C)
        m.write(this + 0x0C, b"\x01")
        m.write(this + 0x215, b"\x00")
        m.put_u32(this + 0x5C, 0)
        m.put_u32(this + 0xF4, 0x55)
        for off, key in ((0x94, "speed"), (0xA0, "acc"), (0xAC, "local"), (0xD0, "fric"), (0x110, "inertia")):
            for i, a in enumerate("xyz"):
                m.put_u32(this + off + 4 * i, _w(c[key + "_" + a]))
        r = host.call2(sym, [this, _w(c["dt"])])
        calls, adds = [], list(cur["adds"])
        for e in host.calls:
            if e[0] == "node" and e[1] == "0x74" and adds:
                calls.append(e[:2] + adds.pop(0))
            else:
                calls.append(e)
        cleared = all(m.u32(this + off + 4 * i) == 0 for off in (0xA0, 0xD0) for i in range(3))
        out = {"speed": _vec(m, this + 0x94), "integration": _vec(m, this + 0xB8), "inertia": _vec(m, this + 0x110),
               "calls": calls, "acc_at_add2": cur["fields"][0] if cur["fields"] else None,
               "fric_at_add2": cur["fields"][1] if cur["fields"] else None, "cleared": cleared,
               "counter": m.u32(this + 0xF4), "fpu_depth": r.fpu_depth}
        case(writer, host, "arith.rotationalPhysics", c["id"], sym, inputs, out,
             model="whole function; fake node; +0x74 adds its vector to +0x94 at binary32 and is recorded (second "
                   "call also the +0xA0 and +0xD0 fields); +0x15C inverse inertia; +0x3C the node's matrix; +0x40 "
                   "recorded; under-water depth 0; the matrix callees run from the image")
        node_mult = [x for x in hooked["mult"] if x[0] == mat]
        tout = {"rotation_args": hooked["rot"][0] if hooked["rot"] else None,
                "rotmult_before": node_mult[-1][1] if node_mult else None,
                "rotmult_rotation": node_mult[-1][2] if node_mult else None,
                "matrix_after": _mat(m, mat), "fpu_depth": r.fpu_depth}
        case(writer, host, "arith.rotationTransform", c["id"], sym, inputs, tout, transcendental=r.transcendental,
             model="as arith.rotationalPhysics; setRotateAboutLine's arguments and the node's rotMult inputs recorded "
                   "by code hooks at the callees' entries; sinf/cosf answered by FSIN/FCOS")


def run_point(host, writer):
    from arith7_models import pt_cases
    m = host.m
    sym = "_ZN4dice3hfe5world16PointPhysicsNode23updatePositionalPhysicsEf"
    for c in pt_cases():
        host.reset()
        pos = m.alloc(16, b"".join(struct.pack("<I", _w(c["pos_" + a])) for a in "xyz") + b"\xa5" * 4)
        cur = {"adds": [], "sets": []}

        def add(args, cur=cur):
            vec = _vec(m, args[0])
            for i in range(3):
                s = f32r(F(bitsf(m.u32(this + 0x20 + 4 * i))) + F(bitsf(int(vec[i], 16))))
                m.put_u32(this + 0x20 + 4 * i, f32_of(s))
            cur["adds"].append(vec)
            return 0

        def setpos(args, cur=cur):
            cur["sets"].append(_vec(m, args[0]))
            return 0
        obj = host.fake("object", {0x6C: pos, 0x70: setpos})
        this = host.fake("node", {0x70: add}, size=0x90)
        m.write(this + 4, b"\xa5" * 0x8C)
        m.write(this + 0x0C, b"\x01")
        m.put_u32(this + 0x10, obj)
        for off, key in ((0x20, "speed"), (0x2C, "acc"), (0x38, "local")):
            for i, a in enumerate("xyz"):
                m.put_u32(this + off + 4 * i, _w(c[key + "_" + a]))
        r = host.call2(sym, [this, _w(c["dt"])])
        cleared = all(m.u32(this + off + 4 * i) == 0 for off in (0x2C, 0x38) for i in range(3))
        calls, adds, sets = [], list(cur["adds"]), list(cur["sets"])
        for e in host.calls:
            if e[:2] == ["node", "0x70"] and adds:
                calls.append(e[:2] + adds.pop(0))
            elif e[:2] == ["object", "0x70"] and sets:
                calls.append(e[:2] + sets.pop(0))
            else:
                calls.append(e)
        out = {"speed": _vec(m, this + 0x20), "integration": _vec(m, this + 0x44), "calls": calls,
               "cleared": cleared, "fpu_depth": r.fpu_depth}
        case(writer, host, "arith.pointPositional", c["id"], sym, dict((k, val) for k, val in c.items() if k != "id"),
             out, model="whole function; fake node and object; node +0x70 adds its vector to +0x20 at binary32 and "
                        "is recorded; object +0x6C position; object +0x70 recorded")


def run(host, writer):
    run_rotational(host, writer)
    run_point(host, writer)
