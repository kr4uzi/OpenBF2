"""Retail cases for functions corrected in server rounds 17 and 18 and the swept functions still without
retail cases (suite "arith", appended after suite_server_arith4). Recorded from the retail ELF before the
tree's implementation of each function was read; inputs chosen from the ELF's instruction order with the
exact models in tools/retail_reference/arith5_models.py (each record is reproduced by the retail model;
that file prints how many records separate each plausible wrong variant).

- arith.detonationUpdate: DefaultDetonationComp::updateComponent (ELF 0x0828DEF0), whole function.
  this (fake with fields): +0x0C owner (fake: +0x6C answers a pointer to position 1 on the first call and to
  position 2 afterwards, +0xD0 the material), +0x18 template (+0x54 proximity radius 0, +0x58 detonation
  distance), +0x20 weak block (+0x04 target: fake answering +0x6C), +0x24 poll timer, +0x28 / +0x30 timers;
  vtable +0x48 (detonate) records its seven argument words, the position and normal read through their
  pointers. Globals: 0x08AB0288 -> debug word 0, 0x08AB0278 -> poll interval. With mutate1 the first
  position's memory changes during the target query; with mutate2 the second position's memory changes
  during the material query (so a reference kept instead of a copy is visible).
- arith.checkHeight: SpawnObjectFireComp::checkHeight (ELF 0x0826DF10), whole function: getPlayerByForce
  (0x0824FC40) answered by a stub returning a fake player; player +0xA4 -> fake object whose +0x6C answers
  the position (x, y, z); heightmap (0x08ABAF24) +0x6C(x, z) and +0x98(x, z) answer the terrain and water
  heights in st(0); collision manager (0x08B1B920) +0x68 writes the hit count through its first argument.
"""
import struct

from suite_server_open2 import case
from suite_server_arith2 import _big_fake

DEBUG_PTR = 0x08AB0288
INTERVAL_PTR = 0x08AB0278
HEIGHTMAP = 0x08ABAF24
COLLISION = 0x08B1B920


def _h(x):
    return int(x, 16)


