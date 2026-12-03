"""Exact models and case lists for suite_server_arith7 (no emulator needed).

Rotational integration of the dedicated server's physics nodes. Each model follows the ELF's instruction
order and keeps x87 extended intermediates (64-bit significand) where the ELF keeps them in registers;
binary32 where it stores. `python3 arith7_models.py RECORDS.jsonl` reproduces every arith7 record with the
retail model and prints, per suite, how many records each plausible wrong variant would get wrong.

- arith.rotationalPhysics: PhysicsNode::updateRotationalPhysics (ELF 0x0835FFA0), whole function with a fake
  node: +0x0C enabled 1, +0x215 platform 0, +0x94 rotational speed, +0xA0 rotational acceleration, +0xAC
  local angular speed, +0xD0 rotational friction, +0x110 inertia modifier, +0x5C under-water depth 0; vtable
  +0x15C (getInverseInertia) answers a pointer to the inverse inertia, +0x3C (getAbsoluteTransformation) a
  pointer to the node's matrix, +0x74 (addRotationalSpeed) records its vector and adds it to +0x94 lane by
  lane at binary32, +0x40 (setAbsoluteTransformation) is recorded. Globals 0x08ABA4C0 -> inertia scale,
  0x08ABA490 -> rotational damping. setRotateAboutLine (0x083B6C30) and Mat4::rotMult (0x083B75D0) run from
  the image.
- arith.pointPositional: PointPhysicsNode::updatePositionalPhysics (ELF 0x08362990), whole function with a fake
  node: +0x0C enabled 1, +0x10 object fake, +0x20 speed, +0x2C acceleration, +0x38 local linear speed, +0x44
  integration velocity (0xA5 filler); node vtable +0x70 (addPositionalSpeed) records its vector and adds it to
  +0x20 lane by lane at binary32; the object's +0x6C answers a pointer to the position, its +0x70
  (setAbsolutePosition) records its vector.
- arith.rotationTransform: the same cases; the outputs are what reaches and leaves the two matrix callees:
  setRotateAboutLine's angle and axis, rotMult's two input matrices and the node's matrix afterwards. The
  rotation matrix comes from the image's setRotateZDeg, whose sinf/cosf the emulator answers with FSIN/FCOS
  (the record is flagged transcendental); rotMult itself is plain x87 arithmetic.
"""
import json
import random
import sys
from fractions import Fraction as F

from arith4_models import bitsf, ext, f32r, f32_of, sqrt_round

EPS = F(bitsf(0x34000000))           # 1.1920929e-07f (ELF 0x08888D4C)
MILLIONTH = F(bitsf(0x358637BD))     # 9.99999997e-07f (ELF 0x088C2CEC)
ROT_MIN = F(bitsf(0x358637BE))       # 1.00000011e-06f (ELF 0x088CDE14)
DEG = F(bitsf(0x42652EE0))           # 57.2957764f (ELF 0x08896068)
FLT_MAX = F(bitsf(0x7F7FFFFF))


def v(b):
    return F(bitsf(b))


def h(x):
    return "%08x" % f32_of(x)


def _vec(c, k):
    return [v(int(c[k + "_" + a], 16)) for a in "xyz"]


