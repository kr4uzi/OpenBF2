"""Server-image suite for the first batch of functions the tree does not have yet ("open1").

Each case runs one retail function of the symbolized Linux server (ELF, addressed by mangled
name) on an object laid out in emulator memory, and records what the function returns and which
bytes of the object it writes. The work list behind it: the generated console classes of eight
console commands and 36 smaller members and helpers (see data/server_open_batch1_classes.csv).
Functions that need engine state (class 3 there) are not emulated; the server scenario covers the
console commands with the real server (scenario_server.py --variant open1).

The suite runs on its own emulator instance, because it redirects a few imports and image
functions to recording stubs:

- std::string (GCC 3.3 copy-on-write string, as the image uses it): the copy constructor shares the
  representation and counts a reference, the const char* constructor builds one, _M_destroy is a
  no-op. Only string contents are recorded, never representations or reference counts.
- operator new / operator delete / the pool allocator: emulator heap, calls recorded.
- __cxa_atexit (function-local static guard): recorded, nothing registered.
- toupper: the C locale mapping (the server never calls setlocale).
- ostream << const char* and << std::endl: text captured per stream object.
- dice::hfe::Debug constructor/destructor: recorded (type, file, line, function, message) instead
  of being formatted and printed. The destructor stub keeps retail's decision (0x083C0580): alias
  types 7/4 fold to 6/3 and always terminate when emitted; an emitted type other than 8 and 1
  terminates (abort, 0x083C0B70); a suppressed message returns. It reads the type's debugOn byte
  from emulator memory (the image default enables every type) and models empty module lists, so
  each case that reaches a Debug is recorded twice: debug-on (image default: terminates) and
  debug-off (debugOn[type] = 0: returns).
- Python C API (PyTuple_New, PyTuple_SetItem, PyInt_FromLong) and the image's to_py(IPlayer*) /
  to_py(IObject*): recorded call boundary with labelled fake objects.
- sprintf (only "%d"), strlen, std::string::append(const char*, size_t): enough to reach the
  debug-mesh helpers' access to the object at address 0, which is recorded as the expected fault.
- PbServerTrapConsole, BundleTemplate::addTemplate: recorded (the callee is outside the function
  under test).

Every other import still stops the case. Only the cases in EXPECTED_SKIPS (they reach the host
libstdc++ stream classes: console argument parsing and value formatting) are recorded as skipped,
on purpose, to document where the emulator stops; any other stop, fault or limit fails the
extraction, and so does an expected skip that no longer happens.
"""

import struct

from common import SPECIAL_FLOATS, fbits, ext_hex, f32_round
from emu import Machine, CW_PC64, CallAborted

STREAM_STOP = "unstubbed call: _ZNSt8ios_baseC2Ev"
EXPECTED_SKIPS = dict(((("open1.console", case_id), STREAM_STOP) for case_id in (
    "combatAreaManager.addVehicleDamage/setArgFromString/1-1",
    "combatAreaManager.addVehicleDamage/setArgFromString/2-0.5",
    "combatAreaManager.addVehicleTimer/setArgFromString/1-1",
    "combatAreaManager.addVehicleTimer/setArgFromString/2-0.5",
    "objectTemplate.animation.loopingFire/getReturnValueAsString/held-1",
    "objectTemplate.animation.loopingFire/setArgFromString/1-1",
    "CollisionCheck.checkStaticCollisionMeshes/setArgFromString/1-1",
    "objectTemplate.accumulate/getReturnValueAsString/held-1",
    "objectTemplate.accumulate/setArgFromString/1-1",
    "objectTemplate.remoteEngineInput/getObjectRangeAsString",
    "objectTemplate.remoteEngineInput/getReturnValueAsString/held-1",
    "objectTemplate.remoteEngineInput/setArgFromString/1-1",
    "renderer.screenMode/getReturnValueAsString/held-1",
    "renderer.screenMode/setArgFromString/1-1",
)))
_seen_skips = set()


class ExtractionError(Exception):
    pass


def skip_or_fail(writer, suite, case_id, error):
    """Record an allowlisted stop as skipped; anything else fails the extraction."""
    if EXPECTED_SKIPS.get((suite, case_id)) != str(error):
        raise ExtractionError("unexpected emulator stop in %s/%s: %s" % (suite, case_id, error))
    _seen_skips.add((suite, case_id))
    writer.skip(suite, case_id, str(error))


DEBUG_ABORT = "abort: Debug type %d emitted"
PATTERNS = (0xA5, 0x5A)      # two fills, so that a byte written with one fill's value still shows
EMPTY_REP = "_ZNSs20_S_empty_rep_storageE@@GLIBCPP_3.2"

# -- the eight console commands: (console name, class, mangled class prefix) ----------------------
NS_GAMELOGIC = "34_GLOBAL__N__ZN4dice3hfe9gameLogicE"
NS_OBJTEMPLBF = "5world54_GLOBAL__N__ZN4dice3hfe5world17addConstantHelperERKSsj"
NS_VEHICLE = "5world68_GLOBAL__N_Game_Objects_Vehicle_ModuleWorldObjTemplVehicle.cppJgxehc"
NS_GAME = "45_GLOBAL__N__ZN4dice3hfe19hudInformationLayerE"
CONSOLE = [
    ("combatAreaManager.addVehicleDamage", "ConsoleClass315", NS_GAMELOGIC),
    ("combatAreaManager.addVehicleTimer", "ConsoleClass316", NS_GAMELOGIC),
    ("objectTemplate.animation.loopingFire", "ConsoleClass520", NS_OBJTEMPLBF),
    ("CollisionCheck.checkStaticCollisionMeshes", "ConsoleClass1332", NS_OBJTEMPLBF),
    ("objectTemplate.accumulate", "ConsoleClass76", NS_VEHICLE),
    ("objectTemplate.remoteEngineInput", "ConsoleClass103", NS_VEHICLE),
    ("renderer.listScreenModes", "ConsoleClass607", NS_GAME),
    ("renderer.screenMode", "ConsoleClass608", NS_GAME),
]
CONSOLE_OBJECT = 0xB0        # the generated classes use fields up to +0xAC
METHODS = {                  # method -> (const?, mangled suffix)
    "D0": (False, "D0Ev"), "D1": (False, "D1Ev"),
    "getReturnValueAsString": (True, "22getReturnValueAsStringEv"),
    "isObjectActive": (True, "14isObjectActiveEv"),
    "objectHasRange": (True, "14objectHasRangeEv"),
    "getObjectRange": (True, "14getObjectRangeEv"),
    "getObjectRangeAsString": (True, "22getObjectRangeAsStringEv"),
    "checkObjectRange": (False, "16checkObjectRangeEb"),
    "setArgFromString": (False, "16setArgFromStringEiRKSs"),
    "executeObjectMethod": (False, "19executeObjectMethodEv"),
}


def console_symbol(cls, ns, method):
    const, suffix = METHODS[method]
    head = "_ZNK4dice3hfe" if const else "_ZN4dice3hfe"
    name = "%d%s" % (len(cls), cls)
    return head + ns + name + suffix


