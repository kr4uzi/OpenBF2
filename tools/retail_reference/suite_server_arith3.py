"""Retail cases for the dedicated arithmetic sweep (suite "arith", appended after
suite_server_arith2): recorded from the retail ELF before the tree's code was read.

- arith.trackedFriction: Engine::handleUpdate's tracked-turn friction arm, run as two instruction
  fragments: the ratio preparation 0x082A0C5B..0x082A0C67 (Engine +0x140 / template +0x188, stored to
  the frame slot -0x160) and the friction block 0x082A10F7..0x082A120E (stops at 0x082A1211 after the
  +0x7C call, or at 0x082A0D90 when the threshold test refuses). esi = Engine (fields +0x140, +0x1B0
  template, +0x210 sum, +0x214 count), edi = physics node (fake: +0x64 answers a pointer to the
  rotational speed, +0xB0 a pointer to the acceleration, +0x7C records its Vec3 argument), ebx = 1
  (the gate at 0x082A0D7E), st(0) = the value the block stores to -0x1B8 (the next input).
  The template's +0x604 / +0x600 change between the two count reads only in retail's live object;
  here they are plain memory (the "reloaded" seam fields equal the first ones unless set apart).
"""
import struct

from suite_server_open2 import case
from suite_server_arith2 import Fragments, _words_to_floats, fb
from unicorn.x86_const import UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBX, UC_X86_REG_EDX

