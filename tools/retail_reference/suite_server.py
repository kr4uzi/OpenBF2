"""Server-image suites, run on the retail Linux dedicated server (i386 ELF, symbolized).

The ELF never changes the x87 control word, so every case runs at the Linux default (64-bit
precision, round to nearest).
"""

import struct

from common import Rng, SPECIAL_FLOATS, fbits, hex_words, f32_round
from emu import CW_PC64, CallAborted

OTD_GENERATE = "_ZN4dice3hfe20OverTimeDistribution20generateDistributionEv"
OTD_SIZE = 0x1AC
OTD_SAMPLES = 102


def _otd_cases(rng):
    """(name, default value, {index: value}) curves covering the generation edges."""
    cases = [
        ("untouched", 1.0, {}),
        ("key0", 1.0, {0: 3.0}),
        ("key101", 0.0, {101: 7.0}),
        ("key100-stops", 0.5, {0: 2.0, 100: 9.0}),
        ("key99", 0.5, {0: 2.0, 99: -4.0}),
        ("ends", 0.0, {0: 0.0, 101: 1.0}),
        ("thirds", 0.0, {0: 1.0, 33: 0.0, 66: 1.0, 101: 0.0}),
        ("tail-extends", 0.25, {10: 5.0, 20: -5.0}),
        ("dense", 0.0, dict((i, float(i % 7) - 3.0) for i in range(0, 102, 3))),
        ("all", 0.0, dict((i, float(i) * 0.1) for i in range(102))),
        ("tiny", 0.0, {0: 1e-38, 50: -1e-38, 101: 1e-45}),
        ("huge", 0.0, {0: 3.0e38, 101: -3.0e38}),
        ("mixed-sign-zero", 1.0, {0: -0.0, 51: 0.0, 101: -0.0}),
    ]
    for n in range(48):
        keys = {}
        for _ in range(1 + rng.below(8)):
            index = rng.below(OTD_SAMPLES)
            if rng.below(4) == 0:
                keys[index] = SPECIAL_FLOATS[rng.below(len(SPECIAL_FLOATS))]
            else:
                keys[index] = rng.uniform(-1000.0, 1000.0)
        cases.append(("random-%02d" % n, rng.uniform(-2.0, 2.0), keys))
    return cases


def run_otd(machine, writer):
    image = machine.image
    target = image.symbol(OTD_GENERATE)
    rng = Rng(0x0D15701)
    for name, default, keys in _otd_cases(rng):
        samples = [f32_round(default)] * OTD_SAMPLES
        mask = [0, 0, 0, 0]
        for index, value in sorted(keys.items()):
            samples[index] = f32_round(value)
            mask[index >> 5] |= 1 << (index & 31)
        blob = struct.pack("<f", default) + struct.pack("<%df" % OTD_SAMPLES, *samples) + \
            struct.pack("<4I", *mask)
        assert len(blob) == OTD_SIZE
        machine.reset_heap()
        obj = machine.alloc(OTD_SIZE, blob)
        inputs = {"samples": [fbits(v) for v in samples], "mask": ["%08x" % m for m in mask]}
        try:
            result = machine.call(target, [obj], cw=CW_PC64)
        except CallAborted as error:
            writer.skip("otd.generateDistribution", name, str(error))
            continue
        out = machine.read(obj + 4, OTD_SAMPLES * 4)
        writer.case("otd.generateDistribution", name, inputs, {"samples": hex_words(out)},
                    image="bf2", addr="0x%08x" % target, pc=64,
                    transcendental=result.transcendental)


# -- BitStream ----------------------------------------------------------------------------------