class Host(object):
    """The suite's emulator with the recording stubs described in the module docstring."""

    def __init__(self, image):
        self.m = Machine(image)
        self.image = image
        self.empty_rep = image.symbol(EMPTY_REP)
        self.log = []
        self.streams = {}
        self.debug = {}
        self.debug_on = self.m.u32(image.symbol("_ZN4dice3hfe7debugOnE"))
        self.debug_default = self.m.read(self.debug_on, 9)
        self.pyobjects = {}
        self._bind_imports()

    # -- memory helpers ------------------------------------------------------------------------
    def reset(self):
        self.m.reset_heap()
        self.log = []
        self.streams = {}
        self.debug = {}
        self.pyobjects = {}
        self.m.write(self.debug_on, self.debug_default)

    def set_debug(self, debug_type, on):
        self.m.write(self.debug_on + debug_type, bytes([1 if on else 0]))

    def u32(self, addr):
        return self.m.u32(addr)

    def cstr(self, addr, limit=4096):
        data = self.m.read(addr, limit)
        return data[:data.index(b"\0")] if b"\0" in data else data

    def string_object(self, text):
        """A std::string object (one pointer) holding text, in emulator memory."""
        obj = self.m.alloc(4)
        self.m.put_u32(obj, self.rep_for(text.encode("latin-1") if isinstance(text, str) else text))
        return obj

    def rep_for(self, data):
        if not data:
            self.m.put_u32(self.empty_rep + 8, self.u32(self.empty_rep + 8) + 1)
            return self.empty_rep + 12
        rep = self.m.alloc(12 + len(data) + 1)
        self.m.write(rep, struct.pack("<IIi", len(data), len(data), 0) + data + b"\0")
        return rep + 12

    def read_string(self, obj):
        p = self.u32(obj)
        length = self.u32(p - 12)
        if length > 1 << 20:
            raise CallAborted("implausible string length")
        return self.m.read(p, length).decode("latin-1")

    # -- stubs ---------------------------------------------------------------------------------
    def _slot(self, name):
        for slot, label in self.image.import_slots.items():
            if label == name:
                return slot
        raise KeyError(name)

    def _bind(self, name, handler):
        self.m.put_u32(self._slot(name), self.m.logging_stub(handler))

    def plt_name(self, addr):
        """The import a PLT entry (jmp [slot]) jumps through."""
        code = self.m.read(addr, 6)
        if code[:2] != b"\xff\x25":
            return None
        return self.image.import_slots.get(struct.unpack("<I", code[2:])[0])

    def _bind_imports(self):
        m = self.m

        def arg(esp, n):
            return m.u32(esp + 4 + 4 * n)

        def string_copy(machine, esp):
            dst, src = arg(esp, 0), arg(esp, 1)
            p = m.u32(src)
            refs = struct.unpack("<i", m.read(p - 4, 4))[0]
            if refs < 0:                            # a leaked representation is cloned
                length = m.u32(p - 12)
                p = self.rep_for(m.read(p, length))
            else:
                m.write(p - 4, struct.pack("<i", refs + 1))
            m.put_u32(dst, p)
            self.log.append(("string-copy",))

        def string_from_cstr(machine, esp):
            dst, src = arg(esp, 0), arg(esp, 1)
            m.put_u32(dst, self.rep_for(self.cstr(src)))

        def rep_destroy(machine, esp):
            self.log.append(("string-free",))

        def op_delete(machine, esp):
            self.log.append(("delete", arg(esp, 0)))

        def op_new(machine, esp):
            size = arg(esp, 0)
            self.log.append(("new", size))
            return m.alloc(size)

        def pool_allocate(machine, esp):
            size = arg(esp, 0)
            self.log.append(("allocate", size))
            return m.alloc(size)

        def cxa_atexit(machine, esp):
            self.log.append(("atexit", arg(esp, 0), arg(esp, 1)))
            return 0

        def toupper(machine, esp):
            c = struct.unpack("<i", m.read(esp + 4, 4))[0]
            return c - 32 if 0x61 <= c <= 0x7A else c

        def ostream_cstr(machine, esp):
            stream, text = arg(esp, 0), arg(esp, 1)
            self.streams[stream] = self.streams.get(stream, "") + \
                self.cstr(text).decode("latin-1")
            return stream

        def ostream_manip(machine, esp):
            stream, fn = arg(esp, 0), arg(esp, 1)
            name = self.plt_name(fn)
            if name != "_ZSt4endlIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_":
                machine.abort_reason = "unexpected stream manipulator %s" % name
                machine.uc.emu_stop()
                return stream
            self.streams[stream] = self.streams.get(stream, "") + "\n"
            self.log.append(("flush", stream))
            return stream

        self._bind("_ZNSsC1ERKSs", string_copy)
        self._bind("_ZNSsC1EPKcRKSaIcE", string_from_cstr)
        self._bind("_ZNSs4_Rep10_M_destroyERKSaIcE", rep_destroy)
        self._bind("_ZdlPv", op_delete)
        self._bind("_Znwj", op_new)
        self._bind("_ZNSt24__default_alloc_templateILb1ELi0EE8allocateEj", pool_allocate)
        self._bind("__cxa_atexit", cxa_atexit)
        self._bind("toupper", toupper)
        self._bind("_ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKc", ostream_cstr)
        self._bind("_ZNSolsEPFRSoS_E", ostream_manip)

        def py_object(kind, detail):
            obj = m.alloc(0x20)
            m.put_u32(obj, 1)                       # ob_refcnt
            m.put_u32(obj + 4, self.py_type)        # ob_type
            label = "%s#%d" % (kind, len(self.pyobjects) + 1)
            self.pyobjects[obj] = label
            self.log.append(("py", kind, detail, label))
            return obj

        def py_tuple_new(machine, esp):
            return py_object("tuple", struct.unpack("<i", m.read(esp + 4, 4))[0])

        def py_int(machine, esp):
            return py_object("int", struct.unpack("<i", m.read(esp + 4, 4))[0])

        def py_set_item(machine, esp):
            tup, index, item = arg(esp, 0), arg(esp, 1), arg(esp, 2)
            self.log.append(("py", "SetItem", self.pyobjects.get(tup, "%08x" % tup),
                             [struct.unpack("<i", struct.pack("<I", index))[0],
                              self.pyobjects.get(item, "%08x" % item)]))
            return 0

        def py_dealloc(machine, esp):
            obj = arg(esp, 0)
            self.log.append(("py", "dealloc", self.pyobjects.get(obj, "%08x" % obj), None))

        self.py_type = m.alloc(0x40)
        m.put_u32(self.py_type + 0x18, m.logging_stub(py_dealloc))
        self.py_object = py_object
        self._bind("PyTuple_New", py_tuple_new)
        self._bind("PyInt_FromLong", py_int)
        self._bind("PyTuple_SetItem", py_set_item)

        def c_sprintf(machine, esp):
            dst, fmt = arg(esp, 0), arg(esp, 1)
            if self.cstr(fmt) != b"%d":
                machine.abort_reason = "sprintf stub: unsupported format"
                machine.uc.emu_stop()
                return 0
            text = b"%d" % struct.unpack("<i", m.read(esp + 12, 4))[0]
            m.write(dst, text + b"\0")
            return len(text)

        def c_strlen(machine, esp):
            return len(self.cstr(arg(esp, 0)))

        def string_append(machine, esp):
            this, src, count = arg(esp, 0), arg(esp, 1), arg(esp, 2)
            p = m.u32(this)
            data = m.read(p, m.u32(p - 12)) + m.read(src, count)
            m.put_u32(this, self.rep_for(data))
            return this

        self._bind("sprintf", c_sprintf)
        self._bind("strlen", c_strlen)
        self._bind("_ZNSs6appendEPKcj", string_append)

        def debug_ctor(machine, esp):
            this = arg(esp, 0)
            self.debug[this] = {"type": arg(esp, 1), "file": self.read_string(arg(esp, 2)),
                                "line": arg(esp, 3), "function": self.read_string(arg(esp, 4))}

        def debug_dtor(machine, esp):
            this = arg(esp, 0)
            record = self.debug.pop(this, {"type": None})
            record["message"] = self.streams.pop(this + 0x10, "")
            kind = record["type"]
            forced = kind in (7, 4)
            kind = {7: 6, 4: 3}.get(kind, kind)
            emitted = m.read(self.debug_on + kind, 1) != b"\0"     # module lists: empty
            record["emitted"] = emitted
            self.log.append(("debug", record))
            if emitted and (forced or kind not in (8, 1)):
                machine.abort_reason = DEBUG_ABORT % kind
                machine.uc.emu_stop()

        def pb_trap(machine, esp):
            text, length = arg(esp, 0), arg(esp, 1)
            data = m.read(text, max(0, min(length, 256)))
            self.log.append(("PbServerTrapConsole", data.split(b"\0")[0].decode("latin-1"),
                             length))

        def bundle_add(machine, esp):
            self.log.append(("BundleTemplate::addTemplate", arg(esp, 0), arg(esp, 1)))

        image = self.image
        m.patch_jump(image.symbol("_ZN4dice3hfe5DebugC1ENS0_9DebugTypeERKSsiS4_"),
                     m.logging_stub(debug_ctor))
        m.patch_jump(image.symbol("_ZN4dice3hfe5DebugD1Ev"), m.logging_stub(debug_dtor))
        m.patch_jump(image.symbol("PbServerTrapConsole"), m.logging_stub(pb_trap))
        m.patch_jump(image.symbol("_ZN4dice3hfe5world14BundleTemplate11addTemplateERKSs"),
                     m.logging_stub(bundle_add))

        def to_py_player(machine, esp):
            return self.py_object("player", self.label(arg(esp, 0)))

        def to_py_object(machine, esp):
            return self.py_object("object", self.label(arg(esp, 0)))

        self.labels = {}
        m.patch_jump(image.symbol("_ZN4dice3hfe6python5to_pyEPNS0_5world7IPlayerE"),
                     m.logging_stub(to_py_player))
        m.patch_jump(image.symbol("_ZN4dice3hfe6python5to_pyEPNS0_5world7IObjectE"),
                     m.logging_stub(to_py_object))

    # -- calls ---------------------------------------------------------------------------------
    def call(self, name_or_addr, args=()):
        target = name_or_addr if isinstance(name_or_addr, int) else self.image.symbol(name_or_addr)
        return self.m.call(target, list(args), cw=CW_PC64)

    def label(self, ptr):
        return None if ptr == 0 else self.labels.get(ptr, "%08x" % ptr)

    def debug_records(self):
        return [entry[1] for entry in self.log if entry[0] == "debug"]

    def vtable_name(self, value):
        """'<vtable symbol>+<offset>' for a vptr value, or the hex value."""
        best = None
        for name, addr in self.image.symbols.items():
            if name.startswith("_ZTV") and addr <= value < addr + 0x400:
                if best is None or addr > best[1]:
                    best = (name, addr)
        return "%s+%d" % (best[0], value - best[1]) if best else "%08x" % value


