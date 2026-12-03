"""Run single functions of a retail i386 image under the Unicorn emulator.

The image is mapped at its link address. Every import slot points at a stub: a small set of
exact x87/integer helpers (floor, truncation, sqrt, memcpy, memset) runs as real machine code;
every other import stops the call and reports its name. Callees inside the image run unchanged
unless a suite patches them with a logging stub.

Each call starts from a clean FPU (FNINIT) with the requested control word, pushes the arguments
on a private stack with a sentinel return address, and ends at the sentinel, where FNSAVE captures
the FPU state so that a value returned in st(0) can be read exactly.
"""

import struct

from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_PROT_ALL, UC_HOOK_CODE,
                     UC_HOOK_MEM_INVALID)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP, UC_X86_REG_ESP,
                               UC_X86_REG_EIP, UC_X86_REG_EFLAGS)

PAGE = 0x1000
STACK_BASE, STACK_SIZE = 0x7F000000, 0x100000
HEAP_BASE, HEAP_SIZE = 0x70000000, 0x1000000
STUB_BASE, STUB_SIZE = 0x6F000000, 0x10000
CTRL_BASE = 0x6EFF0000          # prelude, sentinel, control word, FNSAVE area
CTRL_PRELUDE, CTRL_SENTINEL = CTRL_BASE, CTRL_BASE + 0x20
CTRL_CW, CTRL_TARGET, CTRL_SAVE = CTRL_BASE + 0x40, CTRL_BASE + 0x44, CTRL_BASE + 0x100

# Control words: Linux process default (64-bit precision), the MSVC CRT start-up value
# (_PC_53), and what Direct3D 9 leaves on the device thread without D3DCREATE_FPU_PRESERVE.
CW_PC64, CW_PC53, CW_PC24 = 0x037F, 0x027F, 0x007F

# Opcodes whose x87 results Unicorn 2.1.4 computes through host doubles: their low bits differ
# from hardware (and real FSIN/FCOS differ between CPUs), so cases that execute one are flagged.
TRANSCENDENTAL = {0xF0, 0xF1, 0xF2, 0xF3, 0xF9, 0xFB, 0xFE, 0xFF}


def _rc_body(load, rc_bits):
    """load; set rounding control; FRNDINT; restore; ret (cdecl, result in st0)."""
    return (load + bytes.fromhex("83ec04" "d93c24" "668b0424" "6625fff3") +
            b"\x66\x0d" + struct.pack("<H", rc_bits) +
            bytes.fromhex("6689442402" "d96c2402" "d9fc" "d92c24" "83c404" "c3"))


FTOL = bytes.fromhex("83ec0c" "d93c24" "668b0424" "660d000c" "6689442402" "d96c2402"
                     "df7c2404" "d92c24" "8b442404" "8b542408" "83c40c" "c3")
BUILTINS = {
    "memcpy": bytes.fromhex("5657" "8b7c240c" "8b742410" "8b4c2414" "89f8" "f3a4" "5f5e" "c3"),
    "memset": bytes.fromhex("57" "8b7c2408" "8b44240c" "8b4c2410" "89fa" "f3aa" "89d0" "5f" "c3"),
    "floor": _rc_body(bytes.fromhex("dd442404"), 0x0400),
    "floorf": _rc_body(bytes.fromhex("d9442404"), 0x0400),
    "ceil": _rc_body(bytes.fromhex("dd442404"), 0x0800),
    "ceilf": _rc_body(bytes.fromhex("d9442404"), 0x0800),
    "sqrt": bytes.fromhex("dd442404" "d9fa" "c3"),
    "sqrtf": bytes.fromhex("d9442404" "d9fa" "c3"),
    "_CIsqrt": bytes.fromhex("d9fa" "c3"),
    "_ftol": FTOL,
    "_ftol2": FTOL,
    "fabsf": bytes.fromhex("d9442404" "d9e1" "c3"),
    # The i386 x87 sequences of the 2005-era C libraries. The retail server takes these from the
    # host's libm, so their exact results are a property of the host; cases that reach them are
    # flagged as transcendental and compared with a tolerance.
    "atan2f": bytes.fromhex("d9442404" "d9442408" "d9f3" "c3"),
    "acosf": bytes.fromhex("d9442404" "d9c0" "d8c8" "d9e8" "dee1" "d9fa" "d9c9" "d9f3" "c3"),
    "sinf": bytes.fromhex("d9442404" "d9fe" "c3"),
    "cosf": bytes.fromhex("d9442404" "d9ff" "c3"),
}


