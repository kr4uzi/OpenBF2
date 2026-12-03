"""Exact models and case lists for suite_server_arith4 (no emulator needed).

Each function has the retail model (read from the ELF's instruction order) and a set of plausible
wrong variants. `python3 arith4_models.py RECORDS.jsonl` reproduces every recorded arith4 case with the
retail model and prints, per suite, how many records each variant would get wrong.
"""
import json
import math
import struct
import sys
from fractions import Fraction as F

M = 0xFFFFFFFF


def fbits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def bitsf(b):
    return struct.unpack("<f", struct.pack("<I", b & M))[0]


def dbits(x):
    return struct.unpack("<Q", struct.pack("<d", x))[0]


def bitsd(b):
    return struct.unpack("<d", struct.pack("<Q", b))[0]


def s32(x):
    x &= M
    return x - (1 << 32) if x & 0x80000000 else x


def rnd(x, bits, emin=None):
    """Round a Fraction to `bits` significant bits, nearest-even (no exponent limits)."""
    if x == 0:
        return F(0)
    sign = -1 if x < 0 else 1
    a = abs(x)
    e = a.numerator.bit_length() - a.denominator.bit_length()
    while F(2) ** e > a:
        e -= 1
    while F(2) ** (e + 1) <= a:
        e += 1
    if emin is not None and e < emin:
        e = emin
    scale = F(2) ** (bits - 1 - e)
    q = a * scale
    n = q.numerator // q.denominator
    rem = q - n
    if rem > F(1, 2) or (rem == F(1, 2) and n & 1):
        n += 1
    return sign * F(n) / scale


def ext(x):
    return rnd(x, 64)


def f32r(x):
    return rnd(x, 24, emin=-126)


def dbl(x):
    return rnd(x, 53, emin=-1022)


def ffrac(v):
    return F(v) if math.isfinite(v) else None


def ext80(hexstr):
    """80-bit extended (big-endian hex) -> Fraction / float('nan') / +-inf."""
    raw = bytes.fromhex(hexstr)[::-1]
    mant = int.from_bytes(raw[:8], "little")
    se = int.from_bytes(raw[8:10], "little")
    e = se & 0x7FFF
    sign = -1 if se & 0x8000 else 1
    if e == 0x7FFF:
        return float("nan") if mant & ((1 << 63) - 1) else sign * float("inf")
    v = F(mant) * F(2) ** ((e if e else 1) - 16383 - 63)
    if v == 0:
        return -0.0 if sign < 0 else 0.0
    return sign * v


def f32_of(v):
    """binary32 bits of a Fraction/float value (round to nearest)."""
    if isinstance(v, float):
        return fbits(v)
    r = f32r(v)
    try:
        return fbits(float(r))
    except OverflowError:
        return 0x7F800000 if r > 0 else 0xFF800000


# == canTK ==========================================================================================
def cantk_model(tk_b, wt_b, launch_b, variant="retail"):
    tk = bitsf(tk_b)
    if tk == -1.0:
        return 1
    wt = bitsd(wt_b)
    la = bitsf(launch_b)
    if math.isnan(tk) or math.isnan(wt) or math.isnan(la):
        return 1 if variant == "ordered-nan" else 0
    if math.isinf(wt) or math.isinf(la):
        diff = wt - la
        if variant == "float":
            diff = bitsf(f32_of(F(wt)) if math.isfinite(wt) else fbits(wt)) - la
        if math.isnan(diff):
            return 1 if variant == "ordered-nan" else 0
        return 1 if tk > diff else 0
    if variant == "float":
        w32 = bitsf(f32_of(F(wt)))
        if not math.isfinite(w32):
            return 1 if tk > w32 - la else 0
        diff = f32r(F(w32) - F(la))
    elif variant == "double":
        diff = dbl(F(wt) - F(la))
    else:
        diff = ext(F(wt) - F(la))
    if variant == "ge":
        return 1 if F(tk) >= diff else 0
    return 1 if F(tk) > diff else 0


CANTK_VARIANTS = ["float", "double", "ge", "ordered-nan"]


def cantk_cases():
    out = []
    tks = [0.1, 0.2, 0.3, 0.5, 1.0]
    # world time accumulated in 1/30 s double steps; launch = binary32 world time at launch; the
    # boundary tick after launch for each tk; picked where float narrowing changes the decision.
    want = 22
    found = []
    step = 1.0 / 30.0
    for tk in tks:
        tkf = bitsf(fbits(tk))
        wt = 0.0
        k = 0
        hits = 0
        launches = [97, 3601, 9999, 54000, 77777, 108001, 150001, 216003, 270000, 324000]
        for start in launches:
            wl = start * step
            la = bitsf(fbits(wl))
            for mm in range(int(tk * 30) - 1, int(tk * 30) + 3):
                w = wl + mm * step
                a = cantk_model(fbits(tkf), dbits(w), fbits(la))
                b = cantk_model(fbits(tkf), dbits(w), fbits(la), "float")
                if a != b and hits < 6:
                    found.append(("tk%g-launch%d-tick%d" % (tk, start, mm), fbits(tkf), dbits(w), fbits(la)))
                    hits += 1
    out += found[:want]
    # controls: same decision under every variant (both sides of the boundary)
    for tk, wl, mm in ((0.5, 10.0, 14), (0.5, 10.0, 16), (1.0, 1234.5, 29), (1.0, 1234.5, 31), (0.2, 0.0, 6)):
        la = bitsf(fbits(wl))
        w = wl + mm * step
        out.append(("control-tk%g-%g-%d" % (tk, wl, mm), fbits(tk), dbits(w), fbits(la)))
    # exact equality (tk > diff false; >= true): 100.5 - 100.0 = 0.5
    out.append(("equal-0.5", fbits(0.5), dbits(100.5), fbits(100.0)))
    out.append(("equal-1.0", fbits(1.0), dbits(4097.0), fbits(4096.0)))
    # extended vs double: 1 - 2^-60 (exact in 64 bits, 1.0 in binary64)
    out.append(("ext-vs-double-1", fbits(1.0), dbits(1.0), fbits(2.0 ** -60)))
    out.append(("ext-vs-double-0.5", fbits(0.5), dbits(0.5), fbits(2.0 ** -70)))
    # tk == -1 disables expiry (returns 1 whatever the times, NaN included)
    out.append(("tk-minus1", 0xBF800000, dbits(5000.0), fbits(1.0)))
    out.append(("tk-minus1-nan-time", 0xBF800000, 0x7FF8000000000000, fbits(1.0)))
    out.append(("tk-minus1-minus-ulp", 0xBF800001, dbits(5000.0), fbits(1.0)))
    out.append(("tk-zero-future-launch", 0, dbits(10.0), fbits(10.5)))
    out.append(("tk-minus-0.5", fbits(-0.5), dbits(10.0), fbits(10.25)))
    # unordered
    out.append(("tk-nan", 0x7FC00000, dbits(10.0), fbits(9.9)))
    out.append(("time-nan", fbits(0.5), 0x7FF8000000000000, fbits(9.9)))
    out.append(("launch-nan", fbits(0.5), dbits(10.0), 0x7FC00000))
    out.append(("launch-inf", fbits(0.5), dbits(10.0), 0x7F800000))
    out.append(("time-beyond-float", fbits(0.1), dbits(3.5e38), fbits(3.4e38)))
    return out


# == getReloadTimeLeftInPercent =====================================================================
def reload_left_model(reloading, done, tick, ticks, variant="retail"):
    """-> Fraction, float nan/inf or 0.0 (the st(0) value)."""
    if not reloading:
        return 0.0
    if variant == "signed":
        a, b = s32(done - tick), s32(ticks)
    else:
        a, b = (done - tick) & M, ticks & M
    if b == 0:
        return float("nan") if a == 0 else (float("inf") if a > 0 else float("-inf"))
    if variant == "float-div":
        return f32r(f32r(F(a)) / f32r(F(b)))
    return ext(F(a) / F(b))


