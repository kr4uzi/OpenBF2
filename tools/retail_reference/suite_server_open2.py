"""Server-image suite for the second server work batch ("open2").

Same machinery and rules as suite_server_open.py (its Host: recording stubs for the C++ library,
Debug and allocation), plus:

- fake engine objects: every virtual slot of a fake object goes through one shared stub per slot
  offset that records (object, slot, arguments) and answers from the case's table (an integer, a
  pointer, or a float returned in st(0)); a slot the case did not configure is recorded and answers
  with a distinct "wrong" object, so a body that calls an unexpected virtual (for example a
  getSibling instead of the raw sibling field) shows in the trace and in the result;
- pthread_self, abort, tanf (the classic x87 sequence, flagged transcendental), the Python C API
  functions the batch calls, and three more std::string members (construct from a counted buffer,
  assign, _M_leak_hard);
- image functions outside the function under test are redirected where the batch needs it
  (python::parse_arg; memoryError and internal_memoryDebugCallback run unchanged, with code hooks
  at their entries recording the arguments, and end in the abort stub).

Only the cases in EXPECTED_SKIPS may stop without a result; any other stop, fault or limit fails
the extraction, and so does an expected skip that no longer happens. Expected terminations
(abort) and expected faults are recorded as results.
"""

import struct

from common import fbits, ext_hex
from emu import CW_PC64, CallAborted
from suite_server_open import Host, Patterned, ranges, u32_at, i32_at, fbits_at

EXPECTED_SKIPS = {}
_seen_skips = set()
FNAN = struct.unpack("<f", struct.pack("<I", 0x7FC00000))[0]


class ExtractionError(Exception):
    pass


def skip_or_fail(writer, suite, case_id, error):
    if EXPECTED_SKIPS.get((suite, case_id)) != str(error):
        raise ExtractionError("unexpected emulator stop in %s/%s: %s" % (suite, case_id, error))
    _seen_skips.add((suite, case_id))
    writer.skip(suite, case_id, str(error))


def fb(value):
    """binary32 bits of a float (NaN kept as the quiet NaN 7fc00000)."""
    if value != value:
        return "7fc00000"
    return fbits(value)


SLOTS = 0x60                # 96 virtual slots per fake object (offsets 0..0x17C)


class Host2(Host):
    def __init__(self, image):
        Host.__init__(self, image)
        m = self.m
        self.fakes = {}               # object address -> {"label", "slots": {offset: (kind, value)}}
        self.calls = []
        self.flt = m._stub(bytes(16))  # outside the heap: reset() reuses heap memory
        self.wrong = m.alloc(0x40)    # the answer of an unconfigured slot
        self.int_stubs, self.float_stubs = [], []
        for slot in range(SLOTS):
            self.int_stubs.append(m.logging_stub(self._slot_handler(slot * 4, False)))
            self.float_stubs.append(m._stub(b"\xd9\x05" + struct.pack("<I", self.flt) + b"\xc3",
                                            self._slot_handler(slot * 4, True)))
        self._bind_more()

    def reset(self):
        Host.reset(self)
        self.fakes = {}
        self.calls = []
        self.tanf = []
        self.py = {"error": False, "items": {}, "attrs": {}, "ints": {}, "subtype": True}
        self.wrong = self.fake("unconfigured-slot answer")

    # -- fake objects -----------------------------------------------------------------------------
    def fake(self, label, slots=None, size=0x80, floats=(), args=None):
        """A fake object: slots {offset: value}; offsets in floats answer in st(0); args {offset: n}
        records the first n argument words of those calls (fake objects by label)."""
        obj = self.m.alloc(size)
        vtable = self.m.alloc(SLOTS * 4)
        for i in range(SLOTS):
            stub = self.float_stubs[i] if i * 4 in floats else self.int_stubs[i]
            self.m.put_u32(vtable + i * 4, stub)
        self.m.put_u32(obj, vtable)
        self.fakes[obj] = {"label": label, "slots": dict(slots or {}), "args": dict(args or {})}
        return obj

    def arg_label(self, value):
        return self.fakes[value]["label"] if value in self.fakes else "%08x" % value

    def label(self, ptr):
        if ptr == 0:
            return None
        if ptr in self.fakes:
            return self.fakes[ptr]["label"]
        return "%08x" % ptr

    def _slot_handler(self, offset, is_float):
        def handler(machine, esp):
            this = machine.u32(esp + 4)
            info = self.fakes.get(this)
            args = [machine.u32(esp + 8 + 4 * i) for i in range(4)]
            label = info["label"] if info else "%08x" % this
            if info is None or offset not in info["slots"]:
                self.calls.append([label, "0x%x" % offset, "unconfigured"])
                if is_float:
                    machine.write(self.flt, struct.pack("<f", 0.0))
                    return None
                return self.wrong
            value = info["slots"][offset]
            if callable(value):
                value = value(args)
            count = info["args"].get(offset, 0)
            if count:
                self.calls.append([label, "0x%x" % offset] + [self.arg_label(a) for a in args[:count]])
            else:
                self.calls.append([label, "0x%x" % offset])
            if is_float:
                machine.write(self.flt, struct.pack("<f", value))
                return None
            return value
        return handler

    # -- more imports ------------------------------------------------------------------------------
    def _bind_more(self):
        m = self.m

        def arg(esp, n):
            return m.u32(esp + 4 + 4 * n)

        def pthread_self(machine, esp):
            self.log.append(("pthread_self",))
            return 0x7E57AB1E

        def c_abort(machine, esp):
            machine.abort_reason = "abort"
            machine.uc.emu_stop()

        self._bind("pthread_self", pthread_self)
        self._bind("abort", c_abort)
        # tanf: a model of the host libm (not the shipped one): load, fptan (pushes 1.0), drop it,
        # round to binary32 through the argument slot, then a second stub reloads it and returns.
        # Input and output bits are recorded (self.tanf) so boundary results can be qualified.
        def tanf_in(machine, esp):
            self.tanf.append(["%08x" % machine.u32(esp + 4), None])

        def tanf_out(machine, esp):
            self.tanf[-1][1] = "%08x" % machine.u32(esp + 4)

        tail = self.m._stub(bytes.fromhex("d9442404" "c3"), tanf_out)
        head_code = bytes.fromhex("d9442404" "d9f2" "ddd8" "d95c2404")
        head = self.m.stub_next
        jump = b"\xe9" + struct.pack("<i", tail - (head + len(head_code) + 5))
        assert self.m._stub(head_code + jump, tanf_in) == head
        self.m.put_u32(self._slot("tanf"), head)

        def py_err_occurred(machine, esp):
            self.calls.append(["PyErr_Occurred"])
            return 1 if self.py["error"] else 0

        def py_tuple_getitem(machine, esp):
            tup, index = arg(esp, 0), arg(esp, 1)
            self.calls.append(["PyTuple_GetItem", self.label(tup), index])
            item = self.py["items"].get((tup, index), 0)
            if not item:                # CPython sets IndexError when it returns NULL here
                self.py["error"] = True
            return item

        def py_getattr(machine, esp):
            obj, name = arg(esp, 0), self.cstr(arg(esp, 1)).decode("latin-1")
            self.calls.append(["PyObject_GetAttrString", self.label(obj), name])
            return self.py["attrs"].get((obj, name), 0)

        def py_is_subtype(machine, esp):
            self.calls.append(["PyType_IsSubtype"])
            return 1 if self.py["subtype"] else 0

        def py_int_as_long(machine, esp):
            obj = arg(esp, 0)
            self.calls.append(["PyInt_AsLong", self.label(obj)])
            value = self.py["ints"].get(obj, 0)
            if value is None:
                self.py["error"] = True
                return 0xFFFFFFFF
            return value & 0xFFFFFFFF

        def py_err_set_string(machine, esp):
            self.calls.append(["PyErr_SetString", self.cstr(arg(esp, 1)).decode("latin-1")])
            self.py["error"] = True

        self._bind("PyErr_Occurred", py_err_occurred)
        self._bind("PyTuple_GetItem", py_tuple_getitem)
        self._bind("PyObject_GetAttrString", py_getattr)
        self._bind("PyType_IsSubtype", py_is_subtype)
        self._bind("PyInt_AsLong", py_int_as_long)
        self._bind("PyErr_SetString", py_err_set_string)

        def string_from_buffer(machine, esp):
            dst, src, count = arg(esp, 0), arg(esp, 1), arg(esp, 2)
            m.put_u32(dst, self.rep_for(m.read(src, count)))

        def string_assign(machine, esp):
            dst, src = arg(esp, 0), arg(esp, 1)
            p = m.u32(src)
            refs = struct.unpack("<i", m.read(p - 4, 4))[0]
            if refs < 0:
                p = self.rep_for(m.read(p, m.u32(p - 12)))
            else:
                m.write(p - 4, struct.pack("<i", refs + 1))
            m.put_u32(dst, p)
            self.log.append(("string-assign",))
            return dst

        def leak_hard(machine, esp):
            obj = arg(esp, 0)
            p = m.u32(obj)
            refs = struct.unpack("<i", m.read(p - 4, 4))[0]
            if refs > 0:                # a shared representation is cloned first
                p = self.rep_for(m.read(p, m.u32(p - 12)))
                m.put_u32(obj, p)
            m.write(p - 4, struct.pack("<i", -1))
            self.log.append(("leak",))

        def string_text(obj):
            p = m.u32(obj)
            return m.read(p, m.u32(p - 12))

        def string_reserve(machine, esp):
            self.log.append(("reserve", arg(esp, 1)))

        def string_append_string(machine, esp):
            this, other = arg(esp, 0), arg(esp, 1)
            m.put_u32(this, self.rep_for(string_text(this) + string_text(other)))
            return this

        def string_replace(machine, esp):
            this, pos, n1, src, n2 = (arg(esp, i) for i in range(5))
            data = string_text(this)
            if pos > len(data):
                machine.abort_reason = "replace: position out of range"
                machine.uc.emu_stop()
                return 0
            m.put_u32(this, self.rep_for(data[:pos] + m.read(src, n2) + data[pos + min(n1, len(data) - pos):]))
            return this

        def string_rfind(machine, esp):
            this, src, pos, n = (arg(esp, i) for i in range(4))
            data, sub = string_text(this), m.read(src, n)
            if n > len(data):
                return 0xFFFFFFFF
            start = min(pos, len(data) - n)
            for i in range(start, -1, -1):
                if data[i:i + n] == sub:
                    return i
            return 0xFFFFFFFF

        def string_substr_ctor(machine, esp):
            this, other, pos, n = (arg(esp, i) for i in range(4))
            data = string_text(other)
            if pos > len(data):
                machine.abort_reason = "substring: position out of range"
                machine.uc.emu_stop()
                return
            m.put_u32(this, self.rep_for(data[pos:pos + min(n, len(data) - pos)]))

        self._bind("_ZNSs7reserveEj", string_reserve)
        self._bind("_ZNSs6appendERKSs", string_append_string)
        self._bind("_ZNSs7replaceEjjPKcj", string_replace)
        self._bind("_ZNKSs5rfindEPKcjj", string_rfind)
        self._bind("_ZNSsC1ERKSsjj", string_substr_ctor)
        self._bind("_ZNSsC1EPKcjRKSaIcE", string_from_buffer)
        self._bind("_ZNSs6assignERKSs", string_assign)
        self._bind("_ZNSs12_M_leak_hardEv", leak_hard)

        # memoryError and internal_memoryDebugCallback run as they are (memoryError -> callback ->
        # abort); code hooks at their entries only record the arguments on the way.
        from unicorn import UC_HOOK_CODE

        def entry_hook(label):
            def hook(uc, address, size, user):
                esp = machine_esp(uc)
                self.calls.append([label, m.u32(esp + 4) & 0xFF, self.cstr(m.u32(esp + 8)).decode("latin-1")])
            return hook

        def machine_esp(uc):
            from unicorn.x86_const import UC_X86_REG_ESP
            return uc.reg_read(UC_X86_REG_ESP)

        for label, name in (("memoryError", "_ZN4dice3hfe6memory11memoryErrorEbPKc"),
                            ("internal_memoryDebugCallback",
                             next(n for n in self.image.symbols if n.endswith("internal_memoryDebugCallbackEbPKc")))):
            addr = self.image.symbol(name)
            m.uc.hook_add(UC_HOOK_CODE, entry_hook(label), begin=addr, end=addr)

        def parse_token(machine, esp):
            obj, out = arg(esp, 0), arg(esp, 1)
            self.calls.append(["parse_arg(ObjectToken*&)", self.label(obj)])
            m.put_u32(out, 0x70ED0000)
            return self.py.get("parse_result", 0)

        def parse_double(machine, esp):
            obj, out = arg(esp, 0), arg(esp, 1)
            self.calls.append(["parse_arg(double&)", self.label(obj)])
            m.write(out, struct.pack("<d", 2.5))
            return self.py.get("parse_result", 0)

        m.patch_jump(self.image.symbol("_ZN4dice3hfe6python9parse_argEP7_objectRPNS1_11ObjectTokenE"),
                     m.logging_stub(parse_token))
        m.patch_jump(self.image.symbol("_ZN4dice3hfe6python9parse_argEP7_objectRd"),
                     m.logging_stub(parse_double))

    def call2(self, sym, args):
        return self.m.call(self.image.symbol(sym) if isinstance(sym, str) else sym, list(args), cw=CW_PC64)


