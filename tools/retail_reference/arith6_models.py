"""Exact models and case lists for suite_server_arith6 (no emulator needed).

Physics integration of the dedicated server. Each model follows the ELF's instruction order and keeps
x87 extended intermediates (64-bit significand) where the ELF keeps them in registers; binary32 where it
stores. `python3 arith6_models.py RECORDS.jsonl` reproduces every arith6 record with the retail model and
prints, per suite, how many records each plausible wrong variant would get wrong.

- arith.positionalPhysics: PhysicsNode::updatePositionalPhysics (ELF 0x0835FBC0), whole function with a fake
  node: fields as named below; vtable +0x70 (addPositionalSpeed) records its vector and adds it to the speed
  (+0x20) lane by lane at binary32; +0x48 answers a pointer to the position; +0x4C records its vector.
  Globals: 0x08ABA4C8 -> local linear Y damping, 0x08ABA488 -> positional damping. Under-water depth +0x5C is 0.
- arith.sleepHistory: PhysicsNode::updatePhysics (ELF 0x0835D6C0), whole function on the path of a root node that
  is sleeping after the motion-history update: getRootNode (+0x150) answers the node, the object's template
  class is not the soldier template, getIsSleeping (+0x11C) answers 1, so the integration is skipped; the
  history (+0x144..+0x1D0), the sleep decision (+0x130 setIsAwake / +0x12C setIsSleepier) and the rotational
  history are the outputs. Globals: 0x08ABA4B0 -> linear sleep speed, 0x08ABA4B8 -> angular sleep speed.
"""
import json
import random
import sys
from fractions import Fraction as F

from arith4_models import fbits, bitsf, ext, f32r, f32_of, sqrt_round

MILLIONTH = F(bitsf(0x358637BD))     # 9.99999997e-07f (ELF 0x088C2CEC)


def v(b):
    return F(bitsf(b))


def h(x):
    return "%08x" % f32_of(x)


def pp_model(c, variant="retail"):
    """-> dict of output words (hex) for arith.positionalPhysics."""
    g = lambda k: v(int(c[k], 16))
    acc = [g("acc_" + a) for a in "xyz"]
    fr = [g("fric_" + a) for a in "xyz"]
    ll = [g("local_" + a) for a in "xyz"]
    sp = [g("speed_" + a) for a in "xyz"]
    pos = [g("pos_" + a) for a in "xyz"]
    dt, damp, ydamp = g("dt"), g("damping"), g("ydamping")
    X = (lambda x: f32r(x)) if variant == "float" else ext
    # 0x0835FBE6..0x0835FC48: |a|^2 at extended width, strict > 1e6, then 1000 / sqrt kept in st.
    a2 = X(X(X(acc[0] * acc[0]) + X(acc[1] * acc[1])) + X(acc[2] * acc[2]))
    if a2 > 1000000:
        root = sqrt_round(a2, X)
        s = X(F(1000) / root)
        if variant == "stored_scale":
            s = f32r(s)
        acc = [f32r(X(a * s)) for a in acc]
    f2 = X(X(X(fr[0] * fr[0]) + X(fr[1] * fr[1])) + X(fr[2] * fr[2]))
    if f2 > 62500 or (variant == "ge" and f2 >= 62500):
        fr = [F(0)] * 3
    ll[1] = f32r(ydamp * ll[1])
    calls = [["node", "0x70"] + [h(x) for x in ll]]
    sp = [f32r(sp[i] + ll[i]) for i in range(3)]
    old = list(sp)
    if variant == "stored_sum":
        add = [f32r(X(f32r(X(fr[i] + acc[i])) * dt)) for i in range(3)]
    else:
        add = [f32r(X(X(fr[i] + acc[i]) * dt)) for i in range(3)]
    calls.append(["node", "0x70"] + [h(x) for x in add])
    sp = [f32r(sp[i] + add[i]) for i in range(3)]
    sp = [f32r(x * damp) for x in sp]
    sp = [F(0) if MILLIONTH > abs(x) else x for x in sp]
    live = X(X(sp[0] + old[0]) * F(1, 2))
    liv = [f32r(live), f32r(X(X(sp[1] + old[1]) * F(1, 2))), f32r(X(F(1, 2) * X(sp[2] + old[2])))]
    if variant == "stored_snap":
        live = liv[0]
    if MILLIONTH > abs(live):
        liv[0] = F(0)
    for i in (1, 2):
        if MILLIONTH > abs(liv[i]):
            liv[i] = F(0)
    calls.append(["node", "0x48"])
    if variant == "stored_step":
        nxt = [f32r(X(pos[i] + f32r(X(dt * liv[i])))) for i in range(3)]
    else:
        nxt = [f32r(X(pos[i] + X(dt * liv[i]))) for i in range(3)]
    calls.append(["node", "0x4c"] + [h(x) for x in nxt])
    return {"speed": [h(x) for x in sp], "integration": [h(x) for x in liv], "calls": calls,
            "acc_at_add2": [h(x) for x in acc], "fric_at_add2": [h(x) for x in fr]}


