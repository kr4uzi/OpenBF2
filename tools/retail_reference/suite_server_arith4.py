"""Retail cases for the weapon and projectile functions of the dedicated arithmetic sweep that the
code review still names as wrong, and for the corrected functions of rounds 14 and 15
(suite "arith", appended after suite_server_arith3). Recorded from the retail ELF before the tree's
implementation of each function was read; inputs chosen from the ELF's instruction order with the
exact models in tools/retail_reference/arith4_models.py (each record is reproduced by the retail model;
the counts of records that separate each plausible wrong variant are printed by that file).

- arith.canTK: GenericProjectile::canTK (ELF 0x08284320), whole function: template (this +0x14C) +0x1AC
  compared with the -1.0f constant (0x0888B590, FUCOMI, unordered goes on); otherwise
  tk > (double world time (getWorldTime FLD QWORD 0x08AC0D60) - float launch time +0x190), FSUB on the
  x87 at 64-bit precision, FUCOMPI / SETA (unordered false).
- arith.reloadLeft: AmmoComp::getReloadTimeLeftInPercent (ELF 0x08257C30), whole function: this
  vtable +0xC8 (getIsReloading) answered by the fake; (u32)(this +0x2C - tick) zero-extended (FILD QWORD)
  divided by (u32) template (this +0x58) +0x10 zero-extended, FDIVP, returned in st(0).
- arith.refillPercent: AmmoComp::refillPercent (ELF 0x082573C0), whole function with the real callees
  needsRefill / shouldRefillBullets / getMaxRefillAmount / refillInternal running on the fake object's
  memory (AmmoComp layout: +0x0C owner, +0x14 magazine vector, +0x38 last refill tick, +0x3C carry,
  +0x4D, +0x54 linked weapon 0, +0x58 template: +0x34 magazines, +0x38 magazine size); the owner fake
  answers +0x1C0 (getPlayer), gameLogic (0x08ACBFA0) +0x13C.
- arith.recoilTimers: WeaponBasedRecoilComp::postFire's timer block (ELF 0x0827EB07..0x0827EB73) as a
  fragment: eax = tick, [ebp-0x8C] = this, this +0x74 = template (+0x1C recoil period, +0x20 return
  period); records this +0x6C and +0x70.
- arith.updateDeviation (SoldierDeviationComp::updateDeviation no-owner arm, 0x0825DFE0), arith.doReload (0x08257AF0),
  arith.totalReload (getTotalReloadTimeLeftInPercent, 0x08257C80), arith.coolWeapon (0x082547E0),
  arith.getDamage (GenericProjectile::getDamage, 0x082848D0): whole functions; see each runner.
"""
import struct

from suite_server_open2 import case
from suite_server_arith2 import Fragments, TICK, WORLD_TIME, _big_fake
from unicorn.x86_const import UC_X86_REG_EAX
from emu import CallAborted

GAME_LOGIC = 0x08ACBFA0


def _w(hexbits):
    return int(hexbits, 16) if isinstance(hexbits, str) else hexbits


def _st0(r):
    return r.st0[::-1].hex() if r.st0 is not None else None


def _changed(before, after, base=0):
    return [["0x%x" % (base + k), after[k:k + 4][::-1].hex()] for k in range(0, len(after), 4)
            if after[k:k + 4] != before[k:k + 4]]


# -- arith.canTK ------------------------------------------------------------------------------------
# (id, tk bits, world time double bits, launch bits)
def _cantk_cases():
    from arith4_models import cantk_cases
    return cantk_cases()


def run_cantk(host, writer):
    m = host.m
    sym = "_ZN4dice3hfe5world17GenericProjectile5canTKEv"
    for cid, tk, wt, launch in _cantk_cases():
        tk, wt, launch = "%08x" % tk, "%016x" % wt, "%08x" % launch
        host.reset()
        tmpl = m.alloc(0x200, b"\xa5" * 0x200)
        m.write(tmpl + 0x1AC, struct.pack("<I", _w(tk)))
        this = m.alloc(0x200, b"\xa5" * 0x200)
        m.put_u32(this + 0x14C, tmpl)
        m.write(this + 0x190, struct.pack("<I", _w(launch)))
        m.write(WORLD_TIME, struct.pack("<Q", _w(wt)))
        r = host.call2(sym, [this])
        case(writer, host, "arith.canTK", cid, sym,
             {"tk_tmpl_0x1ac": tk, "world_time": wt, "launch_time_0x190": launch},
             {"eax": r.eax & 0xFF, "fpu_depth": r.fpu_depth, "calls": host.calls},
             model="this +0x14C template as memory; world time global 0x08AC0D60")


