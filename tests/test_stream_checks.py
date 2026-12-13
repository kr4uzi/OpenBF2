"""Exercise the stream diagnostic factors and isolated proposal using synthetic inputs."""
from hashlib import sha256
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import stream_checks as checks, types
from support import PACKAGE_ROOT


TARGET = PACKAGE_ROOT/'targets/bf2-linux-ia32'
PLAN = TARGET/'memstream-checks.json'
HEADER = 'IO/Stream/MemStream.h'
DEBUG = 'struct Debug {};\n'
PREDICATES = {
    'read': 'm_buffer && dest != 0', 'beginRead': 'm_buffer && dest != 0',
    'write': 'm_buffer && src != 0', 'beginWrite': 'm_buffer && src != 0',
    'endRead': 'result != 0', 'endWrite': 'result != 0', 'setMaxSize': '!m_buffer',
}


def fingerprint(text):
    return sha256(text.encode()).hexdigest()


def snippet():
    # Include the literal rewrite anchors and synthetic surrounding statements.
    # Deliberately interleave unrelated functions and vary method order.
    pieces = ['#include "MemStream.h"']
    for method in ('endWrite', 'beginRead', 'untouched', 'write', 'endRead',
                   'setMaxSize', 'read', 'beginWrite'):
        pieces.append('int MemStream::'+method+'()\n{')
        if method in ('read', 'write'):
            pieces.extend(('    if (!n)', '        return 0;'))
        if method == 'read':
            pieces.extend(('    unsigned int count = m_size - m_position;',
                           '    if (m_position + n <= m_size)', '        count = n;'))
        if method == 'write':
            pieces.extend(('    if (m_sizeLimit) return 2;', '    {',
                           '        unsigned int grown = m_maxSize + 2 * n;',
                           '        if (m_maxSize >= n)', '            grown = 2 * m_maxSize;',
                           '        setMaxSize(grown);', '    }'))
        if method in ('read', 'write', 'beginRead', 'beginWrite', 'untouched'):
            pieces.append('    memcpy(left, right, width);')
        pieces.extend(('    observe();', '    return 1;', '}', ''))
    return '\n'.join(pieces)


def body(text, method):
    head = 'int MemStream::'+method+'()\n{'
    start = text.index(head)+len(head)
    return text[start:text.index('\n}', start)]