RELOAD_VARIANTS = ["signed", "float-div"]


def reload_left_cases():
    c = []
    add = lambda cid, rel, done, tick, ticks: c.append((cid, rel, done & M, tick & M, ticks & M))
    add("half", 1, 1000, 970, 60)
    add("third", 1, 1000, 980, 60)
    add("start", 1, 1060, 1000, 60)
    add("zero-left", 1, 1000, 1000, 60)
    add("not-reloading", 0, 1000, 970, 60)
    add("not-reloading-expired", 0, 1000, 1500, 60)
    # expired while still reloading: unsigned difference wraps (ELF zero-extends: ~7e7 * ...)
    add("expired-1", 1, 1000, 1001, 60)
    add("expired-30", 1, 1000, 1030, 60)
    add("expired-big", 1, 1000, 1000 + 0x7FFFFFFF, 90)
    add("tick-wrap", 1, 5, 0xFFFFFFF0, 60)
    add("tick-wrap-done-high", 1, 0xFFFFFFF0, 0xFFFFFF00, 300)
    # negative template ticks: zero-extended denominator
    add("ticks-negative", 1, 1000, 970, -60)
    add("ticks-minus1", 1, 1000, 970, -1)
    add("ticks-2^31", 1, 1000, 970, 0x80000000)
    # division by zero (masked): +inf, and 0/0 (indefinite)
    add("ticks-zero", 1, 1000, 970, 0)
    add("ticks-zero-zero", 1, 1000, 1000, 0)
    # quotients that binary32 operands round (numerator or denominator beyond 2^24)
    add("num-2^24+1", 1, 16777217 + 10, 10, 3)
    add("num-2^24+3-den-7", 1, 16777219, 0, 7)
    add("den-2^24+1", 1, 33554435, 0, 16777217)
    add("both-big", 1, 0x7FFFFFFF, 0, 0x7FFFFFFD)
    add("one-third", 1, 1, 0, 3)
    add("two-thirds-big", 1, 0xAAAAAAAA, 0, 0xFFFFFFFF)
    add("ratio-near-1", 1, 0x01000001, 0, 0x01000003)
    return c


# == refillPercent ==================================================================================
C001 = F(bitsf(0x3C23D70A))


def refill_model(c, variant="retail"):
    """-> dict(result bits, carry bits, last, mags, byte4d, calls)."""
    mags = [s32(v) for v in c["mags"]]
    nm, ms = s32(c["nmags"]), s32(c["magsize"])
    bullets = nm in (1, -1)
    pct = bitsf(_w(c["pct"]))
    carry_bits = _w(c["carry"])
    last, tick = c["last"] & M, c["tick"] & M
    state = {"carry": carry_bits, "last": last, "byte4d": 1, "calls": []}

    def needs():
        if ms == -1:
            return False
        if bullets:
            return mags[0] < ms
        if nm == -1:
            return False
        cnt = len(mags)
        if cnt and mags[0] == 0:
            cnt -= 1
        return cnt < nm

    def internal(amount, test):
        if bullets:
            room = (ms - mags[0]) & M
            if amount >= room:
                rem = amount - room
                if not test:
                    mags[0] = ms
                    state["byte4d"] = 0
            else:
                if not (variant == "test-no-mag-change" and test):
                    mags[0] = s32(mags[0] + amount)
                rem = 0
            return rem
        size = len(mags)
        e = size
        if size and mags[0] == 0 and ms > 0:
            e = size - 1
        n = nm - e
        if n <= 0 or amount == 0:
            return amount
        while True:
            if not test:
                mags.append(ms)
            n -= 1
            amount = (amount - 1) & M
            if n <= 0 or amount == 0:
                break
        return amount

    def finish(result_bits):
        return dict(result=result_bits, carry=state["carry"], last=state["last"],
                    mags=[v & M for v in mags], byte4d=state["byte4d"], calls=state["calls"])

    if not needs():
        return finish(_w(c["pct"]))
    keep = ((last + 30) & M) >= tick
    if variant == "window-signed":
        keep = s32(last + 30) >= s32(tick)
    elif variant == "window-diff":
        keep = ((tick - last) & M) <= 30
    carry = bitsf(carry_bits) if keep else 0.0
    maxr = (ms if bullets else nm) & M
    if variant == "max-signed":
        maxr = s32(maxr)
    if not math.isfinite(pct):
        s = pct * float(C001)
        amount = s * maxr
        total = amount + carry
        amount_f, total_f = amount, total
    else:
        if variant == "s-unstored":
            amount_f = f32r(F(maxr) * F(pct) * C001)
        else:
            s = f32r(F(pct) * C001)
            if variant == "max-float":
                amount_f = f32r(f32r(F(maxr)) * s)
            else:
                amount_f = f32r(F(maxr) * s)
        if variant == "sum-exact":
            total_f = f32r(amount_f + F(carry))
        else:
            total_f = f32r(ext(amount_f + F(carry)))
        amount_f, total_f = float(amount_f), float(total_f)
    result_bits = _w(c["pct"])
    whole = 0
    over = (total_f >= 1.0) if variant == "threshold-ge" else (total_f > 1.0)
    if over:
        whole = int(total_f) if total_f < 2.0 ** 31 else 0x80000000
        fw = float(f32r(F(s32(whole))))
        total_f = float(f32r(ext(F(total_f) - F(fw)))) if math.isfinite(total_f) else total_f - fw
        if whole:
            rem = internal(whole, c["test"])
            result_bits = f32_of(F(rem))
    cur_carry = bitsf(state["carry"])
    if total_f > cur_carry:
        result_bits = 0
    else:
        w = s32(whole) if variant == "final-signed" else whole
        rv = bitsf(result_bits)
        if not math.isnan(rv) and (float(f32r(F(w))) if variant == "final-signed" else w) > rv:
            result_bits = 0
    if c["test"]:
        if amount_f > 0 and variant != "test-returns-result":
            return finish(0)
        return finish(result_bits)
    if whole and c.get("player") and c.get("server"):
        state["calls"].append(("linkedObject", "0x230", tick, 0))
    state["carry"] = fbits(total_f)
    if amount_f > 0.0:
        state["last"] = tick
    return finish(result_bits)


REFILL_VARIANTS = ["final-signed", "max-signed", "max-float", "s-unstored", "window-signed", "window-diff",
                   "threshold-ge", "test-returns-result", "test-no-mag-change"]


def _w(h):
    return int(h, 16) if isinstance(h, str) else h