PP_VARIANTS = ["float", "stored_scale", "ge", "stored_sum", "stored_snap", "stored_step"]


def _r(rng, lo, hi):
    return f32r(F(rng.uniform(lo, hi)))


def pp_cases():
    rng = random.Random(0x0835FBC0)
    cases = []

    def add(cid, acc, fr, ll, sp, pos, dt, damp=F(bitsf(0x3F7D70A4)), ydamp=F(1, 2)):
        c = {"id": cid}
        for k, vec in (("acc", acc), ("fric", fr), ("local", ll), ("speed", sp), ("pos", pos)):
            for a, x in zip("xyz", vec):
                c[k + "_" + a] = h(x)
        c["dt"], c["damping"], c["ydamping"] = h(dt), h(damp), h(ydamp)
        cases.append(c)
    dt30 = f32r(F(1, 30))
    # fixed cases at the boundaries
    add("rest", [F(0)] * 3, [F(0)] * 3, [F(0)] * 3, [F(1), F(2), F(3)], [F(10), F(20), F(30)], dt30)
    add("gravity-only", [F(0), F(-981, 100), F(0)], [F(0)] * 3, [F(0)] * 3, [F(5), F(-3), F(2)], [F(100), F(50), F(-20)], dt30)
    add("acc-exactly-1000", [F(600), F(800), F(0)], [F(0)] * 3, [F(0)] * 3, [F(1)] * 3, [F(0)] * 3, dt30)
    add("acc-above-1000", [F(600), F(800), F(1, 64)], [F(0)] * 3, [F(0)] * 3, [F(1)] * 3, [F(0)] * 3, dt30)
    add("friction-exactly-250", [F(1)] * 3, [F(150), F(200), F(0)], [F(0)] * 3, [F(1)] * 3, [F(0)] * 3, dt30)
    add("friction-above-250", [F(1)] * 3, [F(150), F(200), F(1, 1024)], [F(0)] * 3, [F(1)] * 3, [F(0)] * 3, dt30)
    add("local-impulse", [F(0)] * 3, [F(0)] * 3, [F(3, 2), F(5), F(-7, 4)], [F(1)] * 3, [F(1)] * 3, dt30)
    add("snap-speed", [F(0)] * 3, [F(0)] * 3, [F(0)] * 3, [F(1, 2 ** 21), F(-1, 2 ** 20), F(1, 2 ** 19)], [F(1)] * 3, dt30,
        damp=F(1))
    m = MILLIONTH
    add("snap-half-sum-x", [F(0)] * 3, [F(0)] * 3, [F(0)] * 3, [2 * m, 2 * m, 2 * m], [F(1)] * 3, dt30, damp=F(1))
    # the live half-sum (2m - 2^-60) / 2 is below m, its binary32 store is m: only the live value snaps
    add("snap-live-half-sum-x", [4 * m, F(1), F(-1)], [F(0)] * 3, [F(0)] * 3, [F(-1, 2 ** 60), F(3), F(-5)],
        [F(7), F(8), F(9)], F(1, 2), damp=F(1))
    add("snap-live-half-sum-x-2", [4 * m, F(0), F(0)], [F(0)] * 3, [F(0)] * 3, [F(-3, 2 ** 62), F(1, 4), F(1, 8)],
        [F(-7), F(8), F(-9)], F(1, 2), damp=F(1))
    # random searches: keep a case when it separates a variant not yet separated often enough
    need = dict((k, 0) for k in PP_VARIANTS)
    n = 0
    while n < 4000 and (min(need.values()) < 4 or len(cases) < 40):
        n += 1
        kind = rng.randrange(6)
        big = rng.choice([1, 1, 10, 100, 1000])
        acc = [_r(rng, -600, 600) * big / 100 for _ in range(3)]
        if kind == 0:
            # near the 1000 clamp
            d = [rng.uniform(-1, 1) for _ in range(3)]
            norm = sum(x * x for x in d) ** 0.5
            t = 1000 * (1 + rng.choice([-1, 1]) * rng.random() * 2 ** -rng.randrange(18, 26))
            acc = [f32r(F(x / norm * t)) for x in d]
        fr = [_r(rng, -150, 150) for _ in range(3)]
        if kind == 1:
            d = [rng.uniform(-1, 1) for _ in range(3)]
            norm = sum(x * x for x in d) ** 0.5
            t = 250 * (1 + rng.choice([-1, 1]) * rng.random() * 2 ** -rng.randrange(18, 26))
            fr = [f32r(F(x / norm * t)) for x in d]
        ll = [_r(rng, -5, 5) for _ in range(3)]
        sp = [_r(rng, -80, 80) for _ in range(3)]
        if kind == 2:
            sp = [f32r(F(rng.choice([-1, 1]) * rng.uniform(0.5, 4) * 1e-6)) for _ in range(3)]
            acc = [F(0)] * 3
            fr = [F(0)] * 3
            ll = [F(0)] * 3
        if kind == 3:
            # half-sum at the snap: speed and its next value straddle 2e-6
            x = 2 * MILLIONTH
            sp = [f32r(x * F(1 + rng.randrange(-3, 4), 1)) if False else x for _ in range(3)]
            fr = [F(0)] * 3
            ll = [F(0)] * 3
            acc = [f32r(F(rng.choice([-1, 1]) * rng.uniform(1, 64)) * F(1, 2 ** 40)) for _ in range(3)]
        pos = [_r(rng, -2048, 2048) for _ in range(3)]
        if kind == 4:
            pos = [_r(rng, -2 ** 20, 2 ** 20) for _ in range(3)]
        dt = rng.choice([dt30, f32r(F(1, 60)), f32r(F(rng.uniform(0.001, 0.1)))])
        damp = rng.choice([F(bitsf(0x3F7D70A4)), F(1), f32r(F(rng.uniform(0.9, 1)))])
        c = {"id": "x"}
        for k, vec in (("acc", acc), ("fric", fr), ("local", ll), ("speed", sp), ("pos", pos)):
            for a, x in zip("xyz", vec):
                c[k + "_" + a] = h(x)
        c["dt"], c["damping"], c["ydamping"] = h(dt), h(damp), h(F(1, 2))
        ref = pp_model(c)
        hit = [k for k in PP_VARIANTS if pp_model(c, k) != ref]
        if any(need[k] < 4 for k in hit) or (len(cases) < 40 and hit):
            for k in hit:
                need[k] += 1
            c["id"] = "search-%03d-%s" % (len(cases), "+".join(hit))
            cases.append(c)
    return cases


