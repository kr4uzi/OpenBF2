"""Check the linked ia32 FileModule registration sites without assigning file ownership."""
from collections import Counter, defaultdict
import re
import struct

from .type_evidence import key, unique


CONSUMER = '_ZN4dice3hfe2io10FileModule12getClassListERSt6vectorINS0_12ClassRegInfoESaIS4_EE'
# Unix registration order, spellings and class IDs from the pinned registry and Ids.h.
# Allocation requests are observations to recheck, not C++ sizeof declarations.
EXPECTED = (
    ('FileManager', 'FileManager.Standard', 2677322748, 68),
    ('FileChangeManager', 'FileChangeManager.Standard', 862549759, 64),
    ('UnixFileSystem', 'FileSystem.Unix', 3230030076, 28),
    ('ZipArchiveHandler', 'ArchiveHandler.ZIP', 4289832698, 8),
    ('MemStream', 'Stream.Memory', 2153880317, 32),
    ('BufferedStream', 'Stream.Buffered', 4290310650, 60),
)


def _require(ok, message):
    if not ok:
        raise ValueError(message)


class _Image:
    def __init__(self, program):
        _require(program.kind == 2, 'expected a linked ia32 executable')
        self.program = program
        self.names = defaultdict(list)
        self.addresses = Counter()
        for symbol in program.symtab:
            if symbol.kind in (1, 2) and symbol.section:
                self.names[symbol.name].append(symbol)
                self.addresses[symbol.value] += 1

    def data(self, address, size, code=False):
        section, offset = self.program.at(address, size)
        desc = self.program.section(section)
        _require(desc.kind == 1 and desc.flags & 7 == (6 if code else 2),
                 'unexpected registration section')
        return self.program.bytes(section, offset, size)

    def get(self, name, binding=1, *, code=True):
        symbol = unique(self.names.get(name, []), name)
        _require(symbol.kind == (2 if code else 1) and symbol.binding == binding and
                 not symbol.visibility and self.addresses[symbol.value] == 1 and
                 0 < symbol.size <= 4096 and self.program.at(symbol.value, symbol.size)[0] == symbol.section,
                 'inconsistent or aliased '+name)
        return symbol, self.data(symbol.value, symbol.size, code)

    def vptr(self, owner, index, target):
        table, raw = self.get('_ZTVN'+owner+'E', 2, code=False)
        pos = 8+4*index
        _require(len(raw) >= pos+4 and raw[:4] == bytes(4) and
                 raw[pos:pos+4] == struct.pack('<I', target.value), 'unexpected primary slot '+owner)
        return table.value+8


class _Cursor:
    """Read only the instruction forms used at these six linked sites."""
    def __init__(self, image, symbol, data, offset=0):
        self.image, self.base, self.data, self.pos = image, symbol.value, data, offset

    def op(self, text):
        raw = bytes.fromhex(text)
        _require(self.data.startswith(raw, self.pos), 'unexpected registration instruction')
        self.pos += len(raw)

    def word(self):
        _require(self.pos+4 <= len(self.data), 'short registration operand')
        value = struct.unpack_from('<I', self.data, self.pos)[0]
        self.pos += 4
        return value

    def call(self, name):
        self.op('e8')
        displacement = self.word()
        target = (self.base+self.pos+displacement) & 0xffffffff
        _require(self.image.program.plt.get(target) == name, 'unexpected PLT call '+name)


