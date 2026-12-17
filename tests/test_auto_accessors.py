"""Local accessor trials must be based on matched writers and mapped readers."""
import unittest

from recon import auto_accessors as accessors


class Accessors(unittest.TestCase):
    def setUp(self):
        header = 'namespace n {\nstruct T {\n'
        code = 'namespace n {\n'
        slots, items, rows = {}, [], {}
        for index, name in enumerate(('alpha', 'beta')):
            header += f'    unsigned char m_{name}; // +0x{4+index:X}\n'
            for kind in ('get', 'set'):
                method = 'T::'+kind+name.title()
                read = kind == 'get'
                sid = f'3:{len(slots)+1}'
                marker = slots[sid] = 'slot_'+sid.replace(':', '_')
                items.append(dict(symbol=sid, unit='3:10', prototype='n::'+method+('() const' if read else '(bool)')))
                rows[sid] = dict(state='different' if read else 'exact', dependencies={'/checkout/src/T.h': {}})
                sig = 'bool '+method+'() const' if read else 'void '+method+'(bool v)'
                body = f'return m_{name} != 0;' if read else f'm_{name} = v;'
                code += f'{sig} /* recon:{marker} */ {{ {body} }} /* end:{marker} */\n'
        self.rows = rows
        self.plan = dict(profile={}, units={'3:10': 'src/T.cpp'}, pilot=[], remainder=items,
                         description=dict(units={'3:10': dict(bodies=slots)}))
        self.files = {'src/T.h': header+'};\n}\n', 'src/T.cpp': code+'}\n'}

    def test_group_changes_only_the_declarations_and_getters(self):
        _, _, trial, _ = accessors.propose(self.plan, self.rows, self.files)
        self.assertEqual(trial['symbols'], ['3:1', '3:3'])
        self.assertEqual(trial['definition'], self.files['src/T.cpp'].replace(' != 0;', ';'))
        self.assertEqual(trial['changes']['src/T.h'], self.files['src/T.h'].replace('unsigned char', 'bool'))
        self.rows['3:2']['state'] = 'different'
        self.assertEqual(accessors.propose(self.plan, self.rows, self.files)[2]['symbols'], ['3:3'])

    def test_ambiguous_fields_changed_writers_and_missing_evidence_are_skipped(self):
        for name, old, new in [('src/T.h', 'unsigned char', 'int'), ('src/T.h', '+0x', 'unknown'),
                               ('src/T.cpp', ' = v;', ' = !v;'), ('src/T.cpp', ' != 0;', ' > 0;')]:
            files = self.files | {name: self.files[name].replace(old, new)}
            self.assertIsNone(accessors.propose(self.plan, self.rows, files))
        self.plan['experiments'] = {'3:10': True}
        self.assertIsNone(accessors.propose(self.plan, self.rows, self.files))