def refill_cases():
    cs = []

    def add(cid, pct, test=False, mags=(5,), nmags=1, magsize=30, last=0, carry=0.0, tick=1000, **kw):
        d = dict(id=cid, pct="%08x" % (fbits(pct) if isinstance(pct, float) else pct), test=test,
                 mags=[m & M for m in mags], nmags=nmags & M, magsize=magsize & M, last=last & M,
                 carry="%08x" % (fbits(carry) if isinstance(carry, float) else carry), tick=tick & M)
        d.update(kw)
        cs.append(d)
    # ordinary bullets refills (nmags 1: shouldRefillBullets), carry window inside / outside
    add("bullets-50pct", 50.0)
    add("bullets-10pct", 10.0, mags=(29,))
    add("bullets-3.3pct-carry-kept", 3.3, last=980, carry=0.6)
    add("bullets-3.3pct-carry-dropped", 3.3, last=900, carry=0.6)
    add("bullets-window-edge-kept", 2.0, last=970, carry=0.75, tick=1000)
    add("bullets-window-edge-dropped", 2.0, last=969, carry=0.75, tick=1000)
    add("bullets-window-wrap-kept", 2.0, last=0xFFFFFFF0, carry=0.75, tick=5)
    add("bullets-window-wrap-dropped", 2.0, last=0xFFFFFFF0, carry=0.75, tick=0xFFFFFFF5)
    add("bullets-window-signed", 2.0, last=0x7FFFFFF0, carry=0.75, tick=0x7FFFFFF5)
    add("bullets-below-one", 1.0, carry=0.5, last=995)
    add("bullets-exactly-one", 1.0 / 30.0 * 100.0, mags=(0,), magsize=30, carry=0.0)
    add("bullets-total-1.0", bitsf(0x40555555), carry=0.0)
    add("bullets-nmags-minus1", 20.0, nmags=-1)
    add("bullets-full-no-refill", 50.0, mags=(30,))
    add("bullets-overfill", 200.0, mags=(25,))
    add("bullets-test-partial", 10.0, test=True, mags=(10,))
    add("bullets-test-overfill", 200.0, test=True, mags=(25,))
    add("bullets-test-zero-pct", 0.0, test=True, mags=(10,))
    add("bullets-test-negative", -50.0, test=True, mags=(10,))
    add("bullets-negative-pct", -50.0, mags=(10,), carry=2.5, last=999)
    add("bullets-linked-player", 50.0, mags=(5,), player=1, server=1)
    add("bullets-linked-player-client", 50.0, mags=(5,), player=1, server=0)
    # magazine size beyond 2^24 (binary32 rounds the size; ELF multiplies the exact zero-extended word)
    add("bullets-size-2^24+1", 100.0, mags=(0,), magsize=16777217)
    add("bullets-size-2^24+3", 37.0, mags=(1,), magsize=16777219)
    add("bullets-size-big-odd", 61.0, mags=(7,), magsize=123456789)
    # negative magazine size: zero-extended (4294967294 * s)
    add("bullets-size-minus2", 1e-6, mags=(-5,), magsize=-2)
    add("bullets-size-minus2-test", 1e-6, test=True, mags=(-5,), magsize=-2)
    add("bullets-size-minus100", 3e-7, mags=(-200,), magsize=-100)
    # pct * 0.01 stored to binary32 before the product
    add("bullets-pct-stored-1", 33.333332, mags=(0,), magsize=3000)
    add("bullets-pct-stored-2", 7.77, mags=(0,), magsize=99999)
    add("bullets-pct-stored-3", 0.3, mags=(0,), magsize=1000)
    add("bullets-pct-stored-4", 12.34567, mags=(0,), magsize=777777)
    # indefinite conversion (total >= 2^31) and the exact-whole comparison; carry above total keeps the
    # second test reachable
    add("indefinite-room-1000-300pct", 300.0, mags=(1000000000,), magsize=1000001000, carry=1e20, last=0, tick=5000)
    add("indefinite-room-64-300pct", 300.0, mags=(1000000000,), magsize=1000000064, carry=1e20, last=0, tick=5000)
    add("indefinite-room-5000-300pct-test", 300.0, test=True, mags=(1000000000,), magsize=1000005000, carry=1e20, last=0, tick=5000)
    add("bullets-test-small", 2.0, test=True, mags=(10,), carry=5.0, last=0, tick=5000)
    add("bullets-small-kept", 2.0, mags=(10,), carry=5.0, last=0, tick=5000)
    add("bullets-test-small-negative", -2.0, test=True, mags=(10,), carry=5.0, last=0, tick=5000)
    add("indefinite-room-1000", 100.0, mags=(1000000000,), magsize=1000001000, carry=1e20, last=0, tick=5000)
    add("indefinite-room-10", 100.0, mags=(1000000000,), magsize=1000000010, carry=1e20, last=0, tick=5000)
    add("indefinite-room-1000-test", 100.0, test=True, mags=(1000000000,), magsize=1000001000, carry=1e20, last=0, tick=5000)
    add("big-whole-room-1", 100.0, mags=(16777216,), magsize=16777217, carry=1e20, last=0, tick=5000)
    add("big-whole-exact", 3.0e9 / 4294967294 * 100, mags=(-5,), magsize=-2, carry=1e20, last=0, tick=5000)
    # extended sum then binary32 (carry far below the amount)
    add("sum-gap-1", 99.0, mags=(0,), magsize=16777215, carry=bitsf(0x33800001), last=999)
    add("sum-gap-2", 50.0, mags=(0,), magsize=33554431, carry=bitsf(0x34000001), last=999)
    # magazine mode (nmags 4, magazine size 30)
    add("mags-one-missing", 25.0, mags=(30, 30, 30), nmags=4)
    add("mags-empty-current", 50.0, mags=(0, 30), nmags=4)
    add("mags-two-missing-carry", 30.0, mags=(30, 30), nmags=4, carry=0.9, last=990)
    add("mags-test", 50.0, test=True, mags=(30,), nmags=4)
    add("mags-size-zero-empty", 50.0, mags=(0, 30), nmags=4, magsize=0)
    add("mags-over", 300.0, mags=(30,), nmags=4)
    add("mags-nmags-big", 2e-7, mags=(30,), nmags=0x7FFFFFFF)
    # NaN / inf percent
    add("pct-nan", 0x7FC00000, mags=(5,))
    add("pct-inf", 0x7F800000, mags=(5,), carry=1e30)
    add("pct-tiny", 1e-40, mags=(5,), carry=0.25, last=999)
    return cs


# == WeaponBasedRecoilComp::postFire timers =========================================================
def trunc64_low(v):
    """FISTP QWORD under a truncating control word; low word. v Fraction or float."""
    if isinstance(v, float):
        return 0  # NaN / inf: integer indefinite 0x8000000000000000, low word 0
    i = int(v)  # toward zero
    if not -(1 << 63) <= i < (1 << 63):
        return 0
    return i & M


def recoil_timer_model(tick, period_b, gb_b, variant="retail"):
    p, g = bitsf(period_b), bitsf(gb_b)
    if not (math.isfinite(p) and math.isfinite(g)):
        r1 = trunc64_low(p * 30.0 * 0.5) if math.isfinite(p) else 0
        r2 = trunc64_low(30.0 * g) if math.isfinite(g) else 0
    elif variant == "float-product":
        r1 = _cvtt(f32r(f32r(F(p) * 30) * F(1, 2)))
        r2 = _cvtt(f32r(F(g) * 30))
    elif variant == "nearest":
        r1 = int(rnd_int(ext(ext(F(p) * 30) * F(1, 2)))) & M
        r2 = int(rnd_int(ext(F(g) * 30))) & M
    elif variant == "int32-conv":
        r1 = _cvtt(ext(ext(F(p) * 30) * F(1, 2)))
        r2 = _cvtt(ext(F(g) * 30))
    else:
        r1 = trunc64_low(ext(ext(F(p) * 30) * F(1, 2)))
        r2 = trunc64_low(ext(F(g) * 30))
    e1 = (tick + r1) & M
    e2 = ((tick if variant == "ret-from-tick" else e1) + r2) & M
    return e1, e2


def _cvtt(v):
    i = int(v)
    if not -(1 << 31) <= i < (1 << 31):
        return 0x80000000
    return i & M


def rnd_int(v):
    n = math.floor(v)
    r = v - n
    if r > F(1, 2) or (r == F(1, 2) and n % 2):
        n += 1
    return n


RECOIL_VARIANTS = ["float-product", "nearest", "int32-conv", "ret-from-tick"]


