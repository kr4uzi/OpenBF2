#!/usr/bin/env python3
"""Exact models for suite_server_arith8 (dedicated server, x87 at 64-bit precision control): the case
generators choose inputs so that plausible wrong variants differ, and verify(path) reproduces every record
and counts what each wrong variant gets wrong.

    python3 tools/retail_reference/arith8_models.py Code/Tests/retail_reference/data/server_arith.jsonl

Retail facts the models encode (read from the ELF and confirmed by the records):

- PointPhysicsNode::addPositionalSpeed (0x08362E10): each lane is FLD v + FADD speed, published with FSTS;
  the squared length is (x*x + y*y) + z*z over the unrounded sums; the clamp compares that live value with
  max*max (max read through the pointer global 0x08ABA6D4) by "greater" (equal or unordered: no clamp); the
  factor max / FSQRT(length) stays extended and scales the reloaded binary32 lanes; then each lane whose
  binary32 magnitude is below 1e-6 (0x358637BD) becomes 0.
- PhysicsNode::getDragMod (0x083612C0) and SoldierPhysicsNode::getDragMod (0x083765C0): st(0) =
  (u*25 + 1) - u, extended, returned unrounded; a caller that stores it rounds once to binary32.
- Mat4::rotMult (0x083B75D0): column by column, m[r*4+c] = (R[c+4]*L[r*4+1] + R[c]*L[r*4]) + R[c+8]*L[r*4+2]
  extended, one binary32 store per element; each store is visible to later loads when this aliases L or R.
- Mat4::mult (0x083B5FB0): the same chain for rows 0..3 and columns 0..2, row 3 adds R[12+c] before the
  store; m[3], m[7], m[11] = 0 and m[15] = 1.
- Mat4::setInverse (0x083B5900): the nine rotation lanes are copied transposed through FLD/FST (each
  load after the previous store, so an aliased source sees them); translation row r is
  -(a[r][2]*S14 + (a[r][1]*S13 + a[r][0]*S12)) from the loaded lanes, S12..S14 reloaded for each row
  (after the earlier rows' stores).
- Vec3::makeOrthonormalBasis (0x083B9840): normalise forward, up, this = forward x up, up = this x forward,
  forward = up x this; each squared length (x*x + y*y) + z*z extended; the "already unit" test compares
  |sq - 1| with 2^-23: rounded to binary32 first in steps 1, 2, 3 and 5, live in step 4; then |sq| (live)
  against 2^-23 decides failure; normalisation multiplies the lanes by 1 / FSQRT(sq) (extended); the cross
  products are stored and their unrounded values feed the squared length; a failure zeroes the vector and
  returns -20003 (step 4 only zeroes up and continues); at the end lanes below 2^-23 in magnitude become 0.
"""
import json
import random
import struct
import sys
from fractions import Fraction as F

from arith4_models import bitsf, ext, ext80, f32r, f32_of, sqrt_round

EPS_SNAP = F(bitsf(0x358637BD))
EPS_UNIT = F(bitsf(0x34000000))


def v(b):
    return F(bitsf(int(b, 16)))


def h(x):
    return "%08x" % f32_of(x)


def hb(x):
    """binary32 bits of a float value already representable."""
    return "%08x" % f32_of(x)


def _rnd(variant):
    return f32r if variant == "float" else ext


# == addPositionalSpeed ===========================================================================
# "greater or equal" for the clamp is not a separate variant: at equality the factor is max / max = 1.
AP_VARIANTS = ("float", "stored_len", "k_float", "no_snap")


def ap_model(c, variant="retail"):
    R = _rnd(variant)
    sp = [v(c["speed_" + a]) for a in "xyz"]
    add = [v(c["v_" + a]) for a in "xyz"]
    mx = v(c["max"])
    live = [R(add[i] + sp[i]) for i in range(3)]
    st = [f32r(x) for x in live]
    src = st if variant == "stored_len" else live
    sq = R(R(R(src[0] * src[0]) + R(src[1] * src[1])) + R(src[2] * src[2]))
    m2 = R(mx * mx)
    out = list(st)
    if sq > m2:
        root = sqrt_round(sq, R)
        k = R(mx / root)
        if variant == "k_float":
            k = f32r(k)
        out = [f32r(st[i] * k) for i in range(3)]
    if variant != "no_snap":
        out = [F(0) if abs(x) < EPS_SNAP else x for x in out]
    return {"speed": [h(x) for x in out]}


