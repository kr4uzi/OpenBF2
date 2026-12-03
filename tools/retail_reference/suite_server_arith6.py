"""Retail cases for the dedicated server's physics integration (suite "arith", appended after
suite_server_arith5). Inputs chosen with the exact models in tools/retail_reference/arith6_models.py so that
plausible wrong variants differ (that file reproduces every record and counts the variants' errors).

- arith.positionalPhysics: PhysicsNode::updatePositionalPhysics (ELF 0x0835FBC0), whole function. this (fake,
  0x240 bytes): +0x0C enabled 1, +0x215 platform 0, +0x20 speed, +0x2C acceleration, +0x38 local linear speed,
  +0x44 integration velocity (0xA5 filler), +0x5C under-water depth 0, +0xAC local angular speed, +0xC4 friction;
  vtable +0x70 (addPositionalSpeed) records its vector (and at its second call the acceleration and friction
  fields) and adds the vector to +0x20 lane by lane at binary32; +0x48 answers a pointer to the position;
  +0x4C records its vector. Globals 0x08ABA4C8 -> local linear Y damping, 0x08ABA488 -> positional damping.
- arith.sleepHistory: PhysicsNode::updatePhysics (ELF 0x0835D6C0), whole function on the sleeping path: +0x150
  answers the node itself, +0x2C the object fake (+0x14 template fake: +0x10 class 0x7777, +0x50 answers 0; +0x48
  response fake: +0x24 class 0x7778), +0x48 a pointer to the position, +0x11C answers 1 (sleeping), +0x128 0;
  +0x0C enabled 1, +0x68 sleepiness 0, +0x144 initialised 1, history fields as given. Globals 0x08ABA4B0 ->
  linear sleep speed, 0x08ABA4B8 -> angular sleep speed.
"""
import struct

from suite_server_open2 import case

YDAMP_PTR = 0x08ABA4C8
DAMP_PTR = 0x08ABA488
SLEEP_PTR = 0x08ABA4B0
ROT_SLEEP_PTR = 0x08ABA4B8


def _w(x):
    return int(x, 16)


def _vec(m, addr):
    return ["%08x" % m.u32(addr + 4 * i) for i in range(3)]


def _f(b):
    return struct.unpack("<f", struct.pack("<I", b))[0]


