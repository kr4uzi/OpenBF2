"""Generated classes need independent evidence and the ordinary source judge."""
from copy import deepcopy
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import auto_binding_subset as subset, auto_console as console, auto_console_enroll as enroll
from recon import auto_console_queue as queue, auto_binding_streams as streams
from recon.util import digest


class Selection(unittest.TestCase):
    def test_only_known_reference_and_original_pairs(self):
        path = 'Game/Main/GameConsole.cpp'
        self.assertEqual(subset.destination(path, 'ModuleBF2.cpp'), 'Game/Main/ModuleBF2.cpp')
        self.assertEqual(subset.destination(path, 'GameConsole.cpp'), path)
        self.assertIsNone(subset.destination(path, 'ModuleGameLogic.cpp'))
        self.assertIsNone(subset.destination('Other/GameConsole.cpp', 'ModuleBF2.cpp'))

    def test_filter_before_bounding_and_restore_original_order(self):
        data = [dict(number=i, sizes={'hook': i}) for i in range(1, 200)]
        methods = {i: 'isObjectActive() executeObjectMethod()' for i in range(1, 200)}
        methods[199] = 'isObjectActive()'
        owner = dict(anchor=console._CONSTANT)
        headers = {console._SOURCES[console._CONSTANT]: b''}
        with patch.object(subset.dispatch, 'generate', return_value=('', methods, {198, 197})):
            rows = subset.supported(None, owner, headers, data)
        self.assertEqual([r['number'] for r in rows], list(range(165, 197)))

    def test_large_file_uses_ordinary_mapped_slot_and_rejects_unproven_layouts(self):
        rows = {i: dict(number=i, hooks={'hook': '3:'+str(100+i)}) for i in range(1, 585)}
        owner = dict(unit='3:1', classes=rows)
        code = b'namespace a { bool Module::init() { return true; } }\n'
        prototype = 'a::Module::init()'
        details = dict(coverage=dict(constructors=1, active=1, dispatch=1, unresolved_layouts=0),
                       lifecycle={'3:2': prototype}, initializers={'init': '3:4'},
                       registration_blockers={}, unresolved_layouts=[])
        population = {'3:2': dict(symbol='3:2', unit='3:1', prototype=prototype, address=100, size=6)}
        index = {(100, prototype): {'Code/BF2/Core/ModuleRegistry.cpp'}}
        args = dict(owner=owner, selected=[rows[17]], data=code, details=details,
                    population=population, index=index, spans=[], partial=True)
        text, slots, items, spans = enroll.proposal(**args)
        self.assertEqual(slots, {'3:2': 'slot_3_2'})
        self.assertEqual(spans, [(100, 6)])
        self.assertIn(b'/* recon:slot_3_2 */', text)
        for changes in (dict(partial=False), dict(index={}), dict(selected=[rows[17], rows[17]]),
                        dict(selected=[dict(rows[17], hooks={'hook': '3:2'})]),
                        dict(details=dict(details, unresolved_layouts=[17])),
                        dict(details=dict(details, registration_blockers={'17': 'unknown'})),
                        dict(data=code+b'// unresolved layout\n'), dict(population={})):
            with self.subTest(changes=list(changes)):
                with self.assertRaises(ValueError):
                    enroll.proposal(**(args | changes))

    def test_factory_names_addresses_and_ids_must_agree(self):
        text = b'''void ModuleBF2::getClassList(std::vector<ClassRegInfo>& out) {
out.push_back(ClassRegInfo{CID_GameServer, "server", &GameServer::create});
#if !DEDICATED
out.push_back(ClassRegInfo{CID_GameClient, "client", &GameClient::create});
#endif
out.push_back(ClassRegInfo{world::CID_PlayerManager, "player", &world::PlayerManager::create});
}
void ModuleBF2::getSingletonList(std::vector<SingletonRegInfo>&) {}'''
        headers = {'Core/ModuleRegistry.cpp': text, 'Core/Ids.h': b'''const unsigned int CID_GameServer=7;
const unsigned int CID_PlayerManager=9;'''}
        w = Writer(2)
        code = b''.join(b'\xb8'+u32(name)+b'\xa1'+u32(cid)+b'\xc7\x45\xa0'+u32(factory)
                        for name, cid, factory in ((0x2000,0x3000,0x1100),(0x2007,0x3004,0x1101)))
        section = w.section('.text', code+bytes.fromhex('5589e55dc3')+bytes(300), address=0x1000, flags=6)
        w.section('.rodata', b'server\0player\0', address=0x2000, flags=2)
        data = w.section('.data', u32(7)+u32(9), address=0x3000, flags=3)
        prefix = '_ZN4dice3hfe'
        w.symbol(prefix+'9ModuleBF212getClassListERSt6vectorINS0_12ClassRegInfoESaIS3_EE', 0x1000, len(code),
                 binding=1, kind=2, section=section)
        w.symbol(prefix+'9ModuleBF216getSingletonListERSt6vectorINS0_16SingletonRegInfoESaIS3_EE', 0x1000+len(code),
                 5, binding=1, kind=2, section=section)
        for i, (name, cid) in enumerate((('10GameServer', '14CID_GameServer'),
                                         ('5world13PlayerManager', '5world17CID_PlayerManager'))):
            w.symbol(prefix+name+'6createEjPNS0_5IBaseE', 0x1100+i, 1, binding=2, kind=2, section=section)
            w.symbol(prefix+cid+'E', 0x3000+4*i, 4, binding=1, kind=1, section=data)
        image = ELF(w.build())
        rows, bindings = subset._records(image, headers)
        self.assertEqual(set(bindings), {'classes','singletons'})
        self.assertEqual(len(rows), 2)
        self.assertIn('world::PlayerManager::create', rows[1])
        for before, after in ((b'player', b'other'), (b'CID_GameServer=7', b'CID_GameServer=8'),
                              (b'world::PlayerManager', b'PlayerManager')):
            with self.assertRaises(ValueError):
                subset._records(image, {k: v.replace(before, after) for k, v in headers.items()})