def sh_model(c, variant="retail"):
    g = lambda k: v(int(c[k], 16))
    X = (lambda x: f32r(x)) if variant == "float" else ext
    old = [g("old_" + a) for a in "xyz"]
    pos = [g("pos_" + a) for a in "xyz"]
    dt = g("dt")
    sum3 = [g("sum3_" + a) for a in "xyz"]
    ring3 = [[g("ring3_%d_%s" % (k, a)) for a in "xyz"] for k in range(3)]
    i3 = int(c["index3"])
    sum5 = [g("sum5_" + a) for a in "xyz"]
    ring5 = [[g("ring5_%d_%s" % (k, a)) for a in "xyz"] for k in range(5)]
    i5 = int(c["index5"])
    rot = [g("rot_" + a) for a in "xyz"]
    ss, rs = g("sleep"), g("rot_sleep")
    inv = X(F(1) / X(-dt))
    diff = [X(old[i] - pos[i]) for i in range(3)]
    vel = [f32r(X(diff[i] * inv)) for i in range(3)]
    sum3 = [f32r(sum3[i] - ring3[i3][i]) for i in range(3)]
    ring3[i3] = vel
    # a zero difference (x - x = +0) times the negative reciprocal stores -0
    ring3_neg = [diff[i] == 0 and inv < 0 for i in range(3)]
    slot3 = i3
    live = [X(vel[i] + sum3[i]) for i in range(3)]
    sum3 = [f32r(x) for x in live]
    if variant == "stored_sum":
        live = list(sum3)
    i3 = (i3 + 1) % 3
    s = X(X(X(live[0] * live[0]) + X(live[1] * live[1])) + X(live[2] * live[2]))
    t = X(X(X(ss * ss) * 3) * 3)
    decision = "0x130"
    out_rot = None
    if t > s and not (variant == "le" and t >= s and t == s):
        sum5 = [f32r(sum5[i] - ring5[i5][i]) for i in range(3)]
        ring5[i5] = list(rot)
        live5 = [X(rot[i] + sum5[i]) for i in range(3)]
        sum5 = [f32r(x) for x in live5]
        if variant == "stored_sum":
            live5 = list(sum5)
        i5 = (i5 + 1) % 5
        s5 = X(X(X(live5[0] * live5[0]) + X(live5[1] * live5[1])) + X(live5[2] * live5[2]))
        t5 = X(X(X(rs * rs) * 5) * 5)
        decision = "0x12c" if t5 > s5 else "0x130"
    ring3_hex = [[h(x) for x in r] for r in ring3]
    for i in range(3):
        if ring3_neg[i]:
            ring3_hex[slot3][i] = "80000000"
    return {"old_after": [h(x) for x in pos], "sum3": [h(x) for x in sum3], "ring3": ring3_hex,
            "index3": i3, "sum5": [h(x) for x in sum5], "ring5": [[h(x) for x in r] for r in ring5], "index5": i5,
            "decision": decision}