def sym_addr(host, name):
    return host.image.symbol(name)


def case(writer, host, suite, case_id, sym, inputs, out, **extra):
    writer.case(suite, case_id, inputs, out, image="bf2", addr="0x%08x" % sym_addr(host, sym), pc=64, **extra)


# -- open2.memory --------------------------------------------------------------------------------

def run_memory(host, writer):
    suite = "open2.memory"
    image = host.image
    # The three get_current_thread_id helpers: forwarders to pthread_self (host thread id).
    addrs = sorted(a for n, a in image.symbols.items()
                   if n.startswith("_ZN") and n.endswith("get_current_thread_idEv"))
    for n, addr in enumerate(addrs):
        host.reset()
        r = host.call2(addr, [])
        writer.case(suite, "get_current_thread_id/0x%08x" % addr, {},
                    {"returns_pthread_self": r.eax == 0x7E57AB1E,
                     "pthread_self_calls": len([e for e in host.log if e[0] == "pthread_self"])},
                    image="bf2", addr="0x%08x" % addr, pc=64)
    sym = "_ZN4dice3hfe6memory9CallStack16getLoadedModulesEPNS1_10ModuleInfoEi"
    for n, (mods, count) in enumerate(((0, 0), (1, 16), (1, -1))):
        host.reset()
        buf = host.m.alloc(0x100, b"\xA5" * 0x100) if mods else 0
        r = host.call2(sym, [buf, count])
        written = buf and host.m.read(buf, 0x100) != b"\xA5" * 0x100
        case(writer, host, suite, "getLoadedModules/%d" % n, sym,
             {"buffer": bool(mods), "count": count}, {"eax": r.eax, "buffer_written": bool(written)})
    sym = next(n for n in image.symbols if n.endswith("internal_memoryDebugCallbackEbPKc"))
    host.reset()
    try:
        host.call2(sym, [1, host.m.alloc(8, b"x\0")])
        out = {"terminates": None}
    except CallAborted as error:
        if str(error) != "abort":
            raise ExtractionError("internal_memoryDebugCallback: %s" % error)
        out = {"terminates": "abort"}
    case(writer, host, suite, "internal_memoryDebugCallback", sym, {"flag": True, "text": "x"}, out)

    # PoolHolder::getNextFreePool: holder +4 = free-list head; pool +0x1C used, +0x20 capacity,
    # +0x28 in-list flag, +0x2C next.
    sym = "_ZN4dice3hfe6memory10ChunkPools10PoolHolder15getNextFreePoolEv"
    for name, pools in (("empty", []), ("room", [(3, 10, 1)]), ("last-slot", [(9, 10, 1), (0, 4, 1)]),
                        ("full", [(10, 10, 1), (2, 5, 1)]), ("over", [(11, 10, 1)]),
                        ("negative", [(-5, -1, 1)]),
                        # used + 1 wraps to INT_MIN: the signed compare (jl) still sees room.
                        ("increment-overflow", [(0x7FFFFFFF, 10, 1), (0, 4, 1)]),
                        ("capacity-min", [(0x7FFFFFFE, 0x7FFFFFFF, 1), (0, 4, 1)]),
                        ("flag-clear-full", [(4, 4, 0), (0, 4, 1)])):
        host.reset()
        holder = host.m.alloc(0x10)
        nodes = [host.m.alloc(0x30, b"\xA5" * 0x30) for _ in pools]
        for i, (used, cap, flag) in enumerate(pools):
            host.m.write(nodes[i] + 0x1C, struct.pack("<ii", used, cap))
            host.m.write(nodes[i] + 0x28, bytes([flag]))
            host.m.put_u32(nodes[i] + 0x2C, nodes[i + 1] if i + 1 < len(nodes) else 0)
        host.m.put_u32(holder + 4, nodes[0] if nodes else 0)
        r = host.call2(sym, [holder])
        lab = lambda p: None if p == 0 else ("pool%d" % nodes.index(p) if p in nodes else "%08x" % p)
        case(writer, host, suite, "getNextFreePool/" + name, sym, {"pools": [list(p) for p in pools]},
             {"result": lab(r.eax), "head_after": lab(host.u32(holder + 4)),
              "flags_after": [host.m.read(n + 0x28, 1)[0] for n in nodes],
              "used_after": [i32_at(host.m.read(n + 0x1C, 4), 0) for n in nodes]})

    # ChunkPools::internalAddNewPool(holderIndex, size, pool): m_poolLookup[holderIndex] holder;
    # size <= 0x1FF (unsigned) stores pool at holder+8+size*4 and links it (addFreePoolLink: only
    # when the pool's in-list flag is clear, in front of the existing head); otherwise memoryError
    # (false, text) sets memoryError_useNormalAllocations and ends in internal_memoryDebugCallback ->
    # abort: those cases record the termination, not a return value.
    sym = "_ZN4dice3hfe6memory10ChunkPools18internalAddNewPoolEjiPNS1_15ChunkMemoryPoolE"
    lookup_global = image.symbol("_ZN4dice3hfe6memory10ChunkPools12m_poolLookupE")
    normal_flag = image.symbol("_ZN4dice3hfe6memory32memoryError_useNormalAllocationsE")
    for name, size, flag, head in (("small", 16, 0, False), ("max", 0x1FF, 0, False), ("too-big", 0x200, 0, False),
                                   ("in-list", 32, 1, False), ("zero", 0, 0, False), ("negative", -1, 0, False),
                                   ("existing-head", 16, 0, True), ("existing-head-in-list", 16, 1, True),
                                   ("too-big-existing-head", 0x200, 0, True)):
        host.reset()
        holder = host.m.alloc(0x810)
        table = host.m.alloc(16)
        host.m.put_u32(table + 4, holder)
        other = host.m.alloc(0x30)
        host.m.write(other + 0x28, b"\x01")
        if head:
            host.m.put_u32(holder + 4, other)
        old = host.u32(lookup_global)
        old_flag = host.m.read(normal_flag, 1)
        host.m.put_u32(lookup_global, table)
        host.m.write(normal_flag, b"\x00")
        pool = host.m.alloc(0x30, b"\xA5" * 0x30)
        host.m.write(pool + 0x28, bytes([flag]))
        terminates, al = None, None
        try:
            al = host.call2(sym, [1, size & 0xFFFFFFFF, pool]).eax & 0xFF
        except CallAborted as error:
            if str(error) != "abort":
                raise ExtractionError("internalAddNewPool/%s: %s" % (name, error))
            terminates = "abort"
        finally:
            flag_after = host.m.read(normal_flag, 1)[0]
            host.m.put_u32(lookup_global, old)
            host.m.write(normal_flag, old_flag)
        lab = lambda p: None if p == 0 else ("pool" if p == pool else "existing" if p == other else "%08x" % p)
        slot = host.u32(holder + 8 + size * 4) if 0 <= size <= 0x1FF else None
        out = {"terminates": terminates, "slot": None if slot is None else lab(slot),
               "free_head": lab(host.u32(holder + 4)), "pool_next": lab(host.u32(pool + 0x2C)),
               "pool_in_list_after": host.m.read(pool + 0x28, 1)[0],
               "useNormalAllocations_after": flag_after, "calls": host.calls}
        if terminates is None:
            out["al"] = al
        case(writer, host, suite, "internalAddNewPool/" + name, sym,
             {"size": size, "pool_in_list": bool(flag), "existing_head": head}, out)


# -- open2.mapListRaw ----------------------------------------------------------------------------