def run_detonation(host, writer):
    from arith5_models import detonation_cases
    m = host.m
    sym = "_ZN4dice3hfe5world21DefaultDetonationComp15updateComponentEfj"
    cur = {}

    def detonate(machine, esp):
        w = [machine.u32(esp + 4 + 4 * i) for i in range(7)]
        pos = ["%08x" % machine.u32(w[3] + 4 * i) for i in range(3)]
        nrm = ["%08x" % machine.u32(w[5] + 4 * i) for i in range(3)]
        host.calls.append(["component", "0x48", "%08x" % w[1], "%08x" % w[2]] + pos + ["%08x" % w[4]] + nrm + ["%08x" % w[6]])
        return 0
    det_stub = m.logging_stub(detonate)
    for c in detonation_cases():
        host.reset()
        dbg = m.alloc(16, b"\0" * 16)
        interval = m.alloc(16, struct.pack("<I", _h(c["interval"])) + b"\xa5" * 12)
        m.put_u32(DEBUG_PTR, dbg)
        m.put_u32(INTERVAL_PTR, interval)
        tmpl = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(tmpl + 0x54, 0)
        m.put_u32(tmpl + 0x58, _h(c["distance_tmpl_0x58"]))
        p1 = m.alloc(16, b"".join(struct.pack("<I", _h(c["owner1_" + k])) for k in "xyz") + b"\xa5" * 4)
        p2 = m.alloc(16, b"".join(struct.pack("<I", _h(c["owner2_" + k])) for k in "xyz") + b"\xa5" * 4)
        tp = m.alloc(16, b"".join(struct.pack("<I", _h(c["target_" + k])) for k in "xyz") + b"\xa5" * 4)
        cur.update(n=0)

        def owner_pos(args, p1=p1, p2=p2):
            cur["n"] += 1
            return p1 if cur["n"] == 1 else p2

        def target_pos(args, p1=p1, c=c):
            if c["mutate1"]:
                m.write(p1, struct.pack("<fff", -777.0, 555.0, -333.0))
            return tp

        def material(args, p2=p2, c=c):
            if c["mutate2"]:
                m.write(p2, struct.pack("<fff", 1234.0, -4321.0, 99.0))
            return c["material"] & 0xFFFFFFFF
        owner = _big_fake(host, "owner", {0x6C: owner_pos, 0xD0: material})
        target = host.fake("target", {0x6C: target_pos})
        block = 0
        if c["target"] == 1:
            block = m.alloc(16, b"\0" * 16)
            m.put_u32(block + 4, target)
        elif c["target"] == 2:
            block = m.alloc(16, b"\0" * 16)
        this = _big_fake(host, "component", {}, size=0x80)
        m.write(this + 4, b"\xa5" * 0x7C)
        vt = m.u32(this)
        m.put_u32(vt + 0x48, det_stub)
        m.put_u32(this + 0x0C, owner)
        m.put_u32(this + 0x18, tmpl)
        m.put_u32(this + 0x20, block)
        m.put_u32(this + 0x24, _h(c["poll_0x24"]))
        m.put_u32(this + 0x28, _h(c["timer_0x28"]))
        m.write(this + 0x2C, b"\x00\xa5\xa5\xa5")
        m.put_u32(this + 0x30, _h(c["timer_0x30"]))
        r = host.call2(sym, [this, _h(c["seconds"]), 0])
        case(writer, host, "arith.detonationUpdate", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"),
             {"poll_0x24": "%08x" % m.u32(this + 0x24), "timer_0x28": "%08x" % m.u32(this + 0x28),
              "timer_0x30": "%08x" % m.u32(this + 0x30), "byte_0x2c": m.read(this + 0x2C, 1)[0],
              "calls": host.calls, "fpu_depth": r.fpu_depth},
             model="whole function; fake owner/target/component; debug word 0; proximity radius 0; detonate records its "
                   "arguments (object, material, position words, unsigned, normal words, face)")


def run_check_height(host, writer):
    from arith5_models import check_height_cases
    m = host.m
    sym = "_ZN4dice3hfe5world19SpawnObjectFireComp11checkHeightEv"
    gpf = host.image.symbol("_ZNK4dice3hfe5world14GenericFireArm16getPlayerByForceEv")
    saved = m.read(gpf, 5)
    cur = {}
    stub = m.logging_stub(lambda machine, esp: (host.calls.append(["getPlayerByForce", "%08x" % machine.u32(esp + 4)]), cur["player"])[1])
    m.patch_jump(gpf, stub)
    try:
        for c in check_height_cases():
            host.reset()
            pos = m.alloc(16, b"".join(struct.pack("<I", _h(c[k])) for k in ("x", "y", "z")) + b"\xa5" * 4)
            soldier = host.fake("soldier", {0x6C: pos})
            player = host.fake("player", {0xA4: soldier})
            cur["player"] = player
            tv = struct.unpack("<f", struct.pack("<I", _h(c["terrain"])))[0]
            wv = struct.unpack("<f", struct.pack("<I", _h(c["water"])))[0]
            hm = host.fake("heightmap", {0x6C: tv, 0x98: wv}, floats=(0x6C, 0x98), args={0x6C: 2, 0x98: 2})
            m.put_u32(HEIGHTMAP, hm)

            def ray(args, c=c):
                m.put_u32(args[0], c["hits"])
                return 0
            cm = host.fake("collision", {0x68: ray})
            m.put_u32(COLLISION, cm)
            weapon = m.alloc(0x40, b"\xa5" * 0x40)
            this = m.alloc(0x40, b"\xa5" * 0x40)
            m.put_u32(this + 0x0C, weapon)
            r = host.call2(sym, [this])
            calls = host.calls
            case(writer, host, "arith.checkHeight", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"),
                 {"eax": r.eax & 0xFF, "raycast": any(e[0] == "collision" for e in calls), "calls": calls,
                  "fpu_depth": r.fpu_depth},
                 model="whole function; getPlayerByForce stubbed; heightmap +0x6C terrain / +0x98 water in st(0); "
                       "collision +0x68 writes the hit count")
    finally:
        m.write(gpf, saved)
        m.uc.ctl_remove_cache(gpf, gpf + 5)