class Patterned(object):
    """An object filled with each of PATTERNS in turn: runs fn(host, obj) once per fill and reports
    the bytes the function wrote (bytes that differ from the fill in either run)."""

    def __init__(self, host, size):
        self.host, self.size = host, size

    def run(self, fn, prepare=None):
        results, finals = [], []
        for fill in PATTERNS:
            self.host.reset()
            obj = self.host.m.alloc(self.size, bytes([fill]) * self.size)
            if prepare:
                prepare(self.host, obj)
            before = self.host.m.read(obj, self.size)
            results.append(fn(self.host, obj))
            finals.append((before, self.host.m.read(obj, self.size), obj))
        written = [i for i in range(self.size)
                   if any(b[i] != a[i] for a, b, _ in finals)]
        return results, written, finals[-1]


def ranges(offsets):
    """[0,1,2,3,8] -> ['+0x00..+0x03', '+0x08']"""
    out, start, prev = [], None, None
    for off in offsets + [None]:
        if start is not None and (off is None or off != prev + 1):
            out.append("+0x%02x" % start if start == prev else "+0x%02x..+0x%02x" % (start, prev))
            start = None
        if off is not None and start is None:
            start = off
        prev = off
    return out


def u32_at(data, off):
    return struct.unpack_from("<I", data, off)[0]


def i32_at(data, off):
    return struct.unpack_from("<i", data, off)[0]


def fbits_at(data, off):
    return "%08x" % u32_at(data, off)


# -- console classes --------------------------------------------------------------------------

def run_console(host, writer):
    suite = "open1.console"
    for command, cls, ns in CONSOLE:
        def sym(method):
            return console_symbol(cls, ns, method)
        base = {"command": command, "class": cls}

        # Destructors: the complete one only resets the vptr; the deleting one also frees.
        for method in ("D1", "D0"):
            def call(h, obj, method=method):
                h.call(sym(method), [obj])
                return list(h.log)
            try:
                logs, written, (before, after, obj) = Patterned(host, CONSOLE_OBJECT).run(call)
            except CallAborted as error:
                skip_or_fail(writer, suite, "%s/%s" % (command, method), error)
                continue
            deletes = ["this" if e[1] == obj else "%08x" % e[1]
                       for e in logs[-1] if e[0] == "delete"]
            writer.case(suite, "%s/%s" % (command, method), dict(base, method=method),
                        {"written": ranges(written), "vptr": host.vtable_name(u32_at(after, 0)),
                         "deletes": deletes},
                        image="bf2", addr="0x%08x" % host.image.symbol(sym(method)), pc=64,
                        layout_only=True)

        # objectHasRange / isObjectActive where they take no engine state.
        actives = {"ConsoleClass1332", "ConsoleClass607", "ConsoleClass608"}
        for method in ["objectHasRange"] + (["isObjectActive"] if cls in actives else []):
            def call(h, obj, method=method):
                return h.call(sym(method), [obj]).eax & 0xFF
            values, written, _ = Patterned(host, CONSOLE_OBJECT).run(call)
            writer.case(suite, "%s/%s" % (command, method), dict(base, method=method),
                        {"result": bool(values[-1]), "written": ranges(written)},
                        image="bf2", addr="0x%08x" % host.image.symbol(sym(method)), pc=64)

        # CombatAreaManager's classes: active exactly when the manager instance exists.
        if cls in ("ConsoleClass315", "ConsoleClass316"):
            instance = host.image.symbol("_ZN4dice3hfe17CombatAreaManager10m_instanceE")
            for state, value in (("null", 0), ("set", 0x10000000)):
                def call(h, obj, value=value):
                    old = h.u32(instance)
                    h.m.put_u32(instance, value)
                    try:
                        return h.call(sym("isObjectActive"), [obj]).eax & 0xFF
                    finally:
                        h.m.put_u32(instance, old)
                values, written, _ = Patterned(host, CONSOLE_OBJECT).run(call)
                writer.case(suite, "%s/isObjectActive/manager-%s" % (command, state),
                            dict(base, method="isObjectActive", manager=state),
                            {"result": bool(values[-1]), "written": ranges(written)},
                            image="bf2", addr="0x%08x" % host.image.symbol(sym("isObjectActive")),
                            pc=64, engine_global="CombatAreaManager::m_instance")

        # getObjectRange: a pair of pointers to the range bounds (null when there is no range).
        def call(h, obj):
            out = h.m.alloc(8, b"\xEE" * 8)
            r = h.call(sym("getObjectRange"), [out, obj])
            first, second = h.u32(out), h.u32(out + 4)
            res = {"popped": r.popped}
            for key, ptr in (("min", first), ("max", second)):
                if ptr == 0:
                    res[key] = None
                elif obj <= ptr < obj + CONSOLE_OBJECT:
                    res[key] = {"value": struct.unpack("<i", h.m.read(ptr, 4))[0],
                                "field": "+0x%02x" % (ptr - obj)}
                else:
                    res[key] = {"value": struct.unpack("<i", h.m.read(ptr, 4))[0]}
            return res
        values, written, _ = Patterned(host, CONSOLE_OBJECT).run(call)
        out = dict(values[-1], written=ranges(written))
        writer.case(suite, "%s/getObjectRange" % command, dict(base, method="getObjectRange"),
                    out, image="bf2", addr="0x%08x" % host.image.symbol(sym("getObjectRange")),
                    pc=64)

        # getObjectRangeAsString: (min, max) as strings.
        def call(h, obj):
            out = h.m.alloc(8)
            h.call(sym("getObjectRangeAsString"), [out, obj])
            return [h.read_string(out), h.read_string(out + 4)]
        try:
            values, written, _ = Patterned(host, CONSOLE_OBJECT).run(call)
            writer.case(suite, "%s/getObjectRangeAsString" % command,
                        dict(base, method="getObjectRangeAsString"),
                        {"strings": values[-1], "written": ranges(written)}, image="bf2",
                        addr="0x%08x" % host.image.symbol(sym("getObjectRangeAsString")), pc=64)
        except CallAborted as error:
            skip_or_fail(writer, suite, "%s/getObjectRangeAsString" % command, error)

        # getReturnValueAsString: empty while no value is held (+0xA0 clear); the held-value
        # branch formats through the host libstdc++ and stops at its first stream import.
        for held in (0, 1):
            def prepare(h, obj, held=held):
                h.m.write(obj + 0xA0, bytes([held, 0, 1, 0]))
                h.m.write(obj + 0xA4, struct.pack("<i", 7))
            def call(h, obj):
                out = h.m.alloc(4)
                h.call(sym("getReturnValueAsString"), [out, obj])
                return h.read_string(out)
            case_id = "%s/getReturnValueAsString/held-%d" % (command, held)
            try:
                values, written, _ = Patterned(host, CONSOLE_OBJECT).run(call, prepare)
            except CallAborted as error:
                skip_or_fail(writer, suite, case_id, error)
                continue
            writer.case(suite, case_id, dict(base, method="getReturnValueAsString",
                                             held=held, held_value=7, held_bool=1),
                        {"string": values[-1], "written": ranges(written)}, image="bf2",
                        addr="0x%08x" % host.image.symbol(sym("getReturnValueAsString")), pc=64)

        # checkObjectRange(bool clamp). Only remoteEngineInput has a range (0..64); it clamps the
        # converted argument (through the pointer at +0x24) when +0x20 (argument count) > 0.
        if cls == "ConsoleClass103":
            inputs = [(argc, value, clamp) for argc in (-1, 0, 1, 2)
                      for value in (-2147483648, -1, 0, 1, 63, 64, 65, 2147483647)
                      for clamp in (0, 1)]
        else:
            inputs = [(1, 5, 0), (1, 5, 1)]
        for argc, value, clamp in inputs:
            def prepare(h, obj, argc=argc, value=value):
                slot = h.m.alloc(4, struct.pack("<i", value))
                h.m.put_u32(obj + 0x20, argc)
                h.m.put_u32(obj + 0x24, slot)
                h.slot = slot
            def call(h, obj, clamp=clamp):
                r = h.call(sym("checkObjectRange"), [obj, clamp])
                return (r.eax & 0xFF, struct.unpack("<i", h.m.read(h.slot, 4))[0])
            values, written, _ = Patterned(host, CONSOLE_OBJECT).run(call, prepare)
            writer.case(suite, "%s/checkObjectRange/argc%d-%d-clamp%d" % (command, argc, value,
                                                                          clamp),
                        dict(base, method="checkObjectRange", argc=argc, arg=value, clamp=clamp),
                        {"result": values[-1][0], "arg_after": values[-1][1],
                         "written": ranges(written)},
                        image="bf2", addr="0x%08x" % host.image.symbol(sym("checkObjectRange")),
                        pc=64)

        # setArgFromString: listScreenModes takes no argument (empty body); the others parse with
        # std::istringstream and stop at its first import.
        for index, text in ((1, "1"), (2, "0.5"), (3, "1")):
            def call(h, obj, index=index, text=text):
                h.call(sym("setArgFromString"), [obj, index, h.string_object(text)])
                return None
            case_id = "%s/setArgFromString/%d-%s" % (command, index, text)
            try:
                values, written, _ = Patterned(host, CONSOLE_OBJECT).run(call)
            except CallAborted as error:
                skip_or_fail(writer, suite, case_id, error)
                continue
            writer.case(suite, case_id, dict(base, method="setArgFromString", index=index,
                                             text=text),
                        {"written": ranges(written)}, image="bf2",
                        addr="0x%08x" % host.image.symbol(sym("setArgFromString")), pc=64)