FRICTION_CASES = [
    # (id, sum +0x210, count +0x214, limit tmpl +0x604, rotational speed y, sum after query, count after query,
    #  turn acceleration tmpl +0x600, rotation x Engine +0x140, max rotation x tmpl +0x188, next input, acceleration)
    ('refuse-00', 'c0fc1ecb', 0x00000003, '3e84f351', 'c094d40e', '438ed9b5', 0x00000007, '413b0e0f', '3f8236f6', '402def9f', '7fc00000', ('c0c280a6', 'c18b8b2b', 'c0a76341')),
    ('none-01', '4393993f', 0x00000000, '3f5a1fe3', 'bf62f72d', '43bc08c2', 0x00000000, '41c00f62', '3f22e70f', '3fed195f', '3f7b0af0', ('c093d4f2', '40998c7c', '417b111c')),
    ('thr-live-02', '438590d9', 0x00000001, '3ff9d587', '4402594b', '41b6d3e0', 0x00000001, '41f65d8b', 'bfe19376', '3edf8f69', '7fc00000', ('c15a420c', 'c15c1287', '413f6517')),
    ('ratio-live+unsigned+y-live-03', '4212d96e', 0xfffffffd, '400cda84', 'c00ee671', '43613589', 0x00000007, '40934455', 'bfda7aee', '3f5ad7b0', 'bc489211', ('c10b14a3', 'c178a410', '41645762')),
    ('refuse-04', '43a24169', 0x0000000a, '3fc7a22f', '424a72a0', 'c1c0ef29', 0xfffffffb, '42253b63', 'be873f56', '3ff0cff8', '7fc00000', ('4193b09e', 'bf216a25', 'c112aecb')),
    ('ratio-live-05', '4358bd98', 0x00000002, '3f50d1b0', 'be78bbda', '431709df', 0x00000003, '41e9f79c', '3f61311b', '3fb56a80', '3f3f7f82', ('c184edcf', 'c18ba59c', '40acb463')),
    ('thr-live-06', '439145b7', 0xfffffffd, '3f2e91ff', '43462077', '42f597ce', 0x01000001, '4184a9e2', 'befd6bdb', '3f7c4457', '7fc00000', ('4134ae87', 'c1941de9', 'c0ac1cd0')),
    ('refuse-07', 'c18d9f09', 0x00000001, '3e381675', '3f81a6a6', '43c527ce', 0x00000000, '40855295', '3f9513b1', '402d14da', '7fc00000', ('4118f52e', 'c078c4eb', '4189b537')),
    ('thr-live-08', '42f74df8', 0xfffffffd, '3ffe8162', '4375dc59', '427db864', 0x00000007, '40fbf176', '3f1d709c', '3ff76cda', '00000000', ('410dcced', 'c15bd61d', '40c8a288')),
    ('thr-live-09', '43243d74', 0x00000001, '3fc47933', '437c199d', '4223df5b', 0x01000001, '409bfd04', '3ff31f39', '3f55e6c3', '7fc00000', ('404e83b4', 'c0b52b8c', 'c12afb54')),
    ('none-10', '432861b6', 0x00000000, '3fd73e5e', 'c052aa5c', '433a1fb9', 0x00000000, '41598ea3', 'bf99db42', '400075cc', '00000000', ('c0a2d753', 'c11e8cd3', '418d1e0d')),
    ('ratio-live+narrow+unsigned+y-live-11', '4256c58a', 0xfffffffd, '3e933c10', '3d1de95a', '433907bf', 0x0000000c, '40b16825', 'bfb45f92', '3fad8478', '7fc00000', ('c169d81c', '412ce98f', 'c130f49f')),
    ('none-12', '42f2da7d', 0x0000000a, '3f2dcd2c', 'bf8f7c66', '43b0217b', 0x01000001, '41246596', '3fb239d9', '401bed36', '3e6d9214', ('c125c08e', 'c01b41a5', 'c12e9bfa')),
    ('ratio-live-13', '433a55b8', 0x00000003, '3f2ba469', '402ca6f1', '433f6e02', 0x00000002, '4232f6ba', 'be31a7d8', '4012d4f1', 'bf1fce14', ('c1706ddc', 'c11c0ee7', 'c1855bb7')),
    ('y-live-14', '4367218b', 0x00000002, '3fdb14c4', '4035c14f', '4346240c', 0x00000003, '422de33f', '3f1beb05', '4005dcfe', '00000000', ('c0b7fd52', 'c119f9a4', 'c1919953')),
    ('ratio-live+narrow+unsigned+y-live-15', '4362af9b', 0x00000000, '3f9d5e48', '4077affc', '4381b693', 0xfffffffb, '41dec2d4', '3f3ef40c', '40247523', '00000000', ('4089b734', '40ddef37', 'c17d298b')),
    ('thr-live-16', '436a37b7', 0x00000003, '3e0364b0', '412048d7', '43529e73', 0x00000001, '423fa464', 'beaa841e', '3f4c4851', '3f70b529', ('c07a2f58', 'c136fa15', 'c167993f')),
    ('y-live-17', '433fb3c6', 0x00000001, '3ff41c07', '40989a8d', '435e6de5', 0x0000000c, '41ca533c', 'bf7b568f', '3f347293', 'bf17f884', ('41567bcd', 'c154552b', '3f0e4246')),
    ('narrow-18', '43754806', 0x00000002, '3f2d8da9', '3f9b14bc', '42dcc5ac', 0x00000000, '4128dee5', '3faef228', '3fc8b970', '00000000', ('c15672a1', 'c10eefbb', 'c130c94d')),
    ('unsigned-19', '43a76533', 0xfffffffd, '4033997f', '408115e4', '43913511', 0x00000007, '42448bd3', '3fa676cc', '3e7b127e', '3ba2d93b', ('c15fa12e', '40e4cd09', '409f0daf')),
    ('narrow-20', '423a49ee', 0x00000003, '3f12ed9c', 'bfec3ecf', '4373eed3', 0x00000002, '41477cc0', '3fb945b3', '3fd5a700', '7fc00000', ('c1966924', 'c161977a', 'c1899d14')),
    ('ratio-live+narrow-21', '421ef7ff', 0x00000007, '402661c4', '3f4c53d0', '431cab9b', 0x00000007, '41e8d2fc', '3e9009e7', '3fbc1892', 'bf5cba7c', ('c129c5ed', '418d4c53', 'bfa54a5f')),
    ('unsigned-22', '41589789', 0xfffffffd, '3ff485d4', '403ed566', '4295ae5e', 0xfffffffb, '41092175', '3f0cfc8e', '3fde452c', '7fc00000', ('40b81c4f', '4148fe90', 'c122f182')),
]