# arith.followSegment: DefaultFollowComp::followTarget (ELF 0x08295E10) as the fragment 0x08295F50..0x08296149
# (owner position copy, first direction, arrival time, prediction, distance): [ebp-0x17C] = this (+0x0C owner fake:
# +0x6C position, +0x23C velocity), esi = target (fake: own root (+0x07 bit 0), +0x44 node fake answering +0x14C with
# the absolute speed, or 0; +0x6C answers position 1 on the first query and position 2 afterwards); global 0x08AB05AC
# -> prediction factor. Recorded at the stop: direction [ebp-0x48..-0x40], distance [ebp-0x188], and with a node the
# arrival time [ebp-0x184] and predicted position [ebp-0x78..-0x70].
FOLLOW_FACTOR_PTR = 0x08AB05AC


def run_follow_segment(host, writer):
    from arith5_models import follow_seg_cases
    from suite_server_arith2 import Fragments
    from unicorn.x86_const import UC_X86_REG_ESI
    m = host.m
    frags = Fragments(host)
    sym = "_ZN4dice3hfe5world17DefaultFollowComp12followTargetEPNS1_7IObjectE"
    entry = frags.entry(0x08295F50)
    vec = lambda c, n: m.alloc(16, b"".join(struct.pack("<I", _h(c[n + "_" + a])) for a in "xyz") + b"\xa5" * 4)
    for c in follow_seg_cases():
        host.reset()
        factor = m.alloc(16, struct.pack("<I", _h(c["k"])) + b"\xa5" * 12)
        m.put_u32(FOLLOW_FACTOR_PTR, factor)
        po, p1, p2, pv, pw = vec(c, "o"), vec(c, "t1"), vec(c, "t2"), vec(c, "v"), vec(c, "w")
        cur = {"n": 0}

        def target_pos(args, cur=cur, p1=p1, p2=p2):
            cur["n"] += 1
            return p1 if cur["n"] == 1 else p2
        owner = _big_fake(host, "owner", {0x6C: po, 0x23C: pv})
        node = host.fake("node", {0x14C: pw}) if c["node"] else 0
        target = host.fake("target", {0x6C: target_pos})
        m.write(target + 4, b"\0\0\0\x01" + b"\0" * 0x78)
        m.put_u32(target + 0x44, node)
        this = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(this + 0x0C, owner)
        got = {}

        def setup(machine, ebp, this=this, target=target):
            machine.put_u32((ebp - 0x17C) & 0xFFFFFFFF, this)
            machine.uc.reg_write(UC_X86_REG_ESI, target)

        def at_stop(machine, ebp, c=c):
            rd = lambda off: "%08x" % machine.u32((ebp + off) & 0xFFFFFFFF)
            got["direction"] = [rd(-0x48), rd(-0x44), rd(-0x40)]
            got["distance"] = rd(-0x188)
            if c["node"]:
                got["time"] = rd(-0x184)
                got["predicted"] = [rd(-0x78), rd(-0x74), rd(-0x70)]
        frags.setup, frags.stop_handler = setup, at_stop
        frags.patch_stop(0x08296149)
        m.call(entry, [0])
        frags.restore()
        case(writer, host, "arith.followSegment", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"),
             dict(got, calls=host.calls), fragment=["0x08295f50", "0x08296149"],
             model="instruction fragment; fake owner/target/node; prediction factor global; sqrtf is the emulator's fsqrt of the binary32 argument")
    frags.setup = frags.stop_handler = None


def run(host, writer):
    run_detonation(host, writer)
    run_check_height(host, writer)
    run_follow_segment(host, writer)