def _f(rng, lo, hi):
    return f32r(F(rng.uniform(lo, hi)))


def ap_cases():
    rng = random.Random(0x0AD5)
    cases = []

    def make(sp, add, mx, cid=None):
        c = {"max": hb(mx)}
        for i, a in enumerate("xyz"):
            c["speed_" + a] = hb(sp[i])
            c["v_" + a] = hb(add[i])
        if cid:
            c["id"] = cid
        return c
    fixed = [
        ("rest", [0, 0, 0], [0, 0, 0], 1500),
        ("below-max", [10, 0, 0], [1, 2, 3], 1500),
        ("exactly-max", [900, 1200, 0], [0, 0, 0], 1500),
        ("above-max", [900, 1200, 0], [1, 0, 0], 1500),
        ("far-above", [1e4, -2e4, 3e4], [5, 5, 5], 1500),
        ("snap-small", [1e-7, -5e-7, 2e-6], [0, 0, 0], 1500),
        ("snap-after-clamp", [1e-3, 0, 9e5], [0, 0, 0], 1500),
        ("cancel", [5, -7, 9], [-5, 7, -9], 1500),
    ]
    for cid, sp, add, mx in fixed:
        cases.append(make([f32r(F(x)) for x in sp], [f32r(F(x)) for x in add], f32r(F(mx)), cid))
    need = dict((k, 0) for k in AP_VARIANTS)
    tries = 0
    while len(cases) < 60 and tries < 60000:
        tries += 1
        mx = F(1500)    # the image's g_maxSpeed (a reference to a 1500.0f temporary; the tree's constant)
        scale = float(mx) * rng.choice([0.5, 0.9, 1.0, 1.0, 1.1, 2.0])
        sp = [_f(rng, -scale, scale) for _ in range(3)]
        add = [_f(rng, -scale / 50, scale / 50) for _ in range(3)]
        if rng.random() < 0.2:
            add = [f32r(F(rng.uniform(-1, 1)) * F(2) ** rng.randint(-30, -18)) for _ in range(3)]
        if rng.random() < 0.15:
            k = rng.randint(0, 2)
            sp[k] = f32r(F(rng.uniform(-1, 1)) * F(2) ** rng.randint(-22, -18))
            add[k] = f32r(-sp[k] + F(rng.uniform(-1, 1)) * F(2) ** rng.randint(-26, -19))
        c = make(sp, add, mx)
        ref = ap_model(c)
        hit = [k for k in AP_VARIANTS if ap_model(c, k) != ref]
        if any(need[k] < 8 for k in hit) or (not hit and rng.random() < 0.0005):
            for k in hit:
                need[k] += 1
            c["id"] = "search-%03d-%s" % (len(cases), "+".join(hit) or "none")
            cases.append(c)
    return cases


# == getDragMod ===================================================================================
DM_VARIANTS = ("float", "reversed", "sub_first", "product_float")


def dm_model(c, variant="retail"):
    u = v(c["u"])
    if variant == "float":
        r = f32r(f32r(f32r(u * 25) + 1) - u)
    elif variant == "reversed":
        r = ext(u - ext(ext(u * 25) + 1))
    elif variant == "sub_first":
        r = ext(ext(ext(u * 25) - u) + 1)
    elif variant == "product_float":
        r = ext(ext(f32r(u * 25) + 1) - u)
    else:
        r = ext(ext(ext(u * 25) + 1) - u)
    return {"st0": r, "stored": h(r)}