# -- arith.reloadLeft -------------------------------------------------------------------------------
def run_reload_left(host, writer):
    from arith4_models import reload_left_cases
    m = host.m
    sym = "_ZNK4dice3hfe5world8AmmoComp26getReloadTimeLeftInPercentEv"
    for cid, reloading, done, tick, ticks in reload_left_cases():
        host.reset()
        tmpl = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(tmpl + 0x10, ticks)
        this = host.fake("ammo", {0xC8: reloading}, size=0x80)
        m.write(this + 4, b"\xa5" * 0x7C)
        m.put_u32(this + 0x2C, done)
        m.put_u32(this + 0x58, tmpl)
        m.put_u32(TICK, tick)
        r = host.call2(sym, [this])
        case(writer, host, "arith.reloadLeft", cid, sym,
             {"is_reloading_0xc8": reloading, "reload_done_0x2c": "%08x" % done, "tick": "%08x" % tick,
              "reload_ticks_tmpl_0x10": "%08x" % ticks},
             {"st0": _st0(r), "fpu_depth": r.fpu_depth, "calls": host.calls},
             model="fake this answering vtable +0xC8 (al); template +0x10 as memory; tick global 0x08AC0D68")


# -- arith.refillPercent ----------------------------------------------------------------------------
def run_refill_percent(host, writer):
    from arith4_models import refill_cases
    m = host.m
    sym = "_ZN4dice3hfe5world8AmmoComp13refillPercentEfb"
    for c in refill_cases():
        host.reset()
        tmpl = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(tmpl + 0x34, c["nmags"] & 0xFFFFFFFF)
        m.put_u32(tmpl + 0x38, c["magsize"] & 0xFFFFFFFF)
        store = m.alloc(4 * 64, b"\xa5" * (4 * 64))
        for k, v in enumerate(c["mags"]):
            m.put_u32(store + 4 * k, v & 0xFFFFFFFF)
        gl = host.fake("gameLogic", {0x13C: c.get("server", 0)})
        m.put_u32(GAME_LOGIC, gl)
        weapon = _big_fake(host, "linkedObject", {0x230: 0}) if c.get("player") else 0
        if weapon:
            host.fakes[weapon]["args"][0x230] = 2
        owner = _big_fake(host, "owner", {0x1C0: weapon})
        this = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(this + 0x0C, owner)
        m.put_u32(this + 0x14, store)
        m.put_u32(this + 0x18, store + 4 * len(c["mags"]))
        m.put_u32(this + 0x1C, store + 4 * 64)
        m.put_u32(this + 0x38, c["last"])
        m.put_u32(this + 0x3C, _w(c["carry"]))
        m.write(this + 0x4C, b"\x01\x01\x01\x01")
        m.put_u32(this + 0x54, 0)
        m.put_u32(this + 0x58, tmpl)
        m.put_u32(TICK, c["tick"])
        before = m.read(this, 0x80)
        try:
            r = host.call2(sym, [this, _w(c["pct"]), 1 if c["test"] else 0])
        except CallAborted as error:
            writer.skip("arith.refillPercent", c["id"], "%s; calls %s" % (error, host.calls))
            continue
        after = m.read(this, 0x80)
        end = m.u32(this + 0x18)
        n = (end - store) // 4
        mags = ["%08x" % m.u32(store + 4 * k) for k in range(n)]
        case(writer, host, "arith.refillPercent", c["id"], sym,
             {"percent": c["pct"], "test_only": 1 if c["test"] else 0, "magazines": ["%08x" % (v & 0xFFFFFFFF) for v in c["mags"]],
              "nr_of_mags_tmpl_0x34": "%08x" % (c["nmags"] & 0xFFFFFFFF), "mag_size_tmpl_0x38": "%08x" % (c["magsize"] & 0xFFFFFFFF),
              "last_refill_0x38": "%08x" % c["last"], "carry_0x3c": c["carry"], "tick": "%08x" % c["tick"],
              "player": 1 if weapon else 0, "is_server": c.get("server", 0)},
             {"st0": _st0(r), "fpu_depth": r.fpu_depth, "magazines": mags, "changed_words": _changed(before, after),
              "calls": host.calls},
             model="real needsRefill/getMaxRefillAmount/refillInternal on the fake object's memory; vector capacity 64; "
                   "owner +0x1C0 answers the linked object (0 = none); gameLogic +0x13C")


