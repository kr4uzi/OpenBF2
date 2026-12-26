"""Synthetic ELF and pinned reference controls for game enum operator proposals."""
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_enum_streams as streams


_CONTROL = '''std::istream& operator>>(std::istream& stream, ControlPointType& type)
{
    std::string token;
    stream >> token;
    type = static_cast<ControlPointType>(2);
    if (token == "CPSpawnGroup") type = static_cast<ControlPointType>(2);
    else if (token == "CPObjectSpawner") type = static_cast<ControlPointType>(4);
    else if (token == "CPAreaValue") type = static_cast<ControlPointType>(16);
    return stream;
}
'''
_SIMPLE = '''std::ostream& operator<<(std::ostream& stream, MaskObjectType type)
{
    switch (static_cast<int>(type))
    {
    case 0: stream << "MOTGoggles"; break;
    case 2: stream << "MOTNoMask"; break;
    }
    return stream;
}
std::istream& operator>>(std::istream& stream, MaskObjectType& type)
{
    std::string token;
    stream >> token;
    if (token == "MOTGoggles" || token == "Goggles") type = static_cast<MaskObjectType>(0);
    else type = static_cast<MaskObjectType>(2);
    return stream;
}
'''
_HELPERS = b'''bool equalsIgnoreCase(const std::string& a, const std::string& b);
std::string formatString(const char* fmt, ...);
'''


def binary(*, alias=False, weak=False, missing=False):
    writer = Writer(2)
    rodata, text = bytearray(), bytearray()
    for name in ('ControlPointType', 'MaskObjectType'):
        for read in (False, True):
            symbol, _ = streams._symbol(name, read, '_GLOBAL__N_'+streams._ANCHOR)
            tokens = (['CPSpawnGroup', 'CPAreaValue', 'CPObjectSpawner'] if name == 'ControlPointType'
                      else ['MOTGoggles', 'Goggles'] if read else ['MOTGoggles', 'MOTNoMask'])
            if missing and read:
                tokens.pop()
            writer.symbol(symbol, 0x1000+len(text), 4*len(tokens), binding=2 if weak else 1)
            for token in tokens:
                text.extend(u32(0x2000+len(rodata)))
                rodata.extend(token.encode()+b'\0')
    writer.section('.text', bytes(text), address=0x1000, flags=6)
    writer.section('.rodata', bytes(rodata), address=0x2000)
    if alias:
        writer.symbol('alias', 0x1000, 4)
    return ELF(writer.build())


class EnumStreams(unittest.TestCase):
    def setUp(self):
        self.owner = dict(namespace='dice::hfe::world', anchor=streams._ANCHOR,
                          anonymous='_GLOBAL__N_'+streams._ANCHOR, file='ModuleWorldObjTemplBF.cpp')
        self.headers = {streams.SOURCES[0]: (_CONTROL+_SIMPLE).encode(), 'Core/StringUtil.h': _HELPERS}

    def generate(self, **kw):
        with patch.object(streams, '_TYPES', ('ControlPointType', 'MaskObjectType')):
            return streams.generate(binary(**kw), self.owner, self.headers)

    def test_namespace_and_anonymous_operator_do_not_change_parameter_scope(self):
        decl, code, symbols = self.generate()
        self.assertLess(decl.index('enum MaskObjectType'), decl.index('namespace world'))
        self.assertLess(decl.index('namespace world'), decl.index('enum ControlPointType'))
        self.assertIn('CPAreaValue = 16', decl)
        self.assertIn('namespace {\nstd::ostream& operator<<', code)
        self.assertIn('case CPObjectSpawner: stream << "CPObjectSpawner"; break;', code)
        self.assertIn('token == "MOTGoggles" || token == "Goggles"', code)
        self.assertEqual(len(symbols), 4)
        self.assertIn('dice::hfe::world::(anonymous namespace)::operator>>'
                      '(std::istream&, dice::hfe::world::ControlPointType&)', symbols.values())
        self.assertIn('dice::hfe::world::operator<<(std::ostream&, dice::hfe::MaskObjectType)', symbols.values())

    def test_full_signature_set_is_unique(self):
        names = {streams._symbol(name, r, self.owner['anonymous'])[0] for name in streams._TYPES for r in (0, 1)}
        self.assertEqual(len(names), 38)
        self.assertIn('_ZN4dice3hfe5worldlsERSoNS0_7KitTypeE', names)
        self.assertIn('_ZN4dice3hfe5worldrsERSiRNS1_10TargetTypeE', names)
        self.assertIn('_ZN4dice3hfe5world54_GLOBAL__N__ZN4dice3hfe5world17addConstantHelperERKSsj'
                      'lsERSoNS1_16ControlPointTypeE', names)

    def test_incomplete_or_ambiguous_evidence_stops_the_whole_family(self):
        for option in ('alias', 'weak', 'missing'):
            with self.subTest(option=option), self.assertRaises(ValueError):
                self.generate(**{option: True})
        self.owner['anonymous'] += 'x'
        with self.assertRaises(ValueError):
            self.generate()

    def test_no_guessing_duplicate_or_line_sensitive_definitions(self):
        for source in (_CONTROL+_SIMPLE*2, _SIMPLE, _CONTROL+_SIMPLE.replace('stream >> token;', 'BF_ASSERT(x);')):
            self.headers[streams.SOURCES[0]] = source.encode()
            with self.assertRaises(ValueError):
                self.generate()

    def test_camera_numeric_fallback_uses_ordinary_cpp98_conversion(self):
        names = 'static const char* const names[] = {"CstA","CstB","CstC","CstD","CstE"};'
        body = streams._expand_table('CameraShakeTriggers', names, 'type',
                                     '{\n    std::string token;\n    stream >> token;\n'+names)
        self.assertIn('equalsIgnoreCase(token, "CstA") || token == formatString("%d", -1)', body)
        self.assertIn('static_cast<CameraShakeTriggers>(3)', body)
        self.assertNotIn('to_string', body)

    def test_named_cases_require_identified_values_and_preserve_distinct_reader_aliases(self):
        source = (_SIMPLE.replace('MaskObjectType', 'RadiusTriggerType').replace('case 0:', 'case MTYPersonnel:')
                  .replace('case 2:', 'case MTYPco:').replace('MOTGoggles', 'MTYPersonnel')
                  .replace('MOTNoMask', 'MTYPco').replace('token == "MTYPersonnel"', 'token == "RTAmmo"'))
        headers = {streams._HEADERS['RadiusTriggerType']: b'enum RadiusTriggerType : int { MTYPersonnel=1, MTYPco=3 };'}
        decl, writer, _, reader = streams._pair(headers, source, 'RadiusTriggerType')
        self.assertIn('MTYPersonnel = 1', decl)
        self.assertIn('stream << "MTYPersonnel"', writer)
        self.assertIn('token == "RTAmmo"', reader)
        with self.assertRaises(ValueError):
            streams._pair({}, source, 'RadiusTriggerType')