BS = {
    "ctor": "_ZN4dice3hfe2io9BitStreamC1EPhj",
    "set_data": "_ZN4dice3hfe2io9BitStream7setDataEPhj",
    "bits_w": "_ZN4dice3hfe2io9BitStream9writeBitsEPKvj",
    "bits_r": "_ZN4dice3hfe2io9BitStream8readBitsEPvj",
    "cvec_w": "_ZN4dice3hfe2io9BitStream21writeCompressedVectorERKNS0_4Vec3ES5_f",
    "cvec_r": "_ZN4dice3hfe2io9BitStream20readCompressedVectorERKNS0_4Vec3Ef",
    "hcvec_w": "_ZN4dice3hfe2io9BitStream25writeHighCompressedVectorERKNS0_4Vec3ES5_f",
    "hcvec_r": "_ZN4dice3hfe2io9BitStream24readHighCompressedVectorERKNS0_4Vec3Ef",
    "cvec2_w": "_ZN4dice3hfe2io9BitStream22writeCompressedVector2ERKNS0_4Vec3ES5_f",
    "cvec2_r": "_ZN4dice3hfe2io9BitStream21readCompressedVector2ERKNS0_4Vec3Ef",
    "nvec_w": "_ZN4dice3hfe2io9BitStream17writeNormalVectorERKNS0_4Vec3Ei",
    "nvec_r": "_ZN4dice3hfe2io9BitStream16readNormalVectorEi",
    "quat_w": "_ZN4dice3hfe2io9BitStream19writeUnitQuaternionERKNS0_4QuatEi",
    "quat_r": "_ZN4dice3hfe2io9BitStream18readUnitQuaternionEi",
    "quat3_w": "_ZN4dice3hfe2io9BitStream24writeUnitQuaternion3CompERKNS0_4QuatEi",
    "quat3_r": "_ZN4dice3hfe2io9BitStream23readUnitQuaternion3CompEi",
}
BS_OBJECT = 0x100      # larger than the retail object (0x64); the tail stays zero
VECTOR_OPS = ("cvec", "hcvec", "cvec2")


def _random_op(rng):
    kind = ["bits", "bits", "bits", "cvec", "hcvec", "cvec2", "nvec", "quat", "quat3"][rng.below(9)]
    if kind == "bits":
        nbits = 1 + rng.below(32)
        value = rng.next64() & ((1 << nbits) - 1)
        return ["bits", "%08x" % value, nbits]
    if kind in VECTOR_OPS:
        spread = [0.001, 0.5, 10.0, 1000.0, 100000.0][rng.below(5)]
        ref = [rng.uniform(-500.0, 500.0) for _ in range(3)]
        v = [r + rng.uniform(-spread, spread) for r in ref]
        scale = [1.0, 0.5, 0.01, 4.0][rng.below(4)]
        return [kind, [fbits(x) for x in v], [fbits(x) for x in ref], fbits(scale)]
    if kind == "nvec":
        v = [rng.uniform(-1.0, 1.0) for _ in range(3)]
        return ["nvec", [fbits(x) for x in v], [6, 8, 10, 12, 16][rng.below(5)]]
    q = [rng.uniform(-1.0, 1.0) for _ in range(4)]
    norm = sum(x * x for x in q) ** 0.5 or 1.0
    q = [x / norm for x in q]
    return [kind, [fbits(x) for x in q], [6, 8, 10, 12, 15][rng.below(5)]]


def _bs_scripts(rng):
    scripts = [
        ("bits-widths", 64, [["bits", "%08x" % (0xA5A5A5A5 & ((1 << n) - 1)), n]
                             for n in (1, 2, 3, 5, 7, 8, 9, 13, 16, 17, 24, 31, 32)]),
        ("bits-overflow", 2, [["bits", "000000ff", 8], ["bits", "0000ffff", 16]]),
        ("bits-zero-width", 8, [["bits", "00000001", 0], ["bits", "00000003", 2]]),
        ("cvec-same", 64, [["cvec", [fbits(1.0)] * 3, [fbits(1.0)] * 3, fbits(1.0)]]),
        ("cvec-far", 64, [["cvec", [fbits(1e6), fbits(-1e6), fbits(3.0)], [fbits(0.0)] * 3,
                           fbits(1.0)]]),
        ("nvec-axes", 64, [["nvec", [fbits(1.0), fbits(0.0), fbits(0.0)], 8],
                           ["nvec", [fbits(0.0), fbits(-1.0), fbits(0.0)], 8],
                           ["nvec", [fbits(0.0), fbits(0.0), fbits(1.0)], 12]]),
        ("quat-identity", 64, [["quat", [fbits(0.0)] * 3 + [fbits(1.0)], 8],
                               ["quat3", [fbits(0.0)] * 3 + [fbits(1.0)], 8]]),
    ]
    for n in range(60):
        ops = [_random_op(rng) for _ in range(1 + rng.below(6))]
        scripts.append(("random-%02d" % n, 64 if n % 10 else 6, ops))
    return scripts