def run_maplist_raw(host, writer):
    suite = "open2.mapListRaw"
    image = host.image
    s_ushort = next(n for n in image.symbols if "MapList.cpp" in n and n.endswith("read_rawERPKhPt"))
    s_short = next(n for n in image.symbols if "MapList.cpp" in n and n.endswith("read_rawERPKhPs"))
    s_string = next(n for n in image.symbols if "MapList.cpp" in n and n.endswith("read_rawERPKhPSs"))
    s_write = next(n for n in image.symbols if "MapList.cpp" in n and n.endswith("write_rawERPhs"))
    for value in (0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234):
        for name, sym in (("ushort", s_ushort), ("short", s_short)):
            host.reset()
            buf = host.m.alloc(8, struct.pack("<H", value) + b"\xEE" * 6)
            cursor = host.m.alloc(4, struct.pack("<I", buf))
            out = host.m.alloc(4, b"\xA5" * 4)
            host.call2(sym, [cursor, out])
            case(writer, host, suite, "read_raw_%s/%04x" % (name, value), sym, {"bytes": "%04x" % value},
                 {"value": struct.unpack("<H" if name == "ushort" else "<h", host.m.read(out, 2))[0],
                  "untouched_after_value": host.m.read(out + 2, 2).hex(),
                  "advance": host.u32(cursor) - buf})
    for value in (0, 1, -1, 0x7FFF, -0x8000, 0x1234):
        host.reset()
        buf = host.m.alloc(8, b"\xA5" * 8)
        cursor = host.m.alloc(4, struct.pack("<I", buf))
        host.call2(s_write, [cursor, value & 0xFFFF])
        case(writer, host, suite, "write_raw_short/%d" % value, s_write, {"value": value},
             {"bytes": host.m.read(buf, 4).hex(), "advance": host.u32(cursor) - buf})
    # Strings: 16-bit length, then the bytes (no terminator); read in sequence.
    texts = [b"", b"strike_at_karkand", b"a\0b", b"x" * 300, b"gpm_cq"]
    blob = b"".join(struct.pack("<H", len(t)) + t for t in texts) + b"\xEE" * 4
    host.reset()
    buf = host.m.alloc(len(blob), blob)
    cursor = host.m.alloc(4, struct.pack("<I", buf))
    results = []
    for _ in texts:
        out = host.string_object("previous")
        host.call2(s_string, [cursor, out])
        results.append([host.read_string(out), host.u32(cursor) - buf])
    case(writer, host, suite, "read_raw_string/sequence", s_string,
         {"strings": [t.decode("latin-1") for t in texts]},
         {"reads": results})
    # Lengths with the top bit set (0x8000, 0xFFFF): a signed 16-bit length would go negative.
    import hashlib
    longs = [bytes((i * 7 + 1) & 0xFF for i in range(0x8000)), bytes((i * 13 + 5) & 0xFF for i in range(0xFFFF)),
             b"tail"]
    blob = b"".join(struct.pack("<H", len(t)) + t for t in longs) + b"\xEE" * 4
    host.reset()
    buf = host.m.alloc(len(blob), blob)
    cursor = host.m.alloc(4, struct.pack("<I", buf))
    results = []
    for _ in longs:
        out = host.string_object("previous")
        host.call2(s_string, [cursor, out])
        text = host.read_string(out).encode("latin-1")
        results.append([len(text), hashlib.sha256(text).hexdigest(), host.u32(cursor) - buf])
    case(writer, host, suite, "read_raw_string/long-lengths", s_string,
         {"lengths": [len(t) for t in longs], "sha256": [hashlib.sha256(t).hexdigest() for t in longs],
          "pattern": "byte i = (i*7+1) & 0xFF, then (i*13+5) & 0xFF, then 'tail'"},
         {"reads": results})


# -- open2.dtors ---------------------------------------------------------------------------------

DTOR_CLASSES = ["RadioMessageEW", "ServerRadioMessageEW", "StringMessageEW", "ServerStringMessageEW"]


def run_dtors(host, writer):
    suite = "open2.dtors"
    image = host.image
    names = sorted(n for n in image.symbols
                   if any(("%d%s" % (len(c), c)) + "D" in n for c in DTOR_CLASSES + ["Authenticator", "IClassManager"])
                   and n.endswith("Ev") and ("D0Ev" in n or "D1Ev" in n or "D2Ev" in n))
    names = [n for n in names if n.startswith("_ZN4dice3hfe")]
    for sym in names:
        def call(h, obj, sym=sym):
            h.call2(sym, [obj])
            return list(h.log)
        logs, written, (before, after, obj) = Patterned(host, 0x20).run(call)
        deletes = ["this" if e[1] == obj else "%08x" % e[1] for e in logs[-1] if e[0] == "delete"]
        variant = sym[-4:-2]
        case(writer, host, suite, "%s" % sym, sym, {"variant": variant},
             {"written": ranges(written), "vptr": host.vtable_name(u32_at(after, 0)), "deletes": deletes},
             layout_only=True)


# -- open2.cone: world::isObjectWithinCone(target, coneOwner) -------------------------------------

def run_cone(host, writer):
    """Owner B: queryInterface(IID_IProjectileObject) +0x0C -> projectile P whose +0xA4 gives the cone
    angle (degrees, st(0)); no projectile -> angle 0. +0x6C position, +0x88 world-to-local matrix
    (rows of 4, translation at +0x30). Target A: +0x6C position, +0xCC(1) bool, field +0x40 the
    collision object C whose +0x58(1) gives the bounding box (+0x20 flag: radius needs calcRadius,
    +0x24 width, +0x28 height)."""
    suite = "open2.cone"
    sym = "_ZN4dice3hfe5world18isObjectWithinConeEPNS1_7IObjectES3_"
    I = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]
    cases = [
        ("no-projectile", None, (0, 0, 10), I, True, (2, 2, 0)),
        ("angle-zero", 0.0, (0, 0, 10), I, True, (2, 2, 0)),
        ("angle-negative", -10.0, (0, 0, 10), I, True, (2, 2, 0)),
        ("angle-nan", FNAN, (0, 0, 10), I, True, (2, 2, 0)),
        ("inside", 45.0, (1, 1, 10), I, True, (2, 2, 0)),
        ("outside-x", 10.0, (8, 0, 10), I, True, (2, 2, 0)),
        ("outside-y", 10.0, (0, 8, 10), I, True, (2, 2, 0)),
        ("edge-x", 45.0, (11, 0, 10), I, True, (2, 2, 0)),
        ("edge-y", 45.0, (0, 11, 10), I, True, (2, 2, 0)),
        ("past-edge-y", 45.0, (0, 11.001, 10), I, True, (2, 2, 0)),
        ("behind", 45.0, (0, 0, -1), I, True, (2, 2, 0)),
        ("z-zero", 45.0, (0, 0, 0), I, True, (2, 2, 0)),
        ("z-nan", 45.0, (0, 0, FNAN), I, True, (2, 2, 0)),
        ("x-nan", 45.0, (FNAN, 0, 10), I, True, (2, 2, 0)),
        ("y-nan", 45.0, (0, FNAN, 10), I, True, (2, 2, 0)),
        ("box-nan", 45.0, (5, 5, 10), I, True, (FNAN, FNAN, 0)),
        ("not-collidable", 45.0, (0, 0, 10), I, False, (2, 2, 0)),
        ("translated", 30.0, (0, 0, 0), [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 20, 1], True, (2, 2, 0)),
        ("rotated-away", 30.0, (10, 0, 0), [0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1], True, (2, 2, 0)),
        ("rotated-toward", 30.0, (10, 0, 0), [0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 0, 1], True, (2, 2, 0)),
        ("negative-z-scale", 45.0, (1, 1, 10), [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 1], True, (2, 2, 0)),
        ("wide-box", 5.0, (3, 0, 10), I, True, (10, 1, 0)),
        ("radius-flag", 45.0, (1, 1, 10), I, True, (2, 2, 1)),
        # The owner position is read and not used: a nonzero one must not change the result.
        ("owner-position", 45.0, (1, 1, 10), I, True, (2, 2, 0), (100.0, -50.0, 7.0)),
        ("owner-position-outside", 10.0, (8, 0, 10), I, True, (2, 2, 0), (8.0, 0.0, 10.0)),
        # Angles above 90 degrees: tanf turns negative.
        ("angle-100", 100.0, (0, 0, 10), I, True, (2, 2, 0)),
        ("angle-135-wide", 135.0, (0, 0, 10), I, True, (40, 40, 0)),
        ("angle-89", 89.0, (50, 50, 10), I, True, (2, 2, 0)),
        # Stale width/height with the radius flag set: calcRadius rewrites them from the box corners
        # first, which flips the result against the same stale values without the flag.
        ("stale-dims-flag", 10.0, (20, 0, 10), I, True, (100, 100, 1)),
        ("stale-dims-no-flag", 10.0, (20, 0, 10), I, True, (100, 100, 0)),
        ("stale-dims-flag-y", 10.0, (0, 20, 10), I, True, (1, 100, 1)),
        # x87 width: |x| - w/2 = 100000008.25 exceeds the cone radius 100000008 only while the
        # difference stays extended (rounded to binary32 it equals the radius).
        ("width-x", 45.0, (100000016.0, 0, 100000008.0), I, True, (15.5, 2, 0)),
        ("width-y", 45.0, (0, 100000016.0, 100000008.0), I, True, (2, 15.5, 0)),
    ]
    for entry in cases:
        name, angle, pos, matrix, collidable, box = entry[:6]
        owner_pos = entry[6] if len(entry) > 6 else (0.0, 0.0, 0.0)
        host.reset()
        posA = host.m.alloc(12, struct.pack("<3f", *pos))
        posB = host.m.alloc(12, struct.pack("<3f", *owner_pos))
        mat = host.m.alloc(64, struct.pack("<16f", *matrix))
        bbox = host.m.alloc(0x40)
        host.m.write(bbox, struct.pack("<6f", -1, -1, -1, 1, 1, 1))
        host.m.write(bbox + 0x20, bytes([box[2]]))
        host.m.write(bbox + 0x24, struct.pack("<2f", box[0], box[1]))
        proj = host.fake("projectile", {0xA4: angle if angle is not None else 0.0}, floats=(0xA4,)) \
            if angle is not None else 0
        coll = host.fake("collision", {0x58: bbox}, args={0x58: 1})
        target = host.fake("target", {0x6C: posA, 0xCC: 1 if collidable else 0}, args={0xCC: 1})
        host.m.put_u32(target + 0x40, coll)
        owner = host.fake("owner", {0x0C: proj, 0x6C: posB, 0x88: mat}, args={0x0C: 1})
        try:
            r = host.call2(sym, [target, owner])
        except CallAborted as error:
            skip_or_fail(writer, suite, name, error)
            continue
        case(writer, host, suite, name, sym,
             {"angle": None if angle is None else fb(angle), "target_local_input": [fb(v) for v in pos],
              "matrix": [fb(v) for v in matrix], "collidable": collidable,
              "box_width_height": [fb(box[0]), fb(box[1])], "box_radius_flag": box[2],
              "box_corners": ["bf800000"] * 3 + ["3f800000"] * 3, "owner_position": [fb(v) for v in owner_pos]},
             {"result": r.eax & 0xFF, "calls": host.calls, "tanf": host.tanf,
              "box_after_0x18": host.m.read(bbox + 0x18, 0x28).hex()},
             transcendental=r.transcendental,
             model="fake objects answer the recorded slots; tanf is a binary32-rounded fptan model, not the "
                   "shipped libm (input/output recorded)")


