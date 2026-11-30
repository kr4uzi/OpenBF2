"""Shared helpers: a fixed pseudo-random sequence, value encodings and the result-file writer."""

import json
import struct

MASK64 = (1 << 64) - 1


class Rng(object):
    """splitmix64: the same sequence on every host and Python version."""

    def __init__(self, seed):
        self.state = seed & MASK64

    def next64(self):
        self.state = (self.state + 0x9E3779B97F4A7C15) & MASK64
        z = self.state
        z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
        z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
        return z ^ (z >> 31)

    def below(self, n):
        return self.next64() % n

    def unit(self):
        """A float in [0, 1) with 24 random bits (exactly representable in binary32)."""
        return (self.next64() >> 40) / float(1 << 24)

    def uniform(self, lo, hi):
        return f32_round(lo + (hi - lo) * self.unit())


def f32_round(value):
    return struct.unpack("<f", struct.pack("<f", value))[0]


def fbits(value):
    """binary32 bits of a Python float (rounded to binary32) as 8 hex digits."""
    return "%08x" % struct.unpack("<I", struct.pack("<f", value))[0]


def hex_words(data):
    return ["%08x" % w for w in struct.unpack("<%dI" % (len(data) // 4), data)]


def words_bytes(words):
    return b"".join(struct.pack("<I", int(w, 16)) for w in words)


def ext_hex(st0):
    """An 80-bit x87 value as 20 hex digits, sign and exponent first."""
    return None if st0 is None else st0[::-1].hex()


# Values that exercise the edges of float handling without NaN payload questions.
SPECIAL_FLOATS = [0.0, -0.0, 1.0, -1.0, 0.5, 1e-30, -1e-30, 1.1754944e-38, 1e-45, 3.4028235e38,
                  -3.4028235e38, 1e30, 1.0000001, 0.99999994, 1e-7, 1.1920929e-07]


class ResultWriter(object):
    """Writes one JSON object per line with sorted keys, so reruns produce identical files."""

    def __init__(self, path, meta):
        self.path = path
        self.handle = open(path, "w", newline="\n")
        self._emit({"meta": meta})
        self.count = 0
        self.skipped = 0

    def _emit(self, obj):
        self.handle.write(json.dumps(obj, sort_keys=True, separators=(",", ":")) + "\n")

    def case(self, suite, case_id, inputs, outputs, **extra):
        record = {"suite": suite, "id": case_id, "in": inputs, "out": outputs}
        record.update(extra)
        self._emit(record)
        self.count += 1

    def skip(self, suite, case_id, reason):
        """A case the retail code could not complete under emulation; recorded, not compared."""
        self._emit({"suite": suite, "id": case_id, "skipped": reason})
        self.skipped += 1

    def close(self):
        self.handle.close()
