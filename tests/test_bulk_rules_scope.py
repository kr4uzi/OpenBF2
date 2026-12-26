"""A reply is judged on what it changes: every file it changes is read by a unit which the judge compiles and checks,
and the rules take their macros from every unit which reads a changed file."""
from pathlib import Path
import tempfile
import threading
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import bulk, bulk_rules, bulk_work


def symbol(name, size=40, binding=1):
    return SimpleNamespace(name=name, kind=2, section=1, size=size, binding=binding, value=0)


class Image:
    def __init__(self, *symbols):
        self.symtab = list(symbols)


ORIGINAL = Image(symbol('_Z1fv', 40), symbol('_Z1gv', 60), symbol('_Z1hv', 60))
F = '#include "F.h"\n#include "../C/Common.h"\nint f()\n{\n    return 1;\n}\n'
G = '#include "Port.h"\n#include "../C/Common.h"\nint g()\n{\n    return 2;\n}\n\nint h()\n{\n    return 3;\n}\n'
PORT = '#define ATTR(x) __attribute__(x)\n'
COMMON = 'int common();\n'


class Scope(unittest.TestCase):
    """Unit u reads A/F.cpp, A/F.h and C/Common.h. Unit v reads B/G.cpp, B/Port.h, whose macro holds an attribute,
    and C/Common.h."""

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        tree = self.root/'state/bulk/tree'
        for name, text in (('A/F.cpp', F), ('A/F.h', 'int f();\n'), ('B/G.cpp', G), ('B/Port.h', PORT),
                           ('C/Common.h', COMMON)):
            (tree/'src'/name).parent.mkdir(parents=True, exist_ok=True)
            (tree/'src'/name).write_text(f'#line 1 "{name}"\n'+text)
        config = SimpleNamespace(root=self.root, data={}, compile_workers=1)
        corpus = object.__new__(bulk.Corpus)
        corpus.config, corpus.root, corpus.printed = config, tree, {}
        corpus._closures, corpus._hashes, corpus._lock = {}, {}, threading.Lock()
        self.snapshot = snapshot = object.__new__(bulk.Snapshot)
        snapshot.corpus = corpus
        snapshot.units = dict(u=dict(name='src/A/F.cpp', record='33:1', origin='reference', set='cpp', path='src/A/F.cpp'),
                              v=dict(name='src/B/G.cpp', record='33:2', origin='reference', set='cpp', path='src/B/G.cpp'))
        snapshot.builds = dict(u=dict(status='ok', folder=Path('before-u'), object_sha256='u'),
                               v=dict(status='ok', folder=Path('before-v'), object_sha256='v'))
        snapshot.scores = dict(u=[['_Z1fv', 1, 40, 'different', 50.0]],
                               v=[['_Z1gv', 2, 60, 'different', 70.0], ['_Z1hv', 3, 60, 'exact', 100.0]])
        snapshot.exact = bulk.exact(snapshot.scores)
        self.planner = SimpleNamespace(snapshot=snapshot, corpus=corpus, image=ORIGINAL)
        self.job = dict(kind='match', unit='u', functions=[(1, '_Z1fv', 1, 40, 50.0, 's')])
        self.objects = {'before-u': Image(symbol('_Z1fv', 40)), 'after-u': Image(symbol('_Z1fv', 40)),
                        'before-v': Image(symbol('_Z1gv', 60), symbol('_Z1hv', 60)),
                        'after-v': Image(symbol('_Z1hv', 60))}
        self.compiled = []

    def compile_all(self, corpus, units, overlay=None, area=None):
        self.compiled.append(sorted(units))
        return {key: dict(status='ok', folder=Path('after-'+key), object_sha256='x') for key in units}

    def score(self, corpus, units, builds, cached=False):
        rows = dict(u=[['_Z1fv', 1, 40, 'different', 90.0]], v=[['_Z1hv', 3, 60, 'exact', 100.0]])
        return {key: rows[key] for key in builds}

    def stand_ins(self):
        # The build host and the judge of functions.
        self.enterContext(patch.object(bulk, 'compile_all', side_effect=self.compile_all))
        self.enterContext(patch.object(bulk, 'score', side_effect=self.score))
        self.enterContext(patch.object(bulk_rules.ELF, 'read', side_effect=lambda path: self.objects[path.parent.name]))
        self.enterContext(patch.object(bulk_work, '_tried', return_value={}))
        self.enterContext(patch.object(bulk, 'log'))

    def test_a_file_which_no_unit_of_the_job_reads_is_refused(self):
        self.stand_ins()
        g = 'int g()\n{\n    return 2;\n}\n\n'
        reply = {'A/F.cpp': [dict(old='    return 1;\n', new='    return 1+0;\n')], 'B/G.cpp': [dict(old=g, new='')]}
        good, detail, *_ = bulk_work.judge(self.planner, self.job, reply, self.root/'state/bulk/trial/0')
        # The deletion of g, a function of the original which only v defines, never reaches the gate.
        self.assertEqual((good, detail, self.compiled), (False, 'rule: B/G.cpp is read by no unit of the job; change '
                                                                'only files which its units read', []))
        # The block of the other file is refused on its own, so the reduced trial tries the rest.
        self.assertEqual(bulk_rules.refused(self.snapshot, reply, {'u'}), reply['B/G.cpp'])
        good, detail, *_ = bulk_work.judge(self.planner, self.job, {'A/F.cpp': reply['A/F.cpp']},
                                           self.root/'state/bulk/trial/0')
        self.assertEqual((good, detail, self.compiled), (True, 'f 50.0% to 90.0%', [['u']]))

    def test_a_file_spelled_in_another_case_is_no_file_of_the_unit(self):
        rows = [dict(old='    return 1;\n', new='    return 2;\n')]
        found = bulk_rules.added(self.snapshot, {'a/f.cpp': rows}, {'u'})
        # On a file system which tells names apart the edit does not apply, which the trial reports.
        self.assertIn(found, ('', 'rule: a/f.cpp is read by no unit of the job; change only files which its units '
                                  'read'))
        self.assertEqual(found == '', not (self.snapshot.corpus.root/'src/a/f.cpp').exists())
        self.assertEqual(bulk_rules.added(self.snapshot, {'A/F.cpp': rows}, {'u'}), '')

    def test_a_macro_of_a_construct_is_refused_in_a_file_of_another_unit(self):
        reply = {'A/F.cpp': [dict(old='    return 1;\n', new='    return 1+0;\n')],
                 'B/G.cpp': [dict(old='int g()\n', new='ATTR((noinline)) int g()\n')]}
        self.assertEqual(bulk_rules.added(self.snapshot, {'B/G.cpp': reply['B/G.cpp']}, {'v'}),
                         'rule: macro `ATTR` of a construct in B/Port.h at B/G.cpp:3')
        self.assertEqual(bulk_rules.added(self.snapshot, reply, {'u'}),
                         'rule: B/G.cpp is read by no unit of the job; change only files which its units read; '
                         'macro `ATTR` of a construct in B/Port.h at B/G.cpp:3')

    def test_a_header_which_another_unit_reads_takes_the_macros_of_that_unit(self):
        # u does not read B/Port.h, but v reads it before the shared header.
        reply = {'C/Common.h': [dict(old=COMMON, new='ATTR((noinline)) int common();\n')]}
        self.assertEqual(bulk_rules.added(self.snapshot, reply, {'u'}),
                         'rule: macro `ATTR` of a construct in B/Port.h at C/Common.h:1')
        self.assertEqual(bulk_rules.added(self.snapshot, {'C/Common.h': [dict(old=COMMON, new='int common(int);\n')]},
                                          {'u'}), '')

    def test_a_new_header_counts_as_read_when_the_reply_includes_it(self):
        include = dict(old='#include "F.h"\n', new='#include "F.h"\n#include "New.h"\n')
        header = dict(old='', new='#pragma once\nint added();\n')
        reply = {'A/F.cpp': [include], 'A/New.h': [header]}
        self.assertEqual(bulk_rules.added(self.snapshot, reply, {'u'}), '')
        self.assertEqual(bulk_rules.added(self.snapshot, {'A/New.h': [header]}, {'u'}),
                         'rule: A/New.h is read by no unit of the job; change only files which its units read')
        # Each block is judged with the files which the whole reply makes the units read.
        refused = dict(old='    return 1;\n', new='    __asm__("nop");\n    return 1;\n')
        reply['A/F.cpp'].append(refused)
        self.assertEqual(bulk_rules.refused(self.snapshot, reply, {'u'}), [refused])


if __name__ == '__main__':
    unittest.main()