# -- open2.tickManager: CObjectTickManager::add(IPlayer*) ----------------------------------------

def run_tick_manager(host, writer):
    suite = "open2.tickManager"
    sym = "_ZN4dice3hfe5world18CObjectTickManager3addEPNS1_7IPlayerE"
    force_new = host.image.symbol("_ZNSt24__default_alloc_templateILb1ELi0EE12_S_force_newE@@GLIBCPP_3.2.2")
    for name, players in (("one", ["p1"]), ("three", ["p1", "p2", "p3"]), ("repeat", ["p1", "p1"]),
                          ("null", [None])):
        host.reset()
        old = host.u32(force_new)
        host.m.put_u32(force_new, 1)          # the library's GLIBCPP_FORCE_NEW path: operator new
        header = host.m.alloc(0x10)
        host.m.write(header, struct.pack("<II", header, header))
        mgr = host.m.alloc(0x10, struct.pack("<I", header))
        objs = {}
        try:
            for p in players:
                if p is not None and p not in objs:
                    objs[p] = host.fake(p)
                host.call2(sym, [mgr, objs[p] if p else 0])
        finally:
            host.m.put_u32(force_new, old)
        items, node = [], host.u32(header)
        while node != header and len(items) < 16:
            items.append([host.label(host.u32(node + 8)), i32_at(host.m.read(node + 12, 4), 0)])
            node = host.u32(node)
        case(writer, host, suite, name, sym, {"players": players, "allocator": "force-new"},
             {"list": items, "allocations": [e[1] for e in host.log if e[0] == "new"]})


# -- open2.lerp ------------------------------------------------------------------------------------

def run_lerp(host, writer):
    suite = "open2.lerp"
    image = host.image
    s_float = next(n for n in image.symbols if n.endswith("4lerpIfEET_S1_S1_f"))
    s_vec = next(n for n in image.symbols if n.endswith("4lerpIN4dice3hfe4Vec3EEET_S4_S4_f"))
    values = [(0.0, 1.0, 0.5), (1.0, 3.0, 0.25), (-2.0, 2.0, 1.0), (5.0, 7.0, 0.0), (1.0, 2.0, 2.0),
              (1.0, 2.0, -1.0), (1e30, -1e30, 0.5), (3.4028235e38, 3.4028235e38, 0.5),
              (0.1, 0.2, 0.3), (FNAN, 1.0, 0.5), (1.0, FNAN, 0.0), (1.0, 2.0, FNAN),
              (float("inf"), 1.0, 0.0), (1.0, float("inf"), 0.0)]
    for n, (a, b, t) in enumerate(values):
        host.reset()
        r = host.call2(s_float, [struct.unpack("<I", struct.pack("<f", v))[0] for v in (a, b, t)])
        case(writer, host, suite, "float/%02d" % n, s_float, {"a": fb(a), "b": fb(b), "t": fb(t)},
             {"st0": ext_hex(r.st0)})
    for n, (a, b, t) in enumerate(values):
        va, vb = (a, b - 1.0, 0.5), (b, a + 1.0, -0.5)
        host.reset()
        out = host.m.alloc(12, b"\xA5" * 12)
        pa = host.m.alloc(12, struct.pack("<3f", *va))
        pb = host.m.alloc(12, struct.pack("<3f", *vb))
        r = host.call2(s_vec, [out, pa, pb, struct.unpack("<I", struct.pack("<f", t))[0]])
        case(writer, host, suite, "vec3/%02d" % n, s_vec,
             {"a": [fb(v) for v in va], "b": [fb(v) for v in vb], "t": fb(t)},
             {"result": [fbits_at(host.m.read(out, 12), i * 4) for i in range(3)], "popped": r.popped})


# -- open2.python ----------------------------------------------------------------------------------

def run_python(host, writer):
    def pcase(*a, **k):
        k.setdefault("model", "Python C API and python::parse_arg are stubs: the record shows the caller's decisions, forwarding and reference releases; out bytes written by parse_arg are the stub's (2.5 / a token), also on a configured failure, so they prove forwarding only")
        case(*a, **k)

    suite = "open2.python"
    sym = "_ZN4dice3hfe10pythonHostEv"
    host.reset()
    a, b = host.call2(sym, []).eax, host.call2(sym, []).eax
    names = sorted(n for n, v in host.image.symbols.items() if v == a)
    pcase(writer, host, suite, "pythonHost", sym, {},
         {"same_object_every_call": a == b, "object_symbol": names})
    # py_argot(args, index, token&)
    sym = "_ZN4dice3hfe6python8py_argotEP7_objectiRPNS1_11ObjectTokenE"
    for name, error, has_args, item, parse in (("pending-error", True, True, True, 0),
                                               ("no-args", False, False, True, 0),
                                               ("no-item", False, True, False, 0),
                                               ("parsed", False, True, True, 0),
                                               ("parse-fails", False, True, True, 1)):
        host.reset()
        host.py["error"] = error
        host.py["parse_result"] = parse
        tup = host.fake("args") if has_args else 0
        it = host.fake("item")
        if item and has_args:
            host.py["items"][(tup, 2)] = it
        token = host.m.alloc(4, b"\xA5" * 4)
        r = host.call2(sym, [tup, 2, token])
        pcase(writer, host, suite, "py_argot/" + name, sym,
             {"error_pending": error, "args": has_args, "item": item, "parse_arg_result": parse},
             {"eax": r.eax, "calls": host.calls, "token_written": host.u32(token) != 0xA5A5A5A5,
              "error_after": host.py["error"]})
    # extractField<double> / <int>(object, name, out): a pending error or a missing object/attribute
    # gives false; the attribute is released after use (tp_dealloc at type +0x18 when it drops to
    # zero). <double> forwards to parse_arg (false when it reports 1); <int> takes PyInt_Type or a
    # subtype (PyType_IsSubtype), else sets "expected an integer"; the result is "no error after
    # PyInt_AsLong".
    int_type = host.image.symbol("PyInt_Type")
    for kind, sym in (("double", "_ZN4dice3hfe6python12extractFieldIdEEbP7_objectPKcRT_"),
                      ("int", "_ZN4dice3hfe6python12extractFieldIiEEbP7_objectPKcRT_")):
        # name, error pending, object, attribute, parse_arg result, type kind, int value, refcount
        variants = [("pending-error", True, True, True, 0, "int", 5, 2),
                    ("no-object", False, False, True, 0, "int", 5, 2),
                    ("no-attribute", False, True, False, 0, "int", 5, 2),
                    ("ok", False, True, True, 0, "int", 5, 2),
                    ("ok-last-reference", False, True, True, 0, "int", 5, 1)]
        if kind == "double":
            variants += [("parse-reports-1", False, True, True, 1, "int", 5, 2),
                         ("parse-reports-2", False, True, True, 2, "int", 5, 2)]
        else:
            variants += [("not-int", False, True, True, 0, "other", 5, 2),
                         ("not-int-last-reference", False, True, True, 0, "other", 5, 1),
                         ("int-subtype", False, True, True, 0, "subtype", 9, 2),
                         ("conversion-error", False, True, True, 0, "int", None, 2),
                         ("negative", False, True, True, 0, "int", -7, 2)]
        for name, error, has_obj, attr, parse, tkind, value, refs in variants:
            host.reset()
            host.py["error"] = error
            host.py["parse_result"] = parse
            host.py["subtype"] = tkind == "subtype"
            deallocs = []
            dealloc = host.m.logging_stub(lambda machine, esp: deallocs.append(host.label(machine.u32(esp + 4))))
            obj = host.fake("object") if has_obj else 0
            field = host.fake("field", size=0x20)
            host.m.put_u32(field, refs)                                # ob_refcnt
            if tkind == "int":
                ftype = int_type
            else:
                ftype = host.m.alloc(0x40)
                host.m.put_u32(ftype + 0x18, dealloc)
            host.m.put_u32(field + 4, ftype)
            host.py["ints"][field] = value
            if attr and has_obj:
                host.py["attrs"][(obj, "rr_field")] = field
            out = host.m.alloc(8, b"\xA5" * 8)
            old = host.u32(int_type + 0x18)
            host.m.put_u32(int_type + 0x18, dealloc)
            try:
                r = host.call2(sym, [obj, host.m.alloc(16, b"rr_field\0"), out])
            finally:
                host.m.put_u32(int_type + 0x18, old)
            pcase(writer, host, suite, "extractField_%s/%s" % (kind, name), sym,
                 {"error_pending": error, "object": has_obj, "attribute": attr,
                  "parse_arg_result": parse if kind == "double" else None,
                  "field_type": tkind, "int_value": value if kind == "int" else None, "refcount": refs},
                 {"al": r.eax & 0xFF, "calls": host.calls, "out": host.m.read(out, 8).hex(),
                  "field_refcount_after": host.u32(field) if attr and has_obj else None,
                  "deallocs": deallocs})


# -- open2.objects: walkers and predicates over fake objects --------------------------------------

