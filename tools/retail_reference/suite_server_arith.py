"""Retail cases for dedicated-server arithmetic whose x87 widths matter (suite "arith").

Recorded from the retail ELF only, before the tree's code for these functions was read.

- arith.randomNormal: dice::hfe::Random::getNormal() (ELF 0x08166D70), a polar Box-Muller sampler
  over the object's one-word LCG state with a cached second deviate in two globals (a "have one"
  byte at 0x08987784 and the cached float at 0x08AACDEC, both read from the instructions). Each case
  starts from a seeded state with no cached deviate and calls getNormal three times (compute, cached,
  compute). Recorded per call: st(0) as an 80-bit value, the state word, the flag byte, the cached
  float, and every libm log call (the import is answered by a model: FLDLN2/FYL2X rounded to
  binary64, input and output recorded).
- arith.effectSpeed: dice::hfe::world::EffectBundle::setSpeedForAllEffects() (ELF 0x081FA110), whose
  inline length / normalisation reaches 0x081FA197: the bundle's own speed (+0x170..+0x178, used
  when the byte +0x17C is set) or, for a non-root bundle, the root's physics node's speed at the
  bundle position; every child effect (+0x158..+0x15C) receives +0x50(length) and +0x44(&unit).
- arith.fireStartDelay, arith.gravityModifier: consumers of getNormal (below).
- The generators of ricochet/penetrate, getTimeToLive, calcRecoil, the DeviationComp table, the
  Particle time-to-live block and more fireStartDelay arms: suite_server_arith2.py.
"""
import struct

from suite_server_open2 import Host2, case, fb, sym_addr  # noqa: F401
from emu import CallAborted

FNAN = struct.unpack("<f", struct.pack("<I", 0x7FC00000))[0]


def ext_hex(raw):
    return raw[::-1].hex() if raw is not None else None


class HostArith(Host2):
    def __init__(self, image):
        Host2.__init__(self, image)
        # log (double, cdecl, st(0)): FLDLN2; FLD qword arg; FYL2X; round to binary64 through the
        # argument slot; a tail stub reloads it. Input/output recorded per call (self.logs).
        def log_in(machine, esp):
            self.logs.append([machine.read(esp + 4, 8)[::-1].hex(), None])

        def log_out(machine, esp):
            self.logs[-1][1] = machine.read(esp + 4, 8)[::-1].hex()

        tail = self.m._stub(bytes.fromhex("dd442404" "c3"), log_out)
        head_code = bytes.fromhex("d9ed" "dd442404" "d9f1" "dd5c2404")
        head = self.m.stub_next
        jump = b"\xe9" + struct.pack("<i", tail - (head + len(head_code) + 5))
        assert self.m._stub(head_code + jump, log_in) == head
        self.m.put_u32(self._slot("log"), head)

        # logf (float, cdecl, st(0)): FLDLN2; FLD dword arg; FYL2X; round to binary32 through the
        # argument slot; a tail stub reloads it. Input/output recorded per call (self.logfs).
        def logf_in(machine, esp):
            self.logfs.append(["%08x" % machine.u32(esp + 4), None])

        def logf_out(machine, esp):
            self.logfs[-1][1] = "%08x" % machine.u32(esp + 4)

        tail = self.m._stub(bytes.fromhex("d9442404" "c3"), logf_out)
        head_code = bytes.fromhex("d9ed" "d9442404" "d9f1" "d95c2404")
        head = self.m.stub_next
        jump = b"\xe9" + struct.pack("<i", tail - (head + len(head_code) + 5))
        assert self.m._stub(head_code + jump, logf_in) == head
        self.m.put_u32(self._slot("logf"), head)

    def reset(self):
        Host2.reset(self)
        self.logs = []
        self.logfs = []


def u32(host, addr):
    return host.m.u32(addr)