def _factory(image, owner, size):
    fn, data = image.get('_ZN'+owner+'6createEjPNS0_5IBaseE', 2)
    c = _Cursor(image, fn, data)
    # Reject a non-null outer. The register loaded from [ebp+12] is tested.
    c.op('55 89e5 83ec18')
    guard = re.match(rb'(?:\x89\x5d\xf8\x8b([\x45\x4d\x55\x5d])\x0c\x89\x75\xfc|'
                     rb'\x89\x75\xfc\x8b(\x75)\x0c\x89\x5d\xf8)', data[c.pos:])
    _require(guard, 'unexpected factory outer check')
    reg = (guard[1] or guard[2])[0] >> 3 & 7
    c.pos += guard.end()
    c.op(f'85 {0xc0+reg*9:02x} 740d 31c0 8b5df8 8b75fc 89ec 5d c3 90')
    c.op('c70424')
    allocation = c.word()
    _require(allocation == size, 'unexpected registration allocation')
    c.call('_Znwj')
    release, _ = image.get('_ZN'+owner+'7releaseEv', 2)
    query, _ = image.get('_ZNK'+owner+'14queryInterfaceEj', 2)
    address = image.vptr(owner, 2, release)
    image.vptr(owner, 3, query)
    if owner.endswith('17ZipArchiveHandler'):
        # Inlined constructor sets the primary vptr and one reference.
        c.op('c700')
        _require(c.word() == address, 'unexpected inlined factory vptr')
        c.op('89c3 c74004 01000000 8b4508 891c24 89442404 ff15')
        _require(c.word() == address+12, 'unexpected factory query pointer')
        c.op('85c0 89c6 7404 89f0 ebc0')
    else:
        ctor, _ = image.get('_ZN'+owner+'C1Ev')
        c.op('890424 89c3 e8')
        delta = c.word()
        _require((fn.value+c.pos+delta) & 0xffffffff == ctor.value, 'unexpected factory constructor')
        c.op('8b4508 8b13 891c24 89442404 ff520c 85c0 89c6 7404 89f0 ebc6')
    c.op('8b03 891c24 ff5008 ebf2')
    _require(c.pos == fn.size, 'unexpected factory extent')
    return fn, allocation


def _registration(image, consumer, raw, index, offset):
    name, suffix, expected, size = EXPECTED[index]
    owner = '4dice3hfe2io'+str(len(name))+name
    factory, allocation = _factory(image, owner, size)
    label = 'dice.hfe.io.'+suffix
    # Follow the name temporary into the copied string between the CID
    # and function pointer. The first registration uses different locals.
    c = _Cursor(image, consumer, raw, offset-(68 if index == 0 else 56))
    if index == 0:
        c.op('55 89e5 8d45b8 57 56 8d75dc 53 83ec5c 8b7d0c 89442408 b8')
    elif index == 5:
        c.op('8d45c8 89442408 b8')
    else:
        reg = (6, 3, 1, 2)[index-1]
        c.op(f'8d45c8 {0xb8+reg:02x}')
    literal = c.word()
    _require(image.data(literal, len(label)+1) == label.encode()+b'\0', 'incorrect class label')
    if index in (0, 5):
        c.op('89442404 8d45c8 890424' if not index else '89442404 8d45b8 890424')
    else:
        c.op('89442408 8d45b8')
        move = f'89 {0x44+8*reg:02x} 2404'
        c.op('890424 '+move if index == 1 else move+' 890424')
    c.call('_ZNSsC1EPKcRKSaIcE')
    c.op('893424 a1' if not index else 'a1')
    cid, number = image.get('_ZN4dice3hfe2io'+str(len(name)+4)+'CID_'+name+'E', code=False)
    _require(cid.value == c.word() and len(number) == 4 and int.from_bytes(number, 'little') == expected,
             'incorrect class identifier')
    c.op('8945d8 8d45c8 89442404' if not index else '8945a8 8d45b8 89442404 8d45ac 890424')
    c.call('_ZNSsC1ERKSs')
    c.op('c745e0' if not index else 'c745b0')
    _require(c.pos == offset and c.word() == factory.value, 'incorrect factory pointer')
    c.op('8b7704 3b7708' if index == 5 else '8b5f04 3b5f08')
    return dict(name=name, label=label, cid=cid.name, value=int.from_bytes(number, 'little'),
                target=factory.name, offset=offset, symbol=key(factory), binding='weak',
                cid_symbol=key(cid), allocation=allocation)


def collect(program):
    """Identify the six records materialized in the named class-list function."""
    image = _Image(program)
    fn, raw = image.get(CONSUMER)
    image.vptr('4dice3hfe2io10FileModule', 4, fn)
    offsets = [m.start()+3 for m in re.finditer(rb'\xc7\x45[\xb0\xe0]', raw)]
    _require(len(offsets) == len(EXPECTED) and offsets[0] == 68 and
             all(b-a >= 66 for a, b in zip(offsets, offsets[1:])), 'unexpected factory stores')
    rows = [_registration(image, fn, raw, i, offset) for i, offset in enumerate(offsets)]
    return dict(factory=rows[4]['symbol'], consumer=key(fn), rows=rows,
                limitations=['Registration stores do not establish source-file ownership.',
                             'Allocation requests do not independently establish class sizes.'])