def _entry(frags, start, value_addr):
    """push ebp; mov ebp, esp; sub esp, 0x400; call setup; fld dword [value]; jmp start."""
    m = frags.host.m
    code = bytes.fromhex("5589e5") + b"\x81\xec" + struct.pack("<I", 0x400) + b"\xe8\0\0\0\0" + \
        b"\xd9\x05" + struct.pack("<I", value_addr) + b"\xe9\0\0\0\0"
    addr = m._stub(code)
    m.write(addr + 10, struct.pack("<i", frags.setup_stub - (addr + 14)))
    m.write(addr + 21, struct.pack("<i", start - (addr + 25)))
    return addr


def run_tracked_friction(host, writer):
    suite = "arith.trackedFriction"
    sym = "_ZN4dice3hfe5world6Engine12handleUpdateEfj"
    frags = Fragments(host)
    m = host.m
    value = m._stub(bytes(16))
    ratio_entry = _entry(frags, 0x082A0C5B, value)
    friction_entry = _entry(frags, 0x082A10F7, value)
    stops = {}
    for addr in (0x082A0C67, 0x082A1211, 0x082A0D90):
        frags.watch(addr)
        frags.observe[addr] = (lambda machine, addr=addr: stops.__setitem__("at", addr))
    frags.watch(0x082A113C)
    for row in FRICTION_CASES:
        cid, s, c, lim, ry, s2, c2, acc, rx, mx, nxt, a = row
        out = {}
        # ratio fragment
        host.reset()
        engine = m.alloc(0x300); tmpl = m.alloc(0x700)
        m.write(engine + 0x140, bytes.fromhex(rx)[::-1]); m.write(tmpl + 0x188, bytes.fromhex(mx)[::-1])
        m.write(value, bytes.fromhex(mx)[::-1])
        def setup(machine, ebp):
            machine.uc.reg_write(UC_X86_REG_ESI, engine); machine.uc.reg_write(UC_X86_REG_EDX, tmpl)
        def at_stop(machine, ebp):
            out["ratio"] = "%08x" % machine.u32((ebp - 0x160) & 0xFFFFFFFF)
        frags.setup, frags.stop_handler = setup, at_stop
        frags.patch_stop(0x082A0C67)
        m.call(ratio_entry, [])
        frags.restore()
        # friction fragment
        host.reset()
        engine = m.alloc(0x300); tmpl = m.alloc(0x700)
        rot = m.alloc(16, struct.pack("<I", 0x7F7F7F7F) + bytes.fromhex(ry)[::-1] + struct.pack("<I", 0x7F7F7F7F))
        accv = m.alloc(16, b"".join(bytes.fromhex(x)[::-1] for x in a))
        recorded = []
        def push(args):
            recorded.append(["node", "0x7c"] + ["%08x" % m.u32(args[0] + 4 * k) for k in range(3)])
            return 0
        node = host.fake("node", {0x64: rot, 0xB0: accv, 0x7C: push})
        m.put_u32(engine + 0x1B0, tmpl)
        m.write(engine + 0x210, bytes.fromhex(s)[::-1]); m.put_u32(engine + 0x214, c)
        m.write(tmpl + 0x604, bytes.fromhex(lim)[::-1]); m.write(tmpl + 0x600, bytes.fromhex(acc)[::-1])
        m.write(value, bytes.fromhex(nxt)[::-1])
        ratio = out["ratio"]
        reads = {"count": 0}
        def setup2(machine, ebp):
            machine.uc.reg_write(UC_X86_REG_ESI, engine); machine.uc.reg_write(UC_X86_REG_EDI, node)
            machine.uc.reg_write(UC_X86_REG_EBX, 1)
            machine.put_u32((ebp - 0x160) & 0xFFFFFFFF, int(ratio, 16))
        # the sum and count change after the +0x64 query (the seam's reloaded fields)
        def after_query(machine):
            machine.write(engine + 0x210, bytes.fromhex(s2)[::-1]); machine.put_u32(engine + 0x214, c2)
        frags.observe[0x082A113C] = after_query
        def at_stop2(machine, ebp):
            out["next_input_slot"] = "%08x" % machine.u32((ebp - 0x1B8) & 0xFFFFFFFF)
            out["threshold_slot"] = "%08x" % machine.u32((ebp - 0x198) & 0xFFFFFFFF)
        frags.setup, frags.stop_handler = setup2, at_stop2
        stops.clear()
        frags.patch_stop(0x082A1211); frags.patch_stop(0x082A0D90)
        m.call(friction_entry, [])
        frags.restore()
        frags.observe.pop(0x082A113C, None)
        accepted = stops.get("at") == 0x082A1211
        case(writer, host, suite, cid, sym,
             {"sum_0x210": s, "count_0x214": "%08x" % c, "speed_limit_0x604": lim, "rotational_speed_y": ry,
              "sum_after_query": s2, "count_after_query": "%08x" % c2, "turn_acceleration_0x600": acc,
              "rotation_x_0x140": rx, "max_rotation_x_0x188": mx, "next_input": nxt, "acceleration": list(a)},
             {"ratio_slot": ratio, "accepted": 1 if accepted else 0, "recorded": recorded, "calls": host.calls,
              "turn_slot": out["threshold_slot"] if accepted else None, "next_input_slot": out["next_input_slot"]},
             fragment=["0x082a0c5b", "0x082a0c67", "0x082a10f7", "0x082a1211/0x082a0d90"],
             model="instruction fragments; node fake; ebx = 1; the sum and count are rewritten after the +0x64 query")
    frags.setup = frags.stop_handler = None