def run_random_normal(host, writer):
    suite = "arith.randomNormal"
    sym = "_ZN4dice3hfe6Random9getNormalEv"
    code = host.m.read(sym_addr(host, sym) + 0x0B, 7)
    assert code == bytes.fromhex("803d8477980800"), code.hex()      # cmp byte [0x08987784], 0
    flag_addr, cache_addr = 0x08987784, 0x08AACDEC
    assert host.m.read(sym_addr(host, sym) + 0x14, 6) == bytes.fromhex("d905eccdaa08")
    seeds = [1, 2, 3, 12345, 0x5EED, 0x7FFFFFFE, 0x80000000, 0xFFFFFFFF,
             0x3C6EF372, 0x1F2E3D4C, 0x6A09E667, 0x0BADF00D, 0x41C64E6D, 16807]
    # States 0 and 0x7FFFFFFF are fixed points of the generator: every candidate pair is the same point
    # outside the unit circle and the retail loop never ends (seen: the emulator's instruction limit
    # stops it). Not recorded as a case.
    for seed in seeds:
        host.reset()
        obj = host.m.alloc(8, struct.pack("<II", seed, 0xA5A5A5A5))
        host.m.write(flag_addr, b"\x00")
        host.m.put_u32(cache_addr, 0xA5A5A5A5)
        calls = []
        for _ in range(3):
            first_log = len(host.logs)
            try:
                r = host.call2(sym, [obj])
            except CallAborted as error:
                raise SystemExit("getNormal seed %08x: %s" % (seed, error))
            calls.append({"st0": ext_hex(r.st0), "state": "%08x" % u32(host, obj),
                          "flag": host.m.read(flag_addr, 1)[0], "cached": "%08x" % u32(host, cache_addr),
                          "log": host.logs[first_log:], "transcendental": r.transcendental})
        case(writer, host, suite, "seed/%08x" % seed, sym,
             {"state": "%08x" % seed, "flag": 0, "cached": "a5a5a5a5", "calls": 3},
             {"calls": calls, "after_word_1": "%08x" % u32(host, obj + 4)},
             model="log is an FLDLN2/FYL2X model rounded to binary64 (input/output recorded), not the "
                   "shipped libm; the globals are set for the case")


def run_effect_speed(host, writer):
    suite = "arith.effectSpeed"
    sym = "_ZN4dice3hfe5world12EffectBundle21setSpeedForAllEffectsEv"
    root_sym = "_ZN4dice3hfe5world13getRootParentEPKNS1_7IObjectE"
    cases = [
        ("own-zero", (0.0, 0.0, 0.0)), ("own-unit-x", (1.0, 0.0, 0.0)), ("own-3-4-0", (3.0, 4.0, 0.0)),
        ("own-general", (0.3, -1.7, 2.9)), ("own-near-unit", (1.0, 1e-4, 0.0)),
        ("own-near-unit-2", (0.99999994, 0.0, 0.0)), ("own-tiny", (1e-20, 0.0, 0.0)),
        ("own-small", (1e-4, 2e-4, -3e-4)), ("own-large", (3e19, -4e19, 1e19)),
        ("own-huge", (3.0e38, 3.0e38, 0.0)), ("own-nan", (FNAN, 1.0, 0.0)),
        ("own-denormal", (1e-39, 0.0, 0.0)), ("own-negative", (-2.0, -2.0, -1.0)),
        ("own-thirds", (1.0 / 3, 2.0 / 3, 2.0 / 3)), ("own-0.1", (0.1, 0.2, 0.3)),
    ]
    for name, speed in cases:
        for children in (0, 2):
            host.reset()
            this = host.fake("bundle", size=0x200)
            host.m.write(this + 0x170, struct.pack("<3f", *speed))
            host.m.write(this + 0x17C, b"\x01")
            got = []

            def unit(label):
                return lambda args, label=label: got.append([label, "0x44"] + [fb(v) for v in struct.unpack(
                    "<3f", host.m.read(args[0], 12))]) or 0

            def length(label):
                return lambda args, label=label: got.append([label, "0x50", "%08x" % args[0]]) or 0

            kids = []
            for k in range(children):
                label = "child%d" % k
                kids.append(host.fake(label, {0x50: length(label), 0x44: unit(label)}))
            vec = host.m.alloc(max(4, 4 * children), b"".join(struct.pack("<I", c) for c in kids) or b"\0" * 4)
            host.m.put_u32(this + 0x158, vec)
            host.m.put_u32(this + 0x15C, vec + 4 * children)
            try:
                host.call2(sym, [this])
            except CallAborted as error:
                raise SystemExit("setSpeedForAllEffects %s: %s" % (name, error))
            case(writer, host, suite, "%s/children-%d" % (name, children), sym,
                 {"own_speed_flag": 1, "speed": [fb(v) for v in speed], "children": children},
                 {"child_calls": got, "calls": host.calls,
                  "speed_after": [fb(v) for v in struct.unpack("<3f", host.m.read(this + 0x170, 12))]})
    # The non-own-speed path with the bundle as its own root (flags bit 24): the zero vector (the own
    # speed is not used); without children nothing is observable here (see run_effect_speed_roots).
    host.reset()
    this = host.fake("bundle", size=0x200)
    host.m.put_u32(this + 0x04, 0x01000000)
    host.m.write(this + 0x170, struct.pack("<3f", 3.0, 4.0, 0.0))
    host.m.write(this + 0x17C, b"\x00")
    vec = host.m.alloc(4, b"\0" * 4)
    host.m.put_u32(this + 0x158, vec)
    host.m.put_u32(this + 0x15C, vec)
    host.call2(sym, [this])
    case(writer, host, suite, "root-is-self/children-0", sym,
         {"own_speed_flag": 0, "root": "self", "speed": [fb(3.0), fb(4.0), fb(0.0)], "children": 0},
         {"child_calls": [], "calls": host.calls}, root_symbol=root_sym)
    run_effect_speed_roots(host, writer, suite, sym, root_sym)


