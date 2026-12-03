"""Exact models and case lists for suite_server_arith5 (no emulator needed).

Recorded from the retail ELF before the tree's implementation of each function was read. Each model
follows the ELF's instruction order; each has plausible wrong variants. `python3 arith5_models.py
RECORDS.jsonl` reproduces every arith5 record with the retail model and prints, per suite, how many
records each variant would get wrong.

- arith.detonationUpdate: DefaultDetonationComp::updateComponent (ELF 0x0828DEF0), whole function with fake
  objects (debug flag 0, proximity radius template +0x54 = 0 so the proximity search is never entered).
- arith.checkHeight: SpawnObjectFireComp::checkHeight (ELF 0x0826DF10), whole function with fake objects
  (getPlayerByForce answered by a stub; heightmap +0x6C and +0x98; collision manager +0x68).
"""
import json
import math
import struct
import sys
from fractions import Fraction as F

from arith4_models import M, fbits, bitsf, ext, f32r, f32_of, sqrt_round


def isnan_b(b):
    return (b & 0x7F800000) == 0x7F800000 and (b & 0x007FFFFF) != 0


def val(b):
    """bits -> Fraction (finite) or float (inf / nan); -0 as float -0.0."""
    x = bitsf(b)
    if not math.isfinite(x) or (x == 0 and (b & 0x80000000)):
        return x
    return F(x)


def is_special(v):
    return isinstance(v, float)


def fl(v):
    return float(v)


def xsub(a, b):
    """extended a - b of two binary32 values (exact for finite operands within 2^40 of each other is not
    assumed: rounded to 64 bits); returns Fraction or float special."""
    if is_special(a) or is_special(b):
        r = fl(a) - fl(b)
        if r == 0 and not (math.isnan(r)):
            if fl(a) == 0 and fl(b) == 0 and math.copysign(1, fl(a)) < 0 and math.copysign(1, fl(b)) > 0:
                return -0.0
            return F(0) if not (math.copysign(1, r) < 0) else -0.0
        return r if not math.isfinite(r) else ext(F(r)) if r != 0 else F(0)
    return ext(a - b)


def xmul(a, b):
    if is_special(a) or is_special(b):
        r = fl(a) * fl(b)
        return r if not math.isfinite(r) or r == 0 else F(r)
    return ext(a * b)


def xadd(a, b):
    if is_special(a) or is_special(b):
        r = fl(a) + fl(b)
        return r if not math.isfinite(r) or r == 0 else F(r)
    return ext(a + b)


def to_f32bits(v):
    if is_special(v):
        if math.isnan(v):
            # an input NaN propagates with its sign (quiet); invalid operations give the negative real indefinite
            # (Python's host doubles follow the same rule on x86)
            return 0xFFC00000 if math.copysign(1.0, v) < 0 else 0x7FC00000
        if v == 0:
            return 0x80000000 if math.copysign(1, v) < 0 else 0
        return 0x7F800000 if v > 0 else 0xFF800000
    return f32_of(v)


def gt(a, b):
    """ordered a > b"""
    if (is_special(a) and math.isnan(a)) or (is_special(b) and math.isnan(b)):
        return False
    return fl(a) > fl(b) if (is_special(a) or is_special(b)) else a > b


def ge(a, b):
    if (is_special(a) and math.isnan(a)) or (is_special(b) and math.isnan(b)):
        return False
    return fl(a) >= fl(b) if (is_special(a) or is_special(b)) else a >= b


def isnanv(v):
    return is_special(v) and math.isnan(v)


def f32sub_bits(ab, bb):
    """binary32 store of the extended difference (a - b)."""
    if isnan_b(ab):
        return ab | 0x00400000
    if isnan_b(bb):
        return bb | 0x00400000
    return to_f32bits(xsub(val(ab), val(bb)))


# == DefaultDetonationComp::updateComponent (0x0828DEF0) ===========================================
DET_KEYS = ["poll_0x24", "seconds", "timer_0x28", "timer_0x30", "interval", "distance_tmpl_0x58",
            "owner1_x", "owner1_y", "owner1_z", "owner2_x", "owner2_y", "owner2_z", "target_x", "target_y", "target_z"]