def recoil_timer_cases():
    cs = []
    def add(cid, tick, p, g):
        pb = fbits(p) if isinstance(p, float) else p
        gbb = fbits(g) if isinstance(g, float) else g
        cs.append((cid, tick & M, "%08x" % pb, "%08x" % gbb))
    add("period0.1-gb0.7", 1000, 0.1, 0.7)
    add("period0.2-gb0.3", 1000, 0.2, 0.3)
    add("period-below-2/30", 1000, bitsf(fbits(2.0 / 30.0) - 1), 0.1)
    add("period-2/30", 1000, 2.0 / 30.0, bitsf(fbits(1.0 / 30.0) - 1))
    add("period-below-4/30", 50000, bitsf(fbits(4.0 / 30.0) - 1), bitsf(fbits(3.0 / 30.0) - 1))
    add("period-below-0.4", 7, bitsf(0x3ECCCCCC), 0.7)
    add("period1.0-gb0.5", 123, 1.0, 0.5)
    add("period0.7-gb0.7", 123, 0.7, 0.7)
    add("period0.35-gb1.1", 99, 0.35, 1.1)
    add("period-round-up-half", 0, 0.05, 0.05)      # 0.75 / 1.5: nearest differs
    add("period-0.1666", 0, bitsf(fbits(1.0 / 6.0)), bitsf(fbits(1.0 / 6.0)))  # 2.5 / 5
    add("period0.3-gb0.9", 77, 0.3, 0.9)
    add("negative-period", 1000, -0.125, -0.7)      # -1.875 -> -1 ; -21 -> -20
    add("negative-small", 1000, -0.01, -0.02)
    add("zero", 1000, 0.0, 0.0)
    add("minus-zero", 1000, 0x80000000, 0x80000000)
    add("tick-wrap", 0xFFFFFFF0, 1.0, 1.0)
    add("big-1e9", 1000, 1e9, 1e9)                   # beyond 2^31: FISTP QWORD low word
    add("big-2^31/15", 1000, bitsf(fbits(2.0 ** 31 / 15)), bitsf(fbits(2.0 ** 31 / 30)))
    add("big-just-below-2^31", 1000, bitsf(fbits(2.0 ** 31 / 15) - 1), bitsf(fbits(2.0 ** 31 / 30) - 1))
    add("huge-1e30", 1000, 1e30, -1e30)
    add("nan", 1000, 0x7FC00000, 0x7FC00000)
    add("inf", 1000, 0x7F800000, 0xFF800000)
    add("period-0.0333-gb-0.0333", 5, bitsf(0x3D088889), bitsf(0x3D088889))
    add("period-0.2333", 5, bitsf(fbits(7.0 / 30.0)), bitsf(fbits(7.0 / 30.0)))
    add("period-0.4667", 5, bitsf(fbits(14.0 / 30.0)), bitsf(fbits(14.0 / 30.0)))
    return cs


# == verification ===================================================================================
def _f80_to_bits32(h):
    v = ext80(h)
    return f32_of(v) if not isinstance(v, float) else fbits(v)


def verify(path):
    recs = [json.loads(l) for l in open(path) if '"suite":"arith.' in l]
    by = {}
    for r in recs:
        by.setdefault(r["suite"], []).append(r)
    bad = 0
    # canTK
    rs = by.get("arith.canTK", [])
    cnt = {v: 0 for v in CANTK_VARIANTS}
    for r in rs:
        i = r["in"]
        args = (int(i["tk_tmpl_0x1ac"], 16), int(i["world_time"], 16), int(i["launch_time_0x190"], 16))
        if cantk_model(*args) != r["out"]["eax"]:
            bad += 1; print("MODEL canTK", r["id"], r["out"]["eax"])
        for v in CANTK_VARIANTS:
            cnt[v] += cantk_model(*args, variant=v) != r["out"]["eax"]
    print("arith.canTK %d records; variants wrong in: %s" % (len(rs), cnt))
    # reloadLeft
    rs = by.get("arith.reloadLeft", [])
    cnt = {v: 0 for v in RELOAD_VARIANTS}
    for r in rs:
        i = r["in"]
        args = (i["is_reloading_0xc8"], int(i["reload_done_0x2c"], 16), int(i["tick"], 16), int(i["reload_ticks_tmpl_0x10"], 16))
        got = ext80(r["out"]["st0"])
        want = reload_left_model(*args)
        same = (isinstance(got, float) and isinstance(want, float) and (got == want or (math.isnan(got) and math.isnan(want)))) or \
               (not isinstance(got, float) and not isinstance(want, float) and got == want) or \
               (want == 0 and got == 0)
        if not same:
            bad += 1; print("MODEL reloadLeft", r["id"], got, want)
        rb = _f80_to_bits32(r["out"]["st0"])
        for v in RELOAD_VARIANTS:
            w = reload_left_model(*args, variant=v)
            cnt[v] += (fbits(w) if isinstance(w, float) else f32_of(w)) != rb
    print("arith.reloadLeft %d records; variants wrong (binary32 return) in: %s" % (len(rs), cnt))
    # refillPercent
    rs = by.get("arith.refillPercent", [])
    cnt = {v: 0 for v in REFILL_VARIANTS}
    cases = {c["id"]: c for c in refill_cases()}
    for r in rs:
        c = cases[r["id"]]
        o = r["out"]
        rb = _f80_to_bits32(o["st0"])
        changed = dict((k, v) for k, v in o["changed_words"])
        carry = int(changed.get("0x3c", c["carry"]), 16)
        last = int(changed.get("0x38", "%08x" % c["last"]), 16)
        mags = [int(x, 16) for x in o["magazines"]]
        b4d = (int(changed["0x4c"], 16) >> 8) & 0xFF if "0x4c" in changed else 1
        calls = [x for x in o["calls"] if x[0] == "linkedObject"]
        def key(mm):
            return (mm["result"], mm["carry"], mm["last"], mm["mags"], mm["byte4d"], len(mm["calls"]))
        rec = (rb, carry, last, mags, b4d, len(calls))
        if key(refill_model(c)) != rec:
            bad += 1; print("MODEL refill", r["id"], rec, key(refill_model(c)))
        for v in REFILL_VARIANTS:
            cnt[v] += key(refill_model(c, v)) != rec
    print("arith.refillPercent %d records; variants wrong in: %s" % (len(rs), cnt))
    # recoil timers
    rs = by.get("arith.recoilTimers", [])
    cnt = {v: 0 for v in RECOIL_VARIANTS}
    for r in rs:
        i, o = r["in"], r["out"]
        args = (int(i["tick"], 16), int(i["recoil_period_tmpl_0x1c"], 16), int(i["return_period_tmpl_0x20"], 16))
        rec = (int(o["recoil_end_0x6c"], 16), int(o["return_end_0x70"], 16))
        if recoil_timer_model(*args) != rec:
            bad += 1; print("MODEL recoilTimers", r["id"], rec, recoil_timer_model(*args))
        for v in RECOIL_VARIANTS:
            cnt[v] += recoil_timer_model(*args, variant=v) != rec
    print("arith.recoilTimers %d records; variants wrong in: %s" % (len(rs), cnt))
    bad += verify2(by)
    bad += verify3(by)
    bad += verify4(by)
    print("model mismatches: %d" % bad)
    return bad


def _changed_map(o):
    return dict((k, v) for k, v in o["changed_words"])