def _b(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def run_positional(host, writer):
    from arith6_models import pp_cases
    m = host.m
    sym = "_ZN4dice3hfe5world11PhysicsNode23updatePositionalPhysicsEf"
    for c in pp_cases():
        host.reset()
        cur = {"adds": [], "sets": [], "fields": None}
        ydamp = m.alloc(16, struct.pack("<I", _w(c["ydamping"])) + b"\xa5" * 12)
        damp = m.alloc(16, struct.pack("<I", _w(c["damping"])) + b"\xa5" * 12)
        m.put_u32(YDAMP_PTR, ydamp)
        m.put_u32(DAMP_PTR, damp)
        pos = m.alloc(16, b"".join(struct.pack("<I", _w(c["pos_" + a])) for a in "xyz") + b"\xa5" * 4)

        def add(args, cur=cur):
            vec = _vec(m, args[0])
            cur["adds"].append(vec)
            if len(cur["adds"]) == 2:
                cur["fields"] = (_vec(m, this + 0x2C), _vec(m, this + 0xC4))
            for i in range(3):
                s = _f(m.u32(this + 0x20 + 4 * i)) + _f(int(vec[i], 16))
                m.write(this + 0x20 + 4 * i, struct.pack("<f", s))   # double sum, one binary32 rounding
            return 0

        def setpos(args, cur=cur):
            cur["sets"].append(_vec(m, args[0]))
            return 0
        this = host.fake("node", {0x70: add, 0x48: pos, 0x4C: setpos}, size=0x240)
        m.write(this + 4, b"\xa5" * 0x23C)
        m.write(this + 0x0C, b"\x01")
        m.write(this + 0x215, b"\x00")
        for off, key in ((0x20, "speed"), (0x2C, "acc"), (0x38, "local"), (0xC4, "fric")):
            for i, a in enumerate("xyz"):
                m.put_u32(this + off + 4 * i, _w(c[key + "_" + a]))
        for i in range(3):
            m.put_u32(this + 0xAC + 4 * i, _b(1.0 + i))
        m.put_u32(this + 0x5C, 0)
        r = host.call2(sym, [this, _w(c["dt"])])
        calls, adds, sets = [], list(cur["adds"]), list(cur["sets"])
        for e in host.calls:
            if e[0] == "node" and e[1] == "0x70" and adds:
                calls.append(e[:2] + adds.pop(0))
            elif e[0] == "node" and e[1] == "0x4c" and sets:
                calls.append(e[:2] + sets.pop(0))
            else:
                calls.append(e)
        cleared = all(m.u32(this + off + 4 * i) == 0 for off in (0x2C, 0x38, 0xAC, 0xC4) for i in range(3))
        out = {"speed": _vec(m, this + 0x20), "integration": _vec(m, this + 0x44), "calls": calls,
               "acc_at_add2": cur["fields"][0] if cur["fields"] else None,
               "fric_at_add2": cur["fields"][1] if cur["fields"] else None,
               "cleared": cleared, "fpu_depth": r.fpu_depth}
        case(writer, host, "arith.positionalPhysics", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"), out,
             model="whole function; fake node; +0x70 adds its vector to +0x20 at binary32 and is recorded (second call "
                   "also the +0x2C and +0xC4 fields); +0x48 position; +0x4C recorded; under-water depth 0")


def run_sleep(host, writer):
    from arith6_models import sh_cases
    m = host.m
    sym = "_ZN4dice3hfe5world11PhysicsNode13updatePhysicsEf"
    for c in sh_cases():
        host.reset()
        sleep = m.alloc(16, struct.pack("<I", _w(c["sleep"])) + b"\xa5" * 12)
        rot_sleep = m.alloc(16, struct.pack("<I", _w(c["rot_sleep"])) + b"\xa5" * 12)
        m.put_u32(SLEEP_PTR, sleep)
        m.put_u32(ROT_SLEEP_PTR, rot_sleep)
        pos = m.alloc(16, b"".join(struct.pack("<I", _w(c["pos_" + a])) for a in "xyz") + b"\xa5" * 4)
        tmpl = host.fake("template", {0x10: 0x7777, 0x50: 0})
        resp = host.fake("response", {0x24: 0x7778})
        obj = host.fake("object", {}, size=0x80)
        m.put_u32(obj + 0x14, tmpl)
        m.put_u32(obj + 0x48, resp)
        cur = {}
        this = host.fake("node", {0x150: lambda args: cur["this"], 0x2C: obj, 0x48: pos, 0x130: 0, 0x12C: 0,
                                  0x11C: 1, 0x128: 0, 0x124: 0, 0x118: 0}, size=0x1E0)
        cur["this"] = this
        m.write(this + 4, b"\xa5" * 0x1DC)
        m.write(this + 0x0C, b"\x01")
        m.put_u32(this + 0x10, obj)
        m.put_u32(this + 0x68, 0)
        m.write(this + 0x144, b"\x01")
        for off, key in ((0x148, "old"), (0x1A0, "sum3"), (0x154, "sum5"), (0x94, "rot")):
            for i, a in enumerate("xyz"):
                m.put_u32(this + off + 4 * i, _w(c[key + "_" + a]))
        for k in range(3):
            for i, a in enumerate("xyz"):
                m.put_u32(this + 0x1AC + 12 * k + 4 * i, _w(c["ring3_%d_%s" % (k, a)]))
        for k in range(5):
            for i, a in enumerate("xyz"):
                m.put_u32(this + 0x160 + 12 * k + 4 * i, _w(c["ring5_%d_%s" % (k, a)]))
        m.put_u32(this + 0x1D0, c["index3"])
        m.put_u32(this + 0x19C, c["index5"])
        r = host.call2(sym, [this, _w(c["dt"])])
        node_calls = [e[1] for e in host.calls if e[0] == "node"]
        decision = "0x130" if "0x130" in node_calls else ("0x12c" if "0x12c" in node_calls else "-")
        out = {"old_after": _vec(m, this + 0x148), "sum3": _vec(m, this + 0x1A0),
               "ring3": [_vec(m, this + 0x1AC + 12 * k) for k in range(3)], "index3": m.u32(this + 0x1D0),
               "sum5": _vec(m, this + 0x154), "ring5": [_vec(m, this + 0x160 + 12 * k) for k in range(5)],
               "index5": m.u32(this + 0x19C), "decision": decision, "calls": host.calls, "fpu_depth": r.fpu_depth}
        case(writer, host, "arith.sleepHistory", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"), out,
             model="whole function on the sleeping path; fake node/object/template/response; the decision is the call "
                   "+0x130 (awake) or +0x12C (sleepier)")


def run(host, writer):
    run_positional(host, writer)
    run_sleep(host, writer)