def dm_cases():
    rng = random.Random(0xD4A6)
    cases = []
    for cid, u in (("zero", 0), ("one", 1), ("half", 0.5), ("tenth", 0.1), ("water-0.05", 0.050000001),
                   ("tiny", 1e-30), ("neg", -0.25), ("third", 1 / 3.0)):
        cases.append({"id": cid, "u": hb(f32r(F(u)))})
    need = dict((k, 0) for k in DM_VARIANTS)
    while len(cases) < 40:
        u = f32r(F(rng.uniform(0, 1)) * F(2) ** rng.choice([0, 0, -1, -3, -7, -12]))
        c = {"u": hb(u)}
        ref = dm_model(c)
        hit = [k for k in DM_VARIANTS if dm_model(c, k)["stored"] != ref["stored"] or dm_model(c, k)["st0"] != ref["st0"]]
        if any(need[k] < 6 for k in hit) or rng.random() < 0.05:
            for k in hit:
                need[k] += 1
            c["id"] = "search-%03d-%s" % (len(cases), "+".join(hit) or "none")
            cases.append(c)
    return cases


# == Mat4 =========================================================================================
MAT_VARIANTS = ("float", "assoc", "row_major")
SI_VARIANTS = ("float", "assoc", "reload_first", "copy_quiet_none")


class OutsideModel(Exception):
    """A stored binary32 overflow that a later load reads back: the exact model (Fractions) has no infinity."""


FLT_MAX = F(bitsf(0x7F7FFFFF))


class Mem(object):
    """Three 16-float buffers; 'this' may alias 'lhs' or 'rhs' (index map)."""

    def __init__(self, c):
        self.buf = {"t": [v(x) for x in c["t"]], "l": [v(x) for x in c["l"]]}
        if "r" in c:
            self.buf["r"] = [v(x) for x in c["r"]]
        alias = c.get("alias", "none")
        self.name = {"t": "t", "l": "l", "r": "r"}
        if alias == "lhs":
            self.name["t"] = "l"
        elif alias == "rhs":
            self.name["t"] = "r"

    def get(self, which, k):
        x = self.buf[self.name[which]][k]
        if x is None:
            raise OutsideModel("overflowed element %d read back" % k)
        return x

    def put(self, k, x):
        r = f32r(x)
        self.buf[self.name["t"]][k] = None if abs(r) > FLT_MAX else r
        self.over = getattr(self, "over", {})
        self.over[k] = r

    def out(self):
        buf = self.buf[self.name["t"]]
        return [h(self.over[k]) if buf[k] is None else h(buf[k]) for k in range(16)]



def _chain(R, a, b, c, d, e, f, variant):
    if variant == "assoc":
        return R(R(a * b) + R(R(c * d) + R(e * f)))
    return R(R(R(a * b) + R(c * d)) + R(e * f))


def rm_model(c, variant="retail"):
    R = _rnd(variant)
    m = Mem(c)
    order = [(r, cc) for r in range(3) for cc in range(3)] if variant == "row_major" else \
        [(r, cc) for cc in range(3) for r in range(3)]
    for r, cc in order:
        x = _chain(R, m.get("r", cc + 4), m.get("l", r * 4 + 1), m.get("r", cc), m.get("l", r * 4),
                   m.get("r", cc + 8), m.get("l", r * 4 + 2), variant)
        m.put(r * 4 + cc, x)
    return {"m": m.out()}


def mu_model(c, variant="retail"):
    R = _rnd(variant)
    m = Mem(c)
    order = [(r, cc) for r in range(4) for cc in range(3)] if variant == "row_major" else \
        [(r, cc) for cc in range(3) for r in range(4)]
    for r, cc in order:
        x = _chain(R, m.get("r", cc + 4), m.get("l", r * 4 + 1), m.get("r", cc), m.get("l", r * 4),
                   m.get("r", cc + 8), m.get("l", r * 4 + 2), variant)
        if r == 3:
            x = R(x + m.get("r", cc + 12))
        m.put(r * 4 + cc, x)
    for k in (3, 7, 11):
        m.put(k, F(0))
    m.put(15, F(1))
    return {"m": m.out()}