def verify2(by):
    bad = 0
    # updateDeviation: +0x14 and +0x18
    rs, cnt = by.get("arith.updateDeviation", []), {v: 0 for v in UPD_DEV_VARIANTS}
    for r in rs:
        c = dict(r["in"]); ch = _changed_map(r["out"])
        rec = (int(ch.get("0x14", "a5a5a5a5"), 16), int(ch.get("0x18", c["f18"]), 16))
        if upd_dev_model(c) != rec:
            bad += 1; print("MODEL updateDeviation", r["id"], ["%08x" % x for x in rec], ["%08x" % x for x in upd_dev_model(c)])
        for v in UPD_DEV_VARIANTS:
            cnt[v] += upd_dev_model(c, v) != rec
    print("arith.updateDeviation %d records; variants wrong in: %s" % (len(rs), cnt))
    # doReload
    rs, cnt = by.get("arith.doReload", []), {v: 0 for v in DO_RELOAD_VARIANTS}
    for r in rs:
        c = dict(r["in"]); ch = _changed_map(r["out"])
        g = lambda off, d: int(ch.get(off, "%08x" % d), 16)
        b4c = g("0x4c", 0x01010101); b50 = g("0x50", 0xA5A5A501)
        rec = dict(change=g("0x28", c["change"]), done=g("0x2c", c["done"]), left=s32(g("0x40", c["left"])),
                   state=g("0x48", c["state"]), swapped=b4c & 0xFF, pending=b50 & 0xFF)
        if do_reload_model(c) != rec:
            bad += 1; print("MODEL doReload", r["id"], rec, do_reload_model(c))
        for v in DO_RELOAD_VARIANTS:
            cnt[v] += do_reload_model(c, v) != rec
    print("arith.doReload %d records; variants wrong in: %s" % (len(rs), cnt))
    # totalReload: st0 bits as binary32
    rs, cnt = by.get("arith.totalReload", []), {v: 0 for v in TOTAL_VARIANTS}
    def tb(x):
        w = x[1]
        return fbits(w) if isinstance(w, float) else f32_of(w)
    for r in rs:
        c = dict(r["in"]); got = _f80_to_bits32(r["out"]["st0"])
        if tb(total_reload_model(c)) != got:
            bad += 1; print("MODEL totalReload", r["id"], "%08x" % got, total_reload_model(c))
        for v in TOTAL_VARIANTS:
            cnt[v] += tb(total_reload_model(c, v)) != got
    print("arith.totalReload %d records; variants wrong in: %s" % (len(rs), cnt))
    # coolWeapon
    rs, cnt = by.get("arith.coolWeapon", []), {v: 0 for v in COOL_VARIANTS}
    for r in rs:
        c = dict(r["in"]); ch = _changed_map(r["out"])
        rec = dict(heat=int(ch.get("0x1a0", "a5a5a5a5"), 16), baseline=int(ch.get("0x1a4", c["baseline"]), 16),
                   heat_tick=int(ch.get("0x1a8", "%08x" % c["heat_tick"]), 16))
        if cool_model(c) != rec:
            bad += 1; print("MODEL coolWeapon", r["id"], rec, cool_model(c))
        for v in COOL_VARIANTS:
            cnt[v] += cool_model(c, v) != rec
    print("arith.coolWeapon %d records; variants wrong in: %s" % (len(rs), cnt))
    return bad




# == SoldierDeviationComp::updateDeviation, no-owner arm (0x0825E035..0x0825E07A) ==================
# fire +0x18 -= template +0x0C unless the third argument is set (clamped at 0 on the extended
# difference); +0x14 = ((((((+0x18 + tmpl +0x14) + +0x34) + +0x30) + +0x38) * +0x3C) * +0x40), one store.
def upd_dev_model(c, variant="retail"):
    f = {k: F(bitsf(int(v, 16))) for k, v in c.items() if k.startswith("f") or k.startswith("t")}
    fire = f["f18"]
    if not c["skip_decay"]:
        d = fire - f["t0c"]
        fire = f32r(d) if not (0 > d) else F(0)
    R = (lambda x: f32r(x)) if variant == "float-steps" else ext
    if variant == "turn-first":
        s = R(R(R(R(fire + f["t14"]) + f["f30"]) + f["f34"]) + f["f38"])
    elif variant == "min-last":
        s = R(R(R(R(fire + f["f34"]) + f["f30"]) + f["f38"]) + f["t14"])
    else:
        s = R(R(R(R(fire + f["t14"]) + f["f34"]) + f["f30"]) + f["f38"])
    if variant == "mods-product":
        s = R(s * R(f["f3c"] * f["f40"]))
    elif variant == "zoom-first":
        s = R(R(s * f["f40"]) * f["f3c"])
    else:
        s = R(R(s * f["f3c"]) * f["f40"])
    return f32_of(s), f32_of(fire)


UPD_DEV_VARIANTS = ["float-steps", "turn-first", "min-last"]


def upd_dev_cases():
    import random
    rnd_ = random.Random(0x0825DFE0)
    out = []
    keys = ["f18", "t0c", "t14", "f30", "f34", "f38", "f3c", "f40"]

    def mk(cid, vals, skip=0):
        out.append(dict(id=cid, skip_decay=skip, **{k: "%08x" % (fbits(v) if isinstance(v, float) else v) for k, v in zip(keys, vals)}))
    # hand-made: extended association (magnitudes 2^66 apart), binary32 midpoints, decay clamp
    mk("assoc-big-speed-turn", [1e20, 0.0, 0.0, -1e20, 1.0, 0.5, 1.0, 1.0], 1)
    mk("assoc-big-turn-speed", [1e20, 0.0, 0.0, 1.0, -1e20, 0.5, 1.0, 1.0], 1)
    mk("assoc-min-big", [3e19, 0.0, -3e19, 2.0, 0.25, 0.125, 1.0, 1.0], 1)
    mk("midpoint-steps", [1.0, 0.0, 2.0 ** -24, 2.0 ** -25, 2.0 ** -26, 0.0, 1.0, 1.0], 1)
    mk("midpoint-mods", [1.0, 0.0, 2.0 ** -23, 0.0, 0.0, 0.0, bitsf(0x3F800001), bitsf(0x3F7FFFFF)], 1)
    mk("decay-clamped", [0.25, 0.5, 0.1, 0.2, 0.3, 0.4, 1.5, 0.75], 0)
    mk("decay-exact-zero", [0.5, 0.5, 0.1, 0.2, 0.3, 0.4, 1.5, 0.75], 0)
    mk("decay-positive", [2.5, 0.125, 0.1, 0.2, 0.3, 0.4, 1.5, 0.75], 0)
    mk("decay-skipped", [0.25, 0.5, 0.1, 0.2, 0.3, 0.4, 1.5, 0.75], 1)
    mk("decay-tiny-negative", [bitsf(1), bitsf(2), 0.0, 0.0, 0.0, 0.0, 1.0, 1.0], 0)
    mk("all-zero", [0.0] * 8, 0)
    mk("plain", [0.6, 0.05, 0.15, 0.3, 0.45, 0.2, 1.0, 0.8], 0)
    mk("overflow-mods", [3e38, 0.0, 3e38, 0.0, 0.0, 0.0, 2.0, 0.25], 1)

    # random search: magnitudes mixed so that binary32 steps and the association matter
    def rv():
        k = rnd_.random()
        if k < 0.3:
            return rnd_.uniform(0, 4)
        if k < 0.55:
            return rnd_.choice([1, -1]) * rnd_.uniform(0, 1) * 2.0 ** rnd_.randint(-30, 30)
        if k < 0.7:
            return rnd_.choice([1, -1]) * 2.0 ** rnd_.randint(55, 70) * rnd_.uniform(1, 2)
        return bitsf(fbits(1.0) + rnd_.randint(-3, 3)) * rnd_.choice([1, 2 ** -24, 2 ** -25, 2 ** 24])
    have = {v: 0 for v in UPD_DEV_VARIANTS}
    tries = 0
    while min(have.values()) < 8 and tries < 30000:
        tries += 1
        vals = [bitsf(fbits(rv())) for _ in range(6)] + [bitsf(fbits(rnd_.uniform(0.5, 2.0))), bitsf(fbits(rnd_.uniform(0.5, 2.0)))]
        c = dict(skip_decay=rnd_.randint(0, 1), **{k: "%08x" % fbits(v) for k, v in zip(keys, vals)})
        try:
            base = upd_dev_model(c)
        except (OverflowError, ValueError):
            continue
        hit = [v for v in UPD_DEV_VARIANTS if upd_dev_model(c, v) != base and have[v] < 8]
        if hit:
            for v in hit:
                have[v] += 1
            c["id"] = "search-%03d-%s" % (len(out), "+".join(hit))
            out.append(c)
    return out