class StreamChecks(unittest.TestCase):
    def setUp(self):
        self.text = snippet()
        self.sources = {checks.SOURCE: self.text, checks.HEADER: DEBUG, 'unrelated.cpp': 'void other();'}
        self.enterContext(patch.object(checks, 'SOURCE_PIN', fingerprint(self.text)))
        self.enterContext(patch.object(checks, 'HEADER_PIN', fingerprint(DEBUG)))

    def test_orthogonal_factors_and_placement(self):
        saved = self.sources.copy()
        for enabled in (False, True):
            for branches in (False, True):
                with self.subTest(enabled=enabled, branches=branches):
                    result = checks.candidate(self.sources, checks=enabled, branches=branches)
                    self.assertEqual(self.sources, saved)
                    if not enabled and not branches:
                        self.assertEqual(result, self.text)
                    self.assertEqual(result.count('#include "../../Core/Debug.h"'), int(enabled))
                    self.assertEqual(result.count('static const bool streamChecks = false;'), int(enabled))
                    self.assertEqual(result.count('Debug(DebugTypeAssert,'), len(PREDICATES)*enabled)
                    for method, predicate in PREDICATES.items():
                        block = body(result, method)
                        self.assertEqual(block.count('if (streamChecks && !('+predicate+'))'), int(enabled))
                        self.assertEqual(block.count('__FILE__, __LINE__, "'+predicate+'"'), int(enabled))
                        self.assertEqual(block.count('observe();'), 1)
                        if enabled and method in ('read', 'write'):
                            self.assertTrue(block.startswith('\n    if (!n)\n        return 0;\n    if (streamChecks'))
                            following = 'm_sizeLimit' if method == 'write' else 'unsigned int count'
                            self.assertLess(block.index('Debug('), block.index(following))
                    self.assertEqual(body(result, 'untouched'), body(self.text, 'untouched'))
                    self.assertEqual('m_position + n <= m_size ? n : m_size - m_position;' in
                                     body(result, 'read'), branches)
                    write = body(result, 'write')
                    self.assertEqual('if (m_maxSize < n)' in write, branches)
                    self.assertEqual('setMaxSize(m_maxSize + 2 * n);' in write, branches)
                    self.assertEqual('setMaxSize(2 * m_maxSize);' in write, branches)
                    self.assertEqual('setMaxSize(grown);' in write, not branches)

    def test_pin_drift_or_missing_dependency_rejected_even_with_both_factors_off(self):
        for name in (checks.SOURCE, checks.HEADER):
            for missing in (False, True):
                with self.subTest(name=name, missing=missing), self.assertRaisesRegex(ValueError, 'changed'):
                    sources = self.sources.copy()
                    if missing:
                        del sources[name]
                    else:
                        sources[name] += '\n'
                    checks.candidate(sources, checks=False, branches=False)

    def test_no_crossover_or_changed_early_return(self):
        for changed in (self.text.replace('::beginRead()\n{', '::beginRead();'),
                        self.text.replace('::endWrite()\n{', '::endWrite() { return 0; }'),
                        self.text.replace('\n}', '', 1),
                        self.text.replace('if (!n)', 'if (n)', 1)):
            with self.assertRaises(ValueError):
                checks.assertions(changed)

    def test_reject_repeated_application_and_changed_anchors(self):
        for text in (self.text+self.text, self.text.replace('MemStream.h', 'different.h'),
                     self.text.replace('::endRead(', '::endWrite('), checks.assertions(self.text)):
            with self.subTest(prefix=text[:40]), self.assertRaises(ValueError):
                checks.assertions(text)
        for text in (self.text+self.text, self.text.replace('count = n;', 'count = 1;'),
                     self.text.replace('setMaxSize(grown);', 'other(grown);'), checks.expressions(self.text)):
            with self.assertRaises(ValueError):
                checks.expressions(text)

    def test_proposal_persists_final_definition_only_for_checks_plan(self):
        previous = TARGET/'memstream-refined.json'
        plan = json.loads(PLAN.read_bytes())
        self.assertEqual(plan, dict(json.loads(previous.read_bytes()), refinement='stream-checks'))
        root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        config = SimpleNamespace(root=root, path=Path)
        prefix = 'fixture/'
        raw = {**self.sources, checks.SOURCE: '// before header generation\n',
               HEADER: 'class Stream;\n', types.type_refinements.IDS: '// initial\n'}
        for name, text in raw.items():
            path = root/prefix/name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        doc = dict(program='fixture', program_sha256='linked', language='c++', includes=['fixture'],
                   units={plan['unit']: prefix+checks.SOURCE},
                   pins={prefix+k: fingerprint(v) for k, v in raw.items()})

        def refine(item, proposed, interface):
            proposed[types.type_refinements.IDS] = '// generated identifiers\n'

        self.enterContext(patch.object(types.profiles, 'component', return_value=(doc, [])))
        self.enterContext(patch.object(types, 'inspect', return_value=dict(original='linked')))
        self.enterContext(patch.object(types.type_header, 'generate', return_value=('class Stream {};', self.text, {})))
        self.enterContext(patch.object(types.type_refinements, 'stream', side_effect=refine))
        prior = types.proposal(config, previous)
        result = types.proposal(config, PLAN)
        expected = checks.candidate(self.sources)
        self.assertNotEqual(prior.folder, result.folder)
        self.assertEqual((prior.folder/'definition.cpp').read_text(), self.text)
        self.assertEqual((result.folder/'definition.cpp').read_text(), expected)
        self.assertEqual(result.proposed[checks.SOURCE], expected)
        self.assertEqual(result.sources, raw)
        self.assertEqual((result.folder/'Ids.h').read_text(), '// generated identifiers\n')
        report = json.loads((result.folder/'proposal.json').read_bytes())
        self.assertEqual(report['after'][checks.SOURCE], fingerprint(expected))
        self.assertEqual(report['before'][checks.SOURCE], fingerprint(raw[checks.SOURCE]))
        self.assertEqual((report['scope'], report['status']), ('isolated', 'candidate'))
        self.assertEqual((root/prefix/checks.SOURCE).read_text(), raw[checks.SOURCE])
        doc['units'][plan['unit']] = prefix+'unrelated.cpp'
        with self.assertRaisesRegex(ValueError, 'diagnostic unit'):
            types.proposal(config, PLAN)