# -- arith.tickSetters: template setters that convert seconds to ticks (TickConversion sites) --
# Each setter is called on a 0x200-byte object filled with 0xA5; every changed word is recorded (the
# float copy and the tick field or the reciprocal). ELF patterns: FMULS 30.0 (0x0888B174) then either
# FSTPS + CVTTSS2SI (stored binary32 product) or FISTPLL under a truncating control word (live
# product, low word kept); setTimeToReachMaxStrengthSlow: 1.0 / (x * 30) stored once.
TICK_SETTERS = [
    "_ZN4dice3hfe5world16AmmoCompTemplate13setReloadTimeEf",
    "_ZN4dice3hfe5world16AmmoCompTemplate23setExtraReloadTimeFirstEf",
    "_ZN4dice3hfe5world16AmmoCompTemplate22setExtraReloadTimeLastEf",
    "_ZN4dice3hfe5world16AmmoCompTemplate22setMinimumTimeToReloadEf",
    "_ZN4dice3hfe5world26ExplosivesFireCompTemplate19setToggleWeaponTimeEf",
    "_ZN4dice3hfe5world26ExplosivesFireCompTemplate21setTriggerChargesTimeEf",
    "_ZN4dice3hfe5world26ExplosivesFireCompTemplate29setShowWeaponAfterReloadDelayEf",
    "_ZN4dice3hfe5world16FireCompTemplate18setFireLaunchDelayEf",
    "_ZN4dice3hfe5world18LPFireCompTemplate20setRadioMessageDelayEf",
    "_ZN4dice3hfe5world22ThrownFireCompTemplate22setFireLaunchDelaySoftEf",
    "_ZN4dice3hfe5world22ThrownFireCompTemplate29setShowWeaponAfterReloadDelayEf",
    "_ZN4dice3hfe5world22ThrownFireCompTemplate15setPullbackTimeEf",
    "_ZN4dice3hfe5world22ThrownFireCompTemplate29setTimeToReachMaxStrengthSlowEf",
    "_ZN4dice3hfe5world20LPTargetCompTemplate17setUpdateIntervalEf",
    "_ZN4dice3hfe5world30MultiFireArmTargetCompTemplate12setLockDelayEf",
    "_ZN4dice3hfe5world30MultiFireArmTargetCompTemplate16setLoseLockDelayEf",
    "_ZN4dice3hfe5world28DefaultAnimationCompTemplate13setShiftDelayEf",
    "_ZN4dice3hfe5world25GenericProjectileTemplate14setArmingDelayEf",
    "_ZN4dice3hfe5world23FixedTargetCompTemplate16setTrackingDelayEf",
    "_ZN4dice3hfe5world29SeekClosestTargetCompTemplate16setTrackingDelayEf",
    "_ZN4dice3hfe5world29SeekClosestTargetCompTemplate14setReLockDelayEf",
    "_ZN4dice3hfe5world23DefaultZoomCompTemplate12setZoomDelayEf",
    "_ZN4dice3hfe5world23DefaultZoomCompTemplate17setChangeFovDelayEf",
]
# 0.7 (20 live / 21 stored), x*30 just under 4097 (rounds to 4097 in binary32), 0.1, 1/30, 2.5/30,
# 10.75/30 (nearest 11), -0.125 (-3.75: truncation -3), -0.7, 0, 1e9 / 8e7 / -8e7 (beyond 2^31:
# CVTTSS2SI indefinite, FISTPLL low word), 71582784 (just below 2^31 after the product), -0, NaN, +-inf.
TICK_INPUTS = ["3f333333", "43089111", "3dcccccd", "3d088889", "3daaaaab", "3eb77777", "be000000", "bf333333",
               "00000000", "4e6e6b28", "4c989680", "cc989680", "4c888888", "80000000", "7fc00000", "7f800000",
               "ff800000"]