# == AmmoComp::doReload (0x08257AF0) ================================================================
def do_reload_model(c, variant="retail"):
    start, t10, t18, t20 = c["start"] & M, c["t10"] & M, c["t18"] & M, c["t20"] & M
    t24 = bitsf(int(c["t24"], 16))
    amount, left, total = s32(c["t3c"]), s32(c["left"]), s32(c["total"])
    st = dict(change=c["change"] & M, done=c["done"] & M, left=left, state=c["state"], swapped=1, pending=1)

    def conv():
        base = s32(t10) if variant == "signed-ticks" else t10
        if not math.isfinite(t24):
            return 0
        if variant == "float-product":
            p = f32r(f32r(F(base)) * F(t24))
        else:
            p = ext(F(base) * F(t24))
        if variant == "nearest":
            return int(rnd_int(p)) & M
        i = int(p)
        if variant == "int32-conv":
            return i & M if -(1 << 31) <= i < (1 << 31) else 0x80000000
        return i & M if -(1 << 63) <= i < (1 << 63) else 0
    if amount == 0:
        st.update(state=3, swapped=0, change=(start + conv()) & M, done=(start + t10) & M)
    elif left == total:
        st.update(state=4, swapped=0, change=(t18 + start + conv()) & M, done=(start + t10 + t18) & M)
    elif left == 0:
        st.update(state=6, swapped=1, done=(start + t20) & M)
    else:
        st.update(state=5, swapped=0, change=(start + conv()) & M, done=(start + t10) & M)
    n = s32(left - 1)
    st["left"] = n if n > 0 else 0
    st["pending"] = 0
    return st


DO_RELOAD_VARIANTS = ["signed-ticks", "float-product", "nearest", "int32-conv"]


def do_reload_cases():
    cs = []

    def add(cid, start=1000, t10=60, t18=15, t20=45, t24=0.5, t3c=0, left=0, total=0, change=0xA5A5A5A5,
            done=0xA5A5A5A5, state=2):
        cs.append(dict(id=cid, start=start & M, t10=t10 & M, t18=t18 & M, t20=t20 & M,
                       t24="%08x" % (fbits(t24) if isinstance(t24, float) else t24), t3c=t3c & M, left=left & M,
                       total=total & M, change=change & M, done=done & M, state=state))
    add("mag-half")
    add("mag-0.7", t24=0.7)
    add("mag-0.7-t10-30", t10=30, t24=0.7)
    add("mag-0.333-t10-90", t10=90, t24=bitsf(fbits(1 / 3.0)))
    add("mag-0.1-t10-70", t10=70, t24=0.1)
    add("mag-just-below-1/3-t10-3", t10=3, t24=bitsf(fbits(1 / 3.0) + 1))
    add("mag-big-ticks", t10=16777217, t24=0.5)
    add("mag-big-ticks-odd", t10=33554433, t24=bitsf(0x3F7FFFFF))
    add("mag-negative-ticks", t10=-60, t24=0.5)
    add("mag-negative-fraction", t24=-0.25)
    add("mag-fraction-2^32", t10=0x7FFFFFFF, t24=4.0)
    add("mag-fraction-nan", t24=0x7FC00000)
    add("mag-wrap-start", start=0xFFFFFFF0, t10=60, t24=0.5)
    add("shell-first", t3c=1, left=4, total=4, t24=0.7)
    add("shell-first-big", t3c=1, left=2, total=2, t10=16777217, t24=bitsf(0x3F333333))
    add("shell-middle", t3c=1, left=3, total=5, t24=0.7)
    add("shell-middle-last-step", t3c=1, left=1, total=5, t24=0.7)
    add("shell-last", t3c=1, left=0, total=5)
    add("shell-negative-left", t3c=1, left=-2, total=5, t24=0.3)
    add("shell-amount-negative", t3c=-1, left=2, total=2, t24=0.3)
    add("shell-0.3-t10-10", t3c=2, left=3, total=6, t10=10, t24=0.3)
    add("mag-0.3-t10-10", t10=10, t24=0.3)
    add("mag-0.9-t10-10", t10=10, t24=0.9)
    add("mag-round-half", t10=3, t24=0.5)
    return cs


# == AmmoComp::getTotalReloadTimeLeftInPercent (0x08257C80) =========================================
def total_reload_model(c, variant="retail"):
    t10, t30, start, tick = c["t10"] & M, c["t30"] & M, c["auto_start"] & M, c["tick"] & M
    num = (t10 + start - tick) & M
    if variant == "signed":
        num = s32(num)
    den = F(t10) + F(t30) if variant != "den-int32" else F(s32(t10 + t30))
    numf = f32r(F(num))
    if den == 0:
        q = float("nan") if numf == 0 else (float("inf") if numf > 0 else float("-inf"))
    elif variant == "unstored":
        q = f32r(F(num) / den)
    else:
        q = f32r(numf / den)
    if not c["auto"]:
        return ("manual", reload_left_model(c["reloading"], c["done"], tick, t10))
    if variant == "signed-expiry":
        alive = s32(t10 + start) >= s32(tick)
    else:
        alive = ((t10 + start) & M) >= tick
    return ("auto", q if alive else F(0))


TOTAL_VARIANTS = ["signed", "den-int32", "unstored", "signed-expiry"]


def total_reload_cases():
    cs = []

    def add(cid, t10=60, t30=60, start=0, tick=30, auto=1, reloading=0, done=0):
        cs.append(dict(id=cid, t10=t10 & M, t30=t30 & M, auto_start=start & M, tick=tick & M, auto=auto, reloading=reloading,
                       done=done & M))
    add("quarter")                                   # access_check's own case: 0.25
    add("start")
    add("half", t10=90, t30=30, start=100, tick=130)
    add("expired", t10=60, t30=0, start=0, tick=61)
    add("edge", t10=60, t30=0, start=0, tick=60)
    add("den-wrap", t10=0x7FFFFFFF, t30=0x7FFFFFFF, start=0, tick=0x7FFFFFFE)
    add("expiry-unsigned", t10=0x7FFFFFFF, t30=0x7FFFFFFF, start=0, tick=0x80000000)
    add("expiry-signed-differs", t10=0x7FFFFFF0, t30=10, start=0x20, tick=0x7FFFFFF5)
    add("num-2^24+1", t10=16777217, t30=3, start=0, tick=0)
    add("num-big-odd", t10=123456789, t30=7, start=0, tick=0)
    add("num-big-midway", t10=33554435, t30=1, start=0, tick=0)
    add("den-zero", t10=0, t30=0, start=10, tick=5)
    add("t30-negative", t10=60, t30=-30, start=0, tick=10)
    add("start-wrap", t10=60, t30=60, start=0xFFFFFFF0, tick=0xFFFFFFF8)
    add("manual-not-reloading", auto=0)
    add("manual-reloading", auto=0, reloading=1, done=50, tick=30)
    add("manual-reloading-expired", auto=0, reloading=1, done=20, tick=30)
    add("third", t10=40, t30=80, start=0, tick=0)
    add("num-wrap-alive", t10=0x7FFFFFF0, t30=16, start=0x80000000, tick=0x10)
    add("num-wrap-alive-2", t10=0x7FFFFFFF, t30=1, start=0x80000000, tick=0x7FFFFFFF)
    return cs


# == GenericFireArm::coolWeapon (0x082547E0) ========================================================
def cool_model(c, variant="retail"):
    tick, htick = c["tick"] & M, c["heat_tick"] & M
    base = F(bitsf(int(c["baseline"], 16)))
    rate = F(bitsf(int(c["rate"], 16)))
    d = (tick - htick) & M
    if variant == "signed":
        d = s32(d)
    if variant == "float-steps":
        h = f32r(base - f32r(f32r(f32r(F(d)) / 30) * rate))
    elif variant == "reciprocal":
        h = ext(base - ext(ext(F(d) * ext(F(1) / 30)) * rate))
    else:
        h = ext(base - ext(ext(F(d) / 30) * rate))
    if variant == "stored-compare":
        stored = f32r(h)
        heat = fbits(-0.0) if (stored == 0 and h < 0) else f32_of(h)
        if 0 > stored:
            heat = 0
    else:
        heat = 0 if 0 > h else f32_of(h)
    out = dict(heat=heat, baseline=int(c["baseline"], 16), heat_tick=htick)
    if c["server"]:
        out.update(baseline=heat, heat_tick=tick)
    return out