def run_effect_speed_roots(host, writer, suite, sym, root_sym):
    """The non-own-speed path (+0x17C clear) with children, so the speed the children receive is
    observable. getRootParent (0x0831B8B0) reads raw fields only: byte +0x07 bit 0 (flags bit 24)
    makes the object its own root (+0x0C = itself); otherwise the cached root +0x0C, else the
    parent +0x28 recursively (the result cached in +0x0C). With the root null, the bundle itself, or
    a root without a physics node (+0x44), the local speed stays the zero vector the function starts
    from; otherwise bundle +0x6C (getAbsolutePosition) and node +0xA4 (getTangentSpeed(position))
    are called and the answer copied. The bundle's own speed (+0x170) is set to a nonzero value in
    every case, so an implementation that uses it here gives different child arguments."""
    own = (3.0, 4.0, 0.0)
    position = (5.0, -6.0, 7.5)
    tangent = (0.3, -1.7, 2.9)
    cases = [
        ("root-is-self/children-2", "self", 2),
        ("root-is-self/children-1", "self", 1),
        ("root-none/children-2", "none", 2),
        ("root-other-node/children-2", "other-node", 2),
        ("root-other-cached/children-2", "other-cached", 2),
        ("root-other-no-node/children-2", "other-no-node", 2),
    ]
    for name, root_kind, children in cases:
        host.reset()
        got = []
        this = host.fake("bundle", size=0x200)
        pos = host.m.alloc(12, struct.pack("<3f", *position))
        vel = host.m.alloc(12, struct.pack("<3f", *tangent))

        def get_position(args):
            got.append(["bundle", "0x6c"])
            return pos

        def tangent_speed(args):
            got.append(["node", "0xa4"] + [fb(v) for v in struct.unpack("<3f", host.m.read(args[0], 12))])
            return vel

        host.fakes[this]["slots"][0x6C] = get_position
        host.m.put_u32(this + 0x04, 0x01000000 if root_kind == "self" else 0)
        host.m.write(this + 0x170, struct.pack("<3f", *own))
        host.m.write(this + 0x17C, b"\x00")
        root = 0
        if root_kind.startswith("other"):
            node = 0 if root_kind == "other-no-node" else host.fake("node", {0xA4: tangent_speed})
            root = host.fake("root", size=0x80)
            host.m.put_u32(root + 0x04, 0x01000000)
            host.m.put_u32(root + 0x44, node)
            host.m.put_u32(this + 0x28, root)
            if root_kind == "other-cached":
                host.m.put_u32(this + 0x0C, root)
        kids = []
        for k in range(children):
            label = "child%d" % k

            def length(args, label=label):
                got.append([label, "0x50", "%08x" % args[0]])
                return 0

            def unit(args, label=label):
                got.append([label, "0x44"] + [fb(v) for v in struct.unpack("<3f", host.m.read(args[0], 12))])
                return 0
            kids.append(host.fake(label, {0x50: length, 0x44: unit}))
        vec = host.m.alloc(max(4, 4 * children), b"".join(struct.pack("<I", c) for c in kids) or b"\0" * 4)
        host.m.put_u32(this + 0x158, vec)
        host.m.put_u32(this + 0x15C, vec + 4 * children)
        try:
            host.call2(sym, [this])
        except CallAborted as error:
            raise SystemExit("setSpeedForAllEffects %s: %s" % (name, error))
        inputs = {"own_speed_flag": 0, "root": root_kind, "speed": [fb(v) for v in own], "children": children}
        if root_kind in ("other-node", "other-cached"):
            inputs["position"] = [fb(v) for v in position]
            inputs["tangent_speed"] = [fb(v) for v in tangent]
        case(writer, host, suite, name, sym, inputs,
             {"child_calls": got, "calls": host.calls,
              "speed_after": [fb(v) for v in struct.unpack("<3f", host.m.read(this + 0x170, 12))],
              "cached_root_after": host.label(host.m.u32(this + 0x0C)),
              "root_cached_root_after": host.label(host.m.u32(root + 0x0C)) if root else None},
             root_symbol=root_sym)