def rp_model(c, variant="retail"):
    """-> dict of outputs for arith.rotationalPhysics (and the angle/axis of arith.rotationTransform)."""
    X = (lambda x: f32r(x)) if variant == "float" else ext
    acc, fr, mod, loc, sp, inv = (_vec(c, k) for k in ("acc", "fric", "inertia", "local", "speed", "inv"))
    rows = [[v(int(c["m%d" % (4 * r + k)], 16)) for k in range(3)] for r in range(3)]
    dt, iscale, damp = (v(int(c[k], 16)) for k in ("dt", "iscale", "damping"))
    calls = [["node", "0x15c"], ["node", "0x3c"]]
    # 0x0835FFDD..0x08360044: |a|^2 (y, x, z order) at extended width; strict > 1e6; 1000 / root kept live.
    a2 = X(X(X(acc[1] * acc[1]) + X(acc[0] * acc[0])) + X(acc[2] * acc[2]))
    if a2 > 1000000 or (variant == "ge_clamp" and a2 >= 1000000):
        s = X(F(1000) / sqrt_round(a2, X))
        acc = [f32r(X(a * s)) for a in acc]
    f2 = X(X(X(fr[0] * fr[0]) + X(fr[1] * fr[1])) + X(fr[2] * fr[2]))
    if f2 > 40000:
        fr = [F(0)] * 3
    mod = [f32r(X(m * iscale)) for m in mod]

    def project(x, y, z, axis, stored):
        r = rows[axis]
        length = X(X(X(r[1] * r[1]) + X(r[0] * r[0])) + X(r[2] * r[2]))
        tested = f32r(abs(length)) if stored else abs(length)
        if not EPS < tested:
            return [F(0)] * 3
        sc = X(X(X(y * r[1]) + X(x * r[0])) + X(z * r[2])) / length
        sc = X(sc)
        if variant == "stored_scale":
            sc = f32r(sc)
        return [f32r(X(q * sc)) for q in r]

    def accumulate(delta, p, scale, axis):
        lanes = [X(p[0] * scale), X(p[1] * scale), X(scale * p[2])]
        if axis == 2:
            return [f32r(q) for q in lanes]
        if variant == "stored_lane":
            lanes = [f32r(q) for q in lanes]
        return [f32r(X(lanes[i] + delta[i])) for i in range(3)]

    delta = None
    for axis in (2, 1, 0):
        stored = axis == 2 or variant == "stored_tests"
        p = project(loc[0], loc[1], loc[2], axis, stored)
        delta = accumulate(delta, p, X(inv[axis] / mod[axis]), axis)
    calls.append(["node", "0x74"] + [h(q) for q in delta])
    sp = [f32r(sp[i] + delta[i]) for i in range(3)]
    acc2, fr2 = list(acc), list(fr)
    fx, fy, fz = X(acc[0] + fr[0]), X(fr[1] + acc[1]), X(fr[2] + acc[2])
    if variant == "stored_force":
        fx, fy, fz = f32r(fx), f32r(fy), f32r(fz)
    delta = None
    for axis in (2, 1, 0):
        stored = not (variant == "live_tests2" and axis != 2)
        p = project(fx, fy, fz, axis, stored)
        delta = accumulate(delta, p, X(X(dt * inv[axis]) / mod[axis]), axis)
    u = X(F(1) / iscale)
    if variant == "stored_unscale":
        u = f32r(u)
    mod = [f32r(X(m * u)) for m in mod]
    prev = list(sp)
    calls.append(["node", "0x74"] + [h(q) for q in delta])
    sp = [f32r(sp[i] + delta[i]) for i in range(3)]
    live = [X(q * damp) for q in sp]
    sp = [f32r(q) for q in live]
    if variant == "stored_damped":
        live = list(sp)
    aiv = [f32r(X(X(live[0] + prev[0]) * F(1, 2))), f32r(X(X(live[1] + prev[1]) * F(1, 2))),
           f32r(X(F(1, 2) * X(prev[2] + live[2])))]
    aiv = [F(0) if MILLIONTH > abs(q) else q for q in aiv]
    sq = X(X(X(aiv[1] * aiv[1]) + X(aiv[0] * aiv[0])) + X(aiv[2] * aiv[2]))
    rot = None
    if sq > ROT_MIN:
        root = sqrt_round(sq, X)
        ir = X(F(1) / root)
        axis = [f32r(X(aiv[0] * ir)), f32r(X(aiv[1] * ir)), f32r(X(ir * aiv[2]))]
        calls.append(["node", "0x3c"])
        deg = f32r(X(X(f32r(root) * dt) * DEG))
        if abs(deg) > EPS:
            rot = [h(deg)] + [h(q) for q in axis]
        calls.append(["node", "0x40"])
    return {"speed": [h(q) for q in sp], "integration": [h(q) for q in aiv], "inertia": [h(q) for q in mod],
            "calls": calls, "acc_at_add2": [h(q) for q in acc2], "fric_at_add2": [h(q) for q in fr2],
            "rotation_args": rot}


