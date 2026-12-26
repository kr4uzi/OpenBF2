"""Translation-unit suggestions never generate source or grant match credit."""
import json
from hashlib import sha256
from pathlib import Path
import sqlite3
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_predecessors as pred, auto_refill, auto_schedule
from recon.util import digest


KEY = '3:1'
SOURCE = 'src/T.cpp'
PROGRAM = 'a'*64


def linked(index, name, size=6, **overrides):
    return dict(dict(name=name, unit_table=3, unit_index=1, address=index*16, size=size,
                     section='.text', binding='global', unit_candidates='', symbol_table=3,
                     symbol_index=index), **overrides)


def queue():
    items = [dict(symbol='3:'+str(n), address=n*16, size=6, unit=KEY) for n in (3, 5, 6, 8)]
    profile = dict(program=pred.auto_plan.PROGRAM, program_sha256=PROGRAM)
    plan = dict(units={KEY: SOURCE}, pilot=items[:1], remainder=items[1:], profile=profile)
    rows = {i['symbol']: dict(state='different', facts=['unit '+KEY+' '+PROGRAM],
                              source_sha256='b'*64, object_sha256='c'*64, dependencies={}) for i in items}
    return SimpleNamespace(plan=plan, state=dict(files={SOURCE: 'b'*64}, snapshot='d'*64), rows=rows,
                           view=SimpleNamespace(), policy=SimpleNamespace(covered={}, scope={KEY: SOURCE}),
                           interrupted=False, replay=[])