def si_model(c, variant="retail"):
    R = _rnd(variant)
    m = Mem(c)
    a = [[None] * 3 for _ in range(3)]
    if variant == "reload_first":
        src = [m.get("l", k) for k in range(16)]
        get = lambda k: src[k]
    else:
        get = lambda k: m.get("l", k)
    for dst, row, col, k in ((0, 0, 0, 0), (1, 1, 0, 4), (2, 2, 0, 8), (4, 0, 1, 1), (5, 1, 1, 5), (6, 2, 1, 9),
                             (8, 0, 2, 2), (9, 1, 2, 6), (10, 2, 2, 10)):
        a[row][col] = get(k)
        m.put(dst, a[row][col])
    for r, dst in ((0, 12), (1, 13), (2, 14)):
        x, y, z = a[r]
        if variant == "assoc":
            t = R(R(R(x * get(12)) + R(y * get(13))) + R(z * get(14)))
        else:
            t = R(R(z * get(14)) + R(R(y * get(13)) + R(x * get(12))))
        m.put(dst, -t)
    for k in (11, 7, 3):
        m.put(k, F(0))
    m.put(15, F(1))
    return {"m": m.out()}


def _mat(rng, kind):
    if kind == "unit":
        return [f32r(F(rng.uniform(-1, 1))) for _ in range(16)]
    if kind == "rot":
        # a rotation-like matrix with translation (near-orthonormal rows)
        import math
        a, b, g = (rng.uniform(-3.2, 3.2) for _ in range(3))
        ca, sa, cb, sb, cg, sg = math.cos(a), math.sin(a), math.cos(b), math.sin(b), math.cos(g), math.sin(g)
        rows = [[cb * cg, cb * sg, -sb], [sa * sb * cg - ca * sg, sa * sb * sg + ca * cg, sa * cb],
                [ca * sb * cg + sa * sg, ca * sb * sg - sa * cg, ca * cb]]
        m = []
        for r in rows:
            m += [f32r(F(x)) for x in r] + [F(0)]
        m += [f32r(F(rng.uniform(-2000, 2000))) for _ in range(3)] + [F(1)]
        return m
    return [f32r(F(rng.uniform(-1, 1)) * F(2) ** rng.randint(-20, 20)) for _ in range(16)]


def _matcases(model, variants, seed, with_rhs, count=200):
    rng = random.Random(seed)
    cases = []
    edge = [F(0), F(1), F(-1), F(1, 2), f32r(F(1) - F(1, 2 ** 24)), f32r(F(1) + F(1, 2 ** 23)),
            f32r(F(2) ** -126), f32r(F(3) * F(2) ** 100), F(2) ** -149]
    need = dict((k, 0) for k in variants)
    n = 0
    while len(cases) < count:
        n += 1
        kind = rng.choice(["unit", "rot", "wide"])
        t = [rng.choice(edge) if rng.random() < 0.05 else x for x in _mat(rng, "unit")]
        l = [rng.choice(edge) if rng.random() < 0.05 else x for x in _mat(rng, kind)]
        c = {"t": [hb(x) for x in t], "l": [hb(x) for x in l],
             "alias": rng.choice(["none", "none", "lhs", "rhs"] if with_rhs else ["none", "none", "lhs"])}
        if with_rhs:
            r = [rng.choice(edge) if rng.random() < 0.05 else x for x in _mat(rng, rng.choice(["unit", "rot", "wide"]))]
            c["r"] = [hb(x) for x in r]
        try:        # cases whose binary32 overflow is read back are left out (no infinity in the model)
            ref = model(c)
            hit = [k for k in variants if model(c, k) != ref]
        except OutsideModel:
            continue
        if any(need[k] < 25 for k in hit) or rng.random() < 0.3 or len(cases) < 10:
            for k in hit:
                need[k] += 1
            c["id"] = "case-%03d-%s-%s" % (len(cases), c["alias"], "+".join(hit) or "none")
            cases.append(c)
    return cases


def rm_cases():
    return _matcases(rm_model, MAT_VARIANTS, 0x7A71, True)


def mu_cases():
    return _matcases(mu_model, MAT_VARIANTS, 0x3A17, True)


def si_cases():
    return _matcases(si_model, SI_VARIANTS[:3], 0x51A5, False)