def run_objects(host, writer):
    def pcase(*a, **k):
        k.setdefault("model", 'fake objects: the record shows which slots are called with which arguments and what the function does with the supplied answers, not real-object behaviour')
        case(*a, **k)

    suite = "open2.objects"
    image = host.image
    cid_engine = image.symbol("_ZN4dice3hfe5world18CID_EngineTemplateE")

    # findHelicopterMainEngineObject(obj): walk obj, its raw siblings (+0x2C) recursively and its
    # children (+0xF0 first child): the first object whose template (+0x14) has class id
    # CID_EngineTemplate (+0x10) and whose engine interface (+0x0C, 0x8C230) +0x14 says 0x21.
    sym = "_ZN4dice3hfe5world30findHelicopterMainEngineObjectEPNS1_7IObjectE"
    host.reset()
    engine_cid = host.u32(cid_engine)

    def tmpl(label, cid, etype):
        iface = host.fake(label + ".engine", {0x14: etype})
        return host.fake(label + ".template", {0x10: cid, 0x0C: iface}, args={0x0C: 1})
    scenarios = {
        "null": [],
        "self-engine": [("root", engine_cid, 0x21, None, None)],
        "self-other-type": [("root", engine_cid, 0x20, None, None)],
        "child-engine": [("root", 7, 0, "c1", None), ("c1", engine_cid, 0x21, None, None)],
        "sibling-engine": [("root", 7, 0, None, "s1"), ("s1", engine_cid, 0x21, None, None)],
        "deep": [("root", 7, 0, "c1", "s1"), ("c1", 7, 0, "c2", None), ("c2", engine_cid, 0x21, None, None),
                 ("s1", engine_cid, 0x21, None, None)],
        "no-template": [("root", None, 0, "c1", None), ("c1", engine_cid, 0x21, None, None)],
        "none": [("root", 7, 0, "c1", "s1"), ("c1", 7, 0, None, None), ("s1", 9, 0, None, None)],
    }
    for name, nodes in scenarios.items():
        host.reset()
        engine_cid = host.u32(cid_engine)
        objs = {}
        for label, cid, etype, child, sib in nodes:
            objs[label] = host.fake(label)
        for label, cid, etype, child, sib in nodes:
            o = objs[label]
            host.m.put_u32(o + 0x14, tmpl(label, engine_cid if cid == engine_cid else cid, etype) if cid is not None else 0)
            host.m.put_u32(o + 0x2C, objs[sib] if sib else 0)
            host.fakes[o]["slots"][0xF0] = objs[child] if child else 0
        r = host.call2(sym, [objs.get("root", 0)])
        # Node: [label, the template's class-id word (null: no template), engine type, child, sibling];
        # engine_class_id is the image's CID_EngineTemplate word the comparison uses.
        pcase(writer, host, suite, "findHelicopterMainEngineObject/" + name, sym, {"tree": nodes and
             [[l, "%08x" % (engine_cid if c == engine_cid else c) if c is not None else None, t, ch, s]
              for l, c, t, ch, s in nodes], "engine_class_id": "%08x" % engine_cid},
             {"result": host.label(r.eax), "calls": host.calls})

    # getIsAttached(node, projectile): projectile +0x28 nonzero -> true; null node -> true;
    # node +0x104() false -> false; node +0x1C() true -> false; else true.
    sym = next(n for n in image.symbols if "13getIsAttachedEPNS0_5world12IPhysicsNodeEPNS1_17GenericProjectileE" in n)
    for name, field, node, s104, s1c in (("projectile-flag", 1, True, 1, 0), ("no-node", 0, False, 1, 0),
                                         ("not-104", 0, True, 0, 0), ("104-and-1c", 0, True, 1, 1),
                                         ("104-not-1c", 0, True, 1, 0)):
        host.reset()
        proj = host.m.alloc(0x40)
        host.m.put_u32(proj + 0x28, field)
        n = host.fake("node", {0x104: s104, 0x1C: s1c}) if node else 0
        r = host.call2(sym, [n, proj])
        pcase(writer, host, suite, "getIsAttached/" + name, sym,
             {"projectile_0x28": field, "node": node, "slot_104": s104, "slot_1c": s1c},
             {"result": r.eax & 0xFF, "calls": host.calls})

    # uf_childrenHelper / uf_recurseHelper(obj, a, b): first child from +0xF0, then the raw sibling
    # field +0x2C; each visited object gets +0x60(a, b). Every object also answers its other slots
    # with the "wrong" object, so a virtual sibling query would show.
    for helper in ("uf_childrenHelper", "uf_recurseHelper"):
        sym = next(n for n in image.symbols if helper in n)
        tree = {"root": ["a", "b"], "a": ["a1", "a2"], "b": [], "a1": [], "a2": ["a2x"], "a2x": []}
        host.reset()
        objs = dict((k, host.fake(k, {0x60: 0})) for k in tree)
        for k, kids in tree.items():
            host.fakes[objs[k]]["slots"][0xF0] = objs[kids[0]] if kids else 0
            for i, kid in enumerate(kids):
                host.m.put_u32(objs[kid] + 0x2C, objs[kids[i + 1]] if i + 1 < len(kids) else 0)
        host.m.put_u32(objs["root"] + 0x2C, host.fake("root-sibling"))
        visits = []
        for k, o in objs.items():
            host.fakes[o]["slots"][0x60] = (lambda args, k=k: visits.append([k, args[0], args[1]]) or 0)
        host.call2(sym, [objs["root"], 0x10, 0x20])
        pcase(writer, host, suite, helper, sym, {"tree": tree, "flags": [16, 32]},
             {"visits": visits, "calls": host.calls})

    # NoMobilePredicate::predicate(obj): +0x40 null -> 0; +0x44 null -> 1; +0x44->+0x134() ? 0 : 1.
    pred = next(n for n in image.symbols if n.startswith("_ZN4dice3hfe5world54_") and n.endswith("17NoMobilePredicate9predicateEPNS1_7IObjectE"))
    for name, f40, f44, mobile in (("no-0x40", 0, 1, 0), ("no-0x44", 1, 0, 0), ("mobile", 1, 1, 1),
                                   ("static", 1, 1, 0)):
        host.reset()
        o = host.m.alloc(0x50)
        host.m.put_u32(o + 0x40, host.m.alloc(4) if f40 else 0)
        host.m.put_u32(o + 0x44, host.fake("physics", {0x134: mobile}) if f44 else 0)
        r = host.call2(pred, [host.m.alloc(8), o])
        pcase(writer, host, suite, "NoMobilePredicate.predicate/" + name, pred,
             {"field_0x40": bool(f40), "field_0x44": bool(f44), "isMobile": mobile},
             {"result": r.eax & 0xFF, "calls": host.calls})
    world_pred = "_ZN4dice3hfe5world54_GLOBAL__N__ZN4dice3hfe5world17addConstantHelperERKSsj17NoMobilePredicate"
    for sname, label in (("_ZNK" + world_pred[3:] + "8getFlagsEv", "NoMobilePredicate.getFlags"),
                         (world_pred + "14performCullingEPNS1_7IObjectE", "NoMobilePredicate.performCulling"),
                         ("_ZN4dice3hfe5world13PCOPredicator14performCullingEPNS1_7IObjectE", "PCOPredicator.performCulling")):
        host.reset()
        r = host.call2(sname, [host.m.alloc(8), 0])
        pcase(writer, host, suite, label, sname, {}, {"eax": r.eax})
    sym = "_ZNK4dice3hfe5world13PCOPredicator8getFlagsEv"
    for flags in (0, 1, 0x1000000, 0xFFFFFFFF):
        host.reset()
        o = host.m.alloc(8, struct.pack("<II", 0, flags))
        pcase(writer, host, suite, "PCOPredicator.getFlags/%08x" % flags, sym, {"field_0x04": "%08x" % flags},
             {"eax": "%08x" % host.call2(sym, [o]).eax})
    # NullNametagManager members
    nametag = "41_GLOBAL__N_Game_SingletonServer.cppjskSfb18NullNametagManager"
    for member, sname in (("addTouchItem(TargetObject*)", "_ZN" + nametag + "12addTouchItemEPN4dice3hfe5world12TargetObjectE"),
                          ("getNametagRenderer", "_ZN" + nametag + "18getNametagRendererEv"),
                          ("getOrderMarkertagRenderer", "_ZN" + nametag + "25getOrderMarkertagRendererEv"),
                          ("testAngleToCrosshair", "_ZNK" + nametag + "20testAngleToCrosshairEPN4dice3hfe5world7IObjectEf")):
        host.reset()
        r = host.call2(sname, [host.m.alloc(8), host.m.alloc(8), 0x3F800000])
        pcase(writer, host, suite, "NullNametagManager." + member, sname, {}, {"eax": r.eax})

    # tool::makeConsoleScript(base, stream): null base or stream -> false; queryInterface(
    # IID_IConsoleSaveable) +0x0C null -> false; else saveable +0x10(stream).
    sym = "_ZN4dice3hfe4tool17makeConsoleScriptEPKNS0_5IBaseEPNS0_2io7IStreamE"
    for name, base, stream, saveable, result in (("null-base", False, True, True, 1), ("null-stream", True, False, True, 1),
                                                  ("not-saveable", True, True, False, 1), ("saves", True, True, True, 1),
                                                  ("save-fails", True, True, True, 0), ("save-high-bits", True, True, True, 0x100)):
        host.reset()
        s = host.fake("saveable", {0x10: result}, args={0x10: 1}) if saveable else 0
        b = host.fake("base", {0x0C: s}, args={0x0C: 1}) if base else 0
        st = host.fake("stream") if stream else 0
        r = host.call2(sym, [b, st])
        pcase(writer, host, suite, "makeConsoleScript/" + name, sym,
             {"base": base, "stream": stream, "saveable": saveable, "save_returns": result},
             {"result": r.eax, "calls": host.calls})


# -- open2.getAsString ---------------------------------------------------------------------------

def run_get_as_string(host, writer):
    """tool::getAsString(memStream): size +0x38 == 0 -> ""; else a string from the buffer +0x3C
    (up to its first zero), made unshared, a zero written at index size, then copied."""
    def pcase(*a, **k):
        k.setdefault("model", 'fake IMemStream; the std::string members are model stubs of the library (copy-on-write rep)')
        case(*a, **k)

    suite = "open2.getAsString"
    sym = "_ZN4dice3hfe4tool11getAsStringEPNS0_2io10IMemStreamE"
    for name, data, size in (("empty", b"\0", 0), ("exact", b"abcdef\0", 6), ("shorter-size", b"abcdef\0", 3),
                             ("size-one", b"abcdef\0", 1), ("embedded-zero", b"ab\0def\0", 1),
                             ("size-at-terminator", b"abc\0zzzz", 3)):
        host.reset()
        buf = host.m.alloc(64, data)
        stream = host.fake("memstream", {0x38: size, 0x3C: buf})
        out = host.m.alloc(4)
        r = host.call2(sym, [out, stream])
        p = host.u32(out)
        length = host.u32(p - 12)
        pcase(writer, host, suite, name, sym, {"buffer": data.hex(), "size": size},
             {"length": length, "bytes": host.m.read(p, length).hex(),
              "stream_calls": [c[1] for c in host.calls], "popped": r.popped,
              "leak_hard_calls": len([e for e in host.log if e[0] == "leak"])})


# -- open2.culler: CollisionTestCuller::cull(this, obj, distance) ---------------------------------

