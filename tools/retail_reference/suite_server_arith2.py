"""More x87-width retail cases for the "arith" suite (data/server_arith.jsonl), recorded from the
retail ELF only, before the tree's code for these functions was read.

- arith.ricochetRandom / arith.penetrateRandom: the inline generator of
  DefaultRicochetComp::ricochet (ELF 0x08298E80, steps 0x082992E2..0x082993F6, state global
  0x08AB0660) and DefaultPenetrateComp::penetrate (ELF 0x0829A560, steps 0x0829A89B..0x0829A9BA,
  state global 0x08AB0700). Each runs as an instruction fragment from just after the
  WorldPref::getTickCount call (eax = the tick) to just after the second draw's cvtsi2ss: the seed
  tick % 0x3FF (magic division), four steps (factors 0x5E30, 0x661F, 0x5E30, 0x661F; only the first
  step masks the high half with 0x7FFFFFFF before the arithmetic shift), two draws
  ((r >> 7 arithmetic) | 1) + 1 converted with cvtsi2ss, the state global written once after the
  fourth step, and the first draw's extended derived value (0.5 - draw * 2^-24) * k (ricochet k =
  0.2f constant, penetrate k = the float at -0x1D0, the 0x54 virtual's answer, set here).
- arith.timeToLive: GenericProjectile::getTimeToLive (ELF 0x082843F0), whole function.
- arith.recoil: SoldierBasedRecoilComp::calcRecoil (ELF 0x0827CCD0), whole function, fake objects.
- arith.deviationTable: the DeviationComp constructors (C2 0x0825C2B0 / C1 0x0825C340).
- arith.particleTtl: the time-to-live block of the Particle C2 constructor (ELF 0x08205FC0), run as
  the fragment 0x08206071..0x08206142 (template +0xB4 distribution, compare at 0x08206134 on the
  extended value, float store +0x13C at 0x08206136, negative values replaced by 0.5f at 0x08206FA4).
- arith.fireStartDelay (more cases): FireComp::getFireStartDelayInTicks uniform and exponential arms.

The library calls log (binary64) and logf (binary32) are answered by models (FLDLN2/FYL2X rounded
to binary64 / binary32) with every input and output recorded. Inputs are chosen with an extended
model and a binary32-narrowing model of each function (picked where they disagree, plus controls);
the recorded results are the retail image's.
"""
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EBP, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_FPSW,
                               UC_X86_REG_FP0, UC_X86_REG_XMM0, UC_X86_REG_XMM2)

from suite_server_open2 import case, fb
from suite_server_arith import ext, f32r, f32, normal_ext, _F, SEEDS
from emu import CallAborted
import math as _math

FLAG, CACHE = 0x08987784, 0x08AACDEC          # getNormal's cache byte and cached float
RAND = 0x08ABBCB0                              # the global Rand
TICK, WORLD_TIME = 0x08AC0D68, 0x08AC0D60      # WorldPref tick count (u32), world time (double)


def u32bits(value):
    return struct.unpack("<I", struct.pack("<f", value))[0]


def fhex(value):
    return "%08x" % u32bits(value)


def s32(x):
    x &= 0xFFFFFFFF
    return x - (1 << 32) if x & 0x80000000 else x


def gen_step(x, factor, mask):
    """The ELF's inline generator step (selection model only; the records are the emulator's)."""
    x &= 0xFFFFFFFF
    lo = ((x & 0xFFFF) * factor) & 0xFFFFFFFF
    hi = (s32(x & 0x7FFFFFFF if mask else x) >> 16) * factor
    c = s32(s32(lo) >> 16) + hi
    r = ((lo & 0xFFFF) + (((c & 0x7FFF) << 16) & 0xFFFFFFFF) + (s32(c) >> 15)) & 0xFFFFFFFF
    d = (r - 0x7FFFFFFF) & 0xFFFFFFFF
    return r if s32(d) < 0 else d


def raw_draw(state):
    """Random::getRaw (0x08166CE0, no mask) then ((r >> 7) | 1) + 1: (new state, draw)."""
    r = gen_step(gen_step(state, 0x5E30, False), 0x661F, False)
    return r, ((s32(r) >> 7) | 1) + 1


class Fragments(object):
    """Runs instruction ranges of the retail image inside a frame the host sets up."""

    def __init__(self, host):
        self.host = host
        m = host.m
        self.setup = None
        self.observe = {}
        self.stop_handler = None

        def setup_handler(machine, esp):
            if self.setup:
                self.setup(machine, machine.uc.reg_read(UC_X86_REG_EBP))

        def stop(machine, esp):
            if self.stop_handler:
                self.stop_handler(machine, machine.uc.reg_read(UC_X86_REG_EBP))

        self.setup_stub = m.logging_stub(setup_handler)
        self.stop_stub = m.logging_stub(stop)
        # call stop handler; fninit (clears the x87 stack the fragment leaves); leave; ret
        epilogue = b"\xe8" + b"\0\0\0\0" + bytes.fromhex("dbe3" "89ec" "5d" "c3")
        self.epilogue = m._stub(epilogue)
        m.write(self.epilogue + 1, struct.pack("<i", self.stop_stub - (self.epilogue + 5)))
        self.entries = {}
        self.patched = {}

    def entry(self, start, frame=0x400):
        """push ebp; mov ebp, esp; sub esp, frame; call setup; mov eax, [ebp+8]; jmp start."""
        if start not in self.entries:
            m = self.host.m
            code = bytes.fromhex("5589e5") + b"\x81\xec" + struct.pack("<I", frame) + b"\xe8\0\0\0\0" + \
                bytes.fromhex("8b4508") + b"\xe9\0\0\0\0"
            addr = m._stub(code)
            call_at = addr + 9
            m.write(call_at + 1, struct.pack("<i", self.setup_stub - (call_at + 5)))
            jmp_at = addr + 17
            m.write(jmp_at + 1, struct.pack("<i", start - (jmp_at + 5)))
            self.entries[start] = addr
        return self.entries[start]

    def patch_stop(self, stop):
        m = self.host.m
        if stop not in self.patched:
            self.patched[stop] = m.read(stop, 5)
            m.patch_jump(stop, self.epilogue)

    def restore(self):
        m = self.host.m
        for addr, data in self.patched.items():
            m.write(addr, data)
            m.uc.ctl_remove_cache(addr, addr + 5)
        self.patched = {}

    def watch(self, addr):
        """A code hook at addr calling self.observe[addr](machine) when set."""
        def hook(uc, address, size, user):
            fn = self.observe.get(address)
            if fn:
                fn(self.host.m)
        self.host.m.uc.hook_add(UC_HOOK_CODE, hook, begin=addr, end=addr)