class CallAborted(Exception):
    pass


class Result(object):
    def __init__(self):
        self.eax = self.edx = 0
        self.popped = 0
        self.st0 = None           # 10 bytes, little endian, when st(0) holds a value
        self.fpu_depth = 0
        self.transcendental = False
        self.log = []
        self.instructions = 0


class Machine(object):
    def __init__(self, image):
        self.image = image
        self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self._map_image()
        for base, size in ((STACK_BASE, STACK_SIZE), (HEAP_BASE, HEAP_SIZE),
                           (STUB_BASE, STUB_SIZE), (CTRL_BASE, PAGE)):
            self.uc.mem_map(base, size, UC_PROT_ALL)
        self.heap_next = HEAP_BASE
        self.stub_next = STUB_BASE
        self.handlers = {}        # stub address -> callable(machine, esp) -> eax or None
        self.builtin_addr = {}
        self.result = None
        self.abort_reason = None
        self.fault = None
        self.uc.hook_add(UC_HOOK_CODE, self._on_stub, begin=STUB_BASE,
                         end=STUB_BASE + STUB_SIZE - 1)
        self.uc.hook_add(UC_HOOK_MEM_INVALID, self._on_fault)
        self._text_ranges = [(s.vaddr, s.vaddr + s.memsz - 1) for s in image.segments
                             if s.prot & 4]
        for begin, end in self._text_ranges:
            self.uc.hook_add(UC_HOOK_CODE, self._on_code, begin=begin, end=end)
        self._bind_imports()
        # fninit; fldcw [CTRL_CW]; jmp [CTRL_TARGET]  /  fnsave [CTRL_SAVE]; hlt
        self.uc.mem_write(CTRL_PRELUDE, bytes.fromhex("dbe3") + b"\xd9\x2d" +
                          struct.pack("<I", CTRL_CW) + b"\xff\x25" + struct.pack("<I", CTRL_TARGET))
        self.uc.mem_write(CTRL_SENTINEL, b"\xdd\x35" + struct.pack("<I", CTRL_SAVE) + b"\xf4")

    # -- memory -----------------------------------------------------------------------------
    def _map_image(self):
        ranges = []
        for seg in self.image.segments:
            begin = seg.vaddr & ~(PAGE - 1)
            end = (seg.vaddr + max(seg.memsz, len(seg.data)) + PAGE - 1) & ~(PAGE - 1)
            ranges.append([begin, end])
        ranges.sort()
        merged = []
        for begin, end in ranges:
            if merged and begin <= merged[-1][1]:
                merged[-1][1] = max(merged[-1][1], end)
            else:
                merged.append([begin, end])
        for begin, end in merged:
            self.uc.mem_map(begin, end - begin, UC_PROT_ALL)
        for seg in self.image.segments:
            if seg.data:
                self.uc.mem_write(seg.vaddr, seg.data)

    def alloc(self, size, data=None, align=16):
        self.heap_next = (self.heap_next + align - 1) & ~(align - 1)
        addr = self.heap_next
        self.heap_next += max(size, 1)
        if self.heap_next > HEAP_BASE + HEAP_SIZE:
            raise MemoryError("emulator heap exhausted")
        self.uc.mem_write(addr, b"\0" * size if data is None else bytes(data).ljust(size, b"\0"))
        return addr

    def reset_heap(self):
        self.uc.mem_write(HEAP_BASE, b"\0" * (self.heap_next - HEAP_BASE))
        self.heap_next = HEAP_BASE

    def write(self, addr, data):
        self.uc.mem_write(addr, bytes(data))

    def read(self, addr, size):
        return bytes(self.uc.mem_read(addr, size))

    def u32(self, addr):
        return struct.unpack("<I", self.read(addr, 4))[0]

    def put_u32(self, addr, value):
        self.write(addr, struct.pack("<I", value & 0xFFFFFFFF))

    # -- stubs ------------------------------------------------------------------------------
    def _stub(self, code, handler=None):
        addr = self.stub_next
        self.stub_next += (len(code) + 15) & ~15
        if self.stub_next > STUB_BASE + STUB_SIZE:
            raise MemoryError("stub page exhausted")
        self.uc.mem_write(addr, code)
        if handler is not None:
            self.handlers[addr] = handler
        return addr

    def builtin(self, name):
        if name not in self.builtin_addr:
            self.builtin_addr[name] = self._stub(BUILTINS[name])
        return self.builtin_addr[name]

    def stopping_stub(self, label):
        def handler(machine, esp):
            machine.abort_reason = "unstubbed call: %s" % label
            machine.uc.emu_stop()
        return self._stub(b"\xc3", handler)

    def logging_stub(self, handler, pop_bytes=0):
        """A stub that runs handler(machine, esp) -> eax, then returns popping pop_bytes."""
        code = b"\xc2" + struct.pack("<H", pop_bytes) if pop_bytes else b"\xc3"
        return self._stub(code, handler)

    def patch_jump(self, addr, target):
        """Redirect a function inside the image to a stub (before its first call)."""
        self.write(addr, b"\xe9" + struct.pack("<i", target - (addr + 5)))
        self.uc.ctl_remove_cache(addr, addr + 5)

    def _bind_imports(self):
        for slot, label in sorted(self.image.import_slots.items()):
            name = label.split("!", 1)[-1]
            target = self.builtin(name) if name in BUILTINS else self.stopping_stub(label)
            self.put_u32(slot, target)

    def _on_stub(self, uc, address, size, user):
        self._on_code(uc, address, size, user)
        handler = self.handlers.get(address)
        if handler is None:
            return
        esp = uc.reg_read(UC_X86_REG_ESP)
        value = handler(self, esp)
        if value is not None:
            uc.reg_write(UC_X86_REG_EAX, value & 0xFFFFFFFF)

    def _on_code(self, uc, address, size, user):
        self.result.instructions += 1
        if size == 2 and not self.result.transcendental:
            op = uc.mem_read(address, 2)
            if op[0] == 0xD9 and op[1] in TRANSCENDENTAL:
                self.result.transcendental = True

    def _on_fault(self, uc, access, address, size, value, user):
        self.fault = "invalid memory access at 0x%08x (eip 0x%08x)" % (
            address, uc.reg_read(UC_X86_REG_EIP))
        return False

    # -- calls ------------------------------------------------------------------------------
    def call(self, target, args=(), ecx=0, edx=0, cw=CW_PC64, max_instructions=20000000):
        """Call target with 32-bit stack arguments (first argument at the lowest address)."""
        uc = self.uc
        # The prelude and sentinel never change (translated blocks are cached); the control word
        # and the target are data.
        uc.mem_write(CTRL_CW, struct.pack("<H", cw))
        uc.mem_write(CTRL_TARGET, struct.pack("<I", target))
        prelude, sentinel, save_addr = CTRL_PRELUDE, CTRL_SENTINEL, CTRL_SAVE
        esp = STACK_BASE + STACK_SIZE - 0x1000
        frame = struct.pack("<I", sentinel) + b"".join(struct.pack("<I", a & 0xFFFFFFFF)
                                                       for a in args)
        esp -= len(frame)
        uc.mem_write(esp, frame)
        for reg in (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI,
                    UC_X86_REG_EBP):
            uc.reg_write(reg, 0)
        uc.reg_write(UC_X86_REG_ECX, ecx & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_EDX, edx & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_ESP, esp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        self.result = Result()
        self.abort_reason = None
        self.fault = None
        try:
            uc.emu_start(prelude, sentinel + 6, timeout=20 * 1000 * 1000, count=max_instructions)
        except UcError as error:
            raise CallAborted(self.fault or "emulation error: %s" % error)
        if self.abort_reason:
            raise CallAborted(self.abort_reason)
        if uc.reg_read(UC_X86_REG_EIP) != sentinel + 6:
            raise CallAborted("did not return (instruction limit or timeout)")
        result = self.result
        result.eax = uc.reg_read(UC_X86_REG_EAX)
        result.edx = uc.reg_read(UC_X86_REG_EDX)
        result.popped = uc.reg_read(UC_X86_REG_ESP) - (esp + 4)
        state = self.read(save_addr, 108)
        status, tags = struct.unpack_from("<HxxHxx", state, 4)
        top = (status >> 11) & 7
        depth = sum(1 for i in range(8) if (tags >> (2 * i)) & 3 != 3)
        result.fpu_depth = depth
        if (tags >> (2 * top)) & 3 != 3:
            result.st0 = state[28:38]
        return result