def run_tick_setters(host, writer):
    suite = "arith.tickSetters"
    m = host.m
    for sym in TICK_SETTERS:
        for x in TICK_INPUTS:
            host.reset()
            this = m.alloc(0x200, b"\xa5" * 0x200)
            r = host.call2(sym, [this, int(x, 16)])
            after = m.read(this, 0x200)
            changed = [["0x%x" % k, after[k:k + 4][::-1].hex()] for k in range(0, 0x200, 4) if after[k:k + 4] != b"\xa5" * 4]
            name = sym.split("world", 1)[1]
            case(writer, host, suite, "%s/%s" % (name, x), sym, {"seconds": x},
                 {"changed_words": changed, "calls": host.calls},
                 model="object of 0x200 bytes filled with 0xA5; every changed word recorded")


# -- arith.ammoMags: ReplenishingAmmoComp::getMaxNrOfMags (0x0825B250) / getMagVectorSize (0x0825B2A0) ---
# this +0x14 -> current magazine count word (-1 = none), this +0x70 -> template (+0x34 int magazines,
# +0x5C float); getMagVectorSize calls this vtable +0xF4 (float in st(0)).
AMMO_X = ["3dcccccd", "3e2aaaab", "3e124925", "3c23d70a", "3f800000", "40000000", "3ccccccd", "00000000", "bf000000",
          "3d4ccccd", "3eaaaaab", "7fc00000"]
AMMO_N = [3, 0, -1, -5, 12, 0x7FFFFFFF]
AMMO_V = ["41200000", "3f19999a", "42c80000", "c0400000"]