class Conversions(unittest.TestCase):
    def test_pinned_conversion_template_is_type_specific_and_selective(self):
        definitions = {
            'BF2_CC_CONVERT(T, oneBasedIndex)': [
                'if (index == (oneBasedIndex))', '{', '    static T s;', '    std::istringstream in(value);',
                '    ::dice::hfe::ConsoleArgumentSlot<T> slot(s);', '    in >> slot.target();',
                '    slot.commit(!in.fail());', '    m_args[(oneBasedIndex) - 1] = reinterpret_cast<std::string*>(&s);',
                '}'],
            'BF2_CC_RETURN_AS_STRING': ['virtual std::string getReturnValueAsString() const', '{',
                    '    if (!m_hasReturnValue) return std::string();', '    std::ostringstream out;',
                    '    out << m_returnValue;', '    return out.str();', '}']}
        data = ''.join('#define '+name+' \\\n'+' \\\n'.join(lines)+'\n' for name, lines in definitions.items()).encode()
        templates = streams.macros(data)
        self.assertIsNotNone(templates)
        self.assertIsNone(streams.macros(data.replace(b'in >>', b'bad(); in >>')))
        self.assertIsNone(streams.macros(data+data))
        first = console._property(12, 'int', '')
        second = console._property(13, 'bool', '')
        edit = streams._edits(first+second, {12: {'setArgFromString'}}, templates).decode()
        self.assertTrue(edit.endswith(second))
        self.assertIn('static int arg;', edit)
        self.assertIn('in >> arg;', edit)
        self.assertNotIn('ConsoleArgumentSlot', edit)
        self.assertEqual(edit.count('if (m_hasReturnValue)'), 2)
        self.assertIsNone(streams._edits(first+first, {12: {'setArgFromString'}}, templates))


class Reuse(unittest.TestCase):
    def test_previous_private_measurements_require_same_source_inputs_and_details(self):
        cfg = SimpleNamespace(data={'reference': {'commit': 'rev'}})
        profile = {'program_sha256': 'binary'}
        owner = dict(anchor=console._PORTAL)
        selected = [dict(number=99, name='test', result='float', hooks={'a': '3:2'})]
        prior = dict(status='measured', scope='private', reference='rev', program_sha256='binary',
                     properties=selected, profile=digest(profile), source_sha256=sha256(b'input').hexdigest(),
                     coverage={'active': 1})
        original = dict(prior, scheduled=None, receipt=digest(prior))
        with patch.object(queue, '_key', return_value='key'), patch.object(queue, '_prior',
                side_effect=lambda *a: deepcopy(original)), patch.object(console.type_inventory, 'headers',
                return_value=('rev', {})), patch.object(console, 'expand') as expand:
            def attempt(data, active):
                expand.return_value = data, dict(coverage={'active': active})
                return queue._reuse(cfg, None, profile, owner, 0, selected)
            self.assertEqual(attempt(b'input', 1), prior)
            self.assertIsNone(attempt(b'other', 1))
            self.assertIsNone(attempt(b'input', 0))
            cfg.data['reference']['commit'] = 'other'
            self.assertIsNone(attempt(b'input', 1))