def _dist(o, t, variant):
    d = [xsub(t[i], o[i]) for i in range(3)]
    if variant == "diff-stored":
        d = [val(to_f32bits(x)) for x in d]
    if variant == "float-distance":
        if any(is_special(x) for x in d):
            s = sum(fl(x) * fl(x) for x in d)
            return s if not math.isfinite(s) else F(s)
        sq = [f32r(x * x) for x in d]
        s = f32r(f32r(sq[0] + sq[1]) + sq[2])
        return sqrt_round(s, f32r)
    sq = [xmul(x, x) for x in d]
    s = xadd(xadd(sq[0], sq[1]), sq[2])
    if is_special(s):
        if math.isnan(s):
            return s
        return s if s > 0 else F(0)       # +inf -> fsqrt +inf
    r = sqrt_round(s, ext)
    if variant == "dist-stored":
        r = f32r(r)
    return r


def detonation_model(c, variant="retail"):
    g = lambda k: int(c[k], 16)
    out = {}
    A, B, P = g("timer_0x28"), g("timer_0x30"), g("poll_0x24")
    dt = g("seconds")
    zero = F(0)
    # +0x28, +0x30: decremented (binary32 store) only when > 0 (ordered)
    A2 = f32sub_bits(A, dt) if gt(val(A), zero) else A
    B2 = f32sub_bits(B, dt) if gt(val(B), zero) else B
    out["timer_0x28"] = "%08x" % A2
    out["timer_0x30"] = "%08x" % B2
    p = xsub(val(P), val(dt)) if not (isnan_b(P) or isnan_b(dt)) else float("nan")
    out["poll_0x24"] = "%08x" % f32sub_bits(P, dt)
    calls = []
    out["calls"] = calls
    if variant == "poll-nan-continues":
        go = not ge(p, zero)
    else:
        go = gt(zero, p)          # FUCOMI 0 vs (c - dt); JBE returns (>= or unordered)
    if not go:
        return out
    out["poll_0x24"] = c["interval"]
    D = val(g("distance_tmpl_0x58"))
    target = c.get("target", 1) == 1
    Bt = val(B if variant == "timer-before-decrement" else B2)
    if gt(D, zero) and target and ge(zero, Bt):
        o1 = [val(g("owner1_" + k)) for k in "xyz"]
        t = [val(g("target_" + k)) for k in "xyz"]
        calls.append(["owner", "0x6c"])
        calls.append(["target", "0x6c"])
        dist = _dist(o1, t, variant)
        hit = (ge(D, dist) if variant == "nonstrict" else gt(D, dist))
        if hit:
            calls.append(["owner", "0x6c"])
            calls.append(["owner", "0xd0"])
            pos = [c["owner1_" + k] for k in "xyz"] if variant == "first-position" else [c["owner2_" + k] for k in "xyz"]
            calls.append(["component", "0x48", "00000000", "%08x" % (c["material"] & M)] + pos +
                         ["00000000", "00000000", "00000000", "00000000", "00000000"])
            return out
    return out


DET_VARIANTS = ["first-position", "float-distance", "diff-stored", "dist-stored", "poll-nan-continues",
                "timer-before-decrement", "nonstrict"]