# == makeOrthonormalBasis =========================================================================
OB_VARIANTS = ("float", "image_libaidll", "all_live", "all_stored")


def ob_model(c, variant="retail"):
    R = _rnd(variant)
    vec = {"t": [v(x) for x in c["t"]], "f": [v(x) for x in c["f"]], "u": [v(x) for x in c["u"]]}

    def squared(x, y, z):
        return R(R(R(x * x) + R(y * y)) + R(z * z))

    def normalize(name, sq, live):
        if variant == "image_libaidll":
            d = R(sq - 1)
            if abs(d) < EPS_UNIT:
                return True
            if abs(f32r(sq)) < EPS_UNIT:
                return False
        else:
            d = R(sq - 1)
            if variant == "all_stored" or (not live and variant != "all_live"):
                d = f32r(d)
            if abs(d) < EPS_UNIT:
                return True
            if abs(sq) < EPS_UNIT:
                return False
        root = sqrt_round(sq, R)
        inv = R(F(1) / root)
        vv = vec[name]
        vec[name] = [f32r(vv[0] * inv), f32r(vv[1] * inv), f32r(inv * vv[2])]
        return True

    def cross(out, a, b):
        A, B = vec[a], vec[b]
        x = R(R(B[2] * A[1]) - R(B[1] * A[2]))
        y = R(R(B[0] * A[2]) - R(B[2] * A[0]))
        z = R(R(B[1] * A[0]) - R(B[0] * A[1]))
        vec[out] = [f32r(x), f32r(y), f32r(z)]
        return squared(x, y, z)

    def result(ret):
        return {"ret": ret, "this": [h(x) for x in vec["t"]], "forward": [h(x) for x in vec["f"]],
                "up": [h(x) for x in vec["u"]]}

    def zero(name):
        vec[name] = [F(0)] * 3
    if not normalize("f", squared(*vec["f"]), False):
        zero("f")
        return result(-20003)
    if not normalize("u", squared(*vec["u"]), False):
        zero("u")
        return result(-20003)
    if not normalize("t", cross("t", "f", "u"), False):
        zero("t")
        return result(-20003)
    if not normalize("u", cross("u", "t", "f"), True):
        zero("u")
    if not normalize("f", cross("f", "u", "t"), False):
        zero("f")
        return result(-20003)
    for name in "tfu":      # Vec3 snap at 2^-23 (flds 0x08888D4C at 0x083B9B9E), not the node's 1e-6
        vec[name] = [F(0) if abs(x) < EPS_UNIT else x for x in vec[name]]
    return result(0)


def ob_cases(count=200):
    rng = random.Random(0x0B45)
    cases = []
    one_minus = f32r(F(1) - F(1, 2 ** 24))

    def vecs(kind):
        if kind == "unit":
            import math
            a = [rng.gauss(0, 1) for _ in range(3)]
            n = math.sqrt(sum(x * x for x in a)) or 1
            return [f32r(F(x / n)) for x in a]
        if kind == "near":
            return [f32r(F(rng.uniform(-1, 1)) * F(2) ** rng.randint(-12, 0)) for _ in range(3)]
        if kind == "axis":
            k = rng.randint(0, 2)
            out = [F(0)] * 3
            out[k] = rng.choice([F(1), F(-1), one_minus, f32r(F(1) + F(1, 2 ** 23))])
            return out
        if kind == "tiny":
            return [f32r(F(rng.uniform(-1, 1)) * F(2) ** rng.randint(-40, -10)) for _ in range(3)]
        return [f32r(F(rng.uniform(-50, 50))) for _ in range(3)]
    need = dict((k, 0) for k in OB_VARIANTS)
    fixed = [("identity", [[0, 0, 0], [0, 1, 0], [0, 0, 1]]), ("zero-forward", [[0, 0, 0], [0, 0, 0], [0, 0, 1]]),
             ("zero-up", [[0, 0, 0], [1, 0, 0], [0, 0, 0]]), ("parallel", [[0, 0, 0], [0, 2, 0], [0, 3, 0]]),
             ("scaled", [[9, 9, 9], [0, 3, 4], [5, 0, 12]])]
    for cid, (t, f, u) in fixed:
        cases.append({"id": cid, "t": [hb(f32r(F(x))) for x in t], "f": [hb(f32r(F(x))) for x in f],
                      "u": [hb(f32r(F(x))) for x in u]})
    while len(cases) < count:
        kinds = [rng.choice(["unit", "near", "axis", "tiny", "wide"]) for _ in range(2)]
        f = vecs(kinds[0])
        u = vecs(kinds[1]) if rng.random() > 0.15 else [f32r(x * f32r(F(1) + F(rng.randint(-4, 4), 2 ** 22))) for x in f]
        t = [f32r(F(rng.uniform(-9, 9))) for _ in range(3)]
        c = {"t": [hb(x) for x in t], "f": [hb(x) for x in f], "u": [hb(x) for x in u]}
        ref = ob_model(c)
        hit = [k for k in OB_VARIANTS if ob_model(c, k) != ref]
        if any(need[k] < 25 for k in hit) or rng.random() < 0.2:
            for k in hit:
                need[k] += 1
            c["id"] = "case-%03d-%s" % (len(cases), "+".join(hit) or "none")
            cases.append(c)
    return cases