# -- AI template constructors -----------------------------------------------------------------

AI_FLOATS = [(0.0, 0.0, 0.0), (1.5, -2.25, 100.0), (1e-45, 3.4028235e38, -0.0),
             (0.75, 30.0, 0.1), (-1.0, 1e30, 1.1754944e-38)]
AI_INTS = [0, 7, -1, 2147483647, -2147483648]


def _ai_case(host, writer, suite, case_id, symbol, size, args_fn, inputs, decode):
    try:
        results, written, (before, after, obj) = Patterned(host, size).run(
            lambda h, o: h.call(symbol, args_fn(h, o)))
    except CallAborted as error:
        skip_or_fail(writer, suite, case_id, error)
        return
    out = {"popped": results[-1].popped, "written": ranges(written)}
    out.update(decode(host, after, obj))
    writer.case(suite, case_id, inputs, out, image="bf2",
                addr="0x%08x" % host.image.symbol(symbol), pc=64)


def run_ai_templates(host, writer):
    suite = "open1.aiTemplate"
    for variant in ("C1", "C2"):
        # AITemplate(int, float, float, float, bool, const std::string&): no vptr.
        sym = "_ZN4dice3hfe2ai10AITemplate%sEifffbRKSs" % variant
        names = ["", "rr_template", "a", "x" * 40]
        for n, (i, fl, flag, name) in enumerate(zip(AI_INTS, AI_FLOATS, (0, 1, 1, 0, 1),
                                                     names + ["r\0r"])):
            f = [f32_round(v) for v in fl]

            def args(h, o, i=i, f=f, flag=flag, name=name):
                return [o, i] + [struct.unpack("<I", struct.pack("<f", v))[0] for v in f] + \
                    [flag, h.string_object(name)]

            def decode(h, data, obj):
                return {"fields": {"+0x00": u32_at(data, 0), "+0x04": u32_at(data, 4),
                                   "+0x08": i32_at(data, 8), "+0x0c": fbits_at(data, 0x0C),
                                   "+0x10": fbits_at(data, 0x10), "+0x14": fbits_at(data, 0x14),
                                   "+0x18": data[0x18], "+0x19": data[0x19], "+0x1a": data[0x1A],
                                   "+0x1c": h.read_string(obj + 0x1C)}}
            _ai_case(host, writer, suite, "AITemplate/%s/%d" % (variant, n), sym, 0x40, args,
                     {"ctor": "AITemplate(int, float, float, float, bool, const std::string&)",
                      "variant": variant, "args": [i] + [fbits(v) for v in f] + [bool(flag), name]},
                     decode)

        # AITemplateMobile(int, float, float, float).
        sym = "_ZN4dice3hfe2ai16AITemplateMobile%sEifff" % variant
        for n, (i, fl) in enumerate(zip(AI_INTS, AI_FLOATS)):
            f = [f32_round(v) for v in fl]

            def args(h, o, i=i, f=f):
                return [o, i] + [struct.unpack("<I", struct.pack("<f", v))[0] for v in f]

            def decode(h, data, obj):
                fields = {"+0x04": i32_at(data, 4)}
                for off in (0x08, 0x0C, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x28, 0x2C):
                    fields["+0x%02x" % off] = fbits_at(data, off)
                fields["+0x30"] = data[0x30]
                return {"vptr": h.vtable_name(u32_at(data, 0)), "fields": fields}
            _ai_case(host, writer, suite, "AITemplateMobile/%s/%d" % (variant, n), sym, 0x40,
                     args, {"ctor": "AITemplateMobile(int, float, float, float)",
                            "variant": variant, "args": [i] + [fbits(v) for v in f]}, decode)

        # AITemplatePhysical(float, float, float, float, int).
        sym = "_ZN4dice3hfe2ai18AITemplatePhysical%sEffffi" % variant
        for n, (i, fl) in enumerate(zip(AI_INTS, AI_FLOATS)):
            f = [f32_round(v) for v in fl] + [f32_round(SPECIAL_FLOATS[n + 6])]

            def args(h, o, i=i, f=f):
                return [o] + [struct.unpack("<I", struct.pack("<f", v))[0] for v in f] + [i]

            def decode(h, data, obj):
                fields = {}
                for off in (0x04, 0x08, 0x0C, 0x10, 0x14):
                    fields["+0x%02x" % off] = fbits_at(data, off)
                fields["+0x18"] = i32_at(data, 0x18)
                fields["+0x1c"] = data[0x1C]
                fields["+0x1d"] = data[0x1D]
                return {"vptr": h.vtable_name(u32_at(data, 0)), "fields": fields}
            _ai_case(host, writer, suite, "AITemplatePhysical/%s/%d" % (variant, n), sym, 0x40,
                     args, {"ctor": "AITemplatePhysical(float, float, float, float, int)",
                            "variant": variant, "args": [fbits(v) for v in f] + [i]}, decode)

        # AITemplateUnit(int, int*, int*, int): the two pointers are stored, not dereferenced.
        sym = "_ZN4dice3hfe2ai14AITemplateUnit%sEiPiS3_i" % variant
        for n, (i, j) in enumerate(zip(AI_INTS, reversed(AI_INTS))):
            for nulls in ("", "-null", "-null1", "-null2"):
                null1 = nulls in ("-null", "-null1")
                null2 = nulls in ("-null", "-null2")

                def args(h, o, i=i, j=j, null1=null1, null2=null2):
                    h.p1 = 0 if null1 else h.m.alloc(4, struct.pack("<i", 11))
                    h.p2 = 0 if null2 else h.m.alloc(4, struct.pack("<i", 22))
                    return [o, i, h.p1, h.p2, j]

                def decode(h, data, obj):
                    def ptr(value, mine):
                        return None if value == 0 else ("argument" if value == mine else
                                                        "%08x" % value)
                    fields = {"+0x04": i32_at(data, 4), "+0x08": ptr(u32_at(data, 8), h.p1),
                              "+0x0c": ptr(u32_at(data, 0x0C), h.p2), "+0x10": i32_at(data, 0x10),
                              "+0x18": fbits_at(data, 0x18), "+0x1c": fbits_at(data, 0x1C),
                              "+0x20": i32_at(data, 0x20)}
                    for off in (0x14, 0x15, 0x16, 0x17):
                        fields["+0x%02x" % off] = data[off]
                    return {"vptr": h.vtable_name(u32_at(data, 0)), "fields": fields}
                _ai_case(host, writer, suite, "AITemplateUnit/%s/%d%s" % (variant, n, nulls),
                         sym, 0x40, args,
                         {"ctor": "AITemplateUnit(int, int*, int*, int)", "variant": variant,
                          "args": [i, None if null1 else "pointer", None if null2 else "pointer",
                                   j]},
                         decode)