COOL_VARIANTS = ["signed", "float-steps"]


def cool_cases():
    cs = []

    def add(cid, tick, htick, base, rate, server=1):
        cs.append(dict(id=cid, tick=tick & M, heat_tick=htick & M, baseline="%08x" % (fbits(base) if isinstance(base, float) else base),
                       rate="%08x" % (fbits(rate) if isinstance(rate, float) else rate), server=server))
    add("one-second", 1030, 1000, 0.8, 0.1)
    add("one-tick", 1001, 1000, 0.5, 0.3)
    add("seven-ticks-0.7", 1007, 1000, 0.9, 0.7)
    add("client", 1007, 1000, 0.9, 0.7, 0)
    add("cooled-out", 2000, 1000, 0.5, 0.2)
    add("exact-zero", 1030, 1000, 0.25, 0.25)
    add("tick-wrap", 5, 0xFFFFFFF0, 0.9, 0.05)
    add("tick-before-heat", 990, 1000, 0.5, 0.01)
    add("tick-before-heat-neg-rate", 990, 1000, 0.5, -0.01)
    add("big-diff", 0x7FFFFFFF, 0, 1e9, 0.5)
    add("third-tick", 1010, 1000, bitsf(fbits(1 / 3.0)), 1.0)
    add("tiny-negative", 1001, 1000, bitsf(1), bitsf(fbits(30 * bitsf(1) * 1.0000001)))
    add("subnormal-edge", 1001, 1000, bitsf(3), bitsf(fbits(bitsf(3) * 30 * 1.4)))
    add("rate-big", 1013, 1000, 3e38, 3e38)
    add("ticks-1/30-ulps", 1003, 1000, bitsf(0x3DCCCCCD), bitsf(0x3F800001))
    add("ticks-7-rate-0.1", 1007, 1000, bitsf(0x3E3851EC), 0.1)
    add("ticks-11-rate-0.3", 1011, 1000, 0.11, 0.3)
    add("ticks-29-rate-0.9", 1029, 1000, 0.87, 0.9)
    return cs




# == GenericProjectile::getDamage (0x082848D0) =====================================================
def sqrt_round(x, rounder):
    """Correctly rounded square root of a Fraction (rounder = ext / f32r)."""
    if x <= 0:
        return F(0)
    import math as _m
    k = 0
    while True:
        scaled = x * F(4) ** k
        n = scaled.numerator // scaled.denominator
        if n.bit_length() >= 180:
            break
        k += 8
    s = _m.isqrt(n)
    exact = (s * s == n) and (scaled.denominator == 1 or scaled == n)
    v = F(s) + (0 if exact else F(1, 4))      # sticky: strictly between s and s+1
    return rounder(v / F(2) ** k)


def damage_model(c, variant="retail"):
    if math.isnan(bitsf(int(c["damage"], 16))):
        return int(c["damage"], 16)      # unordered: jb then jbe taken, the damage is returned
    g = lambda k: F(bitsf(int(c[k], 16)))
    d, dflt, mn, start, end = g("damage"), g("tmpl_default"), g("tmpl_min"), g("tmpl_start"), g("tmpl_end")
    L = [g("launch_x"), g("launch_y"), g("launch_z")]
    P = [g("point_x"), g("point_y"), g("point_z")]
    uw = g("underwater")
    minD = dflt if mn == -1 else mn
    if not minD < d:
        return f32_of(minD)
    if not start > 0:
        return f32_of(d)
    dx, dy, dz = (P[0] - L[0], P[1] - L[1], P[2] - L[2])
    if variant == "diff-stored":
        dx, dy, dz = f32r(dx), f32r(dy), f32r(dz)
    if variant == "float-steps":
        s = f32r(f32r(f32r(dx * dx) + f32r(dy * dy)) + f32r(dz * dz))
        dist = sqrt_round(s, f32r)
    else:
        if variant == "sum-order":
            s = ext(ext(ext(dx * dx) + ext(dz * dz)) + ext(dy * dy))
        else:
            s = ext(ext(ext(dx * dx) + ext(dy * dy)) + ext(dz * dz))
        dist = f32r(sqrt_round(s, ext))
    if uw > 0:
        dist = f32r(dist * 100)
    if not dist > start:
        return f32_of(d)
    if not dist > end:
        if variant in ("float-steps", "falloff-float"):
            r = f32r(d - f32r(f32r(f32r(d - minD) / f32r(end - start)) * f32r(dist - start)))
        elif variant == "falloff-ratio-first":
            r = f32r(ext(d - ext(ext(d - minD) * ext(ext(dist - start) / ext(end - start)))))
        else:
            r = f32r(ext(d - ext(ext(ext(d - minD) / ext(end - start)) * ext(dist - start))))
        return f32_of(r)
    return f32_of(minD)


DAMAGE_VARIANTS = ["float-steps", "falloff-float", "diff-stored"]


def damage_cases():
    import random
    rnd_ = random.Random(0x082848D0)
    keys = ["damage", "tmpl_default", "tmpl_min", "tmpl_start", "tmpl_end", "launch_x", "launch_y", "launch_z",
            "point_x", "point_y", "point_z", "underwater"]
    out = []

    def mk(cid, vals):
        out.append(dict(id=cid, **{k: "%08x" % (fbits(v) if isinstance(v, float) else v) for k, v in zip(keys, vals)}))
    mk("short-range", [100.0, 10.0, 20.0, 50.0, 300.0, 0.0, 0.0, 0.0, 10.0, 5.0, 3.0, 0.0])
    mk("mid-falloff", [100.0, 10.0, 20.0, 50.0, 300.0, 0.0, 0.0, 0.0, 120.0, 30.0, 80.0, 0.0])
    mk("beyond-end", [100.0, 10.0, 20.0, 50.0, 300.0, 0.0, 0.0, 0.0, 400.0, 0.0, 0.0, 0.0])
    mk("min-sentinel", [100.0, 7.5, -1.0, 50.0, 300.0, 0.0, 0.0, 0.0, 400.0, 0.0, 0.0, 0.0])
    mk("min-above-damage", [10.0, 10.0, 20.0, 50.0, 300.0, 0.0, 0.0, 0.0, 100.0, 0.0, 0.0, 0.0])
    mk("no-falloff-start-zero", [100.0, 10.0, 20.0, 0.0, 300.0, 0.0, 0.0, 0.0, 100.0, 0.0, 0.0, 0.0])
    mk("underwater-x100", [100.0, 10.0, 20.0, 50.0, 300.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0])
    mk("exact-start", [100.0, 10.0, 20.0, 50.0, 300.0, 0.0, 0.0, 0.0, 30.0, 40.0, 0.0, 0.0])
    mk("exact-end", [100.0, 10.0, 20.0, 50.0, 300.0, 0.0, 0.0, 0.0, 180.0, 240.0, 0.0, 0.0])
    mk("far-from-origin", [44.0, 1.0, 12.0, 25.0, 75.0, 1234.5, 77.25, -2048.75, 1290.125, 80.5, -2010.0625, 0.0])
    mk("damage-nan", [0x7FC00000, 10.0, 20.0, 50.0, 300.0, 0.0, 0.0, 0.0, 100.0, 0.0, 0.0, 0.0])
    have = {v: 0 for v in DAMAGE_VARIANTS}
    tries = 0
    while min(have.values()) < 6 and tries < 6000:
        tries += 1
        start = bitsf(fbits(rnd_.uniform(5, 200)))
        end = bitsf(fbits(start + rnd_.uniform(1, 400)))
        dmg = bitsf(fbits(rnd_.uniform(20, 120)))
        mn = bitsf(fbits(rnd_.uniform(1, dmg)))
        base = [bitsf(fbits(rnd_.uniform(-3000, 3000))) for _ in range(3)]
        r = rnd_.uniform(start, end)
        u = [rnd_.gauss(0, 1) for _ in range(3)]
        n = math.sqrt(sum(x * x for x in u))
        pt = [bitsf(fbits(base[i] + r * u[i] / n)) for i in range(3)]
        vals = [dmg, 10.0, mn, start, end] + base + pt + [0.0]
        c = dict(**{k: "%08x" % fbits(v) for k, v in zip(keys, vals)})
        b = damage_model(c)
        hit = [v for v in DAMAGE_VARIANTS if damage_model(c, v) != b and have[v] < 6]
        if hit:
            for v in hit:
                have[v] += 1
            c["id"] = "search-%03d-%s" % (len(out), "+".join(hit))
            out.append(c)
    return out