def run_culler(host, writer):
    """this: +0 enabled byte, +4 centre (Vec3), +0x10 radius. obj: +0x150() excludes, +0x14 template
    (+0x10 class id vs CID_GenericProjectileTemplate excludes projectiles when distance <= 0),
    +0x6C position. Distance > 0 (ordered compare) uses distance^2, else max(lod distance^2, +0x10)
    via fcmov (unordered picks +0x10); the result is squared distance > threshold (unordered false)."""
    suite = "open2.culler"
    image = host.image
    sym = next(n for n in image.symbols if "19CollisionTestCuller4cullEPN4dice3hfe5world7IObjectEf" in n)
    cid_proj = host.u32(image.symbol("_ZN4dice3hfe5world29CID_GenericProjectileTemplateE"))
    # the global is a reference: a pointer to the float
    lod_global = next(a for n, a in image.symbols.items()
                      if n.startswith("_ZN") and n.endswith("g_lodCollisionMinLodDistanceE"))
    cases = [
        ("disabled", 0, (0, 0, 0), 5.0, 0, None, (1, 1, 1), 2.0, 10.0),
        ("excluded", 1, (0, 0, 0), 5.0, 1, None, (1, 1, 1), 2.0, 10.0),
        ("dist-positive-near", 1, (0, 0, 0), 5.0, 0, None, (1, 1, 1), 2.0, 3.0),
        ("dist-positive-far", 1, (0, 0, 0), 5.0, 0, None, (10, 0, 0), 2.0, 3.0),
        ("dist-nan", 1, (0, 0, 0), 5.0, 0, 7, (10, 0, 0), 2.0, FNAN),
        ("dist-zero-projectile", 1, (0, 0, 0), 5.0, 0, "proj", (10, 0, 0), 2.0, 0.0),
        ("dist-zero-lod", 1, (0, 0, 0), 50.0, 0, 7, (10, 0, 0), 4.0, 0.0),
        ("dist-zero-radius", 1, (0, 0, 0), 2.0, 0, 7, (10, 0, 0), 30.0, 0.0),
        ("dist-negative", 1, (0, 0, 0), 2.0, 0, None, (1, 0, 0), 2.0, -1.0),
        ("pos-nan", 1, (0, 0, 0), 5.0, 0, None, (FNAN, 0, 0), 2.0, 3.0),
        ("radius-nan", 1, (0, 0, 0), FNAN, 0, 7, (10, 0, 0), 2.0, 0.0),
        ("lod-nan", 1, (0, 0, 0), 5.0, 0, 7, (10, 0, 0), FNAN, 0.0),
        ("equal", 1, (0, 0, 0), 5.0, 0, None, (3, 0, 0), 2.0, 3.0),
        # A nonzero centre: the distance is taken from this+4, not from the origin.
        ("centre-near", 1, (100, 50, -20), 5.0, 0, None, (101, 51, -19), 2.0, 3.0),
        ("centre-far", 1, (100, 50, -20), 5.0, 0, None, (1, 1, 1), 2.0, 3.0),
        ("centre-zero-dist", 1, (100, 50, -20), 9.0, 0, 7, (103, 50, -20), 2.0, 0.0),
        # A projectile with a positive distance: the template test only exists on the other branch.
        ("dist-positive-projectile", 1, (0, 0, 0), 5.0, 0, "proj", (10, 0, 0), 2.0, 3.0),
        # Equality with the non-positive-distance threshold (from the radius, then from lod^2).
        ("threshold-equal-radius", 1, (0, 0, 0), 9.0, 0, 7, (3, 0, 0), 2.0, 0.0),
        ("threshold-equal-lod", 1, (0, 0, 0), 5.0, 0, 7, (3, 0, 0), 3.0, 0.0),
        ("threshold-just-above", 1, (0, 0, 0), 9.0, 0, 7, (3.0001, 0, 0), 2.0, 0.0),
        # x87 width: 3^2 + 1e-4^2 exceeds 9 only while the sum stays extended (binary32: exactly 9).
        ("width-positive", 1, (0, 0, 0), 5.0, 0, None, (3, 1e-4, 0), 2.0, 3.0),
        ("width-threshold", 1, (0, 0, 0), 9.0, 0, 7, (3, 1e-4, 0), 2.0, 0.0),
    ]
    for name, enabled, centre, radius, excluded, cid, pos, lod, dist in cases:
        host.reset()
        this = host.m.alloc(0x20)
        host.m.write(this, bytes([enabled]))
        host.m.write(this + 4, struct.pack("<4f", centre[0], centre[1], centre[2], radius))
        tmpl = host.fake("template", {0x10: cid_proj if cid == "proj" else (cid or 0)}) if cid is not None else 0
        posp = host.m.alloc(12, struct.pack("<3f", *pos))
        obj = host.fake("object", {0x150: excluded, 0x6C: posp})
        host.m.put_u32(obj + 0x14, tmpl)
        lodp = host.m.alloc(4, struct.pack("<f", lod))
        old = host.u32(lod_global)
        host.m.put_u32(lod_global, lodp)
        try:
            r = host.call2(sym, [this, obj, struct.unpack("<I", struct.pack("<f", dist))[0]])
        finally:
            host.m.put_u32(lod_global, old)
        case(writer, host, suite, name, sym,
             {"enabled": enabled, "centre": [fb(v) for v in centre], "radius": fb(radius),
              "excluded": excluded, "template_class": cid, "position": [fb(v) for v in pos],
              "lod_distance": fb(lod), "distance": fb(dist)},
             {"result": r.eax & 0xFF, "calls": host.calls})


# -- open2.constructors ----------------------------------------------------------------------------

def run_constructors(host, writer):
    suite = "open2.constructors"
    for variant in ("C1", "C2"):
        sym = "_ZN4dice3hfe28TriggerableTargetNetworkable6UPDATE%sEv" % variant
        results, written, (before, after, obj) = Patterned(host, 0x30).run(lambda h, o: h.call2(sym, [o]))
        fields = dict(("+0x%02x" % off, "%08x" % u32_at(after, off)) for off in (0, 8, 0xC, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24))
        fields["+0x04"] = after[4]
        case(writer, host, suite, "TriggerableTargetNetworkable.UPDATE/" + variant, sym, {},
             {"fields": fields, "written": ranges(written)})
    sym = "_ZN4dice3hfe5world21CollisionMeshTemplate3LodC1Ev"
    results, written, (before, after, obj) = Patterned(host, 0x100).run(lambda h, o: h.call2(sym, [o]))
    case(writer, host, suite, "CollisionMeshTemplate.Lod", sym, {},
         {"written": ranges(written),
          "fields": dict(("+0x%02x" % off, "%08x" % u32_at(after, off)) for off in
                         (0, 4, 8, 0xC, 0x10, 0x14, 0x6C, 0x70, 0x74, 0x78, 0x7C, 0x80, 0x84, 0x88, 0x90, 0x94, 0x98,
                          0x9C, 0xA0, 0xA4, 0xAC, 0xB0, 0xB4, 0xB8, 0xBC, 0xC0, 0xC4, 0xC8, 0xCC, 0xD0)),
          "byte_0x8c": after[0x8C], "untouched": [r for r in ranges([i for i in range(0x100) if i not in written])]})
    sym = "_ZN17BF2VoipPacketData18FullRoutingDataSetC1EPKc"
    for name, src in (("null", None), ("data", bytes(range(256)) + b"\x11\x22\x33\x44")):
        def call(h, o, src=src):
            p = h.m.alloc(0x110, src) if src else 0
            return h.call2(sym, [o, p])
        results, written, (before, after, obj) = Patterned(host, 0x120).run(call)
        case(writer, host, suite, "FullRoutingDataSet/" + name, sym, {"source": None if src is None else src.hex()},
             {"bytes": after[:0x104].hex(), "written": ranges(written)})


# -- open2.md5 -------------------------------------------------------------------------------------

RFC1321 = [b"", b"a", b"abc", b"message digest", b"abcdefghijklmnopqrstuvwxyz",
           b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789",
           b"12345678901234567890123456789012345678901234567890123456789012345678901234567890"]


def md5_init(host):
    ctx = host.m.alloc(0x58)
    host.m.write(ctx, struct.pack("<4III", 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0, 0))
    return ctx


def run_md5(host, writer):
    suite = "open2.md5"
    upd = "_ZN4dice3hfe9MD5UpdateEPNS0_7MD5_CTXEPKhj"
    fin = "_ZN4dice3hfe8MD5FinalEPhPNS0_7MD5_CTXE"
    inputs = [(t, [len(t)]) for t in RFC1321]
    inputs += [(b"x" * 55, [55]), (b"x" * 56, [56]), (b"x" * 63, [63]), (b"x" * 64, [64]), (b"x" * 65, [65]),
               (b"y" * 200, [1, 62, 1, 64, 72]), (bytes(range(256)) * 2, [100, 0, 412]),
               (b"abc", [1, 1, 1]), (b"message digest", [0, 14, 0])]
    for n, (data, chunks) in enumerate(inputs):
        host.reset()
        ctx = md5_init(host)
        buf = host.m.alloc(len(data) + 1, data)
        pos = 0
        for c in chunks:
            host.call2(upd, [ctx, buf + pos, c])
            pos += c
        digest = host.m.alloc(16)
        host.call2(fin, [digest, ctx])
        after = host.m.read(ctx, 0x58)
        case(writer, host, suite, "digest/%02d" % n, fin,
             {"data": data.hex() if len(data) < 80 or n < 7 else None, "data_len": len(data), "chunks": chunks,
              "data_pattern": None if (len(data) < 80 or n < 7) else data[:8].hex()},
             {"digest": host.m.read(digest, 16).hex(), "ctx_after": after.hex()})
    # Seeded bit counts: the low word wraps and carries into the high word; contexts after every
    # update are recorded (state, count, buffer).
    for n, (low, high, data, chunks) in enumerate(((0xFFFFFFF8, 0, b"ab", [1, 1]),
                                                   (0xFFFFFE00, 7, b"z" * 100, [40, 60]),
                                                   (0x1FFFFFF8, 0xFFFFFFFF, b"q" * 70, [3, 67]),
                                                   (0xFFFFFFF8, 0xFFFFFFFF, b"w" * 9, [9]))):
        host.reset()
        ctx = md5_init(host)
        host.m.write(ctx + 0x10, struct.pack("<II", low, high))
        # the buffer index follows the seeded low count: (low >> 3) & 63 bytes already buffered
        buf = host.m.alloc(len(data) + 1, data)
        steps, pos = [], 0
        for c in chunks:
            host.call2(upd, [ctx, buf + pos, c])
            pos += c
            steps.append(host.m.read(ctx, 0x58).hex())
        digest = host.m.alloc(16)
        host.call2(fin, [digest, ctx])
        case(writer, host, suite, "seeded-count/%d" % n, fin,
             {"count_low": "%08x" % low, "count_high": "%08x" % high, "data": data.hex(), "chunks": chunks},
             {"ctx_after_each_update": steps, "digest": host.m.read(digest, 16).hex(),
              "ctx_after": host.m.read(ctx, 0x58).hex()})
    # Intermediate contexts on a plain run across two block boundaries.
    host.reset()
    ctx = md5_init(host)
    data = bytes(range(200))
    buf = host.m.alloc(len(data), data)
    steps, pos = [], 0
    for c in (10, 54, 1, 63, 64, 8):
        host.call2(upd, [ctx, buf + pos, c])
        pos += c
        steps.append(host.m.read(ctx, 0x58).hex())
    case(writer, host, suite, "intermediate-contexts", upd, {"data": data.hex(), "chunks": [10, 54, 1, 63, 64, 8]},
         {"ctx_after_each_update": steps})
    tr = "_ZN4dice3hfe12MD5TransformEPjPKh"
    for n, (state, block) in enumerate(((("67452301", "efcdab89", "98badcfe", "10325476"), bytes(64)),
                                        (("00000000",) * 4, bytes(range(64))),
                                        (("ffffffff",) * 4, b"\xff" * 64),
                                        (("01234567", "89abcdef", "fedcba98", "76543210"), b"abc" + b"\x80" + bytes(52) + struct.pack("<Q", 24)))):
        host.reset()
        st = host.m.alloc(16, b"".join(struct.pack("<I", int(w, 16)) for w in state))
        blk = host.m.alloc(64, block)
        host.call2(tr, [st, blk])
        case(writer, host, suite, "transform/%d" % n, tr, {"state": list(state), "block": block.hex()},
             {"state": ["%08x" % w for w in struct.unpack("<4I", host.m.read(st, 16))]})
    enc = "_ZN4dice3hfe9MD5EncodeEPhPjj"
    dec = "_ZN4dice3hfe9MD5DecodeEPjPKhj"
    for n, length in enumerate((0, 4, 8, 16, 3, 7)):
        host.reset()
        words = host.m.alloc(16, struct.pack("<4I", 0x04030201, 0x08070605, 0xDEADBEEF, 0x80000001))
        out = host.m.alloc(20, b"\xA5" * 20)
        host.call2(enc, [out, words, length])
        case(writer, host, suite, "encode/%d" % length, enc, {"words": ["04030201", "08070605", "deadbeef", "80000001"], "length": length},
             {"bytes": host.m.read(out, 20).hex()})
        host.reset()
        data = host.m.alloc(20, bytes(range(1, 21)))
        out = host.m.alloc(20, b"\xA5" * 20)
        host.call2(dec, [out, data, length])
        case(writer, host, suite, "decode/%d" % length, dec, {"bytes": bytes(range(1, 21)).hex(), "length": length},
             {"words": host.m.read(out, 20).hex()})