# -- TicketHistory::Ticket copy constructor ---------------------------------------------------

def run_ticket(host, writer):
    suite = "open1.ticketCopy"
    sym = "_ZN4dice3hfe13TicketHistory6TicketC1ERKS2_"
    sources = [
        ("empty", ["", "", 0, 0, 0, "", 0, "", 0]),
        ("typical", ["strike_at_karkand", "gpm_cq", 16, 2, 1, "rr_team_a", 250, "rr_team_b", -3]),
        ("extremes", ["x" * 100, "y", -2147483648, 2147483647, -1, "", 2147483647, "z", 0]),
        ("embedded-nul", ["a\0b", "\0", 1, 2, 3, "x\0", 4, "\0y", 5]),
    ]
    for name, values in sources:
        def run(h, dst, values=values):
            src = h.m.alloc(0x24)
            for off, value in zip((0, 4, 8, 0xC, 0x10, 0x14, 0x18, 0x1C, 0x20), values):
                if isinstance(value, str):
                    h.m.put_u32(src + off, h.rep_for(value.encode("latin-1")))
                else:
                    h.m.write(src + off, struct.pack("<i", value))
            return h.call(sym, [dst, src])
        try:
            results, written, (before, after, obj) = Patterned(host, 0x30).run(run)
        except CallAborted as error:
            skip_or_fail(writer, suite, name, error)
            continue
        out = {"string0": host.read_string(obj), "string4": host.read_string(obj + 4),
               "dword8": i32_at(after, 8), "dwordC": i32_at(after, 0xC),
               "dword10": i32_at(after, 0x10),
               "pairs": [[host.read_string(obj + 0x14), i32_at(after, 0x18)],
                         [host.read_string(obj + 0x1C), i32_at(after, 0x20)]],
               "written": ranges(written)}
        writer.case(suite, name, {"source": values}, out, image="bf2",
                    addr="0x%08x" % host.image.symbol(sym), pc=64)


# -- IProjectileObject base implementations -----------------------------------------------------

def run_projectile(host, writer):
    suite = "open1.projectile"
    base = "_ZN%s4dice3hfe5world17IProjectileObject"
    cases = [
        ("getDecalSizeModifier", base % "K" + "20getDecalSizeModifierEv", "st0", []),
        ("getPlayedImpactEffectAtTick", base % "K" + "27getPlayedImpactEffectAtTickEv", "eax", []),
        ("setPlayedImpactEffectAtTick/0", base % "" + "27setPlayedImpactEffectAtTickEj", None, [0]),
        ("setPlayedImpactEffectAtTick/12345", base % "" + "27setPlayedImpactEffectAtTickEj",
         None, [12345]),
        ("getLauncherWeapon", base % "K" + "17getLauncherWeaponEv", "eax", []),
        ("setLauncherWeapon", base % "" + "17setLauncherWeaponEPNS1_7IObjectE", None, ["object"]),
        ("setAssociatedTracer", base % "" + "19setAssociatedTracerEPS2_", None, ["object"]),
        ("getMaxTargetDistance", base % "K" + "20getMaxTargetDistanceEv", "st0", []),
        ("getMaxTargetAngle", base % "K" + "17getMaxTargetAngleEv", "st0", []),
    ]
    for name, sym, ret, extra in cases:
        # First with the image's Debug state; a case that reaches an emitted Debug terminates
        # there, and is then also recorded with that Debug type switched off.
        for mode in ("default", "debug-off"):
            def run(h, obj, sym=sym, extra=extra, mode=mode):
                if mode == "debug-off":
                    h.set_debug(6, False)
                args = [obj] + [h.m.alloc(0x40) if a == "object" else a for a in extra]
                try:
                    r = h.call(sym, args)
                except CallAborted as error:
                    if str(error) != DEBUG_ABORT % 6:
                        raise
                    return None, h.debug_records()
                return r, h.debug_records()
            try:
                results, written, _ = Patterned(host, 0x40).run(run)
            except CallAborted as error:
                skip_or_fail(writer, suite, name, error)
                break
            r, debug = results[-1]
            reached = bool(debug)
            if mode == "debug-off" and not reached:
                break
            case_id = name if not reached else "%s/%s" % (
                name, "debug-on" if mode == "default" else "debug-off")
            out = {"written": ranges(written), "debug": debug}
            if r is None:
                out["terminates"] = "abort"
            else:
                out["fpu_depth"] = r.fpu_depth
                if ret == "eax":
                    out["eax"] = r.eax
                elif ret == "st0":
                    out["st0"] = ext_hex(r.st0)
                    out["float"] = fbits(_ext_to_float(r.st0)) if r.st0 else None
            inputs = {"args": extra}
            if reached:
                inputs["debugOn6"] = mode == "default"
            writer.case(suite, case_id, inputs, out, image="bf2",
                        addr="0x%08x" % host.image.symbol(sym), pc=64)
            if not reached:
                break


def _ext_to_float(st0):
    mantissa, exp_sign = struct.unpack("<QH", st0)
    sign = -1.0 if exp_sign & 0x8000 else 1.0
    exponent = exp_sign & 0x7FFF
    if exponent == 0 and mantissa == 0:
        return sign * 0.0
    return sign * mantissa / float(1 << 63) * 2.0 ** (exponent - 16383)


# -- the console's PunkBuster pre-dispatch hook -----------------------------------------------

PB_HOOK = "_ZN40_GLOBAL__N_Game_Main_BF2Engine.cppEHkP8c19HandleCommandHookPBEPKci"
PB_INPUTS = [
    (b"", 0), (b"pb", 2), (b"pb_", 2), (b"pb_", 3), (b"PB_", 3), (b"Pb_x", 4), (b"pB_cl_x", 7),
    (b"pb_sv", 5), (b"pb_sv_", 5), (b"pb_sv_", 6), (b"PB_SV_VER", 9), (b"pb_Sv_ver", 9),
    (b"pb_sv_ver extra", 15), (b"pbsv", 4), (b"pb-sv_x", 7), (b"xb_sv_x", 7), (b"p_b_sv", 6),
    (b"pb_su_x", 7), (b"pb_sv-x", 7), (b"\xd0b_sv_x", 7), (b"p\xc2_", 3), (b"pb__sv_", 7),
    (b"sv.serverName", 13), (b"pb_sv_ver", 100), (b"pb_sv_ver", -1),
]


def run_pb_hook(host, writer):
    suite = "open1.pbHook"
    for n, (text, length) in enumerate(PB_INPUTS):
        host.reset()
        buf = host.m.alloc(len(text) + 16, text + b"\0")
        try:
            r = host.call(PB_HOOK, [buf, length])
        except CallAborted as error:
            skip_or_fail(writer, suite, "%02d" % n, error)
            continue
        traps = [{"text": e[1], "length": e[2]} for e in host.log if e[0] == "PbServerTrapConsole"]
        writer.case(suite, "%02d" % n, {"command": text.decode("latin-1"), "length": length},
                    {"result": bool(r.eax & 0xFF), "server_traps": traps}, image="bf2",
                    addr="0x%08x" % host.image.symbol(PB_HOOK), pc=64)


# -- small members ----------------------------------------------------------------------------