def detonation_cases():
    import random
    rnd_ = random.Random(0x0828DEF0)
    out = []
    FN = float("nan")

    def b(v):
        return "%08x" % (fbits(v) if isinstance(v, float) else v)

    def mk(cid, poll=0.0, dt=0.1, a=0.0, bb=0.0, interval=0.25, dist=0.0, o1=(0.0, 0.0, 0.0), o2=None,
           t=(0.0, 0.0, 0.0), material=7, target=1, mutate1=1, mutate2=1):
        o2 = o2 if o2 is not None else (o1[0] + 1.0, o1[1] - 2.0, o1[2] + 0.5)
        d = dict(id=cid, poll_0x24=b(poll), seconds=b(dt), timer_0x28=b(a), timer_0x30=b(bb), interval=b(interval),
                 distance_tmpl_0x58=b(dist), material=material, target=target, mutate1=mutate1, mutate2=mutate2)
        for k, v in zip("xyz", o1):
            d["owner1_" + k] = b(v)
        for k, v in zip("xyz", o2):
            d["owner2_" + k] = b(v)
        for k, v in zip("xyz", t):
            d["target_" + k] = b(v)
        out.append(d)
    # poll timer and the two other timers (no target test: distance 0)
    mk("poll-cross", poll=0.05, dt=0.1)
    mk("poll-equal", poll=0.1, dt=0.1)
    mk("poll-above", poll=0.2, dt=0.1)
    mk("poll-zero-zero", poll=0.0, dt=0.0)
    mk("poll-negzero", poll=-0.0, dt=0.0)
    mk("poll-tiny", poll=0.0, dt=bitsf(1))
    mk("poll-nan", poll=FN, dt=0.1)
    mk("poll-dt-nan", poll=0.3, dt=FN)
    mk("poll-inf-inf", poll=float("inf"), dt=float("inf"))
    mk("poll-neg-inf", poll=float("-inf"), dt=0.1)
    mk("poll-dt-negative", poll=-0.5, dt=-1.0)
    mk("poll-rounding", poll=1.0, dt=bitsf(0x3F800001))
    mk("timers-decrement", poll=0.05, dt=0.25, a=1.0, bb=1.0)
    mk("timers-zero", poll=0.05, dt=0.25, a=0.0, bb=-0.0)
    mk("timers-negative", poll=0.05, dt=0.25, a=-1.0, bb=-2.0)
    mk("timers-nan", poll=0.05, dt=0.25, a=FN, bb=FN)
    mk("timers-tiny", poll=0.05, dt=0.25, a=bitsf(1), bb=bitsf(0x00800000))
    mk("timers-on-poll-return", poll=1.0, dt=0.25, a=0.5, bb=0.75)
    mk("timers-rounding", poll=0.05, dt=bitsf(0x33800001), a=1.0, bb=3.0)
    # target test, which position reaches detonate, call order
    base = dict(poll=0.0, dt=0.1)
    mk("hit-basic", dist=10.0, o1=(1.0, 2.0, 3.0), o2=(4.0, -5.0, 6.5), t=(2.0, 2.0, 3.0), **base)
    mk("hit-second-position-same", dist=10.0, o1=(1.0, 2.0, 3.0), o2=(1.0, 2.0, 3.0), t=(2.0, 2.0, 3.0), **base)
    mk("miss-far", dist=1.0, o1=(1.0, 2.0, 3.0), o2=(4.0, -5.0, 6.5), t=(5.0, 2.0, 3.0), **base)
    mk("equal-distance", dist=5.0, o1=(0.0, 0.0, 0.0), o2=(9.0, 9.0, 9.0), t=(3.0, 4.0, 0.0), **base)
    mk("just-inside", dist=bitsf(0x40A00001), o1=(0.0, 0.0, 0.0), o2=(9.0, 9.0, 9.0), t=(3.0, 4.0, 0.0), **base)
    mk("timer30-positive-skips", dist=10.0, bb=0.5, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("timer30-decremented-below", dist=10.0, bb=0.05, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("timer30-exactly-dt", dist=10.0, bb=0.1, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("timer30-nan-skips", dist=10.0, bb=FN, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("timer30-negzero", dist=10.0, bb=-0.0, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("distance-nan-skips", dist=FN, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("distance-zero-skips", dist=0.0, o1=(1.0, 2.0, 3.0), t=(1.0, 2.0, 3.0), **base)
    mk("distance-negative-skips", dist=-1.0, o1=(1.0, 2.0, 3.0), t=(1.0, 2.0, 3.0), **base)
    mk("no-target", dist=10.0, target=0, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("target-block-empty", dist=10.0, target=2, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("target-nan", dist=10.0, o1=(1.0, 2.0, 3.0), t=(FN, 2.0, 3.0), **base)
    mk("target-inf", dist=10.0, o1=(1.0, 2.0, 3.0), t=(float("inf"), 2.0, 3.0), **base)
    mk("both-inf", dist=10.0, o1=(float("inf"), 2.0, 3.0), t=(float("inf"), 2.0, 3.0), **base)
    mk("material-negative", dist=10.0, material=-1, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0), **base)
    mk("no-mutation", dist=10.0, mutate1=0, mutate2=0, o1=(1.0, 2.0, 3.0), o2=(-1.0, -2.0, -3.0), t=(1.5, 2.0, 3.0), **base)
    mk("poll-not-crossed-no-test", dist=10.0, poll=0.5, dt=0.1, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0))
    mk("poll-nan-no-test", dist=10.0, poll=FN, dt=0.1, o1=(1.0, 2.0, 3.0), t=(1.5, 2.0, 3.0))
    # boundary cases: extended distance below the binary32 distance threshold, where a binary32 distance or a
    # stored difference would decide the other way
    found = {"float-distance": 0, "dist-stored": 0, "diff-stored": 0}
    tries = 0
    while min(found.values()) < 3 and tries < 200000:
        tries += 1
        o = [bitsf(fbits(rnd_.uniform(-50, 50))) for _ in range(3)]
        dirv = [rnd_.uniform(-1, 1) for _ in range(3)]
        n = math.sqrt(sum(x * x for x in dirv)) or 1.0
        Dv = bitsf(fbits(rnd_.uniform(0.5, 40)))
        t = [bitsf(fbits(o[i] + dirv[i] / n * Dv)) for i in range(3)]
        c = {}
        for k, v in zip("xyz", o):
            c["owner1_" + k] = b(v)
        for k, v in zip("xyz", t):
            c["target_" + k] = b(v)
        D = F(Dv)
        o1 = [val(int(c["owner1_" + k], 16)) for k in "xyz"]
        tt = [val(int(c["target_" + k], 16)) for k in "xyz"]
        base_d = _dist(o1, tt, "retail")
        for var in found:
            if found[var] >= 3:
                continue
            vd = _dist(o1, tt, var)
            # D chosen at the binary32 neighbour of the variant's distance so that the decisions differ
            for cand in (f32r(base_d), F(bitsf(fbits(float(f32r(base_d))) + 1)), F(bitsf(fbits(float(f32r(base_d))) - 1))):
                if (cand > base_d) != (cand > vd):
                    found[var] += 1
                    mk("boundary-%s-%d" % (var, found[var]), dist=float(cand), o1=tuple(o), o2=(o[0] - 3.0, o[1], o[2] + 7.0),
                       t=tuple(t), **base)
                    break
    for k in range(6):
        o = [bitsf(fbits(rnd_.uniform(-1000, 1000))) for _ in range(3)]
        t = [bitsf(fbits(o[i] + rnd_.uniform(-30, 30))) for i in range(3)]
        o2 = [bitsf(fbits(rnd_.uniform(-1000, 1000))) for _ in range(3)]
        mk("random-%d" % k, dist=bitsf(fbits(rnd_.uniform(5, 60))), o1=tuple(o), o2=tuple(o2), t=tuple(t),
           material=rnd_.randrange(0, 200), **base)
    return out


# == SpawnObjectFireComp::checkHeight (0x0826DF10) =================================================
def check_height_model(c, variant="retail"):
    g = lambda k: int(c[k], 16)
    terrain, water, y = val(g("terrain")), val(g("water")), val(g("y"))
    if variant == "water-on-unordered":
        sel = terrain if gt(terrain, water) else water
        if isnanv(terrain) or isnanv(water):
            sel = water
    elif variant == "fmax":
        if isnanv(terrain):
            sel = water
        elif isnanv(water):
            sel = terrain
        else:
            sel = water if gt(water, terrain) else terrain
    elif variant == "nan-propagates":
        sel = float("nan") if (isnanv(terrain) or isnanv(water)) else (water if gt(water, terrain) else terrain)
    else:
        sel = water if gt(water, terrain) else terrain     # FCMOVBE: terrain on <= or unordered
    two = F(2)
    s = xadd(sel, two)
    if variant == "sum-stored":
        s = val(to_f32bits(s))
    if gt(s, y):
        return {"eax": 0, "raycast": False}
    return {"eax": 1 if c.get("hits", 0) == 0 else 0, "raycast": True}


CH_VARIANTS = ["water-on-unordered", "fmax", "nan-propagates", "sum-stored"]


def check_height_cases():
    out = []
    FN = float("nan")

    def b(v):
        return "%08x" % (fbits(v) if isinstance(v, float) else v)

    def mk(cid, terrain, water, y, hits=0, x=10.0, z=-20.0):
        out.append(dict(id=cid, terrain=b(terrain), water=b(water), y=b(y), x=b(x), z=b(z), hits=hits))
    mk("terrain-above", 5.0, 1.0, 6.0)
    mk("terrain-high-enough", 5.0, 1.0, 7.0)
    mk("terrain-equal-boundary", 5.0, 1.0, 7.0, hits=1)
    mk("terrain-below-boundary", 5.0, 1.0, bitsf(fbits(7.0) - 1))
    mk("water-above", 1.0, 5.0, 6.5)
    mk("water-high-enough", 1.0, 5.0, 7.5)
    mk("water-high-enough-hit", 1.0, 5.0, 7.5, hits=1)
    mk("equal-heights", 3.0, 3.0, 5.0)
    mk("signed-zeros", 0.0, -0.0, 2.0)
    mk("signed-zeros-2", -0.0, 0.0, 2.0)
    mk("terrain-nan", FN, 5.0, 6.0)
    mk("terrain-nan-high", FN, 5.0, 100.0)
    mk("water-nan", 5.0, FN, 6.0)
    mk("water-nan-high", 5.0, FN, 7.0)
    mk("water-nan-low-terrain", -100.0, FN, 6.0)
    mk("both-nan", FN, FN, 6.0)
    mk("y-nan", 1.0, 2.0, FN)
    mk("water-inf", 1.0, float("inf"), 1e30)
    mk("terrain-neg-inf", float("-inf"), 3.0, 4.0)
    mk("terrain-neg-inf-water-neg-inf", float("-inf"), float("-inf"), -1e30)
    # extended sum: (h + 2) not representable in binary32 and just above y = binary32(h + 2)
    mk("sum-extended-above", 1e-7, -5.0, 2.0)
    mk("sum-extended-above-water", -5.0, 1e-7, 2.0)
    mk("sum-extended-below", -1e-7, -5.0, 2.0)
    mk("sum-extended-below-2", -1e-7, -5.0, bitsf(fbits(2.0) - 1))
    mk("sum-large", 3e7, 0.0, 3e7 + 2.0)
    mk("sum-large-2", bitsf(0x4BFFFFFF), 0.0, bitsf(0x4C000000))
    mk("sum-tiny-terrain", bitsf(1), 0.0, 2.0)
    mk("constant-is-two", 0.0, -1.0, bitsf(fbits(2.0) + 1))
    mk("constant-is-two-2", 0.0, -1.0, bitsf(fbits(2.0) - 1))
    return out


# == DefaultFollowComp::followTarget segment 0x08295F50..0x08296149 (owner position, direction, arrival time,
#    prediction, distance) ==========================================================================
FOL_KEYS = ["o_x", "o_y", "o_z", "t1_x", "t1_y", "t1_z", "t2_x", "t2_y", "t2_z", "v_x", "v_y", "v_z",
            "w_x", "w_y", "w_z", "k"]


def _len_ext(vec):
    """fsqrt of ((x*x + y*y) + z*z) at extended width; NaN -> sqrtf(binary32(sum))."""
    sq = [xmul(x, x) for x in vec]
    s = xadd(xadd(sq[0], sq[1]), sq[2])
    if is_special(s):
        return s                       # NaN propagates with its sign; +inf -> +inf
    return sqrt_round(s, ext) if s > 0 else F(0)


def _bits3(vec):
    return ["%08x" % to_f32bits(x) for x in vec]


def follow_seg_model(c, variant="retail"):
    g = lambda k: val(int(c[k], 16))
    o = [g("o_" + a) for a in "xyz"]
    t1 = [g("t1_" + a) for a in "xyz"]
    t2 = [g("t2_" + a) for a in "xyz"]
    v = [g("v_" + a) for a in "xyz"]
    w = [g("w_" + a) for a in "xyz"]
    k = g("k")
    calls = [["owner", "0x6c"], ["target", "0x6c"]]
    d1 = [val(to_f32bits(xsub(t1[i], o[i]))) for i in range(3)]
    out = {"calls": calls}
    d = d1
    if c.get("node", 1):
        calls += [["node", "0x14c"], ["owner", "0x23c"], ["target", "0x6c"]]
        sp = _len_ext(v)
        dl = _len_ext(d1)
        if is_special(sp) or is_special(dl):
            if isnanv(dl):
                T = dl
            elif isnanv(sp):
                T = sp
            elif fl(sp) == 0:
                T = -float("nan") if fl(dl) == 0 else float("inf")
            else:
                T = val(to_f32bits(fl(dl) / fl(sp))) if math.isfinite(fl(dl) / fl(sp)) or math.isinf(fl(dl) / fl(sp)) else -float("nan")
        elif sp == 0:
            T = -float("nan") if dl == 0 else float("inf")      # 0/0: real indefinite
        else:
            T = ext(dl / sp) if variant == "time-unstored" else val(f32_of(ext(dl / sp)))
        if variant == "time-float-lengths" and not (is_special(sp) or is_special(dl)) and sp != 0:
            T = val(f32_of(f32r(f32r(dl) / f32r(sp))))
        tq = t1 if variant == "first-target-position" else t2
        if variant == "factor-first":
            P = [xmul(T, xmul(w[i], k)) for i in range(3)]
        elif variant == "products-stored":
            P = [val(to_f32bits(xmul(val(to_f32bits(xmul(T, w[i]))), k))) for i in range(3)]
        else:
            P = [xmul(xmul(T, w[i]), k) for i in range(3)]
        Q = [xadd(P[i], tq[i]) for i in range(3)]
        if variant == "q-stored":
            Q = [val(to_f32bits(q)) for q in Q]
        D = [val(to_f32bits(xsub(Q[i], o[i]))) for i in range(3)]
        out["time"] = "%08x" % to_f32bits(T)
        out["predicted"] = _bits3(Q)
        d = D
    out["direction"] = _bits3(d)
    out["distance"] = "%08x" % to_f32bits(_len_ext(d))
    return out


FOL_VARIANTS = ["first-target-position", "factor-first", "products-stored", "q-stored", "time-unstored", "time-float-lengths"]


def follow_seg_cases():
    import random
    rnd_ = random.Random(0x08295E10)
    out = []
    FN = float("nan")

    def b(x):
        return "%08x" % (fbits(x) if isinstance(x, float) else x)

    def mk(cid, o, t1, t2, v, w, k, node=1):
        d = dict(id=cid, node=node, k=b(k))
        for name, vec in (("o", o), ("t1", t1), ("t2", t2), ("v", v), ("w", w)):
            for a, x in zip("xyz", vec):
                d[name + "_" + a] = b(x)
        out.append(d)
    f = lambda x: bitsf(fbits(x))
    mk("basic", (0.0, 10.0, 0.0), (100.0, 12.0, 50.0), (101.0, 12.5, 49.0), (0.0, 0.0, 200.0), (10.0, 0.0, -5.0), 1.0)
    mk("no-node", (0.0, 10.0, 0.0), (100.0, 12.0, 50.0), (101.0, 12.5, 49.0), (0.0, 0.0, 200.0), (10.0, 0.0, -5.0), 1.0, node=0)
    mk("factor-zero", (1.0, 2.0, 3.0), (40.0, 5.0, -60.0), (41.0, 5.0, -61.0), (30.0, 0.0, 40.0), (7.0, 1.0, 2.0), 0.0)
    mk("factor-half", (1.0, 2.0, 3.0), (40.0, 5.0, -60.0), (41.0, 5.0, -61.0), (30.0, 0.0, 40.0), (7.0, 1.0, 2.0), 0.5)
    mk("speed-zero", (1.0, 2.0, 3.0), (40.0, 5.0, -60.0), (41.0, 5.0, -61.0), (0.0, 0.0, 0.0), (7.0, 1.0, 2.0), 1.0)
    mk("speed-zero-target-zero-speed", (1.0, 2.0, 3.0), (40.0, 5.0, -60.0), (41.0, 5.0, -61.0), (0.0, 0.0, 0.0), (0.0, 0.0, 0.0), 1.0)
    mk("same-position-zero-speed", (1.0, 2.0, 3.0), (1.0, 2.0, 3.0), (1.0, 2.0, 3.0), (0.0, 0.0, 0.0), (7.0, 1.0, 2.0), 1.0)
    mk("target-nan", (1.0, 2.0, 3.0), (FN, 5.0, -60.0), (41.0, 5.0, -61.0), (30.0, 0.0, 40.0), (7.0, 1.0, 2.0), 1.0)
    mk("velocity-inf", (1.0, 2.0, 3.0), (40.0, 5.0, -60.0), (41.0, 5.0, -61.0), (float("inf"), 0.0, 40.0), (7.0, 1.0, 2.0), 1.0)
    for n in range(14):
        sc = [1.0, 30.0, 1000.0, 8000.0][n % 4]
        o = tuple(f(rnd_.uniform(-sc, sc)) for _ in range(3))
        t1 = tuple(f(o[i] + rnd_.uniform(-sc, sc)) for i in range(3))
        t2 = tuple(f(t1[i] + rnd_.uniform(-3, 3)) for i in range(3))
        v = tuple(f(rnd_.uniform(-300, 300)) for _ in range(3))
        w = tuple(f(rnd_.uniform(-80, 80)) for _ in range(3))
        k = f(rnd_.choice([1.0, 0.75, 1.3, rnd_.uniform(0.1, 2.0)]))
        mk("random-%02d" % n, o, t1, t2, v, w, k)
    # cases chosen so that an association / store variant decides differently
    want = {v: 0 for v in FOL_VARIANTS}
    tries = 0
    while min(want.values()) < 2 and tries < 600:
        tries += 1
        sc = rnd_.choice([10.0, 500.0, 5000.0])
        o = tuple(f(rnd_.uniform(-sc, sc)) for _ in range(3))
        t1 = tuple(f(o[i] + rnd_.uniform(-sc, sc)) for i in range(3))
        t2 = tuple(f(t1[i] + rnd_.uniform(-3, 3)) for i in range(3))
        v = tuple(f(rnd_.uniform(-300, 300)) for _ in range(3))
        w = tuple(f(rnd_.uniform(-80, 80)) for _ in range(3))
        k = f(rnd_.uniform(0.1, 2.0))
        mk("probe", o, t1, t2, v, w, k)
        c = out.pop()
        base = follow_seg_model(c)
        hit = None
        for var in FOL_VARIANTS:
            if want[var] < 2 and var != "first-target-position" and follow_seg_model(c, var) != base:
                hit = var
                break
        if hit:
            want[hit] += 1
            want["first-target-position"] += 1
            c["id"] = "separate-%s-%d" % (hit, want[hit])
            out.append(c)
    return out


def verify(path):
    recs = [json.loads(l) for l in open(path) if '"suite":"arith.' in l]
    by = {}
    for r in recs:
        by.setdefault(r["suite"], []).append(r)
    bad = 0
    rs = by.get("arith.detonationUpdate", [])
    cnt = {v: 0 for v in DET_VARIANTS}
    for r in rs:
        c = dict(r["in"]); c["id"] = r["id"]
        o = r["out"]
        rec = {k: o[k] for k in ("timer_0x28", "timer_0x30", "poll_0x24", "calls")}
        got = detonation_model(c)
        if got != rec:
            bad += 1; print("MODEL detonationUpdate", r["id"], rec, got)
        for v in DET_VARIANTS:
            cnt[v] += detonation_model(c, v) != rec
    print("arith.detonationUpdate %d records; variants wrong in: %s" % (len(rs), cnt))
    rs = by.get("arith.checkHeight", [])
    cnt = {v: 0 for v in CH_VARIANTS}
    for r in rs:
        c = dict(r["in"])
        rec = {"eax": r["out"]["eax"], "raycast": r["out"]["raycast"]}
        if check_height_model(c) != rec:
            bad += 1; print("MODEL checkHeight", r["id"], rec, check_height_model(c))
        for v in CH_VARIANTS:
            cnt[v] += check_height_model(c, v) != rec
    print("arith.checkHeight %d records; variants wrong in: %s" % (len(rs), cnt))
    rs = by.get("arith.followSegment", [])
    cnt = {v: 0 for v in FOL_VARIANTS}
    for r in rs:
        c = dict(r["in"])
        rec = dict((k, r["out"][k]) for k in ("calls", "direction", "distance", "time", "predicted") if k in r["out"])
        if follow_seg_model(c) != rec:
            bad += 1; print("MODEL followSegment", r["id"], rec, follow_seg_model(c))
        for v in FOL_VARIANTS:
            cnt[v] += follow_seg_model(c, v) != rec
    print("arith.followSegment %d records; variants wrong in: %s" % (len(rs), cnt))
    return bad


if __name__ == "__main__":
    sys.exit(1 if verify(sys.argv[1]) else 0)