class Predecessors(unittest.TestCase):
    def setUp(self):
        self.db = sqlite3.connect(':memory:')
        self.addCleanup(self.db.close)
        self.db.execute('CREATE TABLE functions(name TEXT, address INTEGER, coverage INTEGER, metadata TEXT)')
        self.layout = []
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()

    def add(self, n, suffix, prototype):
        r = linked(n, '_ZN1T'+suffix)
        self.db.execute('INSERT INTO functions VALUES (?, ?, 1, ?)',
                        (r['name'], r['address'], json.dumps(dict(r, alias='false', prototype=prototype))))
        self.layout.append(r)
        return r

    def tasks(self, *, rows=None, facts=(), emitted=(), positions=None, covered=None, headers=None):
        return pred.tasks(KEY, self.layout, rows or {}, facts, emitted, positions or {}, covered or {},
                          self.db, headers or {})

    def test_group_variants_by_overload_and_preserve_proven_sibling(self):
        self.add(2, 'C2Ev', 'T::T()')
        self.add(3, 'C1Ev', 'T::T()')
        self.add(4, 'C2Ei', 'T::T(int)')
        self.add(5, 'C1Ei', 'T::T(int)')
        for n in range(3):
            self.add(6+n, 'D'+str(n)+'Ev', 'T::~T()')
        work, _ = self.tasks(facts={'checks function 3:2', 'binding 3:2'})
        self.assertEqual([i['kind'] for i in work], ['constructor', 'constructor', 'destructor'])
        self.assertEqual([m['status'] for m in work[0]['members']], ['verified', 'missing'])
        self.assertEqual([m['variant'] for m in work[2]['members']], ['D0', 'D1', 'D2'])
        self.assertEqual([m['prototype'] for m in work[1]['members']], ['T::T(int)']*2)

    def test_listing_must_agree_with_original(self):
        self.add(2, 'D1Ev', 'T::~T()')['symbol_index'] = 7
        work, _ = self.tasks()
        self.assertEqual(work[0]['action'], 'resolve prototype')
        self.assertIsNone(work[0]['members'][0]['prototype'])

    def test_missing_body_requires_object_and_no_verified_fact_or_binding(self):
        r = self.add(2, '1fEv', 'T::f()')
        for settings, status in ((dict(facts={'binding 3:2'}), 'unmarked'),
                                 (dict(emitted={r['name']}), 'unmarked'),
                                 (dict(emitted=None), 'unknown'), ({}, 'missing')):
            work, _ = self.tasks(**settings)
            self.assertEqual(work[0]['members'][0]['status'], status)
        self.assertFalse(self.tasks(covered={'3:2': KEY})[0])

    def test_declaration_records_only_unique_location_and_content_pin(self):
        q = queue()
        q.root = self.root
        body = b'class T { public:\n void f();\n };\n'
        name = 'src/T.h'
        path = self.root/'current'/name
        path.parent.mkdir(parents=True)
        path.write_bytes(body)
        q.state['files'][name] = pin = sha256(body).hexdigest()
        self.add(2, '1fEv', 'T::f()')
        hints = pred._declarations(q, SOURCE)
        work, _ = self.tasks(headers=hints)
        self.assertEqual(work[0]['declaration_hint'], dict(path=name, sha256=pin, line=2))
        self.assertEqual(work[0]['action'], 'recover definition')
        hints['T'][2].append(hints['T'][2][0])
        self.assertIsNone(self.tasks(headers=hints)[0][0]['declaration_hint'])
        path.write_bytes(body+b' ')
        self.assertEqual(pred._declarations(q, SOURCE), {})

    def test_missing_earlier_and_later_have_different_scope(self):
        for n in (2, 3, 4, 5):
            self.add(n, '2f'+str(n)+'Ev', 'T::f'+str(n)+'()')
        rows = {'3:3': dict(state='different'), '3:4': dict(state='different')}
        work, waiting = self.tasks(rows=rows, positions={'3:4': 0})
        self.assertEqual([t['waiting_bytes'] for t in work], [6, 6, 0])
        self.assertEqual(work[1]['action'], 'resolve queued predecessor')
        self.assertEqual(waiting[0]['position'], 0)
        self.assertEqual(self.tasks(rows=rows, positions={'3:4': 0}, covered={'3:4': KEY})[1], [])

    def test_extra_or_inverted_definitions_are_separate_from_missing_bodies(self):
        layout = [linked(1, 'first'), linked(2, 'second'), linked(3, 'target')]
        targets = [dict(symbol='3:3', address=48)]
        obj = SimpleNamespace(section=lambda _: SimpleNamespace(name='.text'), symtab=[
            SimpleNamespace(value=n, name=name, kind=2, binding=1, section=1, size=4)
            for n, name in enumerate(('second', 'extra', 'first', 'target', 'later'))])
        pred._prefixes(obj, layout, targets)
        self.assertEqual(targets[0]['extra_before'], ['extra'])
        self.assertTrue(targets[0]['different_order'])

    def test_rank_only_open_earlier_siblings_in_the_same_file(self):
        q = queue()
        with patch.object(pred, '_positions', return_value={'3:6': 0}):
            self.assertEqual(pred.demand(q), {'3:3': 6, '3:5': 6})
            q.plan['pilot'][0]['unit'] = '3:99'
            self.assertEqual(pred.demand(q), {'3:5': 6})
            q.rows['3:5']['state'] = 'exact'
            self.assertEqual(pred.demand(q), {})
            q.rows['3:5']['state'] = 'different'
            q.policy.covered['3:6'] = KEY
            self.assertEqual(pred.demand(q), {})
        self.assertEqual(pred.demand(q), {})

    def test_dependency_and_recovery_rank_still_apply(self):
        item = dict(unit=KEY, symbol='3:1', size=7, calls=0, headers=0, unresolved=0)
        for sample in (None, dict(group=0, file=1, body=1)):
            a = dict(item, sample=sample, independent=True)
            b = dict(a, predecessor_bytes=84)
            heavy = dict(b, independent=False, sample=dict(sample, group=1) if sample else None)
            self.assertLess(auto_schedule.rank(b), auto_schedule.rank(a))
            self.assertLess(auto_schedule.rank(a), auto_schedule.rank(heavy))
            self.assertLess(auto_schedule.rank(dict(a, needed_by=['3:7'])), auto_schedule.rank(b))

    def test_stalled_file_refill_prefers_an_eligible_predecessor(self):
        q = queue()
        q.eligible = lambda: []
        q.policy.direct, q.policy.owners = {'3:3': set()}, None
        q.state['finished'] = {}
        q.refresh = lambda: setattr(q, 'ready', [dict(symbol=sid, unit=KEY) for sid in q.policy.refill])
        def score(policy, q, item, parked):
            sid = item['symbol']
            if sid in ('3:3', '3:8'):
                return (False, False, False, -item['address'], sid)
        with patch.object(pred, '_positions', return_value={'3:6': 0}), patch.object(auto_refill, '_candidate', score):
            self.assertEqual(auto_refill.replenish(q.policy, [q]), {'3:3': KEY})
        with patch.object(auto_refill, '_candidate', score):
            self.assertEqual(auto_refill.replenish(q.policy, [q]), {'3:8': KEY})

    def test_inventory_distinguishes_a_missing_receipt_from_a_corrupt_one(self):
        q = queue()
        config = SimpleNamespace(root=self.root)
        for error, expected in ((pred.auto_data.MissingReceipt('absent'), [KEY]),
                                (pred.ReconError('changed cached object'), []), (OSError('unreadable'), [])):
            with self.subTest(error=error), patch.object(pred.disasm, 'open_index', return_value=None), \
                    patch.object(pred.auto_data, '_cached', side_effect=error):
                report = pred.record(config, q.plan['profile'], [linked(7, 'valid')], [q])
                self.assertEqual(report['missing_objects'], expected)
                doc = json.loads((self.root/report['path']).read_bytes())
                self.assertEqual(doc['summary']['missing_objects'], expected)
                self.assertEqual(doc['tasks'][0]['members'][0]['status'], 'unknown')

    def test_inventory_excludes_aliases_weak_unbound_and_forged_stamps(self):
        q = queue()
        rows = [linked(1, 'a'), linked(1, 'alias'), linked(2, 'weak', binding='weak'),
                linked(4, 'unknown', unit_index=''), linked(7, 'valid')]
        cfg = SimpleNamespace(root=self.root)
        def run():
            with patch.object(pred.disasm, 'open_index', return_value=None):
                report = pred.record(cfg, q.plan['profile'], rows, [q])
            doc = json.loads((self.root/report['path']).read_bytes())
            self.assertEqual(doc.pop('checksum'), report['checksum'])
            self.assertEqual(digest(doc), report['checksum'])
            return doc['tasks']
        work = run()
        self.assertEqual(len(work), 1)
        self.assertEqual(work[0]['members'][0]['name'], 'valid')
        q.rows['3:5']['object_sha256'] = 'f'*64
        self.assertEqual(run(), [])


if __name__ == '__main__':
    unittest.main()