# -- arith.recoilTimers -----------------------------------------------------------------------------
def run_recoil_timers(host, writer):
    from arith4_models import recoil_timer_cases
    m = host.m
    frags = Fragments(host)
    sym = "_ZN4dice3hfe5world21WeaponBasedRecoilComp8postFireERNS1_15WeaponFireEventE"
    start, stop = 0x0827EB07, 0x0827EB73
    entry = frags.entry(start)
    for cid, tick, period, gb in recoil_timer_cases():
        host.reset()
        tmpl = m.alloc(0x80, b"\xa5" * 0x80)
        m.write(tmpl + 0x1C, struct.pack("<I", _w(period)))
        m.write(tmpl + 0x20, struct.pack("<I", _w(gb)))
        this = m.alloc(0x100, b"\xa5" * 0x100)
        m.put_u32(this + 0x74, tmpl)
        out = {}

        def setup(machine, ebp, this=this):
            machine.put_u32((ebp - 0x8C) & 0xFFFFFFFF, this)

        def at_stop(machine, ebp, this=this):
            out["recoil_end_0x6c"] = "%08x" % machine.u32(this + 0x6C)
            out["return_end_0x70"] = "%08x" % machine.u32(this + 0x70)
            out["eax"] = "%08x" % machine.uc.reg_read(UC_X86_REG_EAX)
        frags.setup, frags.stop_handler = setup, at_stop
        frags.patch_stop(stop)
        m.call(entry, [tick])
        frags.restore()
        case(writer, host, "arith.recoilTimers", cid, sym,
             {"tick": "%08x" % tick, "recoil_period_tmpl_0x1c": period, "return_period_tmpl_0x20": gb},
             dict(out, calls=host.calls), fragment=["0x0827eb07", "0x0827eb73"],
             model="instruction fragment; eax = tick; [ebp-0x8c] = this; this +0x74 template")
    frags.setup = frags.stop_handler = None


def run(host, writer):
    run_cantk(host, writer)
    run_reload_left(host, writer)
    run_refill_percent(host, writer)
    run_recoil_timers(host, writer)