# -- consumers of Random::getNormal whose continuation keeps the x87 value ---------------------------
#
# Inputs are chosen with two models of the arithmetic after the normal sample: the extended one
# (every operation rounded to a 64-bit significand, the stores to binary32) and a narrowing one
# (the sample and every intermediate rounded to binary32). The models only pick inputs where the
# two disagree (plus control cases where they agree); the recorded results are the retail image's.

from fractions import Fraction as _F
import math as _math


def _round_bits(x, bits):
    if x == 0:
        return _F(0)
    sign = -1 if x < 0 else 1
    x = abs(x)
    e = _math.floor(_math.log2(x.numerator) - _math.log2(x.denominator))
    while _F(2) ** e > x:
        e -= 1
    while _F(2) ** (e + 1) <= x:
        e += 1
    scale = _F(2) ** (bits - 1 - e)
    q = x * scale
    n = q.numerator // q.denominator
    rem = q - n
    if rem > _F(1, 2) or (rem == _F(1, 2) and n % 2):
        n += 1
    return sign * _F(n) / scale


def ext(x):
    return _round_bits(x, 64)


def f32r(x):
    return _round_bits(x, 24)


def f32(v):
    return struct.unpack("<f", struct.pack("<f", v))[0]


def ext80_value(raw):
    mant = int.from_bytes(raw[:8], "little")
    se = int.from_bytes(raw[8:10], "little")
    e = se & 0x7FFF
    if e == 0x7FFF or mant == 0:
        return None
    v = _F(mant) * _F(2) ** (e - 16383 - 63)
    return -v if se & 0x8000 else v


def normal_ext(host, seed, flag_addr=0x08987784, cache_addr=0x08AACDEC):
    """getNormal's extended result for a fresh state (flag clear); None when not finite."""
    host.reset()
    obj = host.m.alloc(8, struct.pack("<II", seed, 0))
    host.m.write(flag_addr, b"\x00")
    host.m.put_u32(cache_addr, 0)
    r = host.call2("_ZN4dice3hfe6Random9getNormalEv", [obj])
    return ext80_value(r.st0)


FIRE_VALUES = [0.7, 0.56666666, 0.099999994, 1.0 / 30, 0.1, 2.0 / 3, 0.25]
FIRE_VARS = [5e-9, 1e-8, 3e-8, 1e-7, 2e-9, 4e-9]
SEEDS = [1, 2, 3, 12345, 0x5EED, 0x7FFFFFFE, 0x3C6EF372, 0x1F2E3D4C, 0x6A09E667, 0x0BADF00D, 0x41C64E6D, 16807]


def fire_models(n, value, var):
    v, w = _F(f32(value)), _F(f32(var))
    e = ext(ext(n * w) + v)
    e = max(e, _F(0))
    ticks_ext = _math.floor(ext(e * 30))
    m = f32r(f32r(f32r(n) * w) + v)
    m = max(m, _F(0))
    ticks_narrow = _math.floor(f32r(m * 30))
    return ticks_ext, ticks_narrow