# -- open2.small -----------------------------------------------------------------------------------

def run_small(host, writer):
    suite = "open2.small"
    image = host.image
    q = next(n for n in image.symbols if "15qualityToStringEN4dice3hfe12SoundQualityE" in n)
    for v in (-1, 0, 1, 2, 3, 100):
        host.reset()
        r = host.call2(q, [v & 0xFFFFFFFF])
        case(writer, host, suite, "qualityToString/%d" % v, q, {"quality": v}, {"text": host.cstr(r.eax).decode("latin-1")})
    t = "_ZN4dice3hfe2ai16insert_in_tripleIiEEvRNS1_6tripleIT_S4_S4_EEiRKS4_"
    for idx in (-1, 0, 1, 2, 3):
        host.reset()
        tri = host.m.alloc(12, struct.pack("<3i", 11, 22, 33))
        val = host.m.alloc(4, struct.pack("<i", -5))
        host.call2(t, [tri, idx & 0xFFFFFFFF, val])
        case(writer, host, suite, "insert_in_triple/%d" % idx, t, {"triple": [11, 22, 33], "index": idx, "value": -5},
             {"triple": list(struct.unpack("<3i", host.m.read(tri, 12)))})
    e = next(n for n in image.symbols if "9edgesSizeEii" in n)
    for a, b in ((0, 0), (1, 1), (2, 3), (10, 10), (-1, 5), (65536, 65536), (3, -2)):
        host.reset()
        r = host.call2(e, [a & 0xFFFFFFFF, b & 0xFFFFFFFF])
        case(writer, host, suite, "edgesSize/%d_%d" % (a, b), e, {"a": a, "b": b},
             {"result": struct.unpack("<i", struct.pack("<I", r.eax))[0]})
    s = "_ZN4dice3hfe2io12InputHandler5mouseEiih"
    host.reset()
    case(writer, host, suite, "InputHandler.mouse", s, {}, {"eax": host.call2(s, [host.m.alloc(8), 1, 2, 3]).eax})
    for name in ("_ZN4dice3hfe2io10FileModule4initEv", "_ZN4dice3hfe2io14InputDX8Module4initEv",
                 "_ZN4dice3hfe5world17ScoreSystemModule5closeEv", "_ZN4dice3hfe5world22BFMaterialSystemModule5closeEv",
                 "_ZN4dice3hfe18ModuleNetworkables4initEv"):
        def call(h, o, name=name):
            return h.call2(name, [o]).eax
        values, written, _ = Patterned(host, 0x20).run(call)
        case(writer, host, suite, "module/" + name, name, {}, {"eax": values[-1], "written": ranges(written)})
    # ObjTemplBaseModule::init: registerConsoleObjects(mainConsoleObjects, objTemplBaseList), true.
    sym = "_ZN4dice3hfe5world18ObjTemplBaseModule4initEv"
    host.reset()
    seen = []
    reg = host.m.logging_stub(lambda machine, esp: seen.append([machine.u32(esp + 4), machine.u32(esp + 8)]))
    target = image.symbol("_ZN4dice3hfe14ConsoleObjects22registerConsoleObjectsERSt4listIPNS0_13ConsoleObjectESaIS4_EE") \
        if "_ZN4dice3hfe14ConsoleObjects22registerConsoleObjectsERSt4listIPNS0_13ConsoleObjectESaIS4_EE" in image.symbols \
        else next(v for n, v in image.symbols.items() if "14ConsoleObjects22registerConsoleObjects" in n)
    saved = host.m.read(target, 5)
    main_addr = image.symbol("_ZN4dice3hfe18mainConsoleObjectsE")
    old_main = host.u32(main_addr)
    main = host.m.alloc(0x10)
    host.m.put_u32(main_addr, main)
    host.m.patch_jump(target, reg)
    try:
        r = host.call2(sym, [host.m.alloc(0x20)])
    finally:
        host.m.write(target, saved)
        host.m.uc.ctl_remove_cache(target, target + 5)
        host.m.put_u32(main_addr, old_main)
    lst = next(v for n, v in image.symbols.items() if n.endswith("16objTemplBaseListE"))
    case(writer, host, suite, "module/" + sym, sym, {},
         {"eax": r.eax, "registerConsoleObjects": [["mainConsoleObjects" if a == main else "%08x" % a,
                                                    "objTemplBaseList" if b == lst else "%08x" % b] for a, b in seen]},
         model="registerConsoleObjects is redirected: the record proves forwarding of its two arguments, "
               "not registration")
    b = next(n for n in image.symbols if "13buildFileInfoEPN4dice3hfe2io8FileInfoEPK4stat" in n)
    for name, mode, size in (("file", 0o100644, 1234), ("dir", 0o040755, 4096), ("link", 0o120777, 7),
                             ("dir-bits-only", 0o040000, 0), ("big", 0o100600, 0x7FFFFFFF)):
        def call(h, o, mode=mode, size=size):
            st = h.m.alloc(0x60)
            h.m.put_u32(st + 0x10, mode)            # i386 struct stat: st_mode
            h.m.put_u32(st + 0x2C, size)            # i386 struct stat: st_size
            return h.call2(b, [o, st])
        results, written, (before, after, obj) = Patterned(host, 0x30).run(call)
        case(writer, host, suite, "buildFileInfo/" + name, b, {"st_mode": "%o" % mode, "st_size": size},
             {"isDirectory": after[4], "size": u32_at(after, 8),
              "zeroed": ["%08x" % u32_at(after, off) for off in (0xC, 0x10, 0x14, 0x18, 0x1C, 0x20)],
              "written": ranges(written)})
    sd = next(n for n in image.symbols if "18FullRoutingDataSet7setDataE" in n)
    for name, ptr, kind, f1, f2, f3, word in (("null", False, 0, 0, 0, 0, 0), ("type2", True, 2, 0, 0, 0, 0x1234),
                                              ("flags", True, 1, 1, 1, 5, 0xBEEF), ("type0", True, 0, 0, 1, 0x1F, 0),
                                              ("all", True, 2, 1, 1, 0xFF, 0xFFFF)):
        host.reset()
        dst = host.m.alloc(8, b"\xA5" * 8) if ptr else 0
        src = host.m.alloc(8, bytes([kind, f1, f2, f3]) + struct.pack("<H", word) + b"\0\0")
        host.call2(sd, [host.m.alloc(8), dst, src])
        case(writer, host, suite, "FullRoutingDataSet.setData/" + name, sd,
             {"player": ptr, "type": kind, "flag1": f1, "flag2": f2, "bits": f3, "word": word},
             {"bytes": host.m.read(dst, 8).hex() if ptr else None})
    iu = next(n for n in image.symbols if "6isUintERKSs" in n)
    for text in ("", "0", "123", "12a", "-1", " 1", "/", ":", "9", "99999999999999999999", "1\x00", "\xb9"):
        host.reset()
        r = host.call2(iu, [host.string_object(text)])
        case(writer, host, suite, "isUint/%s" % text.encode("unicode_escape").decode("ascii"), iu, {"text": text},
             {"result": r.eax & 0xFF})


# -- open2.globals: accessors over engine globals, with the globals laid out ----------------------