def run_small(host, writer):
    image = host.image

    def simple(suite, case_id, sym, size, args_fn, decode, inputs, prepare=None):
        try:
            results, written, (before, after, obj) = Patterned(host, size).run(
                lambda h, o: (h.call(sym, args_fn(h, o)), list(h.log), h.debug_records()),
                prepare)
        except CallAborted as error:
            skip_or_fail(writer, suite, case_id, error)
            return
        out = {"written": ranges(written)}
        out.update(decode(host, results, after, obj))
        writer.case(suite, case_id, inputs, out, image="bf2", addr="0x%08x" % image.symbol(sym),
                    pc=64)

    # BF2Window (dedicated image): open answers true, resize does nothing.
    sym = "_ZN4dice3hfe9BF2Window4openERKSsiibbi"
    for n, args in enumerate([("BF2", 800, 600, 0, 0, 0), ("", -1, 0, 1, 1, 32),
                              ("rr window", 1024, 768, 1, 0, 60)]):
        simple("open1.bf2Window", "open/%d" % n, sym, 0x40,
               lambda h, o, a=args: [o, h.string_object(a[0])] + list(a[1:]),
               lambda h, rs, after, obj: {"result": bool(rs[-1][0].eax & 0xFF), "eax": rs[-1][0].eax},
               {"method": "open", "args": [args[0], args[1], args[2], bool(args[3]),
                                           bool(args[4]), args[5]]})
    sym = "_ZN4dice3hfe9BF2Window6resizeEii"
    for n, args in enumerate([(800, 600), (0, 0), (-1, 2147483647)]):
        simple("open1.bf2Window", "resize/%d" % n, sym, 0x40, lambda h, o, a=args: [o] + list(a),
               lambda h, rs, after, obj: {}, {"method": "resize", "args": list(args)})

    # GameLogic (dedicated image): reportMapEntitlement answers 0; spawnMultipleObjects returns
    # the same function-local static empty vector every time, built on the first call.
    sym = "_ZN4dice3hfe9GameLogic20reportMapEntitlementEPKcS3_i"
    for n, args in enumerate([("strike_at_karkand", "gpm_cq", 16), ("", "", 0)]):
        simple("open1.gameLogic", "reportMapEntitlement/%d" % n, sym, 0x40,
               lambda h, o, a=args: [o, h.m.alloc(64, a[0].encode() + b"\0"),
                                     h.m.alloc(64, a[1].encode() + b"\0"), a[2]],
               lambda h, rs, after, obj: {"eax": rs[-1][0].eax},
               {"method": "reportMapEntitlement", "args": list(args)})
    sym = "_ZN4dice3hfe9GameLogic20spawnMultipleObjectsEPKNS0_5world15IObjectTemplateEi"
    dummy = image.symbol("_ZZN4dice3hfe9GameLogic20spawnMultipleObjectsEPKNS0_5world15IObjectTemplateEiE5dummy")
    host.reset()
    results = []
    try:
        for count in (1, 5, 0):
            host.log = []
            r = host.call(sym, [host.m.alloc(0x40), host.m.alloc(0x40), count])
            vec = host.m.read(r.eax, 12)
            results.append({"count_arg": count, "vector": {"begin": u32_at(vec, 0),
                                                            "end": u32_at(vec, 4),
                                                            "capacity": u32_at(vec, 8)},
                            "atexit_registrations": len([e for e in host.log
                                                         if e[0] == "atexit"]),
                            "returns": "function-local static" if r.eax == dummy
                            else "%08x" % r.eax})
        same = len(set(host.call(sym, [0, 0, 0]).eax for _ in range(2))) == 1
        writer.case("open1.gameLogic", "spawnMultipleObjects", {"calls": [1, 5, 0]},
                    {"calls": results, "same_object_every_call": same}, image="bf2",
                    addr="0x%08x" % image.symbol(sym), pc=64)
    except CallAborted as error:
        skip_or_fail(writer, "open1.gameLogic", "spawnMultipleObjects", error)

    # EffectBundle::getWorkOnMaterials: the address 0x318 bytes into the object at +0x14.
    sym = "_ZN4dice3hfe5world12EffectBundle18getWorkOnMaterialsEv"
    for n, target in enumerate((0x10000000, 0x20000040, 0)):
        def prepare(h, obj, target=target):
            h.m.put_u32(obj + 0x14, target)
        simple("open1.effectBundle", "getWorkOnMaterials/%d" % n, sym, 0x40, lambda h, o: [o],
               lambda h, rs, after, obj, t=target: {"result_minus_field_0x14":
                                                    "0x%x" % ((rs[-1][0].eax - t) & 0xFFFFFFFF)},
               {"field_0x14": "pointer" if target else None}, prepare)

    # EngineSoundTemplate::serialize(std::ostream&): one script line per set flag (+0, +1).
    sym = "_ZN4dice3hfe19EngineSoundTemplate9serializeERSo"
    for b0, b1 in ((0, 0), (1, 0), (0, 1), (1, 1), (2, 0), (0, 255)):
        def prepare(h, obj, b0=b0, b1=b1):
            h.m.write(obj, bytes([b0, b1]))
        def args(h, o):
            h.stream = h.m.alloc(0x100)
            return [o, h.stream]
        simple("open1.engineSoundSerialize", "%d-%d" % (b0, b1), sym, 0x10, args,
               lambda h, rs, after, obj: {"text": h.streams.get(h.stream, ""),
                                          "flushes": len([e for e in rs[-1][1]
                                                          if e[0] == "flush"])},
               {"byte0": b0, "byte1": b1}, prepare)

    # Explosion effect copy constructors: only the vptr.
    for cls, mangled in (("CExplosionEffectMolotovCocktail", "31CExplosionEffectMolotovCocktail"),
                         ("CExplosionEffectTearGas", "23CExplosionEffectTearGas")):
        for variant in ("C1", "C2"):
            sym = "_ZN4dice3hfe5world%s%sERKS2_" % (mangled, variant)
            simple("open1.explosionCopy", "%s/%s" % (cls, variant), sym, 0x40,
                   lambda h, o: [o, h.m.alloc(0x40, b"\x11" * 0x40)],
                   lambda h, rs, after, obj: {"vptr": h.vtable_name(u32_at(after, 0))},
                   {"class": cls, "variant": variant})

    # IProjectileObject::getWeakPtr: creates the control block on first use (count 1, object
    # pointer), stores it at +0x04 and hands out a counted reference.
    sym = "_ZN4dice3hfe5world17IProjectileObject10getWeakPtrEv"

    def weak(h, obj):
        counts, blocks = [], []
        for _ in range(3):
            out = h.m.alloc(4)
            h.call(sym, [out, obj])
            block = h.u32(out)
            blocks.append(block)
            counts.append(h.u32(block))
        return {"counts": counts, "same_block": len(set(blocks)) == 1,
                "block_at_0x04": h.u32(obj + 4) == blocks[0],
                "block_object_is_this": h.u32(blocks[0] + 4) == obj,
                "allocations": [e[1] for e in h.log if e[0] == "new"]}
    try:
        results, written, _ = Patterned(host, 0x20).run(
            weak, lambda h, obj: h.m.put_u32(obj + 4, 0))
        # +0x04 starts null and ends holding the block (block_at_0x04); the byte-wise write
        # detection cannot see block bytes that happen to be zero, so it reports the rest only.
        written = [w for w in written if not 4 <= w < 8]
        writer.case("open1.weakPtr", "three-calls", {"field_0x04": 0, "calls": 3},
                    dict(results[-1], written_besides_0x04=ranges(written)), image="bf2",
                    addr="0x%08x" % image.symbol(sym), pc=64)
    except CallAborted as error:
        skip_or_fail(writer, "open1.weakPtr", "three-calls", error)

    # KitTemplate::addTemplate forwards to BundleTemplate::addTemplate unchanged.
    sym = "_ZN4dice3hfe5world11KitTemplate11addTemplateERKSs"

    def kit(h, obj):
        name = h.string_object("rr_kit_item")
        h.call(sym, [obj, name])
        calls = [e for e in h.log if e[0] == "BundleTemplate::addTemplate"]
        return [{"same_this": c[1] == obj, "same_string": c[2] == name} for c in calls]
    try:
        results, written, _ = Patterned(host, 0x40).run(kit)
        writer.case("open1.kitForward", "addTemplate", {"name": "rr_kit_item"},
                    {"forwarded": results[-1], "written": ranges(written)}, image="bf2",
                    addr="0x%08x" % image.symbol(sym), pc=64)
    except CallAborted as error:
        skip_or_fail(writer, "open1.kitForward", "addTemplate", error)


# -- PlayerControlObjectTemplate::addTargetObjectTypeToWatch ----------------------------------

def _set_contents(host, header):
    out, stack, node = [], [], host.u32(header + 4)
    while stack or node:
        while node:
            stack.append(node)
            node = host.u32(node + 8)
        node = stack.pop()
        out.append(struct.unpack("<i", host.m.read(node + 0x10, 4))[0])
        node = host.u32(node + 0xC)
    return out