RP_VARIANTS = ["float", "ge_clamp", "stored_tests", "live_tests2", "stored_scale", "stored_lane", "stored_force",
               "stored_unscale", "stored_damped"]
RP_KEYS = ("speed", "integration", "inertia", "calls", "acc_at_add2", "fric_at_add2")


def _r(rng, lo, hi):
    return f32r(F(rng.uniform(lo, hi)))


def _unit(rng):
    while True:
        d = [rng.uniform(-1, 1) for _ in range(3)]
        n = sum(q * q for q in d) ** 0.5
        if n > 0.2:
            return [q / n for q in d]


def _boundary_row(rng):
    """A row whose squared length lies at FLT_EPSILON within a few binary32 steps: the live and the
    stored length test differ for some of them."""
    y, z = (f32r(F(rng.uniform(-3e-6, 3e-6))) for _ in range(2))
    x = f32r(F((float(EPS) - float(y * y) - float(z * z)) ** 0.5))
    x = F(bitsf(f32_of(x) + rng.randrange(-2, 3)))
    if rng.random() < 0.5:
        x = -x
    row = [x, y, z]
    k = rng.randrange(3)
    return row[k:] + row[:k]


def rp_cases():
    rng = random.Random(0x0835FFA0)
    cases = []
    one = F(1)

    def add(cid, acc, fr, mod, loc, sp, inv, rows, dt, iscale=one, damp=F(bitsf(0x3F7AE148))):
        c = {"id": cid}
        for k, vec in (("acc", acc), ("fric", fr), ("inertia", mod), ("local", loc), ("speed", sp), ("inv", inv)):
            for a, q in zip("xyz", vec):
                c[k + "_" + a] = h(q)
        for r in range(3):
            for k in range(3):
                c["m%d" % (4 * r + k)] = h(rows[r][k])
        c["dt"], c["iscale"], c["damping"] = h(dt), h(iscale), h(damp)
        cases.append(c)
        return c
    dt30 = f32r(F(1, 30))
    ident = [[one, F(0), F(0)], [F(0), one, F(0)], [F(0), F(0), one]]
    add("identity-basis", [F(3), F(-2), F(1, 2)], [F(1, 4), F(1, 8), F(-1, 16)], [one, one, one], [F(1, 2), F(-1), F(2)],
        [F(1), F(2), F(-3)], [F(1, 2), F(1, 3), F(1, 4)], ident, dt30)
    add("acc-exactly-1000", [F(600), F(800), F(0)], [F(1)] * 3, [one] * 3, [F(1)] * 3, [F(1)] * 3, [F(1, 2)] * 3,
        ident, dt30)
    add("acc-above-1000", [F(600), F(800), F(1, 4)], [F(1)] * 3, [one] * 3, [F(1)] * 3, [F(1)] * 3, [F(1, 2)] * 3, ident,
        dt30)
    add("friction-above-200", [F(1)] * 3, [F(120), F(160), F(1, 64)], [one] * 3, [F(1)] * 3, [F(1)] * 3, [F(1, 2)] * 3,
        ident, dt30)
    add("friction-exactly-200", [F(1)] * 3, [F(120), F(160), F(0)], [one] * 3, [F(1)] * 3, [F(1)] * 3, [F(1, 2)] * 3,
        ident, dt30)
    add("no-rotation", [F(1, 2 ** 30)] * 3, [F(1, 2 ** 31)] * 3, [one] * 3, [F(1, 2 ** 28)] * 3, [F(1, 2 ** 24)] * 3,
        [F(1, 2)] * 3, ident, dt30)
    need = dict((k, 0) for k in RP_VARIANTS if k != "ge_clamp")    # ge_clamp: the fixed case above
    n = 0
    while n < 2500 and (min(need.values()) < 4 or len(cases) < 40):
        n += 1
        kind = rng.randrange(6)
        big = rng.choice([1, 1, 10, 100])
        acc = [_r(rng, -8, 8) * big for _ in range(3)]
        if kind == 0:
            d = _unit(rng)
            t = 1000 * (1 + rng.choice([-1, 1]) * rng.random() * 2 ** -rng.randrange(18, 26))
            acc = [f32r(F(q * t)) for q in d]
        fr = [_r(rng, -40, 40) for _ in range(3)]
        mod = [_r(rng, 0.5, 2.5) for _ in range(3)]
        loc = [_r(rng, -6, 6) for _ in range(3)]
        sp = [_r(rng, -6, 6) for _ in range(3)]
        inv = [_r(rng, 0.1, 3) for _ in range(3)]
        a, b = _unit(rng), _unit(rng)
        cx = [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
        s = rng.choice([1.0, rng.uniform(0.3, 2)])
        rows = [[f32r(F(q * s)) for q in a], [f32r(F(q)) for q in b], [f32r(F(q)) for q in cx]]
        if kind in (1, 2):
            rows[rng.randrange(3)] = _boundary_row(rng)
            if kind == 2:
                rows[rng.randrange(3)] = _boundary_row(rng)
        dt = rng.choice([dt30, f32r(F(1, 60)), _r(rng, 0.001, 0.1)])
        iscale = rng.choice([one, _r(rng, 0.2, 3)])
        damp = rng.choice([F(bitsf(0x3F7AE148)), one, _r(rng, 0.9, 1)])
        c = {"id": "x"}
        for k, vec in (("acc", acc), ("fric", fr), ("inertia", mod), ("local", loc), ("speed", sp), ("inv", inv)):
            for ax, q in zip("xyz", vec):
                c[k + "_" + ax] = h(q)
        for r in range(3):
            for k in range(3):
                c["m%d" % (4 * r + k)] = h(rows[r][k])
        c["dt"], c["iscale"], c["damping"] = h(dt), h(iscale), h(damp)
        ref = rp_model(c)
        hit = [k for k in RP_VARIANTS if any(rp_model(c, k)[q] != ref[q] for q in RP_KEYS)]
        if any(need.get(k, 9) < 4 for k in hit) or (len(cases) < 40 and hit):
            for k in hit:
                need[k] = need.get(k, 0) + 1
            c["id"] = "search-%03d-%s" % (len(cases), "+".join(hit))
            cases.append(c)
    return cases


def pt_model(c, variant="retail"):
    """-> dict of outputs for arith.pointPositional."""
    X = (lambda x: f32r(x)) if variant == "float" else ext
    acc, ll, sp, pos = (_vec(c, k) for k in ("acc", "local", "speed", "pos"))
    dt = v(int(c["dt"], 16))
    calls = [["node", "0x70"] + [h(q) for q in ll]]
    sp = [f32r(sp[i] + ll[i]) for i in range(3)]
    old = list(sp)
    dv = [f32r(dt * q) for q in acc]                 # 0x083629C8..0x08362A05: each product stored
    calls.append(["node", "0x70"] + [h(q) for q in dv])
    sp = [f32r(sp[i] + dv[i]) for i in range(3)]
    if variant == "stored_sum":
        sums = [f32r(sp[i] + old[i]) for i in range(3)]
        if any(abs(q) > FLT_MAX for q in sums):          # the binary32 sum overflows
            return {"speed": [h(q) for q in sp], "integration": ["inf"], "calls": calls}
        liv = [f32r(X(sums[0] * F(1, 2))), f32r(X(sums[1] * F(1, 2))), f32r(X(F(1, 2) * sums[2]))]
    else:
        liv = [f32r(X(X(sp[0] + old[0]) * F(1, 2))), f32r(X(X(sp[1] + old[1]) * F(1, 2))),
               f32r(X(F(1, 2) * X(sp[2] + old[2])))]
    liv = [F(0) if MILLIONTH > abs(q) else q for q in liv]
    calls.append(["object", "0x6c"])
    if variant == "stored_step":
        nxt = [f32r(X(pos[i] + f32r(dt * liv[i]))) for i in range(3)]
    else:
        nxt = [f32r(X(pos[i] + X(dt * liv[i]))) for i in range(3)]
    calls.append(["object", "0x70"] + [h(q) for q in nxt])
    return {"speed": [h(q) for q in sp], "integration": [h(q) for q in liv], "calls": calls}


PT_VARIANTS = ["float", "stored_sum", "stored_step"]
PT_KEYS = ("speed", "integration", "calls")


def pt_cases():
    rng = random.Random(0x08362990)
    cases = []

    def make(acc, ll, sp, pos, dt):
        c = {"id": "x"}
        for k, vec in (("acc", acc), ("local", ll), ("speed", sp), ("pos", pos)):
            for a, q in zip("xyz", vec):
                c[k + "_" + a] = h(q)
        c["dt"] = h(dt)
        return c
    dt30 = f32r(F(1, 30))
    m = MILLIONTH
    for cid, args in (("rest", ([F(1, 8)] * 3, [F(1, 16)] * 3, [F(1), F(2), F(3)], [F(10), F(20), F(30)], dt30)),
                      ("gravity", ([F(1, 64), F(-981, 100), F(1, 32)], [F(1, 4)] * 3, [F(5), F(-3), F(2)],
                                   [F(100), F(50), F(-20)], dt30)),
                      ("snap-integration", ([F(1, 2 ** 30)] * 3, [F(1, 2 ** 31)] * 3, [m / 4, -m / 4, m / 8],
                                            [F(7), F(8), F(9)], dt30))):
        c = make(*args)
        c["id"] = cid
        cases.append(c)
    need = dict((k, 0) for k in PT_VARIANTS)
    n = 0
    while n < 1500 and (min(need.values()) < 4 or len(cases) < 30):
        n += 1
        kind = rng.randrange(6)
        acc = [_r(rng, -30, 30) for _ in range(3)]
        ll = [_r(rng, -2, 2) for _ in range(3)]
        sp = [_r(rng, -60, 60) for _ in range(3)]
        pos = [_r(rng, -2048, 2048) for _ in range(3)]
        if kind == 1:
            pos = [_r(rng, -2 ** 20, 2 ** 20) for _ in range(3)]
        if kind == 2:
            # half-sums near the snap threshold and below binary32 normal range
            sp = [f32r(F(rng.choice([-1, 1]) * rng.uniform(0.5, 4)) * m) for _ in range(3)]
            acc = [f32r(F(rng.choice([-1, 1]) * rng.uniform(1, 64)) * F(1, 2 ** 40)) for _ in range(3)]
            ll = [f32r(F(rng.choice([-1, 1]) * rng.uniform(1, 64)) * F(1, 2 ** 42)) for _ in range(3)]
        if kind == 3:
            sp = [f32r(F(rng.choice([-1, 1]) * rng.uniform(1, 8)) * F(1, 2 ** 127)) for _ in range(3)]
            acc = [f32r(F(rng.choice([-1, 1]) * rng.uniform(1, 8)) * F(1, 2 ** 128)) for _ in range(3)]
            ll = [f32r(F(rng.choice([-1, 1]) * rng.uniform(1, 8)) * F(1, 2 ** 129)) for _ in range(3)]
        dt = rng.choice([dt30, f32r(F(1, 60)), _r(rng, 0.001, 0.1)])
        if kind == 4:
            # the stored displacement lands on a tie of the position's grid; the exact one does not
            acc, ll = [F(0)] * 3, [F(0)] * 3
            sp, pos = [], []
            for _ in range(3):
                while True:
                    unit = F(2) ** rng.randrange(-12, 4)
                    p0 = f32r(F(rng.randrange(2 ** 23, 2 ** 24)) * unit) * rng.choice([-1, 1])
                    q = F(2 * rng.randrange(1, 2 ** 18) + 1) * unit / 2 * rng.choice([-1, 1])
                    lv = f32r(q / dt)
                    if lv != 0 and f32r(dt * lv) == q and dt * lv != q and abs(lv) > 2 * MILLIONTH:
                        break
                sp.append(lv)
                pos.append(p0)
        if kind == 5:
            sp = [f32r(F(rng.uniform(1.5, 1.99)) * F(2) ** 127) * rng.choice([-1, 1]) for _ in range(3)]
            acc = [_r(rng, -1, 1) for _ in range(3)]
            ll = [_r(rng, -1, 1) for _ in range(3)]
        c = make(acc, ll, sp, pos, dt)
        ref = pt_model(c)
        hit = [k for k in PT_VARIANTS if any(pt_model(c, k)[q] != ref[q] for q in PT_KEYS)]
        if any(need[k] < 4 for k in hit) or (len(cases) < 30 and hit):
            for k in hit:
                need[k] += 1
            c["id"] = "search-%03d-%s" % (len(cases), "+".join(hit))
            cases.append(c)
    return cases


# Records each suite must hold (the generators' case counts; rotationTransform comes from the rotational cases). A
# missing, short or duplicated suite fails the verification; with --cases the record ids must also equal the
# generators' ids in order (slow: the rotational search reruns).
EXPECTED = {"arith.rotationalPhysics": 44, "arith.pointPositional": 30, "arith.rotationTransform": 44}


def verify(path, check_ids=False):
    from arith6_models import coverage
    recs = [json.loads(l) for l in open(path) if l.strip()]
    by = {}
    for r in recs:
        if r.get("suite") in EXPECTED:
            by.setdefault(r["suite"], []).append(r)
    generated = None
    if check_ids:
        rp = [c["id"] for c in rp_cases()]
        generated = {"arith.rotationalPhysics": rp, "arith.rotationTransform": rp,
                     "arith.pointPositional": [c["id"] for c in pt_cases()]}
    ok = coverage(by, EXPECTED, generated)
    rows = [r for r in recs if r.get("suite") == "arith.rotationalPhysics"]
    bad = 0
    wrong = dict((k, 0) for k in RP_VARIANTS)
    for r in rows:
        got = rp_model(dict(r["in"], id=r["id"]))
        if any(got[k] != r["out"][k] for k in RP_KEYS):
            bad += 1
            print("MODEL MISMATCH arith.rotationalPhysics", r["id"])
            for k in RP_KEYS:
                if got[k] != r["out"][k]:
                    print("  ", k, "model", got[k], "retail", r["out"][k])
        for k in RP_VARIANTS:
            g2 = rp_model(dict(r["in"], id=r["id"]), k)
            if any(g2[q] != r["out"][q] for q in RP_KEYS):
                wrong[k] += 1
    print("arith.rotationalPhysics: %d records, retail model reproduces %d; wrong variants: %s"
          % (len(rows), len(rows) - bad, ", ".join("%s %d" % kv for kv in sorted(wrong.items()))))
    ok = ok and bad == 0
    rows = [r for r in recs if r.get("suite") == "arith.pointPositional"]
    bad = 0
    wrong = dict((k, 0) for k in PT_VARIANTS)
    for r in rows:
        got = pt_model(dict(r["in"], id=r["id"]))
        if any(got[k] != r["out"][k] for k in PT_KEYS):
            bad += 1
            print("MODEL MISMATCH arith.pointPositional", r["id"])
            for k in PT_KEYS:
                if got[k] != r["out"][k]:
                    print("  ", k, "model", got[k], "retail", r["out"][k])
        for k in PT_VARIANTS:
            g2 = pt_model(dict(r["in"], id=r["id"]), k)
            if any(g2[q] != r["out"][q] for q in PT_KEYS):
                wrong[k] += 1
    print("arith.pointPositional: %d records, retail model reproduces %d; wrong variants: %s"
          % (len(rows), len(rows) - bad, ", ".join("%s %d" % kv for kv in sorted(wrong.items()))))
    ok = ok and bad == 0
    tr = [r for r in recs if r.get("suite") == "arith.rotationTransform"]
    tbad = 0
    for r in tr:
        got = rp_model(dict(r["in"], id=r["id"]))["rotation_args"]
        want = r["out"]["rotation_args"]
        if got != want:
            tbad += 1
            print("MODEL MISMATCH arith.rotationTransform angle/axis", r["id"], got, want)
    print("arith.rotationTransform: %d records, angle and axis reproduced in %d" % (len(tr), len(tr) - tbad))
    return ok and tbad == 0


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if a != "--cases"]
    if args:
        sys.exit(0 if verify(args[0], "--cases" in sys.argv[1:]) else 1)
    cs = rp_cases()
    print(len(cs), "rotationalPhysics cases")