def _vec(machine, words, count):
    return machine.alloc(4 * count, b"".join(struct.pack("<I", int(w, 16)) for w in words))


def _state(machine, obj):
    pos_r, pos_w, high, error, code = struct.unpack("<IIIBxxxi", machine.read(obj + 0x10, 20))
    return {"read_pos": pos_r, "write_pos": pos_w, "high_water": high, "error": error,
            "error_code": code}


def run_bitstream(machine, writer):
    image = machine.image
    addr = dict((key, image.symbol(name)) for key, name in BS.items())
    rng = Rng(0xB175)
    for name, size, ops in _bs_scripts(rng):
        machine.reset_heap()
        try:
            transcendental = False
            buf = machine.alloc(size + 16)
            obj = machine.alloc(BS_OBJECT)
            machine.call(addr["ctor"], [obj, buf, size])
            for op in ops:
                kind = op[0]
                if kind == "bits":
                    src = machine.alloc(4, struct.pack("<I", int(op[1], 16)))
                    r = machine.call(addr["bits_w"], [obj, src, op[2]])
                elif kind in VECTOR_OPS:
                    r = machine.call(addr[kind + "_w"], [obj, _vec(machine, op[1], 3),
                                                         _vec(machine, op[2], 3), int(op[3], 16)])
                elif kind == "nvec":
                    r = machine.call(addr["nvec_w"], [obj, _vec(machine, op[1], 3), op[2]])
                else:
                    r = machine.call(addr[kind + "_w"], [obj, _vec(machine, op[1], 4), op[2]])
                transcendental |= r.transcendental
            written = machine.read(buf, size)
            write_state = _state(machine, obj)

            # The receive path: a stream over its own buffer, filled through setData with the
            # bytes the writer reached.
            used = (write_state["high_water"] + 7) // 8
            reader = machine.alloc(BS_OBJECT)
            reader_buf = machine.alloc(size + 16)
            machine.call(addr["ctor"], [reader, reader_buf, size])
            machine.call(addr["set_data"], [reader, buf, used])
            reads = []
            for op in ops:
                kind = op[0]
                if kind == "bits":
                    dst = machine.alloc(4)
                    machine.call(addr["bits_r"], [reader, dst, op[2]])
                    reads.append(hex_words(machine.read(dst, 4)))
                    continue
                if kind in VECTOR_OPS:
                    out = machine.alloc(12)
                    r = machine.call(addr[kind + "_r"], [out, reader, _vec(machine, op[2], 3),
                                                         int(op[3], 16)])
                    reads.append(hex_words(machine.read(out, 12)))
                else:
                    width = 12 if kind == "nvec" else 16
                    out = machine.alloc(width)
                    r = machine.call(addr[kind + "_r"], [out, reader, op[2]])
                    reads.append(hex_words(machine.read(out, width)))
                transcendental |= r.transcendental
            read_state = _state(machine, reader)
        except CallAborted as error:
            writer.skip("bitstream.script", name, str(error))
            continue
        writer.case("bitstream.script", name, {"size": size, "ops": ops},
                    {"bytes": written.hex(), "writer": write_state, "reads": reads,
                     "reader": read_state},
                    image="bf2", pc=64, transcendental=transcendental)
