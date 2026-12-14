"""Synthetic ia32 RTTI, constructor stores and deallocation paths."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import destructor_ownership as ownership
from recon.config import ReconError
from recon.type_evidence import TypeEvidence


CHILD = '4demo5Child'
BASE = '4demo4Base'


def primary_image(*, inherited=False, alias=False, swapped=False):
    w = Writer(2)
    w.section('.text', bytes(96), address=0x1000, flags=6)
    raw = bytearray(512)

    def obj(name, offset, data):
        raw[offset:offset+len(data)] = data
        w.symbol(name, 0x2000+offset, len(data), kind=1, section=2)

    obj('_ZTVN10__cxxabiv117__class_type_infoE', 0, bytes(16))
    obj('_ZTVN10__cxxabiv120__si_class_type_infoE', 16, bytes(16))
    for n, tag in enumerate(('4demo4Root', BASE, CHILD)):
        addr, text = 32+16*n, 96+32*n
        ancestor = 0x2000+addr-16 if n == 2 or n == 1 and inherited else 0
        name = 'N'+tag+'E'
        obj('_ZTS'+name, text, name.encode()+b'\0')
        obj('_ZTI'+name, addr, u32(0x2018 if ancestor else 0x2008)+u32(0x2000+text)+
            (u32(ancestor) if ancestor else b''))
    for i, variant in enumerate(('D0', 'D1', 'D2')):
        w.symbol('_ZN'+CHILD+variant+'Ev', 0x1000+i*16, 8)
    if alias:
        w.symbol('alias', 0x1010, 8)
    addresses = (0x1000, 0x1010) if swapped else (0x1010, 0x1000)
    obj('_ZTVN'+CHILD+'E', 256, u32(0)+u32(0x2040)+u32(0)+b''.join(map(u32, addresses)))
    w.section('.rodata', bytes(raw), address=0x2000)
    return ELF(w.build())


def instructions(tokens):
    code = {}
    offset = 0
    for token in tokens:
        code[offset] = token
        offset += len(token)
    return code


POINT = 0x2008
DELETE = 0x3300
OUTER = 0x2090
ADDRESS = 0x1000
MEMBER = 0x1bc


def constructor():
    return [bytes.fromhex(s) for s in ('55', '89e5', '56', '53', '83ec20', '8b5d08', '8b750c', '8d5308')]+[
        b'\xc7\x03'+u32(POINT), b'\x89\xb3'+u32(MEMBER), b'\x31\xc0', b'\x8b\x06', b'\x89\x34\x24',
        b'\xff\x50\x20', b'\xc3']


def destruction(deleting=False):
    ops = [bytes.fromhex(s) for s in ('55', '89e5', '57', '56', '53', '83ec7c', '8b4508', '894594')]
    ops += [b'\xc7\0'+u32(POINT), b'\x8b\x80'+u32(MEMBER), b'\x89\x04\x24']

    def call():
        ops.append(b'\xe8'+u32(DELETE-ADDRESS-sum(map(len, ops))-5))

    call()
    if deleting:
        ops += [b'\x8b\x4d\x94', b'\xc7\x01'+u32(OUTER), b'\x89\x0c\x24']
        call()
    return ops+[b'\xc3']


BACKEND = '''namespace dice { namespace hfe { namespace console {
class Console {
public:
    virtual Parser* getParser() = 0;
    virtual ~Console() {}
};
} } }
'''
LOCAL = '''namespace dice { namespace hfe { namespace console {
class LocalConsole : public Console {
public:
    Parser* getParser();
    ~LocalConsole();
};
} } }
'''


class DestructorOwnership(unittest.TestCase):
    def test_primary_checks_the_rtti_and_variant_order(self):
        proof, slots = ownership.primary(TypeEvidence(primary_image()), CHILD, BASE, 1)
        self.assertEqual(proof['base_name'], 'demo::Base')
        self.assertEqual(proof['methods']['D1']['slots'], [1])
        self.assertEqual(proof['methods']['D0']['slots'], [2])
        self.assertEqual(proof['methods']['D2']['slots'], [])
        self.assertEqual(len(slots), 3)
        for options in ({'alias': True}, {'swapped': True}, {'inherited': True}):
            with self.subTest(options=options), self.assertRaises(ReconError):
                ownership.primary(TypeEvidence(primary_image(**options)), CHILD, BASE, 1)
        read = TypeEvidence(primary_image(inherited=True))
        ownership.primary(read, CHILD, BASE, 1, base_must_be_root=False)
        with self.assertRaises(ReconError):
            ownership.primary(read, CHILD, '4demo4Root', 1, base_must_be_root=False)

    def test_constructor_follows_original_receiver_and_parameter(self):
        data = ownership._construct(instructions(constructor()), POINT, 8)
        self.assertEqual(data['member'], MEMBER)
        for n, bad in ((6, b'\x8b\x75\x10'), (10, b'\x31\xf6'), (11, b'\x8b\x03'),
                       (12, b'\x89\x1c\x24'), (13, b'\xff\x50\x24')):
            ops = constructor()
            ops[n] = bad
            with self.subTest(n=n), self.assertRaises((ValueError, ReconError)):
                ownership._construct(instructions(ops), POINT, 8)
        for extra in (b'\x89\xb3'+u32(MEMBER+8), b'\x89\x83'+u32(MEMBER-2)):
            ops = constructor()
            ops.insert(10, extra)
            with self.assertRaises((ValueError, ReconError)):
                ownership._construct(instructions(ops), POINT, 8)

    def test_member_delete_and_owner_delete_are_distinct(self):
        for variant in ownership.VARIANTS:
            ops = destruction(variant == 'D0')
            proof = ownership._destroy(instructions(ops), ADDRESS, POINT, MEMBER, DELETE, variant, OUTER)
            self.assertEqual(proof['member_delete'], 30)
            self.assertEqual(bool(proof['owner_delete']), variant == 'D0')
            for index, change in [(8, b'\xc7\0'+u32(OUTER)), (9, b'\x8b\x80'+u32(MEMBER+4)),
                                  (10, b'\x89\x0c\x24'), (11, b'\xe8'+u32(1))]:
                bad = ops.copy()
                bad[index] = change
                with self.subTest(variant=variant, index=index), self.assertRaises(ReconError):
                    ownership._destroy(instructions(bad), ADDRESS, POINT, MEMBER, DELETE, variant, OUTER)
            ops.insert(-1, b'\xff\x50\x24')
            with self.assertRaises(ReconError):
                ownership._destroy(instructions(ops), ADDRESS, POINT, MEMBER, DELETE, variant, OUTER)
        with self.assertRaises(ReconError):
            ownership._destroy(instructions(destruction(True)), ADDRESS, POINT, MEMBER, DELETE, 'D2', OUTER)

    def test_reject_index_drift(self):
        reader = TypeEvidence(primary_image())
        name = '_ZN'+CHILD+'D1Ev'
        sym, = reader.program.functions[name]
        ins = dict(bytes='00 '*8, offset=0)
        metadata = dict(name=name, coverage=True, alias='false', symbol_table=sym.table, symbol_index=sym.index,
                        address=sym.value, size=8, listing=dict(origin=sym.value, inside_instruction_jumps=[],
                                                              instructions=[ins]))
        with patch.object(ownership.disasm, 'read_function', return_value=metadata):
            ownership._instructions(reader, None, name)
            ins['bytes'] = '01 '*8
            with self.assertRaisesRegex(ReconError, 'indexed bytes'):
                ownership._instructions(reader, None, name)

    def test_exact_header_edit_and_drift(self):
        (left, right), methods = ownership._edit(BACKEND, LOCAL)
        self.assertEqual(methods, ['getParser'])
        self.assertEqual(left, BACKEND.replace('    virtual ~Console() {}\n', ''))
        self.assertEqual(right, LOCAL.replace('~LocalConsole', 'virtual ~LocalConsole'))
        with self.assertRaises(ReconError):
            ownership._edit(BACKEND, LOCAL.replace('public Console', 'private Console'))
        files = {ownership.BACKEND: BACKEND.encode(), ownership.LOCAL: LOCAL.encode()}
        pins = {k: sha256(v).hexdigest() for k, v in files.items()}
        with patch.object(ownership, 'PINS', pins), self.assertRaisesRegex(ReconError, 'changed'):
            ownership.propose(SimpleNamespace(), files | {ownership.LOCAL: b''}, '')