# -- SoldierDeviationComp::updateDeviation (no owner), doReload, getTotalReloadTimeLeftInPercent,
#    coolWeapon ------------------------------------------------------------------------------------------
# arith.updateDeviation: whole function, this +0x0C = 0 (findClosestParentHavingNetworkable(0) = 0, the
# no-owner arm 0x0825E035..0x0825E07A); PlayerInput passed by value (0x114 zero bytes), then the two bools.
def run_update_deviation(host, writer):
    from arith4_models import upd_dev_cases
    m = host.m
    sym = "_ZN4dice3hfe5world20SoldierDeviationComp15updateDeviationENS0_2io11PlayerInputEbb"
    for c in upd_dev_cases():
        host.reset()
        tmpl = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(tmpl + 0x0C, int(c["t0c"], 16)); m.put_u32(tmpl + 0x14, int(c["t14"], 16))
        this = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(this + 0x0C, 0)
        m.put_u32(this + 0x18, int(c["f18"], 16))
        for off, k in ((0x30, "f30"), (0x34, "f34"), (0x38, "f38"), (0x3C, "f3c"), (0x40, "f40")):
            m.put_u32(this + off, int(c[k], 16))
        m.put_u32(this + 0x50, tmpl)
        before = m.read(this, 0x80)
        r = host.call2(sym, [this] + [0] * (0x114 // 4) + [0, c["skip_decay"]])
        after = m.read(this, 0x80)
        case(writer, host, "arith.updateDeviation", c["id"], sym,
             dict((k, v) for k, v in c.items() if k != "id"),
             {"changed_words": _changed(before, after), "fpu_depth": r.fpu_depth, "calls": host.calls},
             model="no owner (this +0x0C = 0); PlayerInput zero; first bool 0; template +0x0C/+0x14 as memory")


def run_do_reload(host, writer):
    from arith4_models import do_reload_cases
    m = host.m
    sym = "_ZN4dice3hfe5world8AmmoComp8doReloadEj"
    for c in do_reload_cases():
        host.reset()
        tmpl = m.alloc(0x80, b"\xa5" * 0x80)
        for off, k in ((0x10, "t10"), (0x18, "t18"), (0x20, "t20"), (0x3C, "t3c")):
            m.put_u32(tmpl + off, c[k])
        m.put_u32(tmpl + 0x24, int(c["t24"], 16))
        this = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(this + 0x28, c["change"]); m.put_u32(this + 0x2C, c["done"])
        m.put_u32(this + 0x40, c["left"]); m.put_u32(this + 0x44, c["total"]); m.put_u32(this + 0x48, c["state"])
        m.write(this + 0x4C, b"\x01\x01\x01\x01"); m.write(this + 0x50, b"\x01")
        m.put_u32(this + 0x58, tmpl)
        before = m.read(this, 0x80)
        r = host.call2(sym, [this, c["start"]])
        after = m.read(this, 0x80)
        case(writer, host, "arith.doReload", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"),
             {"changed_words": _changed(before, after), "calls": host.calls},
             model="this and template as memory (+0x4C..+0x50 bytes 01)")


def run_total_reload(host, writer):
    from arith4_models import total_reload_cases
    m = host.m
    sym = "_ZNK4dice3hfe5world8AmmoComp31getTotalReloadTimeLeftInPercentEv"
    for c in total_reload_cases():
        host.reset()
        vt = m.alloc(0x100)
        m.put_u32(vt + 0xC8, 0x08259360)      # AmmoComp::getIsReloading (real)
        m.put_u32(vt + 0xCC, 0x08257C30)      # AmmoComp::getReloadTimeLeftInPercent (real)
        tmpl = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(tmpl + 0x10, c["t10"]); m.put_u32(tmpl + 0x30, c["t30"]); m.write(tmpl + 0x28, bytes([c["auto"]]))
        this = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(this, vt)
        m.put_u32(this + 0x2C, c["done"]); m.put_u32(this + 0x34, c["auto_start"]); m.put_u32(this + 0x48, 2 if c["reloading"] else 0)
        m.put_u32(this + 0x58, tmpl)
        m.put_u32(TICK, c["tick"])
        r = host.call2(sym, [this])
        case(writer, host, "arith.totalReload", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"),
             {"st0": _st0(r), "fpu_depth": r.fpu_depth, "calls": host.calls},
             model="vtable +0xC8/+0xCC point at the real getIsReloading/getReloadTimeLeftInPercent; state +0x48 = 2 when reloading")


def run_cool_weapon(host, writer):
    from arith4_models import cool_cases
    m = host.m
    sym = "_ZN4dice3hfe5world14GenericFireArm10coolWeaponEf"
    for c in cool_cases():
        host.reset()
        tmpl = m.alloc(0x200, b"\xa5" * 0x200)
        m.put_u32(tmpl + 0x1B4, int(c["rate"], 16))
        this = m.alloc(0x200, b"\xa5" * 0x200)
        m.put_u32(this + 0x1A4, int(c["baseline"], 16)); m.put_u32(this + 0x1A8, c["heat_tick"])
        m.put_u32(this + 0x1D0, tmpl)
        gl = host.fake("gameLogic", {0x13C: c["server"]})
        m.put_u32(GAME_LOGIC, gl)
        m.put_u32(TICK, c["tick"])
        before = m.read(this, 0x200)
        r = host.call2(sym, [this, 0x3DCCCCCD])
        after = m.read(this, 0x200)
        case(writer, host, "arith.coolWeapon", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"),
             {"changed_words": _changed(before, after), "calls": host.calls},
             model="this and template (+0x1D0) as memory; seconds argument 0.1f (unused by the ELF); gameLogic +0x13C")


_run1 = run


def run(host, writer):
    _run1(host, writer)
    run_update_deviation(host, writer)
    run_do_reload(host, writer)
    run_total_reload(host, writer)
    run_cool_weapon(host, writer)


# arith.getDamage: GenericProjectile::getDamage (ELF 0x082848D0), whole function: fake projectile (vtable +0x264
# getUnderWater answered in st(0)), +0x1C0 damage, +0x1A8 start position, +0x14C template (+0x1DC default,
# +0x1E0 minimum (-1 sentinel), +0x1E4 / +0x1E8 falloff distances); the point passed by hidden reference.
def run_get_damage(host, writer):
    from arith4_models import damage_cases
    m = host.m
    sym = "_ZN4dice3hfe5world17GenericProjectile9getDamageENS0_4Vec3E"
    for c in damage_cases():
        host.reset()
        tmpl = m.alloc(0x200, b"\xa5" * 0x200)
        for off, k in ((0x1DC, "tmpl_default"), (0x1E0, "tmpl_min"), (0x1E4, "tmpl_start"), (0x1E8, "tmpl_end")):
            m.put_u32(tmpl + off, int(c[k], 16))
        uw = struct.unpack("<f", struct.pack("<I", int(c["underwater"], 16)))[0]
        this = _big_fake(host, "projectile", {0x264: uw}, floats=(0x264,), size=0x200)
        m.write(this + 4, b"\xa5" * 0x1FC)
        m.put_u32(this + 0x14C, tmpl)
        m.put_u32(this + 0x1C0, int(c["damage"], 16))
        for k, off in (("launch_x", 0x1A8), ("launch_y", 0x1AC), ("launch_z", 0x1B0)):
            m.put_u32(this + off, int(c[k], 16))
        point = m.alloc(16, b"".join(struct.pack("<I", int(c[k], 16)) for k in ("point_x", "point_y", "point_z")) + b"\xa5" * 4)
        r = host.call2(sym, [this, point])
        case(writer, host, "arith.getDamage", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"),
             {"st0": _st0(r), "fpu_depth": r.fpu_depth, "calls": host.calls},
             model="fake projectile answering +0x264 in st(0); template and fields as memory")


_run2 = run


def run(host, writer):
    _run2(host, writer)
    run_get_damage(host, writer)


# arith.thrownLaunch: ThrownFireComp::launchProjectile (ELF 0x0826F830) as the fragment 0x0826F965..0x0826FC48:
# [ebp-0x1b0] this (+0x12C strength, +0x188 template: +0x98 rotation, +0x9C..+0xA4 vector), [ebp-0x1b8] projectile
# (+0x10 generator state), [ebp-0x1bc] its node (fake: +0x68 / +0x6C record their Vec3), [ebp-0x178..-0x170] the
# launch direction products, [ebp-0x168] / [ebp-0x160] the parent node speed x / z, ebx = 0 (the ELF's zero word).
# Stops: 0x0826FC48 (after +0x6C), 0x0826FC4D (rotation <= 0), 0x0826FC54 (template vector not zero).
def run_thrown_launch(host, writer):
    from arith4_models import thrown_cases
    from unicorn.x86_const import UC_X86_REG_EBX
    m = host.m
    frags = Fragments(host)
    sym = "_ZN4dice3hfe5world14ThrownFireComp16launchProjectileEv"
    entry = frags.entry(0x0826F965)
    for c in thrown_cases():
        host.reset()
        got = {}
        tmpl = m.alloc(0x200, b"\xa5" * 0x200)
        m.put_u32(tmpl + 0x98, int(c["rotation_0x98"], 16))
        for off, k in ((0x9C, "q_x"), (0xA0, "q_y"), (0xA4, "q_z")):
            m.put_u32(tmpl + off, int(c[k], 16))
        this = m.alloc(0x200, b"\xa5" * 0x200)
        m.put_u32(this + 0x12C, int(c["strength_0x12c"], 16)); m.put_u32(this + 0x188, tmpl)
        proj = m.alloc(0x40, b"\xa5" * 0x40)
        m.put_u32(proj + 0x10, int(c["state"], 16))

        def rec(key):
            def f(args):
                got[key] = ["%08x" % m.u32(args[0] + 4 * i) for i in range(3)]
                return 0
            return f
        node = host.fake("node", {0x68: rec("speed_0x68"), 0x6C: rec("spin_0x6c")})
        stops = {}

        def setup(machine, ebp):
            w = lambda off, v: machine.put_u32((ebp + off) & 0xFFFFFFFF, v)
            w(-0x1B0, this); w(-0x1B8, proj); w(-0x1BC, node)
            w(-0x178, int(c["dir_x"], 16)); w(-0x174, int(c["dir_y"], 16)); w(-0x170, int(c["dir_z"], 16))
            w(-0x168, int(c["parent_x"], 16)); w(-0x164, int(c["parent_y"], 16)); w(-0x160, int(c["parent_z"], 16))
            machine.uc.reg_write(UC_X86_REG_EBX, 0)

        def at_stop(machine, ebp):
            stops["state_after"] = "%08x" % machine.u32(proj + 0x10)
        frags.setup, frags.stop_handler = setup, at_stop
        for a in (0x0826FC48, 0x0826FC4D, 0x0826FC54):
            frags.patch_stop(a)
        m.call(entry, [0])
        frags.restore()
        case(writer, host, "arith.thrownLaunch", c["id"], sym, dict((k, v) for k, v in c.items() if k != "id"),
             {"speed_0x68": got.get("speed_0x68"), "spin_0x6c": got.get("spin_0x6c"), "state_after": stops.get("state_after"),
              "calls": host.calls}, fragment=["0x0826f965", "0x0826fc48/0x0826fc4d/0x0826fc54"],
             model="instruction fragment; node fake records +0x68 / +0x6C; ceil is the emulator's exact round-up of the double")
    frags.setup = frags.stop_handler = None


_run3 = run


def run(host, writer):
    _run3(host, writer)
    run_thrown_launch(host, writer)