SH_VARIANTS = ["float", "stored_sum"]


def sh_cases():
    rng = random.Random(0x0835DA9E)
    cases = []
    need = dict((k, 0) for k in SH_VARIANTS)
    dt30 = f32r(F(1, 30))

    def mk(cid, old, pos, dt, sum3, ring3, i3, sum5, ring5, i5, rot, ss, rs):
        c = {"id": cid, "index3": i3, "index5": i5, "dt": h(dt), "sleep": h(ss), "rot_sleep": h(rs)}
        for k, vec in (("old", old), ("pos", pos), ("sum3", sum3), ("sum5", sum5), ("rot", rot)):
            for a, x in zip("xyz", vec):
                c[k + "_" + a] = h(x)
        for k in range(3):
            for a, x in zip("xyz", ring3[k]):
                c["ring3_%d_%s" % (k, a)] = h(x)
        for k in range(5):
            for a, x in zip("xyz", ring5[k]):
                c["ring5_%d_%s" % (k, a)] = h(x)
        return c
    z3 = [[F(0)] * 3 for _ in range(3)]
    z5 = [[F(0)] * 3 for _ in range(5)]
    cases.append(mk("still", [F(1), F(2), F(3)], [F(1), F(2), F(3)], dt30, [F(0)] * 3, z3, 0, [F(0)] * 3, z5, 0,
                    [F(0)] * 3, F(1, 2), F(1, 2)))
    cases.append(mk("moving", [F(1), F(2), F(3)], [F(2), F(2), F(3)], dt30, [F(0)] * 3, z3, 1, [F(0)] * 3, z5, 2,
                    [F(0)] * 3, F(1, 2), F(1, 2)))
    cases.append(mk("rotating", [F(1), F(2), F(3)], [F(1), F(2), F(3)], dt30, [F(0)] * 3, z3, 2, [F(0)] * 3, z5, 4,
                    [F(3), F(0), F(0)], F(1, 2), F(1, 2)))
    n = 0
    while n < 6000 and (min(need.values()) < 6 or len(cases) < 36):
        n += 1
        old = [_r(rng, -500, 500) for _ in range(3)]
        scale = F(1, 2 ** rng.randrange(4, 12))
        pos = [f32r(o + _r(rng, -1, 1) * scale) for o in old]
        dt = rng.choice([dt30, f32r(F(1, 60)), f32r(F(rng.uniform(0.005, 0.1)))])
        ring3 = [[_r(rng, -1, 1) * scale * 30 for _ in range(3)] for _ in range(3)]
        sum3 = [f32r(ring3[0][i] + ring3[1][i] + ring3[2][i]) for i in range(3)]
        ring5 = [[_r(rng, -1, 1) * scale for _ in range(3)] for _ in range(5)]
        sum5 = [f32r(sum(r[i] for r in ring5)) for i in range(3)]
        rot = [_r(rng, -1, 1) * scale for _ in range(3)]
        ss = f32r(F(rng.uniform(0.001, 0.6)))
        rs = f32r(F(rng.uniform(0.001, 0.6)))
        c = mk("x", old, pos, dt, sum3, ring3, rng.randrange(3), sum5, ring5, rng.randrange(5), rot, ss, rs)
        # move the threshold onto the computed sum so the strict comparison is exercised
        if rng.random() < 0.5:
            ref = sh_model(c)
        if rng.random() < 0.5:
            # put the linear threshold between the squared live sums and the squared stored sums
            inv = ext(F(1) / ext(-dt))
            vel = [f32r(ext(ext(old[i] - pos[i]) * inv)) for i in range(3)]
            k3 = int(c["index3"])
            s3 = [f32r(sum3[i] - ring3[k3][i]) for i in range(3)]
            live = [ext(vel[i] + s3[i]) for i in range(3)]
            st = [f32r(x) for x in live]
            a = ext(ext(ext(live[0] ** 2) + ext(live[1] ** 2)) + ext(live[2] ** 2))
            b = ext(ext(ext(st[0] ** 2) + ext(st[1] ** 2)) + ext(st[2] ** 2))
            if a != b:
                mid = (a + b) / 2 / 9
                ss = f32r(sqrt_round(mid, ext))
                c["sleep"] = h(ss)
        ref = sh_model(c)
        hit = [k for k in SH_VARIANTS if sh_model(c, k) != ref]
        if any(need[k] < 6 for k in hit) or (len(cases) < 36 and rng.random() < 0.02):
            for k in hit:
                need[k] += 1
            c["id"] = "search-%03d-%s" % (len(cases), "+".join(hit) or "none")
            cases.append(c)
    return cases


