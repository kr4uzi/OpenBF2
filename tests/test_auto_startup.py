"""Compiler-independent controls for startup and event linkage proposals."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_completion, auto_owners, auto_startup as startup, auto_storage


SRC = 'src/Game/GameEvents/TestEvent.cpp'
HEADER = SRC[:-4]+'.h'
GETTER = '_ZNK4dice3hfe9TestEvent7getTypeEv'
ID = '_ZN4dice3hfe6GETestE'
BASE = '_ZN4dice3hfe9GameEventD2Ev'
TEXT = b'''namespace dice {
namespace hfe {
namespace {
const int GETest = 15;
}
TestEvent::TestEvent(int x) : value(x)
{
}
int TestEvent::getType() const { return GETest; }
}
}
'''
DECL = b'''namespace dice {
namespace hfe {
class TestEvent : public GameEvent
{
    explicit TestEvent(int x);
    virtual int getType() const;
};
}
}
'''
FILES = {SRC: TEXT, HEADER: DECL, startup._BASE: b'class GameEvent\n{\n    virtual ~GameEvent() {}\n};\n'}


def record(name, check='functions', state='different', **kw):
    return dict(check=check, state=state, name=name, **kw)


def fixture(*, changed=False, id_value=15, broken_call=False):
    p = Writer(2)
    # The same 27 array elements are initialized at successive word addresses.
    names = ['Name'+chr(97+i//26)+chr(97+i%26) for i in range(27)]
    data = b''.join(name.encode().ljust(16, b'\0') for name in names)
    ro = p.section('.rodata', data+u32(id_value), address=0x5000)
    bss = p.section('.bss', kind=8, size=0x100, flags=3, address=0x4000)
    data = bytearray(b'\xc7\x04\x24'+u32(0x4000)+b'\xb8'+u32(0))
    for pos in range(3):
        data += b'\xa3'+u32(0x4004+4*pos)
    for pos in range(27):
        literal = b'\xb8'+u32(0x5000+16*pos)
        dest = b'\xc7\x04\x24'+u32(0x4010+pos*4)
        data += bytes(4)+literal+bytes(4)+dest if pos else dest+bytes(3)+literal+bytes(8)
        data += b'\xe8'+u32(0x800-len(data)-5+int(changed and pos == 5))
    get = b'\x55\xa1'+u32(0x5000+27*16)+b'\x89\xe5\x5d\xc3'
    code = data.ljust(0x400, b'\0')+get
    for off, distance in ((0x500, 21), (0x600, 18)):
        code = code.ljust(off+distance, b'\0')+b'\xe8'+u32(0x700-off-distance-5+int(broken_call and off == 0x600))
    text = p.section('.text', code.ljust(0x801, b'\0'), flags=6, address=0x1000)
    p.symbol('TestEvent.cpp', kind=4, binding=0, section=0xfff1)
    p.symbol(startup._INIT, 0x1000, len(data), binding=0, section=text)
    p.symbol('_GLOBAL__I_'+ID, 0x1400, 3, binding=0, section=text)
    p.symbol('_ZSt8__ioinit', 0x4000, 1, binding=0, kind=1, section=bss)
    p.symbol(auto_storage.ZERO, 0x4004, 12, binding=0, kind=1, section=bss)
    p.symbol(auto_storage.SQUADS, 0x4010, 108, binding=0, kind=1, section=bss)
    p.symbol(ID, 0x5000+27*16, 4, kind=1, section=ro)
    p.symbol(GETTER, 0x1400, len(get), binding=2, section=text)
    p.symbol(BASE, 0x1700, 1, section=text)
    rows = [record(GETTER, reason='symbol binding differs'), record('__tcf_0', 'startup', 'missing'),
            record('__tcf_1', 'startup', 'missing')]
    for pos, offset in enumerate((0x1500, 0x1600)):
        name = f'_ZN4dice3hfe9TestEventD{pos}Ev'
        p.symbol(name, offset, 32, binding=2, section=text)
        rows.append(record(name, 'headers'))
        rows.append(record(f'_ZN4dice3hfe9TestEventC{pos+1}Ei', state='extra'))
    image = ELF(p.build())
    unit = dict(table=image.file_record(1).table, index=1, name='TestEvent.cpp')
    for s in image.symtab:
        if s.section == bss:
            rows.append(record(s.name, 'bss', 'missing',
                               symbol=dict(table=s.table, name=s.name, index=s.index, address=s.value)))
    return image, dict(program_sha256=sha256(image.data).hexdigest(), unit=unit, checks=rows), names


class Startup(unittest.TestCase):
    def propose(self, files=FILES, writable=FILES, **options):
        image, report, _ = fixture(**options)
        with patch.object(startup.auto_serialization, 'PROGRAM_SHA', report['program_sha256']):
            return startup.propose(image, SRC, files, writable, report)

    def test_coupled_storage_and_linkage_are_proposed_without_touching_slots(self):
        values = FILES | {'src/Math/Vec3.h': b'Vec3() : x(0), y(0), z(0) {}\nfloat x, y, z;'}
        result = self.propose(files=values)
        self.assertEqual(result.keys(), FILES.keys())
        self.assertIn(b'#include <iostream>', result[SRC])
        self.assertIn(b'static const Vec3 zeroVec;', result[SRC])
        self.assertIn(b'static const std::string defaultSquadNames[]', result[SRC])
        for name in fixture()[2]:
            self.assertEqual(result[SRC].count(('"'+name+'"').encode()), 1)
        self.assertNotIn(b'namespace {', result[SRC])
        self.assertNotIn(b'TestEvent::TestEvent', result[SRC])
        self.assertIn(b'const int GETest = 15;', result[SRC])
        self.assertIn(b'extern const int GETest;', result[HEADER])
        self.assertIn(b'virtual int getType() const { return GETest; }', result[HEADER])
        self.assertIn(b'explicit TestEvent(int x) : value(x)', result[HEADER])
        self.assertIn(b'virtual ~GameEvent();', result[startup._BASE])
        self.assertFalse(self.propose(files=result))
        self.assertEqual(FILES[SRC], TEXT)

    def test_wrong_call_literal_or_getter_never_justifies_a_repair(self):
        result = self.propose(changed=True, id_value=16, broken_call=True)
        self.assertNotIn(b'defaultSquadNames', result[SRC])
        self.assertNotIn(b'zeroVec', result[SRC])
        self.assertIn(b'TestEvent::getType()', result[SRC])
        self.assertNotIn(b'extern const', result[HEADER])
        self.assertNotIn(startup._BASE, result)

    def test_linkage_trials_preserve_storage_inputs_and_the_original_fallback(self):
        image, report, _ = fixture()
        owner = SimpleNamespace(path=SRC, clean=lambda text: text)
        seed = dict(kind='storage', reason='preserve prior proposal',
                    changes={SRC: b'#include "../../IO/Input/Input.h"\n'+TEXT}, reused=[auto_storage.INPUT])
        with (patch.object(startup.auto_serialization, 'PROGRAM_SHA', report['program_sha256']),
              patch.object(auto_owners, '_proposals', return_value=[seed])):
            options = auto_owners._alternatives(owner, image, {auto_storage.INPUT: b''}, FILES, set(FILES),
                                                 report, 0, 4)
            new, old = list(options)
        self.assertEqual([new[2]['kind'], old[2]['kind']], ['initialization', 'storage'])
        self.assertIn(b'extern const int GETest;', new[0][HEADER])
        self.assertEqual(old[0], FILES | seed['changes'])
        for changes, dependencies, _ in (new, old):
            self.assertIn(b'IO/Input/Input.h', changes[SRC])
            self.assertEqual(dependencies, set(FILES) | {auto_storage.INPUT})

    def test_no_edits_to_production_or_mismatched_inputs(self):
        image, report, _ = fixture()
        self.assertFalse(startup.propose(image, SRC, FILES, FILES, report))
        with patch.object(startup.auto_serialization, 'PROGRAM_SHA', report['program_sha256']):
            self.assertFalse(startup.propose(image, SRC, FILES, {HEADER}, report))
            self.assertEqual(set(startup.propose(image, SRC, FILES, {SRC}, report)), {SRC})
            report['unit']['name'] = 'Wrong.cpp'
            self.assertFalse(startup.propose(image, SRC, FILES, FILES, report))

    def test_constructor_requires_its_own_declaration_and_both_extra_variants(self):
        _, report, _ = fixture()
        for header, rows in ((DECL, report['checks'][:5]), (DECL.replace(b'TestEvent :', b'Other :'), report['checks'])):
            decl = header.decode()
            text = TEXT.decode()
            self.assertEqual(startup._inline_constructor(rows, 'TestEvent', text, decl), (text, decl))

    def test_compact_scope_places_the_array_outside_the_child_namespace(self):
        header = ('enum PlayerInputMap { PIYaw=0, PIPitch=1, PIRoll=2, PIThrottle=3, '
                  'PIMouseLookX=4, PIMouseLookY=5, PICameraX=6, PICameraY=7, PINone=64 };')
        text = 'namespace dice { namespace hfe { namespace world {\nint f();\n} } }\n'
        table = auto_completion._axis_table(text, header)
        self.assertLess(table.index('playerInputAxes'), table.index('namespace world'))
        self.assertFalse(auto_completion._axis_table(text+text, header))
        self.assertFalse(auto_completion._axis_table(table, header))

    def test_old_diagnostics_reopen_only_potentially_affected_owners(self):
        related = dict(tasks=[dict(kind='binding', name=GETTER)])
        self.assertTrue(auto_storage.applicable(SRC, related))
        self.assertFalse(auto_storage.applicable('src/Other.cpp', related))
        self.assertTrue(auto_storage.applicable('src/Other.cpp', dict(tasks=[dict(name=auto_storage.AXES)])))
        self.assertTrue(auto_storage.applicable('src/Other.cpp', dict(tasks=related['tasks']*64)))