def run_target_types(host, writer):
    suite = "open1.targetTypes"
    sym = "_ZN4dice3hfe5world27PlayerControlObjectTemplate26addTargetObjectTypeToWatchEi"
    sequences = [
        ("single", [5]), ("three", [3, 1, 2]), ("duplicates", [1, 1, 1, 2, 1]),
        ("extremes", [-1, 0, 2147483647, -2147483648, 0]),
        ("ascending", list(range(10))), ("descending", list(range(9, -1, -1))),
        ("mixed", [17, 3, 42, 3, 8, -5, 17, 99, 0, 64, 8, 23]),
    ]
    for name, values in sequences:
        def run(h, obj, values=values):
            header = h.m.alloc(0x14)            # empty tree: red header, no root, ends at itself
            h.m.write(header, struct.pack("<iIII", 0, 0, header, header))
            h.m.put_u32(obj + 0x2C8, header)
            h.m.put_u32(obj + 0x2CC, 0)
            for v in values:
                h.call(sym, [obj, v & 0xFFFFFFFF])
            leftmost = h.u32(header + 8)
            rightmost = h.u32(header + 0xC)
            contents = _set_contents(h, header)
            ends = [struct.unpack("<i", h.m.read(leftmost + 0x10, 4))[0],
                    struct.unpack("<i", h.m.read(rightmost + 0x10, 4))[0]] if contents else None
            return {"contents": contents, "count": h.u32(obj + 0x2CC), "ends": ends,
                    "node_allocations": len([e for e in h.log if e[0] == "allocate"])}
        try:
            results, written, _ = Patterned(host, 0x2D8).run(run)
        except CallAborted as error:
            skip_or_fail(writer, suite, name, error)
            continue
        written = [w for w in written if w < 0x2C8 or w >= 0x2D0]
        writer.case(suite, name, {"inserts": values},
                    dict(results[-1], written_outside_set=ranges(written)), image="bf2",
                    addr="0x%08x" % host.image.symbol(sym), pc=64)


# -- getWeaponIndex(const std::vector<IObject*>&, IObject*) -----------------------------------

def run_weapon_index(host, writer):
    suite = "open1.weaponIndex"
    sym = "_ZN4dice3hfe14getWeaponIndexERKSt6vectorIPNS0_5world7IObjectESaIS4_EES4_"
    # weapons as small integers (0 = null pointer); the query is one of them or absent (-1 means
    # a pointer not in the vector)
    cases = [
        ("empty-null", [], 0), ("empty-absent", [], -1), ("only", [1], 1), ("first", [1, 2, 3], 1),
        ("last", [1, 2, 3], 3), ("absent", [1, 2, 3], -1), ("null-entry", [1, 0, 3], 0),
        ("null-absent", [1, 2, 3], 0), ("duplicate", [2, 1, 2], 2),
        ("long", list(range(1, 33)), 32),
    ]
    for (name, weapons, query), mode in [(c, m) for c in cases for m in ("default", "debug-off")]:
        host.reset()
        if mode == "debug-off":
            host.set_debug(6, False)
        objs = {i: host.m.alloc(0x10) for i in range(1, 64)}
        objs[0] = 0
        query_ptr = objs[query] if query >= 0 else host.m.alloc(0x10)
        data = b"".join(struct.pack("<I", objs[w]) for w in weapons)
        begin = host.m.alloc(max(4, len(data)), data)
        vec = host.m.alloc(12, struct.pack("<III", begin if weapons else 0,
                                           begin + len(data) if weapons else 0,
                                           begin + len(data) if weapons else 0))
        try:
            r = host.call(sym, [vec, query_ptr])
        except CallAborted as error:
            if str(error) != DEBUG_ABORT % 6:
                skip_or_fail(writer, suite, name, error)
                continue
            r = None
        debug = host.debug_records()
        if not debug and mode == "debug-off":
            continue                        # found: no Debug, already recorded once
        inputs = {"weapons": weapons, "query": query}
        out = {"debug": debug}
        if debug:
            inputs["debugOn6"] = mode == "default"
            name_id = "%s/%s" % (name, "debug-on" if mode == "default" else "debug-off")
        else:
            name_id = name
        if r is None:
            out["terminates"] = "abort"
        else:
            out["result"] = struct.unpack("<i", struct.pack("<I", r.eax))[0]
        writer.case(suite, name_id, inputs, out, image="bf2",
                    addr="0x%08x" % host.image.symbol(sym), pc=64)

# -- combat area: the console executor with the real CombatAreaManager store -------------------

def _tree_header(host):
    """An empty GCC 3.3 _Rb_tree header node: red, no root, leftmost = rightmost = itself."""
    header = host.m.alloc(0x14)
    host.m.write(header, struct.pack("<iIII", 0, 0, header, header))
    return header


def _tree_items(host, header):
    out, stack, node = [], [], host.u32(header + 4)
    while stack or node:
        while node:
            stack.append(node)
            node = host.u32(node + 8)
        node = stack.pop()
        out.append([struct.unpack("<i", host.m.read(node + 0x10, 4))[0],
                    "%08x" % host.u32(node + 0x14)])
        node = host.u32(node + 0xC)
    return out


COMBAT_CALLS = [
    ("single", 2, [(0, 0.5)]),
    ("categories", 2, [(0, 0.5), (1, 2.0), (2, -1.0), (3, 0.0), (4, 1.0)]),
    ("overwrite", 2, [(1, 2.0), (1, 3.0), (1, -0.0)]),
    ("outside-enum", 2, [(99, 1.0), (-1, 1e30), (4, 7.0)]),
    ("argc0", 0, [(0, 0.5)]), ("argc1", 1, [(0, 0.5)]), ("argc3", 3, [(0, 0.5)]),
]


def run_combat_area(host, writer):
    """combatAreaManager.addVehicleDamage / addVehicleTimer past the argument parse: the executor
    (argument count +0x20, argument pointers +0x24 / +0x28) calls CombatAreaManager::
    addVehicleDamage / addVehicleTimer on CombatAreaManager::m_instance, which store into the
    std::map<VehicleCategory, float> at +0x1C (damage) / +0x28 (timer). The manager is laid out
    with both maps empty; the parse itself (libstdc++) is not part of this."""
    suite = "open1.combatArea"
    instance = host.image.symbol("_ZN4dice3hfe17CombatAreaManager10m_instanceE")
    for command, cls in (("combatAreaManager.addVehicleDamage", "ConsoleClass315"),
                         ("combatAreaManager.addVehicleTimer", "ConsoleClass316")):
        sym = console_symbol(cls, NS_GAMELOGIC, "executeObjectMethod")
        for name, argc, calls in COMBAT_CALLS:
            host.reset()
            manager = host.m.alloc(0x40, b"\xCC" * 0x40)
            damage, timer = _tree_header(host), _tree_header(host)
            host.m.write(manager + 0x1C, struct.pack("<II", damage, 0))
            host.m.write(manager + 0x28, struct.pack("<II", timer, 0))
            before = host.m.read(manager, 0x40)
            obj = host.m.alloc(CONSOLE_OBJECT)
            slot1, slot2 = host.m.alloc(4), host.m.alloc(4)
            host.m.put_u32(obj + 0x20, argc)
            host.m.put_u32(obj + 0x24, slot1)
            host.m.put_u32(obj + 0x28, slot2)
            old = host.u32(instance)
            host.m.put_u32(instance, manager)
            results = []
            try:
                for category, value in calls:
                    host.m.write(obj + 0xA0, b"\x01")
                    host.m.write(slot1, struct.pack("<i", category))
                    host.m.write(slot2, struct.pack("<f", value))
                    r = host.call(sym, [obj])
                    results.append({"eax": r.eax, "held_flag": host.m.read(obj + 0xA0, 1)[0]})
            except CallAborted as error:
                skip_or_fail(writer, suite, "%s/%s" % (command, name), error)
                continue
            finally:
                host.m.put_u32(instance, old)
            after = host.m.read(manager, 0x40)
            changed = [i for i in range(0x40) if before[i] != after[i]
                       and not 0x20 <= i < 0x24 and not 0x2C <= i < 0x30]
            writer.case(suite, "%s/%s" % (command, name),
                        {"command": command, "argc": argc,
                         "calls": [[c, fbits(v)] for c, v in calls]},
                        {"calls": results, "damage": _tree_items(host, damage),
                         "damage_count": host.u32(manager + 0x20),
                         "timer": _tree_items(host, timer), "timer_count": host.u32(manager + 0x2C),
                         "manager_written_besides_counts": ranges(changed)},
                        image="bf2", addr="0x%08x" % host.image.symbol(sym), pc=64)