def run_fire_delay(host, writer):
    suite = "arith.fireStartDelay"
    sym = "_ZN4dice3hfe5world8FireComp24getFireStartDelayInTicksEv"
    cases = []
    # Constant distribution (type 0): the extended value*30 truncates differently from a binary32 product.
    for value in (0.7, 0.56666666, 0.8999999761581421, 0.1, 0.25):
        cases.append(("constant/%08x" % struct.unpack("<I", struct.pack("<f", value))[0], 1, 0, value, 0.0))
    for seed in SEEDS:
        n = normal_ext(host, seed)
        if n is None:
            continue
        chosen = None
        for value in FIRE_VALUES:
            for var in FIRE_VARS:
                a, b = fire_models(n, value, var)
                if a != b:
                    chosen = (value, var)
                    break
            if chosen:
                break
        if chosen:
            cases.append(("gauss-width/%08x" % seed, seed, 3, chosen[0], chosen[1]))
        cases.append(("gauss-control/%08x" % seed, seed, 3, 0.5, 0.25))
    for name, seed, dist, value, var in cases:
        host.reset()
        host.m.write(0x08987784, b"\x00")
        state_word = (seed - 0xCFB) & 0x7FFFFFFF or 0x7FFFFFFF
        owner = host.m.alloc(0x200)
        host.m.put_u32(owner + 0x1C4, state_word)
        tmpl = host.m.alloc(0x40)
        host.m.write(tmpl + 0x08, struct.pack("<Iff", dist, value, var))
        host.m.write(tmpl + 0x14, b"\x00")
        this = host.m.alloc(0x100)
        host.m.put_u32(this + 0x0C, owner)
        host.m.put_u32(this + 0x8C, tmpl)
        r = host.call2(sym, [this])
        case(writer, host, suite, name, sym,
             {"owner_0x1c4": "%08x" % state_word, "distribution": dist, "value": fb(value), "variation": fb(var), "relative": 0},
             {"ticks": r.eax - (1 << 32) if r.eax & 0x80000000 else r.eax, "state_after": "%08x" % host.m.u32(this + 0x88),
              "log": host.logs},
             model="log is an FLDLN2/FYL2X model rounded to binary64; the template fields are plain memory")


GRAV_VALUES = [1.0, 3.0, 0.5, 100.0, 10.0, 0.3, 1000.0]
GRAV_VARS = [1.0, 0.3, 3.0, 0.1, 1e-3, 7.0]


def grav_models(n, value, var):
    v, w = _F(f32(value)), _F(f32(var))
    return f32r(ext(ext(n * w) + v)), f32r(f32r(f32r(n) * w) + v)


def run_gravity(host, writer):
    suite = "arith.gravityModifier"
    sym = "_ZN4dice3hfe5world16ParticleTemplate18setGravityModifierENS0_12ContRandDistEffb"
    rand = 0x08ABBCB0
    cases = []
    for seed in SEEDS:
        n = normal_ext(host, seed)
        if n is None:
            continue
        chosen = None
        for value in GRAV_VALUES:
            for var in GRAV_VARS:
                a, b = grav_models(n, value, var)
                if a != b:
                    chosen = (value, var)
                    break
            if chosen:
                break
        if chosen:
            cases.append(("gauss-width/%08x" % seed, seed, 3, chosen[0], chosen[1]))
        cases.append(("gauss-control/%08x" % seed, seed, 3, 0.0, 1.0))
    cases.append(("constant/1.5", 1, 0, 1.5, 0.25))
    for name, seed, dist, value, var in cases:
        host.reset()
        host.m.write(0x08987784, b"\x00")
        host.m.put_u32(rand, seed)
        this = host.m.alloc(0x500)
        r = host.call2(sym, [this, dist, struct.unpack("<I", struct.pack("<f", value))[0],
                             struct.unpack("<I", struct.pack("<f", var))[0], 0])
        case(writer, host, suite, name, sym,
             {"rand_state": "%08x" % seed, "distribution": dist, "value": fb(value), "variation": fb(var), "relative": 0},
             {"sampled_0x98": "%08x" % host.m.u32(this + 0x98),
              "field_0xf0": ["%08x" % host.m.u32(this + 0xF0 + 4 * i) for i in range(3)],
              "relative_byte_0xfc": host.m.read(this + 0xFC, 1)[0],
              "rand_state_after": "%08x" % host.m.u32(rand), "log": host.logs},
             model="log is an FLDLN2/FYL2X model rounded to binary64; the template is plain memory")


def run(machine, writer):
    host = HostArith(machine.image)
    host.reset()
    run_random_normal(host, writer)
    run_effect_speed(host, writer)
    run_fire_delay(host, writer)
    run_gravity(host, writer)
    import suite_server_arith2
    suite_server_arith2.run(host, writer)
    import suite_server_arith3
    suite_server_arith3.run(host, writer)
    import suite_server_arith4
    suite_server_arith4.run(host, writer)
    import suite_server_arith5
    suite_server_arith5.run(host, writer)
    import suite_server_arith6
    suite_server_arith6.run(host, writer)
    import suite_server_arith7
    suite_server_arith7.run(host, writer)
    import suite_server_arith8
    suite_server_arith8.run(host, writer)
