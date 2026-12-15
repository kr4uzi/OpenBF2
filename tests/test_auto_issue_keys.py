import unittest

from recon.auto_issue_keys import identify, key
from recon.util import digest


class IssueKeys(unittest.TestCase):
    def setUp(self):
        self.first = dict(unit='3:1', symbol='3:21', prototype='ns::Widget::show()')
        self.second = dict(unit='3:2', symbol='3:22', prototype='ns::Other::show()')
        self.path = 'src/Common/Display.h'
        self.dep = dict(path='/checkout/'+self.path, sha256='a'*64)
        self.diagnostic = '+0x1a R_386_PC32 different: expected 0xab, got _ZN2ns12displayCountEv'
        self.row = dict(dependencies={'h': self.dep, 'sys': 'kit'}, diagnostics=self.diagnostic)
        self.report = dict(status='parked', header_request='inline unsigned int displayCount();')

    def isolated(self, row=None, report=None, kind='type'):
        a, b = [identify(i, row or self.row, report or self.report, kind)
                for i in (self.first, self.second)]
        self.assertNotEqual(a[0], b[0])
        self.assertIsNone(a[2])
        self.assertIsNone(b[2])

    def test_helper_requires_relocation_and_shared_header(self):
        a = identify(self.first, self.row, self.report, 'type')
        other = dict(self.report, header_request='Please inline ns::displayCount() here.')
        b = identify(self.second, self.row, other, 'type')
        self.assertEqual(a, b)
        self.assertEqual(a[1:], ('ns::displayCount()', self.path))
        self.assertEqual(a[:2], key(self.first, self.row, self.report, 'type'))
        for name in ('displayCount(x)', 'obj.displayCount()', 'wrong::displayCount()', 'otherCount()'):
            self.isolated(report=dict(self.report, header_request='inline '+name))
        for diagnostic in ('', self.diagnostic.replace('PC32', '32'), self.diagnostic.replace('ns12', 'ns11'),
                           self.diagnostic+'\n'+self.diagnostic[:-1]+'i'):
            self.isolated(row=dict(self.row, diagnostics=diagnostic))
        self.isolated(row=dict(self.row, dependencies={'a': self.dep, 'b': dict(self.dep, path='src/Display.h')}))
        different = dict(self.row, dependencies={'b': dict(self.dep, sha256='b'*64)})
        self.assertNotEqual(a[0], identify(self.second, different, self.report, 'type')[0])

    def test_explicit_base_and_virtual_have_same_identity(self):
        report = dict(self.report, header_request='Check Display::show() as a base declaration.')
        a = identify(self.first, self.row, report, 'dispatch')
        self.assertEqual(a[1:], ('ns::Display::show()', self.path))
        for text in ('// matching virtual in Display\nvirtual bool show();',
                     '// Display base slot 3\nvirtual bool show();',
                     'bool Other::show(); Verify the virtual declaration in Display.'):
            self.assertEqual(a, identify(self.second, self.row, dict(report, header_request=text), 'dispatch'))
        for text in ('virtual bool show();', 'Display::show(int);', 'Display::show() const;',
                     'matching virtual in Display/Second\nvirtual bool show();',
                     'Display::other();', 'Display::show() and Second::show();',
                     'foreign::Display::show()', 'Display::show() or Display::show(int);'):
            self.isolated(report=dict(report, header_request=text), kind='dispatch')
        for proto in ('ns::Other::show(int)', 'ns::Other::show() const', 'ns::Other::Other()'):
            self.assertIsNone(identify(dict(self.second, prototype=proto), self.row, report, 'dispatch')[2])

    def test_ambiguous_helpers_or_different_mapped_overloads(self):
        report = dict(self.report, header_request='inline displayCount() and displayState()')
        row = dict(self.row, diagnostics=self.diagnostic+'\n'+self.diagnostic.replace('Count', 'State'))
        self.isolated(row, report)
        a = identify(self.first, self.row, self.report, 'type')
        overloaded = dict(self.second, prototype='ns::Other::show(int)')
        self.assertNotEqual(a[0], identify(overloaded, self.row, self.report, 'type')[0])

    def test_stale_missing_and_untrusted_evidence(self):
        pin = digest({self.dep['path']: self.dep['sha256']})
        good = dict(self.report, worker_inputs=dict(headers=pin))
        self.assertEqual(key(self.first, self.row, good, 'type'), key(self.first, self.row, self.report, 'type'))
        self.isolated(report=dict(good, worker_inputs=dict(headers='b'*64)))
        self.isolated(report=dict(good, status='exact'))
        self.isolated(report=dict(good, symbol='3:50'))
        self.isolated(kind='body')
        self.isolated(row=dict(self.row, dependencies={}))
        self.isolated(row=dict(self.row, diagnostics='x'*65536+self.diagnostic))
        for text in (None, {}, 'inline displayCount()\x1b', 'inline displayCount()'+'x'*4096):
            self.isolated(report=dict(self.report, header_request=text))
        for dep in (dict(self.dep, sha256='?'), dict(self.dep, path='/private/Display.h'),
                    dict(self.dep, path='src/../Display.h')):
            self.isolated(row=dict(self.row, dependencies={'x': dep}))