def st_hex(machine, i):
    uc = machine.uc
    top = (uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7
    mant, exp = uc.reg_read(UC_X86_REG_FP0 + ((top + i) & 7))
    return (struct.pack("<QH", mant, exp & 0xFFFF))[::-1].hex()


def ext80_hex_value(text):
    raw = bytes.fromhex(text)[::-1]
    mant = int.from_bytes(raw[:8], "little")
    se = int.from_bytes(raw[8:10], "little")
    e = se & 0x7FFF
    if e == 0x7FFF:
        return None
    v = _F(mant) * _F(2) ** (e - 16383 - 63) if e else _F(mant) * _F(2) ** (1 - 16383 - 63)
    return -v if se & 0x8000 else v


# -- generators ---------------------------------------------------------------------------------

def run_generator(host, frags, writer, suite, sym, start, stop, frame_words, hooks, state_global,
                  draw_slot, draw2_reg, derived_at, k_note):
    """hooks: {address: (name, register)}; draw_slot: ebp offset of the first draw's float."""
    obs = {}
    for addr, (name, reg) in hooks.items():
        frags.watch(addr)

        def grab(machine, name=name, reg=reg):
            obs[name] = "%08x" % machine.uc.reg_read(reg)
        frags.observe[addr] = grab
    frags.watch(derived_at)

    def derived(machine):
        obs["derived_st0"] = st_hex(machine, 0)
        ebp = machine.uc.reg_read(UC_X86_REG_EBP)
        obs["draw1_float"] = "%08x" % machine.u32((ebp + draw_slot) & 0xFFFFFFFF)
    frags.observe[derived_at] = derived

    def setup(machine, ebp):
        for off, word in frame_words.items():
            machine.put_u32((ebp + off) & 0xFFFFFFFF, word)
    frags.setup = setup

    def at_stop(machine, ebp):
        obs["draw2_float"] = "%08x" % (machine.uc.reg_read(draw2_reg) & 0xFFFFFFFF)
    frags.stop_handler = at_stop
    frags.patch_stop(stop)
    entry = frags.entry(start)
    ticks = [("seed/%03x" % s, s) for s in range(0x3FF)]
    ticks += [("tick/%08x" % t, t) for t in (0x3FF, 0x400, 0x7FE, 0x7FF, 0x12345678, 0x7FFFFFFF, 0x80000000,
                                              0xFFFFFFFE, 0xFFFFFFFF)]
    for name, tick in ticks:
        host.reset()
        host.m.put_u32(state_global, 0xA5A5A5A5)
        obs.clear()
        try:
            host.m.call(entry, [tick])
        except CallAborted as error:
            raise SystemExit("%s %s: %s" % (suite, name, error))
        steps = [obs["r1"], obs["r2"], obs["r3"], obs["r4"]]
        case(writer, host, suite, name, sym, {"tick": "%08x" % tick},
             {"seed": obs["seed"], "steps": steps, "draw_floats": [obs["draw1_float"], obs["draw2_float"]],
              "derived_first_st0": obs["derived_st0"], "state_global_after": "%08x" % host.m.u32(state_global)},
             fragment=["0x%08x" % start, "0x%08x" % stop],
             model="instruction fragment; derived = (0.5 - draw1 * 2^-24) * %s in the extended format" % k_note)
    frags.setup = frags.stop_handler = None
    for addr in list(hooks) + [derived_at]:
        frags.observe.pop(addr, None)


def run_ricochet_random(host, frags, writer):
    sym = "_ZN4dice3hfe5world19DefaultRicochetComp8ricochetERKNS0_4Vec3ES5_S5_fffRfRS3_S6_"
    assert host.m.read(0x082992E2, 6) == bytes.fromhex("81e1ffff0000")
    assert host.m.read(0x082993F6, 6) == bytes.fromhex("89156006ab08")
    # Frame locals loaded onto the x87 stack before the steps (not used by the recorded values).
    frame = {-0x148: u32bits(1.0), -0x144: u32bits(2.0), -0x140: u32bits(-3.0), -0x134: u32bits(0.25)}
    hooks = {0x082992E2: ("seed", UC_X86_REG_ECX), 0x08299325: ("r1", UC_X86_REG_EDX),
             0x0829935F: ("r2", UC_X86_REG_EDX), 0x082993B4: ("r3", UC_X86_REG_EDX),
             0x082993F6: ("r4", UC_X86_REG_EDX)}
    run_generator(host, frags, writer, "arith.ricochetRandom", sym, 0x0829928C, 0x08299409, frame, hooks,
                  0x08AB0660, -0x1AC, UC_X86_REG_XMM0, 0x082993E7, "0.2f (0x08899EF0)")


def run_penetrate_random(host, frags, writer):
    sym = "_ZN4dice3hfe5world20DefaultPenetrateComp9penetrateEPNS1_7IObjectERKNS0_4Vec3EiifffRfRS5_S8_"
    assert host.m.read(0x0829A89B, 6) == bytes.fromhex("81e1ffff0000")
    assert host.m.read(0x0829A9C1, 6) == bytes.fromhex("89150007ab08")
    frame = {-0x148: u32bits(1.0), -0x144: u32bits(2.0), -0x140: u32bits(-3.0), -0x134: u32bits(0.25),
             -0x130: u32bits(0.5), -0x1D0: u32bits(0.3)}
    hooks = {0x0829A89B: ("seed", UC_X86_REG_ECX), 0x0829A8DE: ("r1", UC_X86_REG_EDX),
             0x0829A918: ("r2", UC_X86_REG_EDX), 0x0829A96D: ("r3", UC_X86_REG_EDX),
             0x0829A9C1: ("r4", UC_X86_REG_EDX)}
    run_generator(host, frags, writer, "arith.penetrateRandom", sym, 0x0829A839, 0x0829A9DC, frame, hooks,
                  0x08AB0700, -0x21C, UC_X86_REG_XMM2, 0x0829A9AE, "0.3f (frame -0x1D0, the +0x54 answer)")


# -- GenericProjectile::getTimeToLive ---------------------------------------------------------------

def ttl_models(kind, n_or_u, v, w, launch, logf_out=None):
    """(extended, all-binary32, sample-only-narrowed) float stores of sample + launch."""
    v, w, L = _F(f32(v)), _F(f32(w)), _F(f32(launch))
    if kind == "gauss":
        n = n_or_u
        e = ext(ext(n * w) + v)
        nar = f32r(f32r(f32r(n) * w) + v)
    elif kind == "uniform":
        u = n_or_u
        e = ext(ext(u * ext(w - v)) + v)
        nar = f32r(f32r(u * f32r(w - v)) + v)
    elif kind == "exp":
        lg = _F(logf_out)
        e = ext(lg * -v)
        nar = f32r(lg * -v)
    else:
        e = nar = v
    return f32r(ext(e + L)), f32r(f32r(nar) + L), f32r(ext(f32r(e) + L))


def approx_logf(u):
    return f32(_math.log(float(u)))


TTL_V = [1.5, 3.0, 0.75, 10.0, 2.5, 0.3]
TTL_W = [0.1, 0.3, 1.0, 0.07, 2.0, 0.013]
TTL_L = [1000.123, 300.7, 77.77, 4096.5, 12345.6, 1.1]


def run_time_to_live(host, writer):
    suite = "arith.timeToLive"
    sym = "_ZN4dice3hfe5world17GenericProjectile13getTimeToLiveEv"
    cases = []
    seeds = SEEDS + [7, 99, 0x2468ACE, 0x13579BD, 0x55555555, 0x0F0F0F0F]
    for seed in seeds:
        n = normal_ext(host, seed)
        if n is not None:
            hit = None
            for L in TTL_L:
                for v in TTL_V:
                    for w in TTL_W:
                        a, b, c = ttl_models("gauss", n, v, w, L)
                        if a != b:
                            hit = (v, w, L)
                            break
                    if hit:
                        break
                if hit:
                    break
            if hit:
                cases.append(("gauss-width/%08x" % seed, seed, 3, 0, hit[0], hit[1], hit[2], 0.0))
            cases.append(("gauss-control/%08x" % seed, seed, 3, 0, 2.0, 0.5, 8.0, 0.0))
        # uniform (non-relative): u from the global Rand's raw draw
        _, d = raw_draw(seed)
        u = _F(d) / _F(1 << 24)
        hit = None
        for L in TTL_L:
            for v in TTL_V:
                for w in TTL_W:
                    a, b, c = ttl_models("uniform", u, v, v + w * 7, L)
                    if a != b:
                        hit = (v, v + w * 7, L)
                        break
                if hit:
                    break
            if hit:
                break
        if hit:
            cases.append(("uniform-width/%08x" % seed, seed, 1, 0, hit[0], hit[1], hit[2], 0.0))
        # exponential (non-relative)
        lg = approx_logf(u)
        hit = None
        for L in TTL_L:
            for v in TTL_V:
                a, b, c = ttl_models("exp", None, v, 0.0, L, lg)
                if a != b:
                    hit = (v, L)
                    break
            if hit:
                break
        if hit:
            cases.append(("exp-width/%08x" % seed, seed, 2, 0, hit[0], 0.0, hit[1], 0.0))
    for seed in (1, 0x5EED, 0x6A09E667):
        cases.append(("uniform-control/%08x" % seed, seed, 1, 0, 1.0, 3.0, 8.0, 0.0))
        cases.append(("exp-control/%08x" % seed, seed, 2, 0, 2.0, 0.0, 8.0, 0.0))
        cases.append(("constant/%08x" % seed, seed, 0, 0, 1.5, 0.25, 1000.123, 0.0))
        cases.append(("constant-world/%08x" % seed, seed, 0, 0, 1.5, 0.25, 1000.123, 999.25))
        # relative arms: the sample is narrowed to float before the random sign (controls)
        cases.append(("relative-gauss/%08x" % seed, seed, 3, 1, 3.0, 0.3, 1000.123, 0.0))
        cases.append(("relative-uniform/%08x" % seed, seed, 1, 1, 1.0, 3.0, 300.7, 0.0))
        cases.append(("relative-exp/%08x" % seed, seed, 2, 1, 2.0, 0.0, 300.7, 0.0))
        cases.append(("relative-constant/%08x" % seed, seed, 0, 1, 1.5, 0.25, 77.77, 0.0))
    # World times that binary32 cannot hold: retail narrows the double (fstps at 0x082844A6) before
    # the subtraction, so a double subtraction gives another result.
    for world in (999.9, 1000.0001, 12.345678901, 0.1):
        cases.append(("world-narrow/%s" % repr(world), 1, 0, 0, 1.5, 0.25, 1000.123, world))
        cases.append(("world-narrow-gauss/%s" % repr(world), 0x5EED, 3, 0, 3.0, 0.3, 1000.123, world))
    for name, seed, dist, rel, v, w, L, world in cases:
        host.reset()
        host.m.write(FLAG, b"\x00")
        host.m.put_u32(CACHE, 0xA5A5A5A5)
        host.m.put_u32(RAND, seed)
        host.m.write(WORLD_TIME, struct.pack("<d", world))
        tmpl = host.m.alloc(0x200)
        host.m.write(tmpl + 0x184, struct.pack("<Iff", dist, v, w) + bytes([rel]))
        this = host.m.alloc(0x200)
        host.m.put_u32(this + 0x14C, tmpl)
        host.m.write(this + 0x190, struct.pack("<f", L))
        r = host.call2(sym, [this])
        case(writer, host, suite, name, sym,
             {"rand_state": "%08x" % seed, "distribution": dist, "value": fb(v), "variation": fb(w), "relative": rel,
              "launch_time_0x190": fb(L), "world_time": struct.pack("<d", world)[::-1].hex()},
             {"st0": r.st0[::-1].hex() if r.st0 is not None else None, "rand_state_after": "%08x" % host.m.u32(RAND),
              "cache_flag_after": host.m.read(FLAG, 1)[0], "cached_after": "%08x" % host.m.u32(CACHE),
              "log": list(host.logs), "logf": list(host.logfs)},
             model="log/logf are FLDLN2/FYL2X models rounded to binary64/binary32 (inputs and outputs recorded); "
                   "template and projectile are plain memory; world time is the double at 0x08AC0D60")


# -- SoldierBasedRecoilComp::calcRecoil -----------------------------------------------------------

def recoil_state(tick):
    return gen_step(gen_step(tick, 0x5E30, True), 0x661F, False) & 0x7FFFFFFF


def recoil_models(n, v, w, m):
    v, w, m = _F(f32(v)), _F(f32(w)), _F(f32(m))
    e = f32r(f32r(ext(ext(n * w) + v)) * m)
    nar = f32r(f32r(f32r(f32r(n) * w) + v) * m)
    return e, nar


REC_V = [0.5, 1.0, 2.5, 0.125, 3.0]
REC_W = [0.3, 0.1, 1.0, 0.07, 0.013]
REC_M = [1.0, 0.75, 1.5, 3.0]


def run_recoil(host, writer):
    suite = "arith.recoil"
    sym = "_ZN4dice3hfe5world22SoldierBasedRecoilComp10calcRecoilEv"
    timer_global = 0x08AD45A0
    cases = []
    for tick in [1, 2, 3, 12345, 0x5EED, 0x3C6EF372, 0x1F2E3D4C, 0x6A09E667, 0x0BADF00D, 0x41C64E6D, 16807, 99,
                 0x2468ACE, 0x13579BD, 5, 6, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67]:
        state = recoil_state(tick)
        n = normal_ext(host, state)
        if n is None:
            continue
        hit = None
        for m in REC_M:
            for v in REC_V:
                for w in REC_W:
                    a, b = recoil_models(n, v, w, m)
                    if a != b:
                        hit = (v, w, m)
                        break
                if hit:
                    break
            if hit:
                break
        if hit:
            cases.append(("gauss-width/%08x" % tick, tick, (3, hit[0], hit[1], 0), (3, hit[0], hit[1], 0), hit[2], 1))
        cases.append(("gauss-control/%08x" % tick, tick, (3, 0.0, 1.0, 0), (3, 0.0, 1.0, 0), 1.0, 1))
    for tick in (1, 0x5EED, 0x6A09E667):
        cases.append(("uniform/%08x" % tick, tick, (1, 0.5, 2.0, 0), (1, -1.0, 1.0, 0), 0.75, 1))
        cases.append(("exponential/%08x" % tick, tick, (2, 0.5, 0.0, 0), (2, 1.5, 0.0, 0), 1.5, 1))
        cases.append(("constant/%08x" % tick, tick, (0, 0.3, 0.1, 0), (0, -0.7, 0.1, 0), 3.0, 1))
        cases.append(("relative/%08x" % tick, tick, (3, 1.0, 0.3, 1), (1, 0.5, 2.0, 1), 0.75, 1))
        cases.append(("relative-exp-const/%08x" % tick, tick, (2, 0.5, 0.0, 1), (0, 0.3, 0.1, 1), 1.5, 1))
    cases.append(("inactive/00000001", 1, (3, 1.0, 0.3, 0), (3, 1.0, 0.3, 0), 1.0, 0))
    for name, tick, a, b, mult, active in cases:
        host.reset()
        host.m.write(FLAG, b"\x00")
        host.m.put_u32(CACHE, 0xA5A5A5A5)
        dist_a = host.m.alloc(0x10, struct.pack("<Iff", a[0], a[1], a[2]) + bytes([a[3]]))
        dist_b = host.m.alloc(0x10, struct.pack("<Iff", b[0], b[1], b[2]) + bytes([b[3]]))
        timer = host.fake("timer", {0x6C: tick})
        host.m.put_u32(timer_global, timer)
        this = host.fake("recoil", {0xB4: active, 0xAC: dist_a, 0xB0: dist_b, 0xB8: mult}, size=0x100, floats=(0xB8,))
        host.m.write(this + 0x90, struct.pack("<II", 0xA5A5A5A5, 0xA5A5A5A5))
        host.call2(sym, [this])
        case(writer, host, suite, name, sym,
             {"tick": "%08x" % tick, "active": active, "first": [a[0], fb(a[1]), fb(a[2]), a[3]],
              "second": [b[0], fb(b[1]), fb(b[2]), b[3]], "multiplier_0xb8": fb(mult)},
             {"field_0x90": "%08x" % host.m.u32(this + 0x90), "field_0x94": "%08x" % host.m.u32(this + 0x94),
              "calls": host.calls, "cache_flag_after": host.m.read(FLAG, 1)[0], "cached_after": "%08x" % host.m.u32(CACHE),
              "log": list(host.logs), "logf": list(host.logfs)},
             model="log is an FLDLN2/FYL2X model rounded to binary64; this and the timer (global 0x08AD45A0, "
                   "slot +0x6C) are fake objects; the distributions are plain memory (first from +0xAC, second "
                   "from +0xB0); +0xB8 answers the multiplier in st(0)")


# -- DeviationComp constructors -----------------------------------------------------------------------

def run_deviation_table(host, writer):
    suite = "arith.deviationTable"
    done, table = 0x08AAEAB0, 0x08AAEAC0
    variants = [("C2", "_ZN4dice3hfe5world13DeviationCompC2EPNS1_21DeviationCompTemplateE"),
                ("C1", "_ZN4dice3hfe5world13DeviationCompC1EPNS1_21DeviationCompTemplateE")]
    for label, sym in variants:
        for name, initialised, flag, cached in (("fresh", 0, 0, 0xA5A5A5A5), ("fresh-cached-deviate", 0, 1, 0x3F800000),
                                               ("already-initialised", 1, 0, 0xA5A5A5A5)):
            host.reset()
            host.m.write(done, bytes([initialised]))
            host.m.write(table, struct.pack("<I", 0x7FC00001) * 1024)
            host.m.write(FLAG, bytes([flag]))
            host.m.put_u32(CACHE, cached)
            this = host.m.alloc(0x40, b"\xa5" * 0x40)
            host.call2(sym, [this, 0x0BADBEEF])
            words = ["%08x" % host.m.u32(this + 4 * i) for i in range(0x30 // 4)]
            entries = host.m.read(table, 4096)
            case(writer, host, suite, "%s/%s" % (label, name), sym,
                 {"initialised_byte": initialised, "cache_flag": flag, "cached": "%08x" % cached,
                  "template": "0badbeef"},
                 {"object_words": words, "table": entries.hex(), "initialised_after": host.m.read(done, 1)[0],
                  "cache_flag_after": host.m.read(FLAG, 1)[0], "cached_after": "%08x" % host.m.u32(CACHE),
                  "log": list(host.logs)},
                 model="log is an FLDLN2/FYL2X model rounded to binary64; the table (0x08AAEAC0, 1024 floats "
                       "little endian, preset to 7fc00001) and the done byte 0x08AAEAB0 are set for the case")


# -- Particle constructor: the time-to-live block -----------------------------------------------------

def particle_models(n, v, w):
    v, w = _F(f32(v)), _F(f32(w))
    e = ext(ext(n * w) + v)
    nar = f32r(f32r(f32r(n) * w) + v)
    return e, nar


TINY = struct.unpack("<f", struct.pack("<I", 1))[0]          # 2^-149


def run_particle_ttl(host, frags, writer):
    suite = "arith.particleTtl"
    sym = "_ZN4dice3hfe5world8ParticleC2EPKNS1_16ParticleTemplateE"
    start, stop = 0x08206071, 0x08206142
    assert host.m.read(0x08206134, 2) == bytes.fromhex("dfe9")
    cases = []
    for seed in SEEDS + [7, 99, 0x2468ACE, 0x13579BD, 0x55555555, 0x0F0F0F0F]:
        n = normal_ext(host, seed)
        if n is None:
            continue
        hit = None
        for v in [1.0, 3.0, 0.5, 100.0, 10.0, 0.3, 1000.0]:
            for w in [1.0, 0.3, 3.0, 0.1, 1e-3, 7.0]:
                e, nar = particle_models(n, v, w)
                if f32r(e) != nar:
                    hit = (v, w)
                    break
            if hit:
                break
        if hit:
            cases.append(("gauss-width/%08x" % seed, seed, 3, 0, hit[0], hit[1]))
        # Compare on the extended value: w = m * 2^-149 and v = j * 2^-149 (subnormal floats) with
        # n*m + j in (-0.5, 0): the extended sample is negative (retail takes the 0.5f branch) but
        # rounds to -0.0f, which a binary32 compare would accept and store.
        tiny = None
        for m in range(1, 16):
            j = -_math.ceil(n * m) if n > 0 else _math.floor(-n * m)
            x = n * m + j
            if _F(-1, 2) < x < 0 and abs(j) < (1 << 23):
                tiny = (j, m)
                break
        if tiny:
            v = struct.unpack("<f", struct.pack("<I", tiny[0] if tiny[0] >= 0 else 0x80000000 | -tiny[0]))[0]
            w = struct.unpack("<f", struct.pack("<I", tiny[1]))[0]
            cases.append(("tiny-negative/%08x" % seed, seed, 3, 0, v, w))
        cases.append(("gauss-control/%08x" % seed, seed, 3, 0, 2.0, 0.5))
    for seed in (1, 0x5EED, 0x6A09E667):
        cases.append(("constant/%08x" % seed, seed, 0, 0, 1.25, 0.5))
        cases.append(("constant-negative/%08x" % seed, seed, 0, 0, -1.25, 0.5))
        cases.append(("uniform/%08x" % seed, seed, 1, 0, 0.5, 2.0))
        cases.append(("exponential/%08x" % seed, seed, 2, 0, 1.5, 0.0))
        cases.append(("relative-gauss/%08x" % seed, seed, 3, 1, 3.0, 0.3))
        cases.append(("relative-uniform/%08x" % seed, seed, 1, 1, 0.5, 2.0))
    state = {}

    def setup(machine, ebp):
        uc = machine.uc
        machine.put_u32((ebp - 0x17C) & 0xFFFFFFFF, state["this"])
        machine.put_u32((ebp - 0x28) & 0xFFFFFFFF, 0x08990C4C)
        uc.reg_write(UC_X86_REG_ESI, state["tmpl"])
        uc.reg_write(UC_X86_REG_EBX, 0)
        uc.reg_write(UC_X86_REG_EDI, 1)
    frags.setup = setup
    frags.stop_handler = None
    frags.patch_stop(stop)
    negative = []
    frags.watch(0x08206EF1)
    frags.observe[0x08206EF1] = lambda machine: negative.append(1)
    entry = frags.entry(start, frame=0x200)
    host.set_debug(6, False)
    for name, seed, dist, rel, v, w in cases:
        host.reset()
        host.set_debug(6, False)
        del negative[:]
        host.m.write(FLAG, b"\x00")
        host.m.put_u32(CACHE, 0xA5A5A5A5)
        host.m.put_u32(RAND, seed)
        tmpl = host.m.alloc(0x200)
        host.m.write(tmpl + 0xB4, struct.pack("<Iff", dist, v, w) + bytes([rel]))
        this = host.m.alloc(0x200)
        host.m.put_u32(this + 0x13C, 0xA5A5A5A5)
        state["this"], state["tmpl"] = this, tmpl
        try:
            host.m.call(entry, [0])
        except CallAborted as error:
            raise SystemExit("%s %s: %s" % (suite, name, error))
        debug = [e[1] for e in host.log if e[0] == "debug"]
        case(writer, host, suite, name, sym,
             {"rand_state": "%08x" % seed, "distribution": dist, "value": fb(v), "variation": fb(w), "relative": rel},
             {"field_0x13c": "%08x" % host.m.u32(this + 0x13C), "negative_branch": 1 if negative else 0,
              "debug_messages": len(debug), "rand_state_after": "%08x" % host.m.u32(RAND),
              "cache_flag_after": host.m.read(FLAG, 1)[0], "cached_after": "%08x" % host.m.u32(CACHE),
              "log": list(host.logs)},
             fragment=["0x%08x" % start, "0x%08x" % stop],
             model="instruction fragment of the constructor (template +0xB4 distribution, this +0x13C); log is an "
                   "FLDLN2/FYL2X model rounded to binary64; the negative branch's Debug warning goes to the "
                   "host's Debug stub (type 6 off)")
    frags.observe.pop(0x08206EF1, None)
    frags.setup = None


# -- FireComp::getFireStartDelayInTicks: uniform and exponential arms ---------------------------------

def fire_uniform_models(u, v, w):
    v, w = _F(f32(v)), _F(f32(w))
    e = max(ext(ext(u * ext(w - v)) + v), _F(0))
    nar = max(f32r(f32r(u * f32r(w - v)) + v), _F(0))
    return _math.floor(ext(e * 30)), _math.floor(f32r(nar * 30))


def fire_exp_models(lg32, v):
    v = _F(f32(v))
    e = max(ext(_F(lg32) * -v), _F(0))
    nar = max(f32r(_F(lg32) * -v), _F(0))
    return _math.floor(ext(e * 30)), _math.floor(f32r(nar * 30))




def run_fire_more(host, writer):
    suite = "arith.fireStartDelay"
    sym = "_ZN4dice3hfe5world8FireComp24getFireStartDelayInTicksEv"
    cases = []
    # Uniform: x = v + u * (w - v) with v a value whose extended v*30 truncates below the binary32
    # product (0.7f: 20.99999964 vs 21.0) and w a few ulps above v, so the narrowed chain rounds back
    # to v while the extended one keeps the small product.
    for owner in range(1, 13):
        state = (owner + 0xCFB) & 0x7FFFFFFF
        _, d = raw_draw(state)
        u = _F(d) / _F(1 << 24)
        hit = None
        for v in (0.7, 0.56666666, 0.8999999761581421, 0.099999994):
            vb = u32bits(v)
            for k in (1, 2, 3, 5, 8, 13, 40, 100):
                w = struct.unpack("<f", struct.pack("<I", vb + k))[0]
                a, b = fire_uniform_models(u, v, w)
                if a != b:
                    hit = (v, w)
                    break
            if hit:
                break
        if hit:
            cases.append(("uniform-width/%08x" % owner, owner, 1, hit[0], hit[1], 0))
    # Exponential: f32(log(u)) * -v * 30 near an integer N: v scanned around N / (30 * -log(u)).
    for owner in range(1, 13):
        state = (owner + 0xCFB) & 0x7FFFFFFF
        _, d = raw_draw(state)
        u = _F(d) / _F(1 << 24)
        lg = f32(_math.log(float(u)))
        if lg == 0:
            continue
        hit = None
        for N in range(1, 40):
            vb = u32bits(f32(N / (30.0 * -lg)))
            for k in range(-24, 25):
                v = struct.unpack("<f", struct.pack("<I", vb + k))[0]
                a, b = fire_exp_models(lg, v)
                if a != b:
                    hit = v
                    break
            if hit:
                break
        if hit:
            cases.append(("exponential-width/%08x" % owner, owner, 2, hit, 0.0, 0))
    for owner in (1, 2, 3, 0x5EED, 0x6A09E667, 0x41C64E6D):
        cases.append(("uniform-control/%08x" % owner, owner, 1, 0.25, 0.5, 0))
        cases.append(("exponential-control/%08x" % owner, owner, 2, 0.5, 0.0, 0))
    for owner in (1, 0x5EED, 0x6A09E667):
        cases.append(("relative-uniform/%08x" % owner, owner, 1, 0.1, 0.8, 1))
        cases.append(("relative-exponential/%08x" % owner, owner, 2, 0.25, 0.0, 1))
        cases.append(("uniform-negative-range/%08x" % owner, owner, 1, -0.5, 0.2, 0))
    for name, owner_word, dist, value, var, rel in cases:
        host.reset()
        host.m.write(FLAG, b"\x00")
        owner = host.m.alloc(0x200)
        host.m.put_u32(owner + 0x1C4, owner_word)
        tmpl = host.m.alloc(0x40)
        host.m.write(tmpl + 0x08, struct.pack("<Iff", dist, value, var) + bytes([rel]))
        this = host.m.alloc(0x100)
        host.m.put_u32(this + 0x0C, owner)
        host.m.put_u32(this + 0x8C, tmpl)
        r = host.call2(sym, [this])
        case(writer, host, suite, name, sym,
             {"owner_0x1c4": "%08x" % owner_word, "distribution": dist, "value": fb(value), "variation": fb(var),
              "relative": rel},
             {"ticks": r.eax - (1 << 32) if r.eax & 0x80000000 else r.eax, "state_after": "%08x" % host.m.u32(this + 0x88),
              "log": list(host.logs)},
             model="log is an FLDLN2/FYL2X model rounded to binary64; the template fields are plain memory")


def run(host, writer):
    frags = Fragments(host)
    run_ricochet_random(host, frags, writer)
    run_penetrate_random(host, frags, writer)
    frags.restore()
    run_time_to_live(host, writer)
    run_recoil(host, writer)
    run_deviation_table(host, writer)
    run_particle_ttl(host, frags, writer)
    frags.restore()
    run_fire_more(host, writer)
    run_ricochet_full(host, writer)
    run_penetrate_full(host, writer)
    run_full_extra(host, writer)
    run_time_extra(host, writer)


# -- Full ricochet / penetrate: the rebuilt frame and the scaled speed --------------------------------
#
# DefaultRicochetComp::ricochet (0x08298E80) and DefaultPenetrateComp::penetrate (0x0829A560) run whole
# with fake objects: the projectile (this +0x0C) answers +0x6C getAbsolutePosition (the matrix's
# translation), +0x230 getDamage (1.0f), +0x84 getAbsoluteTransformation (the case's matrix) and
# records +0x8C setAbsoluteTransformation (16 floats); its physics node (+0x44) answers +0x60
# getPositionalSpeed and records +0x68 setPositionalSpeed (3 floats); objectManager (0x08B1B920)
# records +0xD0 postMessage (object, message, float); g_system (0x08AC0D20) answers +0x18
# getExactTime with 0.0. Penetrate's material comes from materialManager (0x08AD2820) +0x24 and
# answers +0x5C overrideNeverPenetrate 1, +0x64 hasWaterPhysics 1, +0x3C damageLoss 0.0f, +0x54
# penetrationDeviation, +0x44 minDamageLoss 0.0f; the target is null (the water path).

def _rot(a, b):
    ca, sa, cb, sb = _math.cos(a), _math.sin(a), _math.cos(b), _math.sin(b)
    r0 = (f32(ca * cb), f32(sa * cb), f32(-sb))
    r1 = (f32(-sa), f32(ca), 0.0)
    r2 = (f32(ca * sb), f32(sa * sb), f32(cb))
    return r0, r1, r2


FULL_GEOMETRIES = [
    # (rows, translation, node speed, incoming, normal, impact offset)
    (((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)), (10.0, 20.0, 30.0), (0.0, 0.0, 0.0),
     (300.0, -40.0, 5.0), (0.0, 1.0, 0.0), (0.25, -0.5, 0.125)),
    (_rot(0.7, 0.3), (-512.5, 77.25, 1033.75), (1.5, -0.25, 0.75),
     (-123.456, 78.9, 333.3), (f32(0.6), f32(0.8), 0.0), (0.1, 0.2, 0.3)),
    (_rot(-2.1, 1.2), (3.0, 4.0, 5.0), (0.0, -9.81, 0.0),
     (17.0, 900.0, -45.5), (0.0, f32(_math.sqrt(0.5)), f32(_math.sqrt(0.5))), (0.0, 0.0, 0.0)),
]
FULL_TICKS = [0, 1, 2, 3, 77, 0x1FF, 0x200, 0x3FE, 0x3FF, 12345, 0x5EED, 0x7FFFFFFF]


def _big_fake(host, label, slots, floats=(), size=0x200, count=0xA0):
    """host.fake with a vtable of `count` slots (Host2's fakes stop at 0x17C; the projectile's
    getDamage is +0x230). Extra slot stubs are made once per host and offset."""
    from suite_server_open2 import SLOTS
    extra = host.__dict__.setdefault("_extra_stubs", {})
    obj = host.fake(label, slots, size=size, floats=floats)
    vtable = host.m.alloc(count * 4)
    for i in range(count):
        if i < SLOTS:
            stub = host.float_stubs[i] if i * 4 in floats else host.int_stubs[i]
        else:
            key = (i, i * 4 in floats)
            if key not in extra:
                if key[1]:
                    extra[key] = host.m._stub(b"\xd9\x05" + struct.pack("<I", host.flt) + b"\xc3", host._slot_handler(i * 4, True))
                else:
                    extra[key] = host.m.logging_stub(host._slot_handler(i * 4, False))
            stub = extra[key]
        host.m.put_u32(vtable + i * 4, stub)
    host.m.put_u32(obj, vtable)
    return obj


def _full_common(host, case_geom, launch=100.0, world=101.5):
    rows, trans, speed, incoming, normal, offset = case_geom
    got = []
    matrix = []
    for r in rows:
        matrix += [r[0], r[1], r[2], 0.0]
    matrix += [trans[0], trans[1], trans[2], 1.0]
    mat = host.m.alloc(64, struct.pack("<16f", *matrix))
    pos = host.m.alloc(12, struct.pack("<3f", *trans))
    spd = host.m.alloc(12, struct.pack("<3f", *speed))

    def set_matrix(args):
        got.append(["projectile", "0x8c"] + [fb(v) for v in struct.unpack("<16f", host.m.read(args[0], 64))])
        return 0

    def set_speed(args):
        got.append(["node", "0x68"] + [fb(v) for v in struct.unpack("<3f", host.m.read(args[0], 12))])
        return 0

    def post(args):
        got.append(["objectManager", "0xd0", host.arg_label(args[0]), "%08x" % args[1], "%08x" % args[2]])
        return 0

    node = host.fake("node", {0x60: spd, 0x68: set_speed}, size=0x200)
    projectile = _big_fake(host, "projectile", {0x6C: pos, 0x230: 1.0, 0x84: mat, 0x8C: set_matrix}, floats=(0x230,))
    host.m.put_u32(projectile + 0x44, node)
    host.m.write(projectile + 0x190, struct.pack("<f", launch))
    om = host.fake("objectManager", {0xD0: post})
    system = host.fake("system", {0x18: 0.0}, floats=(0x18,))
    host.m.put_u32(0x08B1B920, om)
    host.m.put_u32(0x08AC0D20, system)
    host.m.write(WORLD_TIME, struct.pack("<d", world))
    vin = host.m.alloc(12, struct.pack("<3f", *incoming))
    vnorm = host.m.alloc(12, struct.pack("<3f", *normal))
    voff = host.m.alloc(12, struct.pack("<3f", *offset))
    inputs = {"matrix": [fb(v) for v in matrix], "node_speed": [fb(v) for v in speed], "incoming": [fb(v) for v in incoming],
              "normal": [fb(v) for v in normal], "offset": [fb(v) for v in offset], "launch_time_0x190": fb(launch),
              "world_time": struct.pack("<d", world)[::-1].hex(), "damage_0x230": fb(1.0)}
    return got, projectile, vin, vnorm, voff, inputs


def run_ricochet_full(host, writer):
    suite = "arith.ricochetFull"
    sym = "_ZN4dice3hfe5world19DefaultRicochetComp8ricochetERKNS0_4Vec3ES5_S5_fffRfRS3_S6_"
    for gi, geom in enumerate(FULL_GEOMETRIES):
        for tick in FULL_TICKS:
            host.reset()
            got, projectile, vin, vnorm, voff, inputs = _full_common(host, geom)
            host.m.put_u32(TICK, tick)
            host.m.put_u32(0x08AB0660, 0xA5A5A5A5)
            this = host.m.alloc(0x40)
            host.m.put_u32(this + 0x0C, projectile)
            out_time = host.m.alloc(4, struct.pack("<I", 0xA5A5A5A5))
            out_pos = host.m.alloc(12, b"\xa5" * 12)
            out_dmg = host.m.alloc(4, struct.pack("<I", 0xA5A5A5A5))
            r = host.call2(sym, [this, voff, vin, vnorm, u32bits(1.0), u32bits(0.0), u32bits(2.0), out_time, out_pos, out_dmg])
            inputs.update({"tick": "%08x" % tick, "retained": fb(1.0), "base_damage": fb(0.0), "sampled_lifetime": fb(2.0)})
            case(writer, host, suite, "geometry%d/tick-%08x" % (gi, tick), sym, inputs,
                 {"result": r.eax & 0xFF, "recorded": got, "calls": host.calls,
                  "last_ricochet_time": "%08x" % host.m.u32(out_time),
                  "world_position": ["%08x" % host.m.u32(out_pos + 4 * k) for k in range(3)],
                  "current_damage": "%08x" % host.m.u32(out_dmg), "state_global_after": "%08x" % host.m.u32(0x08AB0660)},
                 model="fake projectile, node, objectManager and g_system; world time 101.5, launch time 100.0")


def run_penetrate_full(host, writer):
    suite = "arith.penetrateFull"
    sym = "_ZN4dice3hfe5world20DefaultPenetrateComp9penetrateEPNS1_7IObjectERKNS0_4Vec3EiifffRfRS5_S8_"
    for gi, geom in enumerate(FULL_GEOMETRIES):
        for tick in FULL_TICKS:
            host.reset()
            got, projectile, vin, vnorm, voff, inputs = _full_common(host, geom)
            host.m.put_u32(TICK, tick)
            host.m.put_u32(0x08AB0700, 0xA5A5A5A5)
            material = host.fake("material", {0x5C: 1, 0x64: 1, 0x3C: 0.0, 0x54: 0.3, 0x44: 0.0}, floats=(0x3C, 0x54, 0x44))
            mm = host.fake("materialManager", {0x24: material})
            host.m.put_u32(0x08AD2820, mm)
            tmpl = host.m.alloc(0x40)
            this = host.m.alloc(0x40)
            host.m.put_u32(this + 0x0C, projectile)
            host.m.put_u32(this + 0x18, tmpl)
            out_time = host.m.alloc(4, struct.pack("<I", 0xA5A5A5A5))
            out_pos = host.m.alloc(12, b"\xa5" * 12)
            out_dmg = host.m.alloc(4, struct.pack("<I", 0xA5A5A5A5))
            r = host.call2(sym, [this, 0, voff, 0, 0, u32bits(1.0), u32bits(0.0), u32bits(2.0), out_time, out_pos, out_dmg])
            inputs.update({"tick": "%08x" % tick, "damage_scale": fb(1.0), "min_damage": fb(0.0), "time_scale": fb(2.0),
                           "penetration_deviation": fb(0.3)})
            case(writer, host, suite, "geometry%d/tick-%08x" % (gi, tick), sym, inputs,
                 {"result": r.eax & 0xFF, "recorded": got, "calls": host.calls,
                  "out_time": "%08x" % host.m.u32(out_time),
                  "out_position": ["%08x" % host.m.u32(out_pos + 4 * k) for k in range(3)],
                  "out_damage": "%08x" % host.m.u32(out_dmg), "state_global_after": "%08x" % host.m.u32(0x08AB0700)},
                 model="fake projectile, node, material (water, override), materialManager, objectManager and g_system; "
                       "null target (offset passed as the direction)")


# -- More full-function cases: the deviation-sum association and every normalisation branch ----
#
# Chosen before the tree's code was read, from the ELF operation order only (checked
# against the emulator's x87 operands at the sum instructions: ricochet 0x0829940D/0x08299419/
# 0x0829944F + 0x08299483/0x0829947F/0x0829948B, penetration 0x0829A9CD/0x0829A9DC/0x0829A9E4 +
# 0x0829AA2C/0x0829AA30/0x0829AA3A):
# - "assoc/*": the z sum (row0.z*a + row2.z) + row1.z*b, with row0.z*a + row1.z*b chosen so that the
#   exact sum is a binary32 midpoint; (row0*a + row2) + row1*b and row2 + (row0*a + row1*b) then store
#   different binary32 values (the products of the 64-bit deviation round differently). Ricochet:
#   direction = node speed (0.5, 0.5, 0.70710677f) with zero incoming velocity (length within 2^-23 of
#   one, so the first normalisation keeps it), matrix row 1 = (0, m1y, m1z) giving row0.z = -m1y/2 and
#   row1.z = f32(m1z/2 + row0.z * 0.70710677f). Penetration: the matrix rows are the sum's rows.
# - "branch/*": the zero, near-one and normalising arms of each normalisation (ricochet: the direction,
#   the deviated forward vector and the two cross products; penetration: the forward vector and the two
#   cross products), including near-one cases whose extended |l^2 - 1| lies in (eps/2, eps), where a
#   test on the binary32-rounded length would normalise, and one below 1 (penetration); and four
#   narrow-band cases whose extended test value lies in (eps*(1 - 2^-25), eps), so that a binary32
#   rounding of the difference (near-one) or of the length (near-zero) reaches eps.
# Penetration's material deviation (+0x54) is per case (0.3f unless stated).

def _words_to_floats(words):
    return tuple(struct.unpack("<f", struct.pack("<I", int(w, 16)))[0] for w in words)


FULL_EXTRA = [
    # (function, id, matrix rows 0-2, translation, node speed, incoming, normal, offset, tick, deviation)
    ('p', 'assoc/tick-00000007', (('3f800000', '3e800000', '3f9b5355'), ('3f000000', 'bf400000', 'bf24e4a2'), ('3e000000', '3f200000', '3ec00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000007, '3e99999a'),
    ('p', 'assoc/tick-0000000e', (('3f800000', '3e800000', '41535e38'), ('3f000000', 'bf400000', 'c139b0d8'), ('3e000000', '3f200000', '3f500000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000000e, '3e99999a'),
    ('p', 'assoc/tick-00000015', (('3f800000', '3e800000', '415acb54'), ('3f000000', 'bf400000', 'c1232f44'), ('3e000000', '3f200000', '3fc00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000015, '3e99999a'),
    ('p', 'assoc/tick-0000001c', (('3f800000', '3e800000', 'c04623f0'), ('3f000000', 'bf400000', '40ab2ace'), ('3e000000', '3f200000', 'bf200000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000001c, '3e99999a'),
    ('p', 'assoc/tick-00000023', (('3f800000', '3e800000', '40b747f4'), ('3f000000', 'bf400000', 'c08401d8'), ('3e000000', '3f200000', '3ec00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000023, '3e99999a'),
    ('p', 'assoc/tick-0000002a', (('3f800000', '3e800000', '41395088'), ('3f000000', 'bf400000', 'c0e8e690'), ('3e000000', '3f200000', '3f500000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000002a, '3e99999a'),
    ('p', 'assoc/tick-00000054', (('3f800000', '3e800000', 'c183c918'), ('3f000000', 'bf400000', '418ab80c'), ('3e000000', '3f200000', '3fc00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000054, '3e99999a'),
    ('p', 'assoc/tick-0000005b', (('3f800000', '3e800000', '3f3dd6d8'), ('3f000000', 'bf400000', 'c0ce5838'), ('3e000000', '3f200000', 'bf200000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000005b, '3e99999a'),
    ('p', 'assoc/tick-00000069', (('3f800000', '3e800000', 'c2209d36'), ('3f000000', 'bf400000', '42536aea'), ('3e000000', '3f200000', '3ec00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000069, '3e99999a'),
    ('p', 'assoc/tick-00000077', (('3f800000', '3e800000', 'c13380c2'), ('3f000000', 'bf400000', '414d23c4'), ('3e000000', '3f200000', '3f500000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000077, '3e99999a'),
    ('p', 'assoc/tick-0000007e', (('3f800000', '3e800000', 'c19f7662'), ('3f000000', 'bf400000', '41b34766'), ('3e000000', '3f200000', '3fc00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000007e, '3e99999a'),
    ('p', 'assoc/tick-00000085', (('3f800000', '3e800000', '3e3ed0f0'), ('3f000000', 'bf400000', 'bfc2dfd0'), ('3e000000', '3f200000', 'bf200000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000085, '3e99999a'),
    ('p', 'assoc/tick-0000008c', (('3f800000', '3e800000', '40df8d6a'), ('3f000000', 'bf400000', '40aa1024'), ('3e000000', '3f200000', '3ec00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000008c, '3e99999a'),
    ('p', 'assoc/tick-000000a8', (('3f800000', '3e800000', '40a6dd90'), ('3f000000', 'bf400000', 'bfbe1890'), ('3e000000', '3f200000', '3f500000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x000000a8, '3e99999a'),
    ('p', 'assoc/tick-000000e0', (('3f800000', '3e800000', 'c22465e8'), ('3f000000', 'bf400000', '42f2c484'), ('3e000000', '3f200000', '3fc00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x000000e0, '3e99999a'),
    ('p', 'assoc/tick-000000e7', (('3f800000', '3e800000', '418121b8'), ('3f000000', 'bf400000', 'c23474da'), ('3e000000', '3f200000', 'bf200000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x000000e7, '3e99999a'),
    ('p', 'assoc/tick-000000f5', (('3f800000', '3e800000', 'c1660410'), ('3f000000', 'bf400000', '41cbdbc8'), ('3e000000', '3f200000', '3ec00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x000000f5, '3e99999a'),
    ('p', 'assoc/tick-000000fc', (('3f800000', '3e800000', 'c1e16708'), ('3f000000', 'bf400000', '4215bb0c'), ('3e000000', '3f200000', '3f500000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x000000fc, '3e99999a'),
    ('p', 'assoc/tick-00000103', (('3f800000', '3e800000', '41b1331a'), ('3f000000', 'bf400000', '41eb56f0'), ('3e000000', '3f200000', '3fc00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000103, '3e99999a'),
    ('p', 'assoc/tick-0000010a', (('3f800000', '3e800000', 'c15267b0'), ('3f000000', 'bf400000', 'c1579a64'), ('3e000000', '3f200000', 'bf200000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000010a, '3e99999a'),
    ('p', 'assoc/tick-00000111', (('3f800000', '3e800000', '4086f4dc'), ('3f000000', 'bf400000', '4043a9d0'), ('3e000000', '3f200000', '3ec00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000111, '3e99999a'),
    ('p', 'assoc/tick-0000011f', (('3f800000', '3e800000', '422e43c8'), ('3f000000', 'bf400000', 'c1c22d6c'), ('3e000000', '3f200000', '3f500000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000011f, '3e99999a'),
    ('p', 'assoc/tick-00000126', (('3f800000', '3e800000', '424f9004'), ('3f000000', 'bf400000', 'c1af48b0'), ('3e000000', '3f200000', '3fc00000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000126, '3e99999a'),
    ('p', 'assoc/tick-0000012d', (('3f800000', '3e800000', 'bf15a75c'), ('3f000000', 'bf400000', '400c5cc8'), ('3e000000', '3f200000', 'bf200000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('43960000', 'c2200000', '40a00000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000012d, '3e99999a'),
    ('r', 'assoc/tick-000000fc', (('3f800000', '00000000', '00000000'), ('00000000', '431b3bbc', '43905f78'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000000fc, None),
    ('r', 'assoc/tick-00000103', (('3f800000', '00000000', '00000000'), ('00000000', 'c31f110d', '423b155a'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000103, None),
    ('r', 'assoc/tick-0000010a', (('3f800000', '00000000', '00000000'), ('00000000', 'c2a5524c', 'c1edb904'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000010a, None),
    ('r', 'assoc/tick-0000019d', (('3f800000', '00000000', '00000000'), ('00000000', 'c313d2b9', 'c282b5f9'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000019d, None),
    ('r', 'assoc/tick-000002fb', (('3f800000', '00000000', '00000000'), ('00000000', '42929130', 'c1dca42f'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000002fb, None),
    ('r', 'assoc/tick-0000036b', (('3f800000', '00000000', '00000000'), ('00000000', '42d25094', '421c10d7'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000036b, None),
    ('r', 'assoc/tick-00000372', (('3f800000', '00000000', '00000000'), ('00000000', '4337ed48', 'c21aea57'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000372, None),
    ('r', 'assoc/tick-00000379', (('3f800000', '00000000', '00000000'), ('00000000', '429a91fa', '4115e9a6'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000379, None),
    ('r', 'assoc/tick-00000055', (('3f800000', '00000000', '00000000'), ('00000000', '42b0b9c4', 'c1aef44f'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000055, None),
    ('r', 'assoc/tick-0000005c', (('3f800000', '00000000', '00000000'), ('00000000', 'c32068e0', 'c400a8ee'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000005c, None),
    ('r', 'assoc/tick-0000006a', (('3f800000', '00000000', '00000000'), ('00000000', 'c2c53520', 'c3d4362c'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000006a, None),
    ('r', 'assoc/tick-000000da', (('3f800000', '00000000', '00000000'), ('00000000', '42968e4c', '3fdf6938'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000000da, None),
    ('r', 'assoc/tick-000002e0', (('3f800000', '00000000', '00000000'), ('00000000', 'c29c42e0', 'c1ca8a53'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000002e0, None),
    ('r', 'assoc/tick-0000035e', (('3f800000', '00000000', '00000000'), ('00000000', 'c2a14f72', 'c0dbc29f'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000035e, None),
    ('r', 'assoc/tick-00000365', (('3f800000', '00000000', '00000000'), ('00000000', 'c2af5f48', 'c1bdb257'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000365, None),
    ('r', 'assoc/tick-0000010c', (('3f800000', '00000000', '00000000'), ('00000000', '43e1e190', '4221d386'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000010c, None),
    ('r', 'assoc/tick-00000113', (('3f800000', '00000000', '00000000'), ('00000000', '432a78f4', '41932d22'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000113, None),
    ('r', 'assoc/tick-0000013d', (('3f800000', '00000000', '00000000'), ('00000000', 'c29defd8', '417f58d5'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000013d, None),
    ('r', 'assoc/tick-00000198', (('3f800000', '00000000', '00000000'), ('00000000', '430bc5fc', '420dd2fc'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000198, None),
    ('r', 'assoc/tick-000001bb', (('3f800000', '00000000', '00000000'), ('00000000', 'c2900270', '43146d6f'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000001bb, None),
    ('r', 'assoc/tick-000002a9', (('3f800000', '00000000', '00000000'), ('00000000', '4347c42e', 'c268bd8b'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000002a9, None),
    ('r', 'assoc/tick-00000320', (('3f800000', '00000000', '00000000'), ('00000000', '42d4bfef', '424a4c8c'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000320, None),
    ('r', 'assoc/tick-0000032e', (('3f800000', '00000000', '00000000'), ('00000000', '42971953', '41d7f5c2'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000032e, None),
    ('r', 'assoc/tick-00000335', (('3f800000', '00000000', '00000000'), ('00000000', '43a0b546', 'c3686cb4'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000335, None),
    ('r', 'assoc/tick-000000b2', (('3f800000', '00000000', '00000000'), ('00000000', 'c3934b30', 'c42c0c09'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000000b2, None),
    ('r', 'assoc/tick-000000f8', (('3f800000', '00000000', '00000000'), ('00000000', '42ed30aa', '42e12452'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000000f8, None),
    ('r', 'branch/zero-direction', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000004d, None),
    ('r', 'branch/tiny-direction', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('39000000', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000001ff, None),
    ('r', 'branch/direction-below-eps-ext', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('39b504f3', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00003039, None),
    ('r', 'branch/direction-above-eps', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('39b504f4', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00003039, None),
    ('r', 'branch/N1-near-one-band-above-1', (('3f800000', '00000000', '00000000'), ('00000000', '3ba1daeb', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '3f800000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000001, None),
    ('r', 'branch/N1-near-one-band-above-3', (('3f800000', '00000000', '00000000'), ('00000000', '3b302b38', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '3f800000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000003, None),
    ('r', 'branch/N1-near-one-clear-2', (('3f800000', '00000000', '00000000'), ('00000000', '3c07a534', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '3f800000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000002, None),
    ('r', 'branch/N1-near-one-after-init-normalise', (('3f800000', '00000000', '00000000'), ('00000000', '38800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '3f7fffff'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000200, None),
    ('r', 'branch/N2-near-one-1f1', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '3f800000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000001f1, None),
    ('r', 'branch/N2-near-one-22e', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '3f800000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000022e, None),
    ('r', 'branch/N2-near-one-26b', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '3f800000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000026b, None),
    ('p', 'branch/zero-forward', (('00000000', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '00000000', '00000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000004d, '3e99999a'),
    ('p', 'branch/tiny-forward', (('38800000', '00000000', '00000000'), ('00000000', '38800000', '00000000'), ('00000000', '00000000', '00000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x000001ff, '3e99999a'),
    ('p', 'branch/forward-below-eps-ext', (('00000000', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('39b504f3', '00000000', '00000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00003039, '3e99999a'),
    ('p', 'branch/forward-above-eps', (('00000000', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('39b504f4', '00000000', '00000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00003039, '3e99999a'),
    ('p', 'branch/N1-near-one-band-above-1', (('3b57ce8e', '00000000', '00000000'), ('00000000', '3b57ce8e', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000001, '3e99999a'),
    ('p', 'branch/N1-near-one-band-above-3', (('3aeae44a', '00000000', '00000000'), ('00000000', '3aeae44a', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000003, '3e99999a'),
    ('p', 'branch/N1-near-one-clear-2', (('3bb4dc45', '00000000', '00000000'), ('00000000', '3bb4dc45', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000002, '3e99999a'),
    ('p', 'branch/N1-near-one-band-below', (('38800000', '00000000', '00000000'), ('00000000', '38800000', '00000000'), ('00000000', '00000000', '3f7fffff')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000200, '3e99999a'),
    ('p', 'branch/small-deviation', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000001, '37800000'),
    ('p', 'branch/N3-normalise-9', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000009, '3b176003'),
    ('p', 'branch/N2-zero-parallel', (('3f800000', '00000000', '00000000'), ('00000000', '00000000', '3f800000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000002, '37800000'),
    ('p', 'branch/N2-zero-row1-zero', (('3f800000', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000003, '3e99999a'),
    # Narrow bands: extended test value in (eps*(1 - 2^-25), eps), its binary32 rounding is eps.
    ('r', 'branch/N1-near-one-difference-rounds-to-eps-5', (('3f800000', '00000000', '00000000'), ('00000000', '3c7dd912', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('00000000', '00000000', '3f800000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000005, None),
    ('r', 'branch/direction-length-rounds-to-eps', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('39b504f3', '334e2899', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00003039, None),
    ('p', 'branch/N1-near-one-difference-rounds-to-eps-3', (('3b462bf6', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000003, '3e99999a'),
    ('p', 'branch/N1-length-rounds-to-eps-3', (('3b462bf6', '00000000', '00000000'), ('00000000', '00000000', '00000000'), ('00000000', '00000000', '00000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000003, '3e99999a'),
    # The same midpoint construction in the x / y sums (ricochet y: row0.y = m1z/2, row1.y =
    # f32(r2z * (m1y*r2z - m1z/2) + m1y/4), r2y = 0.5); speed/*: direction or node speed whose squared
    # length has a square root that rounds differently from the root of its binary32 rounding.
    ('p', 'assoc-x/tick-0000012c', (('3f8d8d08', '3f000000', '3f400000'), ('3e096f40', '3e800000', '3f200000'), ('3f200000', '3ec00000', '3f000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000012c, '3e99999a'),
    ('p', 'assoc-y/tick-0000012c', (('3e800000', '3f0d8d08', '3f400000'), ('bf000000', '3d896f40', '3f200000'), ('3e000000', 'bee00000', '3f000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x0000012c, '3e99999a'),
    ('p', 'assoc-x/tick-00000132', (('c320b328', '3f000000', '3f400000'), ('4362b114', '3e800000', '3f200000'), ('3f200000', '3ec00000', '3f000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000132, '3e99999a'),
    ('p', 'assoc-y/tick-00000132', (('3e800000', '41109268', '3f400000'), ('bf000000', 'c12a7cb4', '3f200000'), ('3e000000', 'bee00000', '3f000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000132, '3e99999a'),
    ('p', 'assoc-x/tick-00000135', (('c1bf26e8', '3f000000', '3f400000'), ('4131bc6c', '3e800000', '3f200000'), ('3f200000', '3ec00000', '3f000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000135, '3e99999a'),
    ('p', 'assoc-y/tick-00000135', (('3e800000', '414fde38', '3f400000'), ('bf000000', 'c0ec2284', '3f200000'), ('3e000000', 'bee00000', '3f000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000135, '3e99999a'),
    ('p', 'assoc-x/tick-00000138', (('c1dfaaea', '3f000000', '3f400000'), ('c0db8228', '3e800000', '3f200000'), ('3f200000', '3ec00000', '3f000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000138, '3e99999a'),
    ('p', 'assoc-y/tick-00000138', (('3e800000', '412827fe', '3f400000'), ('bf000000', '40207378', '3f200000'), ('3e000000', 'bee00000', '3f000000')), ('41200000', '41a00000', '41f00000'), ('3fc00000', 'c0000000', '3f000000'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000138, '3e99999a'),
    ('r', 'assoc-y/tick-000001f4', (('3f800000', '00000000', '00000000'), ('00000000', '41a262fc', 'c19bd43c'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000001f4, None),
    ('r', 'assoc-y/tick-000001f9', (('3f800000', '00000000', '00000000'), ('00000000', 'c118ce94', '403ce8b0'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000001f9, None),
    ('r', 'assoc-y/tick-000001fe', (('3f800000', '00000000', '00000000'), ('00000000', '4025aae4', 'c107e978'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x000001fe, None),
    ('r', 'assoc-y/tick-00000208', (('3f800000', '00000000', '00000000'), ('00000000', 'c0a002cd', 'be3e7c40'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000208, None),
    ('r', 'assoc-y/tick-0000020d', (('3f800000', '00000000', '00000000'), ('00000000', '432019f1', '42bf9df8'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x0000020d, None),
    ('r', 'assoc-y/tick-00000212', (('3f800000', '00000000', '00000000'), ('00000000', 'c1ee0055', 'c1ffff18'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('3f000000', '3f000000', '3f3504f3'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000212, None),
    ('r', 'speed/0', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('bfb9d09e', '42b3aa67', '4370d332'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000001, None),
    ('p', 'speed/0', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('bfb9d09e', '42b3aa67', '4370d332'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000001, '3e99999a'),
    ('r', 'speed/1', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('4243b00e', 'c356b79b', 'c382b01e'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000002, None),
    ('p', 'speed/1', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('4243b00e', 'c356b79b', 'c382b01e'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000002, '3e99999a'),
    ('r', 'speed/2', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('4362d88d', 'c35b03ba', '431e93c2'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000003, None),
    ('p', 'speed/2', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('4362d88d', 'c35b03ba', '431e93c2'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000003, '3e99999a'),
    ('r', 'speed/3', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('40400000', '40800000', '40a00000'), ('40bbfbd7', 'c38092e1', '4371eeb0'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', '3f000000', 'be000000'), 0x00000004, None),
    ('p', 'speed/3', (('3f800000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('00000000', '00000000', '3f800000')), ('41200000', '41a00000', '41f00000'), ('40bbfbd7', 'c38092e1', '4371eeb0'), ('00000000', '00000000', '00000000'), ('00000000', '3f800000', '00000000'), ('3e800000', 'bf000000', '3e000000'), 0x00000004, '3e99999a'),
]


def run_full_extra(host, writer):
    for fn, cid, rows, trans, speed, incoming, normal, offset, tick, dev in FULL_EXTRA:
        geom = (tuple(_words_to_floats(r) for r in rows), _words_to_floats(trans), _words_to_floats(speed),
                _words_to_floats(incoming), _words_to_floats(normal), _words_to_floats(offset))
        host.reset()
        got, projectile, vin, vnorm, voff, inputs = _full_common(host, geom)
        host.m.put_u32(TICK, tick)
        out_time = host.m.alloc(4, struct.pack("<I", 0xA5A5A5A5))
        out_pos = host.m.alloc(12, b"\xa5" * 12)
        out_dmg = host.m.alloc(4, struct.pack("<I", 0xA5A5A5A5))
        if fn == "r":
            suite = "arith.ricochetFull"
            sym = "_ZN4dice3hfe5world19DefaultRicochetComp8ricochetERKNS0_4Vec3ES5_S5_fffRfRS3_S6_"
            host.m.put_u32(0x08AB0660, 0xA5A5A5A5)
            this = host.m.alloc(0x40)
            host.m.put_u32(this + 0x0C, projectile)
            r = host.call2(sym, [this, voff, vin, vnorm, u32bits(1.0), u32bits(0.0), u32bits(2.0), out_time, out_pos, out_dmg])
            inputs.update({"tick": "%08x" % tick, "retained": fb(1.0), "base_damage": fb(0.0), "sampled_lifetime": fb(2.0)})
            case(writer, host, suite, cid, sym, inputs,
                 {"result": r.eax & 0xFF, "recorded": got, "calls": host.calls,
                  "last_ricochet_time": "%08x" % host.m.u32(out_time),
                  "world_position": ["%08x" % host.m.u32(out_pos + 4 * k) for k in range(3)],
                  "current_damage": "%08x" % host.m.u32(out_dmg), "state_global_after": "%08x" % host.m.u32(0x08AB0660)},
                 model="fake projectile, node, objectManager and g_system; world time 101.5, launch time 100.0")
        else:
            suite = "arith.penetrateFull"
            sym = "_ZN4dice3hfe5world20DefaultPenetrateComp9penetrateEPNS1_7IObjectERKNS0_4Vec3EiifffRfRS5_S8_"
            deviation = _words_to_floats([dev])[0]
            host.m.put_u32(0x08AB0700, 0xA5A5A5A5)
            material = host.fake("material", {0x5C: 1, 0x64: 1, 0x3C: 0.0, 0x54: deviation, 0x44: 0.0}, floats=(0x3C, 0x54, 0x44))
            mm = host.fake("materialManager", {0x24: material})
            host.m.put_u32(0x08AD2820, mm)
            tmpl = host.m.alloc(0x40)
            this = host.m.alloc(0x40)
            host.m.put_u32(this + 0x0C, projectile)
            host.m.put_u32(this + 0x18, tmpl)
            r = host.call2(sym, [this, 0, voff, 0, 0, u32bits(1.0), u32bits(0.0), u32bits(2.0), out_time, out_pos, out_dmg])
            inputs.update({"tick": "%08x" % tick, "damage_scale": fb(1.0), "min_damage": fb(0.0), "time_scale": fb(2.0),
                           "penetration_deviation": dev})
            case(writer, host, suite, cid, sym, inputs,
                 {"result": r.eax & 0xFF, "recorded": got, "calls": host.calls,
                  "out_time": "%08x" % host.m.u32(out_time),
                  "out_position": ["%08x" % host.m.u32(out_pos + 4 * k) for k in range(3)],
                  "out_damage": "%08x" % host.m.u32(out_dmg), "state_global_after": "%08x" % host.m.u32(0x08AB0700)},
                 model="fake projectile, node, material (water, override), materialManager, objectManager and g_system; "
                       "null target (offset passed as the direction)")


# -- Time output of ricochet / penetration -----------------------------------------
#
# ELF ricochet 0x082997A9..0x082997E0, penetration 0x0829AEB6..0x0829AEE8: the product (ricochet
# sampledLifetime +0x20 * retainedFraction +0x18; penetration arg +0x24 * arg +0x1C) stays on the x87
# stack through the launch-time addition (+0x190, FSTS is a copy only), the sum is stored to float,
# the world time (double return) is stored to float, and the float difference goes to postMessage.
# Inputs chosen with that model so that a product narrowed before the add ("P"), a world time kept
# double ("D") or a sum kept extended through the subtraction ("E") give another result; "none" are
# controls. Identity geometry, tick 1, penetration deviation 0.3f.
TIME_CASES = [
    # (id, s, r, launch, world time (binary64 big-endian hex))
    ('P-00', '41b2a019', '3f756f2c', '42c96a86', '4058bf0b1e353f7d'),
    ('P-01', '41c556d4', '3f3a7564', '42f5dba2', '405abee41fdbc327'),
    ('P-02', '41eea452', '3f1231ab', '431c19f9', '4059cfa2cde46f54'),
    ('P-03', '4196b5bf', '3ef31c5f', '43139c33', '405e8c796478f47a'),
    ('P-04', '41730127', '3f6ab970', '42b5faf7', '40624e81c3e38b4a'),
    ('P-05', '41d5d996', '3f54d530', '42ca260b', '40593d965df3b646'),
    ('P-06', '41c3f64d', '3f6c2406', '42cbdbac', '405940e623d70a3d'),
    ('P-07', '41ea1a27', '3f6cd54f', '431d6144', '4063b6c83e76c8b4'),
    ('D-08', '41a9cf68', '3f2b606a', '42c2f4bc', '405825a1bd70a3d7'),
    ('D-09', '41115c0c', '3df3b36e', '430d7590', '4061aa7f207d1004'),
    ('D-10', '4141e0ce', '3f69d9a2', '431718f8', '40673943d024a4cd'),
    ('D-11', '41c2a71d', '3ec907aa', '42e0312f', '406259440d61de9c'),
    ('D-12', '3fa8ecef', '3e9ee672', '4303a341', '4060667469ba5e35'),
    ('D-13', '41edbdfa', '3eeef55b', '42ec83be', '40673f892691fad5'),
    ('E-14', '41a10abe', '3e9f8541', '42ca8c0d', '40586c5ae19c4360'),
    ('E-15', '41c06295', '3f06844b', '42d28bdb', '40667fcf83a7a942'),
    ('E-16', '41d20605', '3e9a467e', '42d43477', '40638dd241134142'),
    ('E-17', '41eebb79', '3f28d976', '42e72af8', '4066918bde4a9236'),
    ('PD-18', '41d2738d', '3f09c06c', '42c14110', '40617927bb0a9c8e'),
    ('PD-19', '416aa5e3', '3ebf9970', '42d06852', '4060570a86cc4f0e'),
    ('PD-20', '41cb0ff2', '3dafa3f0', '42d54332', '405a82b412f1a9fc'),
    ('PD-21', '41ce7ace', '3f25d644', '42fa6e2b', '4065ce9f45904d22'),
    ('none-22', '3f02c095', '3f08058c', '42b7869f', '4066503e0675a42e'),
    ('none-23', '41e035de', '3f2c8803', '42e57c96', '4057c5e0a43c8a2e'),
]


def run_time_extra(host, writer):
    geom = FULL_GEOMETRIES[0]
    for cid, sw, rw, lw, world_hex in TIME_CASES:
        s_, r_, launch = _words_to_floats([sw, rw, lw])
        world = struct.unpack(">d", bytes.fromhex(world_hex))[0]
        for fn in ("r", "p"):
            host.reset()
            got, projectile, vin, vnorm, voff, inputs = _full_common(host, geom, launch, world)
            host.m.put_u32(TICK, 1)
            out_time = host.m.alloc(4, struct.pack("<I", 0xA5A5A5A5))
            out_pos = host.m.alloc(12, b"\xa5" * 12)
            out_dmg = host.m.alloc(4, struct.pack("<I", 0xA5A5A5A5))
            if fn == "r":
                sym = "_ZN4dice3hfe5world19DefaultRicochetComp8ricochetERKNS0_4Vec3ES5_S5_fffRfRS3_S6_"
                host.m.put_u32(0x08AB0660, 0xA5A5A5A5)
                this = host.m.alloc(0x40)
                host.m.put_u32(this + 0x0C, projectile)
                r = host.call2(sym, [this, voff, vin, vnorm, u32bits(r_), u32bits(0.0), u32bits(s_), out_time, out_pos, out_dmg])
                inputs.update({"tick": "%08x" % 1, "retained": fb(r_), "base_damage": fb(0.0), "sampled_lifetime": fb(s_)})
                case(writer, host, "arith.ricochetFull", "time/" + cid, sym, inputs,
                     {"result": r.eax & 0xFF, "recorded": got, "calls": host.calls,
                      "last_ricochet_time": "%08x" % host.m.u32(out_time),
                      "world_position": ["%08x" % host.m.u32(out_pos + 4 * k) for k in range(3)],
                      "current_damage": "%08x" % host.m.u32(out_dmg), "state_global_after": "%08x" % host.m.u32(0x08AB0660)},
                     model="fake projectile, node, objectManager and g_system; launch and world time per case")
            else:
                sym = "_ZN4dice3hfe5world20DefaultPenetrateComp9penetrateEPNS1_7IObjectERKNS0_4Vec3EiifffRfRS5_S8_"
                host.m.put_u32(0x08AB0700, 0xA5A5A5A5)
                material = host.fake("material", {0x5C: 1, 0x64: 1, 0x3C: 0.0, 0x54: 0.3, 0x44: 0.0}, floats=(0x3C, 0x54, 0x44))
                mm = host.fake("materialManager", {0x24: material})
                host.m.put_u32(0x08AD2820, mm)
                tmpl = host.m.alloc(0x40)
                this = host.m.alloc(0x40)
                host.m.put_u32(this + 0x0C, projectile)
                host.m.put_u32(this + 0x18, tmpl)
                r = host.call2(sym, [this, 0, voff, 0, 0, u32bits(r_), u32bits(0.0), u32bits(s_), out_time, out_pos, out_dmg])
                inputs.update({"tick": "%08x" % 1, "damage_scale": fb(r_), "min_damage": fb(0.0), "time_scale": fb(s_),
                               "penetration_deviation": fb(0.3)})
                case(writer, host, "arith.penetrateFull", "time/" + cid, sym, inputs,
                     {"result": r.eax & 0xFF, "recorded": got, "calls": host.calls,
                      "out_time": "%08x" % host.m.u32(out_time),
                      "out_position": ["%08x" % host.m.u32(out_pos + 4 * k) for k in range(3)],
                      "out_damage": "%08x" % host.m.u32(out_dmg), "state_global_after": "%08x" % host.m.u32(0x08AB0700)},
                     model="fake projectile, node, material (water, override), materialManager, objectManager and g_system; "
                           "null target; launch and world time per case")