# -- debug-mesh helpers: the dedicated image's access to the object at address 0 --------------

DEBUG_MESH = [
    ("createDebugMesh", "_ZN4dice3hfe5world21CollisionMeshTemplate15createDebugMeshEPPNS0_4geom9"
     "IGeometryERKSsiiPhPtSt6vectorINS3_23DebugXMeshFaceColorInfoESaISC_EE",
     "invalid memory access at 0x00000000 (eip 0x083a62a8)"),
    ("extractAdjacencyFromDebugMesh", "_ZN4dice3hfe5world21CollisionMeshTemplate29extractAdjacency"
     "FromDebugMeshERKSsiiPhPtSt6vectorINS0_4geom23DebugXMeshFaceColorInfoESaIS9_EEPS6_",
     "invalid memory access at 0x00000000 (eip 0x083a6400)"),
]


def run_debug_mesh(host, writer):
    suite = "open1.debugMesh"
    for name, sym, expected in DEBUG_MESH:
        host.reset()
        this = host.m.alloc(0x100)
        vec = host.m.alloc(12)
        if name == "createDebugMesh":
            args = [this, host.m.alloc(4), host.string_object("rr_mesh"), 3, 4,
                    host.m.alloc(64), host.m.alloc(64), vec]
        else:
            args = [this, host.string_object("rr_mesh"), 3, 4, host.m.alloc(64),
                    host.m.alloc(64), vec, host.m.alloc(4)]
        try:
            host.call(sym, args)
        except CallAborted as error:
            if str(error) != expected:
                raise ExtractionError("unexpected emulator stop in %s/%s: %s" % (suite, name, error))
            writer.case(suite, name, {"vertices": 3, "faces": 4},
                        {"fault": str(error), "calls": [e[0] for e in host.log]},
                        image="bf2", addr="0x%08x" % host.image.symbol(sym), pc=64)
            continue
        raise ExtractionError("%s/%s returned; the dedicated image is expected to fault" % (suite, name))


# -- Python event arguments ------------------------------------------------------------------

PY_HOST = "_ZN4dice3hfe10pythonHostEv"
BUILD5 = ("_ZN4dice3hfe6python9buildArgsIPNS0_5world7IPlayerES5_PNS3_7IObjectESt3mapIS5_iSt4less"
          "IS5_ESaISt4pairIKS5_iEEES7_EENS1_5PyRefERKT_RKT0_RKT1_RKT2_RKT3_")
BUILD3 = "_ZN4dice3hfe6python9buildArgsIPNS0_5world7IPlayerEPNS3_7IObjectES7_EENS1_5PyRefERKT_RKT0_RKT1_"
TO_PY_MAP = ("_ZN4dice3hfe6python5to_pyIPNS0_5world7IPlayerEiEEP7_objectRKSt3mapIT_T0_St4lessIS9_"
             "ESaISt4pairIKS9_SA_EEE")


def _player_map(host, entries):
    """std::map<IPlayer*, int> (GCC 3.3: header pointer, count) holding entries [(ptr, value)]:
    the nodes form a right-leaning chain in key order, which the iterator walks like any tree."""
    header = _tree_header(host)
    entries = sorted(entries)
    nodes = [host.m.alloc(0x18) for _ in entries]
    for i, (node, (key, value)) in enumerate(zip(nodes, entries)):
        parent = nodes[i - 1] if i else header
        right = nodes[i + 1] if i + 1 < len(nodes) else 0
        host.m.write(node, struct.pack("<iIIIIi", 1, parent, 0, right, key, value))
    if nodes:
        host.m.write(header + 4, struct.pack("<III", nodes[0], nodes[0], nodes[-1]))
    obj = host.m.alloc(8, struct.pack("<II", header, len(entries)))
    return obj


def _py_trace(host):
    return [[e[1], e[2], e[3]] for e in host.log if e[0] == "py"]


def run_python_args(host, writer):
    suite = "open1.pythonArgs"
    image = host.image

    def setup(initialised):
        host.reset()
        pyhost = host.call(PY_HOST).eax
        impl = host.m.alloc(4, bytes([1 if initialised else 0]))
        host.m.put_u32(pyhost + 4, impl)

    def players(names):
        out = []
        for n in names:
            ptr = host.m.alloc(0x10)
            host.labels[ptr] = n
            out.append(ptr)
        return out

    def ref(value):
        return host.m.alloc(4, struct.pack("<I", value))

    def result_of(sret):
        value = host.u32(sret)
        if not value:
            return {"result": None}
        return {"result": host.pyobjects.get(value, "%08x" % value), "refcount": host.u32(value)}

    for initialised in (False, True):
        state = "host-initialised" if initialised else "host-uninitialised"
        # PlayerKilled: (victim, attacker, weapon, assists map, victim soldier)
        setup(initialised)
        victim, attacker, assist1, assist2 = players(["victim", "attacker", "assist1", "assist2"])
        weapon, soldier = players(["weapon", "soldier"])
        assists = _player_map(host, [(assist1, 3), (assist2, -1)])
        sret = host.m.alloc(4, b"\xEE" * 4)
        try:
            host.call(BUILD5, [sret, ref(victim), ref(attacker), ref(weapon), assists, ref(soldier)])
        except CallAborted as error:
            skip_or_fail(writer, suite, "buildArgs5/" + state, error)
        else:
            writer.case(suite, "buildArgs5/" + state,
                        {"host_initialised": initialised,
                         "args": ["victim", "attacker", "weapon",
                                  [["assist1", 3], ["assist2", -1]], "soldier"]},
                        dict(result_of(sret), calls=_py_trace(host)), image="bf2",
                        addr="0x%08x" % image.symbol(BUILD5), pc=64)
        # PlayerChangeWeapon: (player, old weapon, new weapon), and a null old weapon
        for name, old_null in (("", False), ("-null-old", True)):
            setup(initialised)
            player, = players(["player"])
            old, new = players(["oldWeapon", "newWeapon"])
            if old_null:
                old = 0
            sret = host.m.alloc(4, b"\xEE" * 4)
            case_id = "buildArgs3/%s%s" % (state, name)
            try:
                host.call(BUILD3, [sret, ref(player), ref(old), ref(new)])
            except CallAborted as error:
                skip_or_fail(writer, suite, case_id, error)
                continue
            writer.case(suite, case_id,
                        {"host_initialised": initialised,
                         "args": ["player", None if old_null else "oldWeapon", "newWeapon"]},
                        dict(result_of(sret), calls=_py_trace(host)), image="bf2",
                        addr="0x%08x" % image.symbol(BUILD3), pc=64)

    for name, entries in (("empty", []), ("one", [("p1", 0)]),
                          ("three", [("p1", 5), ("p2", -2147483648), ("p3", 2147483647)])):
        setup(True)
        ptrs = players([e[0] for e in entries])
        mapping = _player_map(host, [(p, v) for p, (_, v) in zip(ptrs, entries)])
        order = [host.labels[p] for p, _ in sorted((p, v) for p, (_, v) in zip(ptrs, entries))]
        try:
            r = host.call(TO_PY_MAP, [mapping])
        except CallAborted as error:
            skip_or_fail(writer, suite, "to_py_map/" + name, error)
            continue
        writer.case(suite, "to_py_map/" + name,
                    {"entries": [[n, v] for n, v in entries], "key_order": order},
                    {"result": host.pyobjects.get(r.eax, "%08x" % r.eax), "calls": _py_trace(host)},
                    image="bf2", addr="0x%08x" % image.symbol(TO_PY_MAP), pc=64)


def run(machine, writer):
    host = Host(machine.image)
    run_console(host, writer)
    run_ai_templates(host, writer)
    run_ticket(host, writer)
    run_projectile(host, writer)
    run_pb_hook(host, writer)
    run_small(host, writer)
    run_target_types(host, writer)
    run_weapon_index(host, writer)
    run_combat_area(host, writer)
    run_debug_mesh(host, writer)
    run_python_args(host, writer)
    missing = sorted(set(EXPECTED_SKIPS) - _seen_skips)
    if missing:
        raise ExtractionError("expected skips that did not happen: %s" % missing)