def verify3(by):
    bad = 0
    rs, cnt = by.get("arith.getDamage", []), {v: 0 for v in DAMAGE_VARIANTS}
    for r in rs:
        c = dict(r["in"]); got = _f80_to_bits32(r["out"]["st0"])
        if damage_model(c) != got:
            bad += 1; print("MODEL getDamage", r["id"], "%08x" % got, "%08x" % damage_model(c))
        for v in DAMAGE_VARIANTS:
            cnt[v] += damage_model(c, v) != got
    print("arith.getDamage %d records; variants wrong in: %s" % (len(rs), cnt))
    return bad




# == ThrownFireComp::launchProjectile fragment 0x0826F965..0x0826FC48 ==============================
def _gen_step(x, factor, mask):
    x &= M
    lo = ((x & 0xFFFF) * factor) & M
    hi = (s32(x & 0x7FFFFFFF if mask else x) >> 16) * factor
    c = s32(s32(lo) >> 16) + hi
    r = ((lo & 0xFFFF) + (((c & 0x7FFF) << 16) & M) + (s32(c) >> 15)) & M
    d = (r - 0x7FFFFFFF) & M
    return r if s32(d) < 0 else d


def thrown_model(c, variant="retail"):
    g = lambda k: F(bitsf(int(c[k], 16)))
    d = [g("dir_x"), g("dir_y"), g("dir_z")]
    k = g("strength_0x12c")
    p = [g("parent_x"), F(0) if variant != "parent-y-kept" else g("parent_y"), g("parent_z")]
    if variant == "velocity-float-product":
        v = [f32_of(f32r(f32r(d[i] * k) + p[i])) for i in range(3)]
    else:
        v = [f32_of(ext(ext(d[i] * k) + p[i])) for i in range(3)]
    q = [g("q_x"), g("q_y"), g("q_z")]
    if ext(ext(ext(q[0] * q[0]) + ext(q[1] * q[1])) + ext(q[2] * q[2])) != 0:
        return dict(speed=v, spin=None)
    r = g("rotation_0x98")
    if not r > 0:
        return dict(speed=v, spin=None)
    st = int(c["state"], 16)
    s = _gen_step(_gen_step(st, 0x5E30, variant != "no-mask-first"), 0x661F, False)
    d1 = ((s32(s) >> 7) | 1) + 1
    s = _gen_step(_gen_step(s, 0x5E30, False), 0x661F, False)
    d2 = ((s32(s) >> 7) | 1) + 1
    C = F(1, 1 << 24)
    out = []
    for dd in (d1, d2):
        prod = ext(r * ext(f32r(F(dd)) * C))
        if variant == "float-ceil":
            x = f32r(prod)
        elif variant == "ext-ceil":
            x = prod
        else:
            x = dbl(prod)
        n = math.ceil(x)
        out.append(f32r(F(n)))
    c1, c2 = out
    spin = [f32_of(ext(F(0) * k)) if k == k else None, f32_of(ext(-c1 * k)), f32_of(ext(c2 * k))]
    if spin[0] is not None and k < 0:
        spin[0] = 0x80000000
    return dict(speed=v, spin=spin)


THROWN_VARIANTS = ["float-ceil", "ext-ceil", "no-mask-first", "velocity-float-product", "parent-y-kept"]


def thrown_cases():
    import random
    rnd_ = random.Random(0x0826F830)
    keys = ["dir_x", "dir_y", "dir_z", "strength_0x12c", "parent_x", "parent_y", "parent_z", "q_x", "q_y", "q_z", "rotation_0x98"]
    out = []

    def mk(cid, vals, state):
        d = {k: "%08x" % (fbits(v) if isinstance(v, float) else v) for k, v in zip(keys, vals)}
        d.update(id=cid, state="%08x" % (state & M))
        out.append(d)
    C = F(1, 1 << 24)
    # rotation chosen so that r*u is within half a binary32 ulp above an integer (ceil differs on the
    # binary32-rounded product) or exactly an integer
    for k_ in range(14):
        st = rnd_.randrange(1, 0x7FFFFFFF) | (0x80000000 if k_ % 4 == 3 else 0)
        s = _gen_step(_gen_step(st, 0x5E30, True), 0x661F, False)
        d1 = ((s32(s) >> 7) | 1) + 1
        u = ext(f32r(F(d1)) * C)
        n = rnd_.choice([1, 2, 3, 5, 8, 13, 40, 100])
        r = f32r(F(n) / u)
        for _ in range(64):
            prod = ext(r * u)
            if prod > n and f32r(prod) == n:
                break
            r = F(bitsf(fbits(float(r)) + 1))
        mk("ceil-edge-%02d" % k_, [0.6, 0.0, 0.8, 12.5, 1.0, 2.0, -3.0, 0.0, 0.0, 0.0, float(r)], st)
    for k_ in range(10):
        st = rnd_.randrange(1, 0xFFFFFFFF)
        vals = [bitsf(fbits(rnd_.uniform(-1, 1))) for _ in range(3)] + [bitsf(fbits(rnd_.uniform(1, 40)))] + \
               [bitsf(fbits(rnd_.uniform(-20, 20))) for _ in range(3)] + [0.0, 0.0, 0.0, bitsf(fbits(rnd_.uniform(0.1, 30)))]
        mk("random-%02d" % k_, vals, st)
    mk("velocity-midpoint", [bitsf(0x3F800001), 1.0, bitsf(0x3F7FFFFF), bitsf(0x3F800001), 2.0 ** -24, 5.0, -(2.0 ** -25), 0.0, 0.0, 0.0, 1.0], 12345)
    mk("rotation-zero", [0.5, 0.5, 0.5, 2.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0], 777)
    mk("rotation-negative", [0.5, 0.5, 0.5, 2.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -4.0], 777)
    mk("q-nonzero", [0.5, 0.5, 0.5, 2.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 4.0], 777)
    mk("strength-negative", [0.5, 0.5, 0.5, -2.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 7.5], 0x80000001)
    mk("state-high-bit", [0.5, 0.5, 0.5, 2.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 9.0], 0xFFFFFFFF)
    return out


def verify4(by):
    bad = 0
    rs, cnt = by.get("arith.thrownLaunch", []), {v: 0 for v in THROWN_VARIANTS}
    for r in rs:
        c = dict(r["in"]); o = r["out"]
        speed = [int(x, 16) for x in o["speed_0x68"]] if o["speed_0x68"] else None
        spin = [int(x, 16) for x in o["spin_0x6c"]] if o["spin_0x6c"] else None
        rec = dict(speed=speed, spin=spin)
        if thrown_model(c) != rec:
            bad += 1; print("MODEL thrownLaunch", r["id"], rec, thrown_model(c))
        for v in THROWN_VARIANTS:
            cnt[v] += thrown_model(c, v) != rec
    print("arith.thrownLaunch %d records; variants wrong in: %s" % (len(rs), cnt))
    return bad


if __name__ == "__main__":
    sys.exit(1 if verify(sys.argv[1]) else 0)