# Records each suite must hold (the generators' case counts). A missing, short or duplicated suite fails the
# verification; with --cases the record ids must also equal the generators' ids in order (slow: the searches rerun).
EXPECTED = {"arith.positionalPhysics": 44, "arith.sleepHistory": 36}


def coverage(by, expected, generated=None):
    ok = True
    for suite, count in sorted(expected.items()):
        ids = [r["id"] for r in by.get(suite, [])]
        if len(ids) != count or len(set(ids)) != len(ids):
            print("COVERAGE %s: %d records (%d distinct ids), expected %d" % (suite, len(ids), len(set(ids)), count))
            ok = False
        if generated is not None and ids != generated[suite]:
            print("COVERAGE %s: record ids differ from the generator's" % suite)
            ok = False
    return ok


def verify(path, check_ids=False):
    recs = [json.loads(l) for l in open(path) if l.strip()]
    by = {}
    for r in recs:
        if r.get("suite") in ("arith.positionalPhysics", "arith.sleepHistory"):
            by.setdefault(r["suite"], []).append(r)
    generated = None
    if check_ids:
        generated = {"arith.positionalPhysics": [c["id"] for c in pp_cases()],
                     "arith.sleepHistory": [c["id"] for c in sh_cases()]}
    ok = coverage(by, EXPECTED, generated)
    for suite, model, variants, keys in (
            ("arith.positionalPhysics", pp_model, PP_VARIANTS, ("speed", "integration", "calls", "acc_at_add2", "fric_at_add2")),
            ("arith.sleepHistory", sh_model, SH_VARIANTS, ("old_after", "sum3", "ring3", "index3", "sum5", "ring5",
                                                           "index5", "decision"))):
        rows = by.get(suite, [])
        bad = 0
        wrong = dict((k, 0) for k in variants)
        for r in rows:
            got = model(dict(r["in"], id=r["id"]))
            if any(got[k] != r["out"][k] for k in keys):
                bad += 1
                print("MODEL MISMATCH", suite, r["id"])
                for k in keys:
                    if got[k] != r["out"][k]:
                        print("  ", k, "model", got[k], "retail", r["out"][k])
            for k in variants:
                g2 = model(dict(r["in"], id=r["id"]), k)
                if any(g2[q] != r["out"][q] for q in keys):
                    wrong[k] += 1
        print("%s: %d records, retail model reproduces %d; wrong variants: %s"
              % (suite, len(rows), len(rows) - bad, ", ".join("%s %d" % kv for kv in sorted(wrong.items()))))
        ok = ok and bad == 0
    return ok


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if a != "--cases"]
    if args:
        sys.exit(0 if verify(args[0], "--cases" in sys.argv[1:]) else 1)
    print(len(pp_cases()), "positionalPhysics cases;", len(sh_cases()), "sleepHistory cases")