def run_globals(host, writer):
    def pcase(*a, **k):
        k.setdefault("model", 'engine globals set to fake objects for the call: calls and supplied answers only')
        case(*a, **k)

    suite = "open2.globals"
    image = host.image

    def with_global(name, value, fn):
        addr = image.symbol(name)
        old = host.u32(addr)
        host.m.put_u32(addr, value)
        try:
            return fn()
        finally:
            host.m.put_u32(addr, old)

    cam = next(n for n in image.symbols if "14CAM_acc_activeEv" in n)
    for name, manager, area in (("no-manager", False, 0), ("no-area", True, 0), ("area", True, 1)):
        host.reset()
        m = host.m.alloc(0x40)
        host.m.put_u32(m, host.m.alloc(8) if area else 0)
        r = with_global("_ZN4dice3hfe17CombatAreaManager10m_instanceE", m if manager else 0,
                        lambda: host.call2(cam, []))
        pcase(writer, host, suite, "CAM_acc_active/" + name, cam, {"manager": manager, "active_area": bool(area)},
             {"result": None if r.eax == 0 else ("the active area" if manager and r.eax == host.u32(m) else "%08x" % r.eax)},
             engine_global="CombatAreaManager::m_instance")
    gam = next(n for n in image.symbols if "getActiveAnimationManagerEv" in n)
    ga = next(n for n in image.symbols if "18getActiveAnimationEv" in n)
    for name, manager, anim in (("none", False, False), ("manager-no-animation", True, False), ("animation", True, True)):
        host.reset()
        m = host.m.alloc(0x20)
        a = host.m.alloc(8)
        host.m.put_u32(m + 0x10, a if anim else 0)
        r1 = with_global("_ZN4dice4anim16animationManagerE", m if manager else 0, lambda: host.call2(gam, []))
        r2 = with_global("_ZN4dice4anim16animationManagerE", m if manager else 0, lambda: host.call2(ga, []))
        lab = lambda v: None if v == 0 else ("manager" if v == m else "animation (+0x10)" if v == a else "%08x" % v)
        pcase(writer, host, suite, "activeAnimation/" + name, ga, {"manager": manager, "animation": anim},
             {"getActiveAnimationManager": lab(r1.eax), "getActiveAnimation": lab(r2.eax)},
             engine_global="anim::animationManager")
    gh = "_ZN4dice3hfe5world18getActiveHeightmapEv"
    for name, cluster in (("no-cluster", False), ("cluster", True)):
        host.reset()
        hm = host.fake("heightmap")
        c = host.fake("cluster", {0x40: hm})
        r = with_global("_ZN4dice3hfe5world16heightmapClusterE", c if cluster else 0, lambda: host.call2(gh, []))
        pcase(writer, host, suite, "getActiveHeightmap/" + name, gh, {"cluster": cluster},
             {"result": host.label(r.eax), "calls": host.calls}, engine_global="world::heightmapCluster")
    gcm = next(n for n in image.symbols if "19getActiveControlMapEv" in n)
    host.reset()
    cmap = host.fake("controlMap")
    mgr = host.fake("controlMapManager", {0x34: cmap})
    r = with_global("_ZN4dice3hfe2io17controlMapManagerE", mgr, lambda: host.call2(gcm, []))
    pcase(writer, host, suite, "getActiveControlMap/manager", gcm, {"manager": True},
         {"result": host.label(r.eax), "calls": host.calls}, engine_global="io::controlMapManager")
    gid = next(n for n in image.symbols if n.endswith("fileManagerE14getInputDeviceENS1_16InputDeviceFlagsE"))
    inv = next(n for n in image.symbols if "25inputDevice_setInvertAxisE" in n)
    scl = next(n for n in image.symbols if "24inputDevice_setAxisScaleE" in n)
    for name, manager, device, word in (("no-manager", False, False, 0x101), ("no-device", True, False, 0x101),
                                        ("device", True, True, 0x101), ("device-invert-high-byte", True, True, 0x100)):
        host.reset()
        dev = host.fake("device", {0x3C: 0, 0x44: 0}, args={0x3C: 2, 0x44: 2})
        mgr = host.fake("inputDeviceManager", {0x14: dev if device else 0}, args={0x14: 1})
        g = "_ZN4dice3hfe2io18inputDeviceManagerE"
        r0 = with_global(g, mgr if manager else 0, lambda: host.call2(gid, [4]))
        r1 = with_global(g, mgr if manager else 0, lambda: host.call2(inv, [4, 2, word]))
        r2 = with_global(g, mgr if manager else 0, lambda: host.call2(scl, [4, 2, 0x3FC00000]))
        pcase(writer, host, suite, "inputDevice/" + name, inv, {"manager": manager, "device": device,
             "flags": 4, "axis": 2, "invert_arg_word": "%08x" % word,
             # the image tests and forwards only the low byte: a native bool is (word & 0xFF) != 0
             "invert_native_bool": (word & 0xFF) != 0, "scale": "3fc00000"},
             {"getInputDevice": host.label(r0.eax), "setInvertAxis": r1.eax & 0xFF, "setAxisScale": r2.eax & 0xFF,
              "calls": host.calls}, engine_global="io::inputDeviceManager")
    gsm = next(n for n in image.symbols if "21getServerSquadManagerEv" in n)
    for name, is_server in (("server", 1), ("client", 0), ("value-2", 2), ("value-ff", 0xFF)):
        host.reset()
        flag = host.m.alloc(4, bytes([is_server]))
        keys = []
        settings = host.fake("settings", {0x50: lambda args: keys.append(
            [host.read_string(args[0]), host.m.read(args[1], 1)[0]]) or flag})
        squad = host.m.alloc(8)
        r = with_global("_ZN4dice3hfe8settingsE", settings,
                        lambda: with_global("_ZN4dice3hfe12squadManagerE", squad, lambda: host.call2(gsm, [])))
        extra = {}
        if is_server not in (0, 1):
            # Instruction-level evidence (the image compares the byte with 1); a valid C++ bool
            # object cannot hold this value, so typed native replay must not use the record.
            extra["native_replay"] = "ineligible: setting byte is not a canonical bool (0 or 1)"
        pcase(writer, host, suite, "getServerSquadManager/" + name, gsm, {"setting_byte": is_server},
             {"result": None if r.eax == 0 else ("squadManager" if r.eax == squad else "%08x" % r.eax),
              "setting_queries": keys, "string_frees": len([e for e in host.log if e[0] == "string-free"])},
             engine_global="settings, squadManager", **extra)


# -- open2.consoleHelpers: the two class-3 console helpers with controlled globals ----------------

def run_console_helpers(host, writer):
    """heightmapCluster_create(name): name.substr(0, name.rfind("Editable")); classManager +0x2C(
    "dice.hfe.world." + that, &cid) found -> classManager +0x44(descriptor {class name string,
    &heightmapCluster, IID_IHeightmapCluster, cid, 2}). collisionManager_createTemplate(name):
    collisionManager +0x28(name) found -> template +0x20 = mainConsole +0x88() + "Meshes/"; else
    collisionManager +0x24(name). The managers and the console are fake objects behind the real
    globals; the std::string members are model stubs of the library."""
    suite = "open2.consoleHelpers"
    image = host.image
    model = "globals point to fake objects for the call; the record shows the names and descriptor the " \
            "helper passes and which manager slot it uses, not real creation or loading"
    g_class = image.symbol("_ZN4dice3hfe12classManagerE")
    g_cluster = image.symbol("_ZN4dice3hfe5world16heightmapClusterE")
    iid = host.u32(image.symbol("_ZN4dice3hfe5world21IID_IHeightmapClusterE"))
    sym = "_ZN4dice3hfe5world23heightmapCluster_createERKSs"
    known = {"dice.hfe.world.HeightmapCluster": 0x1234}
    for name in ("HeightmapCluster", "HeightmapClusterEditable", "EditableHeightmapCluster", "NoSuchClass", "",
                 "AEditableBEditable", "Editable", "HeightmapClustereditable"):
        host.reset()
        lookups, creates = [], []

        def lookup(args):
            text = host.read_string(args[0])
            lookups.append(text)
            if text in known:
                host.m.put_u32(args[1], known[text])
                return 1
            return 0

        def create(args):
            d = args[0]
            creates.append({"class_name": host.read_string(d),
                            "target_is_heightmapCluster": host.u32(d + 4) == g_cluster,
                            "iid_is_IHeightmapCluster": host.u32(d + 8) == iid,
                            "class_id": "%08x" % host.u32(d + 12), "mode": host.u32(d + 16)})
            return 0
        manager = host.fake("classManager", {0x2C: lookup, 0x44: create})
        old = host.u32(g_class)
        host.m.put_u32(g_class, manager)
        try:
            host.call2(sym, [host.string_object(name)])
        finally:
            host.m.put_u32(g_class, old)
        case(writer, host, suite, "heightmapCluster_create/" + (name or "empty"), sym,
             {"name": name, "known_classes": sorted(known)},
             {"lookups": lookups, "creates": creates, "calls": host.calls}, model=model)

    g_coll = image.symbol("_ZN4dice3hfe5world16collisionManagerE")
    g_console = image.symbol("_ZN4dice3hfe2io11mainConsoleE")
    sym = "_ZN4dice3hfe5world31collisionManager_createTemplateERKSs"
    for label, name, exists, directory in (("rr_mesh-new", "rr_mesh", False, "levels/rr/"),
                                           ("rr_mesh-existing", "rr_mesh", True, "levels/rr/"),
                                           ("rr_mesh-existing-no-directory", "rr_mesh", True, ""),
                                           ("empty-existing", "", True, "objects/a/")):
        host.reset()
        finds, made = [], []
        tmpl = host.m.alloc(0x40)
        host.m.put_u32(tmpl + 0x20, host.rep_for(b"old/"))

        def find(args):
            finds.append(host.read_string(args[0]))
            return tmpl if exists else 0

        def make(args):
            made.append(host.read_string(args[0]))
            return 0
        coll = host.fake("collisionManager", {0x28: find, 0x24: make})
        console = host.fake("mainConsole", {0x88: host.string_object(directory)})
        old_c, old_k = host.u32(g_coll), host.u32(g_console)
        host.m.put_u32(g_coll, coll)
        host.m.put_u32(g_console, console)
        try:
            host.call2(sym, [host.string_object(name)])
        finally:
            host.m.put_u32(g_coll, old_c)
            host.m.put_u32(g_console, old_k)
        case(writer, host, suite, "collisionManager_createTemplate/" + label, sym,
             {"name": name, "template_exists": exists, "console_directory": directory},
             {"finds": finds, "creates": made, "template_0x20_after": host.read_string(tmpl + 0x20),
              "calls": host.calls}, model=model)


def run(machine, writer):
    _seen_skips.clear()
    host = Host2(machine.image)
    host.reset()
    run_memory(host, writer)
    run_maplist_raw(host, writer)
    run_dtors(host, writer)
    run_cone(host, writer)
    run_tick_manager(host, writer)
    run_lerp(host, writer)
    run_python(host, writer)
    run_objects(host, writer)
    run_get_as_string(host, writer)
    run_culler(host, writer)
    run_constructors(host, writer)
    run_md5(host, writer)
    run_small(host, writer)
    run_globals(host, writer)
    run_console_helpers(host, writer)
    missing = sorted(set(EXPECTED_SKIPS) - _seen_skips)
    if missing:
        raise ExtractionError("expected skips that did not happen: %s" % missing)