# == verification =================================================================================
EXPECTED = {"arith.addPositionalSpeed": 52, "arith.dragModifier": 80, "arith.rotMult": 200, "arith.matMult": 200,
            "arith.setInverse": 200, "arith.orthonormalBasis": 200}


def _dm_out(r):
    return {"st0": ext80(r["out"]["st0"]), "stored": r["out"]["stored"]}


def verify(path):
    from arith6_models import coverage
    recs = [json.loads(l) for l in open(path) if l.strip()]
    by = {}
    for r in recs:
        if r.get("suite") in EXPECTED:
            by.setdefault(r["suite"], []).append(r)
    ok = coverage(by, EXPECTED)
    table = (("arith.addPositionalSpeed", ap_model, AP_VARIANTS, lambda r: {"speed": r["out"]["speed"]}),
             ("arith.dragModifier", dm_model, DM_VARIANTS, _dm_out),
             ("arith.rotMult", rm_model, MAT_VARIANTS, lambda r: {"m": r["out"]["m"]}),
             ("arith.matMult", mu_model, MAT_VARIANTS, lambda r: {"m": r["out"]["m"]}),
             ("arith.setInverse", si_model, SI_VARIANTS[:3], lambda r: {"m": r["out"]["m"]}),
             ("arith.orthonormalBasis", ob_model, OB_VARIANTS,
              lambda r: dict((k, r["out"][k]) for k in ("ret", "this", "forward", "up"))))
    for suite, model, variants, want_of in table:
        rows = by.get(suite, [])
        bad = 0
        wrong = dict((k, 0) for k in variants)
        outside = 0
        for r in rows:
            want = want_of(r)
            try:
                got = model(r["in"])
            except OutsideModel as error:
                outside += 1
                print("OUTSIDE MODEL", suite, r["id"], error)
                continue
            keys = list(want.keys())
            if any(got[k] != want[k] for k in keys):
                bad += 1
                print("MODEL MISMATCH", suite, r["id"], [(k, got[k], want[k]) for k in keys if got[k] != want[k]][:2])
            for k in variants:
                try:
                    g2 = model(r["in"], k)
                except OutsideModel:
                    wrong[k] += 1
                    continue
                if any(g2[q] != want[q] for q in keys):
                    wrong[k] += 1
        print("%s: %d records, retail model reproduces %d%s; wrong variants: %s"
              % (suite, len(rows), len(rows) - bad - outside, " (%d outside the model)" % outside if outside else "",
                 ", ".join("%s %d" % kv for kv in sorted(wrong.items()))))
        ok = ok and bad == 0
    return ok


if __name__ == "__main__":
    if len(sys.argv) > 1:
        sys.exit(0 if verify(sys.argv[1]) else 1)
    print(len(ap_cases()), len(dm_cases()), len(rm_cases()), len(mu_cases()), len(si_cases()), len(ob_cases()))
