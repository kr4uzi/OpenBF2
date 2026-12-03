"""Retail cases for the point node's speed clamp, the drag modifier and the matrix / basis callees of the
physics nodes (suite "arith", appended after suite_server_arith7). Inputs chosen with the exact models in
tools/retail_reference/arith8_models.py so that plausible wrong variants differ (that file reproduces every
record and counts the variants' errors; its docstring states the retail facts).

- arith.addPositionalSpeed: PointPhysicsNode::addPositionalSpeed (ELF 0x08362E10), whole function: this (0x90
  bytes, 0xA5 filler) with +0x20 speed; the argument vector; the pointer global 0x08ABA6D4 -> max speed.
  Output: +0x20..+0x28 after the call.
- arith.dragModifier: PhysicsNode::getDragMod (0x083612C0, ids "physics/...") and SoldierPhysicsNode::getDragMod
  (0x083765C0, ids "soldier/..."): st(0) as an 80-bit value and its binary32 rounding (what a caller's FSTP
  stores).
- arith.rotMult / arith.matMult / arith.setInverse: Mat4::rotMult (0x083B75D0), Mat4::mult (0x083B5FB0),
  Mat4::setInverse (0x083B5900) on three separate 64-byte buffers, or with this aliasing the left / right
  operand ("alias"); output: this's 16 floats after the call.
- arith.orthonormalBasis: Vec3::makeOrthonormalBasis (0x083B9840): this, forward, up separate; output: eax and
  the three vectors after the call.
"""
import struct

from suite_server_open2 import case

MAX_SPEED_PTR = 0x08ABA6D4


def _w(x):
    return int(x, 16)


def _floats(m, addr, n):
    return ["%08x" % m.u32(addr + 4 * i) for i in range(n)]


def _put(m, addr, words):
    for i, x in enumerate(words):
        m.put_u32(addr + 4 * i, _w(x))


def ext_hex(raw):
    return raw[::-1].hex() if raw is not None else None


def run_add_speed(host, writer):
    from arith8_models import ap_cases
    m = host.m
    sym = "_ZN4dice3hfe5world16PointPhysicsNode18addPositionalSpeedERKNS0_4Vec3E"
    saved = m.u32(MAX_SPEED_PTR)
    for c in ap_cases():
        host.reset()
        this = m.alloc(0x90, b"\xa5" * 0x90)
        _put(m, this + 0x20, [c["speed_x"], c["speed_y"], c["speed_z"]])
        vec = m.alloc(16, b"\xa5" * 16)
        _put(m, vec, [c["v_x"], c["v_y"], c["v_z"]])
        mx = m.alloc(16, b"\xa5" * 16)
        m.put_u32(mx, _w(c["max"]))
        m.put_u32(MAX_SPEED_PTR, mx)
        r = host.call2(sym, [this, vec])
        out = {"speed": _floats(m, this + 0x20, 3), "untouched": m.read(this + 0x2C, 0x64) == b"\xa5" * 0x64,
               "calls": host.calls, "fpu_depth": r.fpu_depth}
        case(writer, host, "arith.addPositionalSpeed", c["id"], sym, dict((k, x) for k, x in c.items() if k != "id"),
             out, model="whole function; max speed through the pointer global 0x08ABA6D4 (set per case)")
    m.put_u32(MAX_SPEED_PTR, saved)


def run_drag_mod(host, writer):
    from arith8_models import dm_cases
    for prefix, sym in (("physics", "_ZN4dice3hfe5world11PhysicsNode10getDragModEf"),
                        ("soldier", "_ZN4dice3hfe5world18SoldierPhysicsNode10getDragModEf")):
        for c in dm_cases():
            host.reset()
            this = host.m.alloc(0x240, b"\xa5" * 0x240)
            r = host.call2(sym, [this, _w(c["u"])])
            raw = ext_hex(r.st0)
            stored = "%08x" % struct.unpack("<I", struct.pack("<f", _ext_to_float(r.st0)))[0] if r.st0 else None
            case(writer, host, "arith.dragModifier", prefix + "/" + c["id"], sym, {"u": c["u"]},
                 {"st0": raw, "stored": stored, "fpu_depth": r.fpu_depth},
                 model="st(0) returned unrounded; 'stored' is its binary32 rounding (round to nearest)")


def _ext_to_float(raw):
    """80-bit little-endian -> Python float rounded to binary32 by the model's rounding (exact)."""
    from arith4_models import ext80, f32r
    value = ext80(raw[::-1].hex())
    if isinstance(value, float):
        return value
    return float(f32r(value))


def run_matrices(host, writer):
    from arith8_models import rm_cases, mu_cases, si_cases
    m = host.m
    table = (("arith.rotMult", "_ZN4dice3hfe4Mat47rotMultERKS1_S3_", rm_cases, True),
             ("arith.matMult", "_ZN4dice3hfe4Mat44multERKS1_S3_", mu_cases, True),
             ("arith.setInverse", "_ZN4dice3hfe4Mat410setInverseERKS1_", si_cases, False))
    for suite, sym, gen, with_rhs in table:
        for c in gen():
            host.reset()
            t = m.alloc(64)
            _put(m, t, c["t"])
            lhs = m.alloc(64)
            _put(m, lhs, c["l"])
            rhs = None
            if with_rhs:
                rhs = m.alloc(64)
                _put(m, rhs, c["r"])
            target = {"none": t, "lhs": lhs, "rhs": rhs}[c["alias"]]
            r = host.call2(sym, [target, lhs, rhs] if with_rhs else [target, lhs])
            case(writer, host, suite, c["id"], sym, dict((k, x) for k, x in c.items() if k != "id"),
                 {"m": _floats(m, target, 16), "fpu_depth": r.fpu_depth},
                 model="pure function on 64-byte buffers; 'alias' names the operand this points to")


def run_basis(host, writer):
    from arith8_models import ob_cases
    m = host.m
    sym = "_ZN4dice3hfe4Vec320makeOrthonormalBasisERS1_S2_"
    for c in ob_cases():
        host.reset()
        t, f, u = (m.alloc(16, b"\xa5" * 16) for _ in range(3))
        _put(m, t, c["t"])
        _put(m, f, c["f"])
        _put(m, u, c["u"])
        r = host.call2(sym, [t, f, u])
        ret = r.eax - (1 << 32) if r.eax & 0x80000000 else r.eax
        case(writer, host, "arith.orthonormalBasis", c["id"], sym, dict((k, x) for k, x in c.items() if k != "id"),
             {"ret": ret, "this": _floats(m, t, 3), "forward": _floats(m, f, 3), "up": _floats(m, u, 3),
              "fpu_depth": r.fpu_depth},
             model="pure function; sqrtf (the NaN fallback) is the emulator's FLD/FSQRT stub")


def run(host, writer):
    run_add_speed(host, writer)
    run_drag_mod(host, writer)
    run_matrices(host, writer)
    run_basis(host, writer)