def run_ammo_mags(host, writer):
    m = host.m
    k = 0
    for x in AMMO_X:
        for n in AMMO_N:
            for cur in (2, -1):
                host.reset()
                tmpl = m.alloc(0x80, b"\xa5" * 0x80)
                m.put_u32(tmpl + 0x34, n); m.write(tmpl + 0x5C, bytes.fromhex(x)[::-1])
                curp = m.alloc(4, struct.pack("<i", cur))
                this = host.fake("ammo", {}, size=0x100)
                m.put_u32(this + 0x14, curp); m.put_u32(this + 0x70, tmpl)
                sym = "_ZNK4dice3hfe5world20ReplenishingAmmoComp14getMaxNrOfMagsEv"
                r = host.call2(sym, [this])
                case(writer, host, "arith.ammoMags", "maxNrOfMags/%s/%d/%d" % (x, n, cur), sym,
                     {"tmpl_0x5c": x, "tmpl_0x34": "%08x" % (n & 0xFFFFFFFF), "current_0x14": "%08x" % (cur & 0xFFFFFFFF)},
                     {"eax": "%08x" % r.eax, "calls": host.calls}, model="fake this; template and current word as memory")
                for v in AMMO_V:
                    host.reset()
                    tmpl = m.alloc(0x80, b"\xa5" * 0x80)
                    m.put_u32(tmpl + 0x34, n); m.write(tmpl + 0x5C, bytes.fromhex(x)[::-1])
                    curp = m.alloc(4, struct.pack("<i", cur))
                    this = host.fake("ammo", {0xF4: struct.unpack(">f", bytes.fromhex(v))[0]}, size=0x100, floats=(0xF4,))
                    m.put_u32(this + 0x14, curp); m.put_u32(this + 0x70, tmpl)
                    sym = "_ZNK4dice3hfe5world20ReplenishingAmmoComp16getMagVectorSizeEv"
                    r = host.call2(sym, [this])
                    case(writer, host, "arith.ammoMags", "magVectorSize/%s/%d/%d/%s" % (x, n, cur, v), sym,
                         {"tmpl_0x5c": x, "tmpl_0x34": "%08x" % (n & 0xFFFFFFFF), "current_0x14": "%08x" % (cur & 0xFFFFFFFF),
                          "vtable_0xf4": v},
                         {"eax": "%08x" % r.eax, "calls": host.calls}, model="fake this answering +0xF4 in st(0)")


# -- arith.soldierMaxDeviation: SoldierDeviationComp::getMaxDeviation (0x0825E560): this +0x50 -> template,
# (((((+0x10 + +0x14) + +0x2C) + +0x3C) + +0x48) * +0x4C) returned in st(0) (recorded 80-bit).
def run_soldier_max_deviation(host, writer):
    import random
    rnd = random.Random(0x0825E560)
    m = host.m
    sym = "_ZNK4dice3hfe5world20SoldierDeviationComp15getMaxDeviationEv"
    for k in range(40):
        vals = [struct.pack("<f", rnd.choice([rnd.uniform(0, 3), rnd.uniform(-1, 1) * 1e-4, rnd.uniform(0, 1e5)])) for _ in range(5)]
        mod = struct.pack("<f", rnd.uniform(0.1, 3.0))
        host.reset()
        tmpl = m.alloc(0x80, b"\xa5" * 0x80)
        for off, b in zip((0x10, 0x14, 0x2C, 0x3C, 0x48), vals):
            m.write(tmpl + off, b)
        m.write(tmpl + 0x4C, mod)
        this = m.alloc(0x80, b"\xa5" * 0x80)
        m.put_u32(this + 0x50, tmpl)
        r = host.call2(sym, [this])
        case(writer, host, "arith.soldierMaxDeviation", "case-%02d" % k, sym,
             {"tmpl_terms": [b[::-1].hex() for b in vals], "tmpl_0x4c": mod[::-1].hex()},
             {"st0": r.st0[::-1].hex() if r.st0 else None, "calls": host.calls}, model="this +0x50 template as memory")


def run(host, writer):
    run_tracked_friction(host, writer)
    run_tick_setters(host, writer)
    run_ammo_mags(host, writer)
    run_soldier_max_deviation(host, writer)
