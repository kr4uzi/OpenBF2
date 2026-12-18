"""Reporting needs a body identity and a verified transition, never just a prompt or file name."""
from hashlib import sha256
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_attribution_origins as origins
from recon.util import digest


UNIT, SYMBOL, SOURCE = '33:21', '33:54', 'src/Point.cpp'
OLD, NEW = b'{ return 1; }', b'{ return 2; }'
PROFILE = dict(program=origins.auto_plan.PROGRAM, program_sha256=origins.auto_serialization.PROGRAM_SHA)


def pin(data):
    return sha256(data).hexdigest()


def marked(body):
    return b'int point() /* recon:slot_33_54 */ '+body+b' /* end:slot_33_54 */\n'


def row(body=NEW):
    return dict(unit=UNIT, symbol=SYMBOL, body_sha256=pin(body) if body else None)


class AttributionOrigins(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory())).resolve()
        self.config = SimpleNamespace(root=self.root)
        self.folder = 'state/auto-pool/units/'+UNIT
        self.entry = dict(source=SOURCE, bodies={SYMBOL: 'slot_33_54'})

    def write(self, name, data):
        path = self.root/name
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_bytes(data if isinstance(data, bytes) else json.dumps(data).encode())
        return path

    def queue(self, *, status='different', version=3, body=OLD):
        data = marked(body)
        self.plan = dict(version=version, profile=PROFILE, units={UNIT: SOURCE}, files={SOURCE: pin(data)},
                         description=dict(units={UNIT: self.entry}), receipts={}, reference='1'*64)
        self.base = dict(plan=digest(self.plan), results={SYMBOL: dict(state=status, source_sha256=pin(data))})
        self.state = dict(baseline=digest(self.base), finished={})
        self.write(self.folder+'/plan.json', self.plan)
        self.write(self.folder+'/baseline.json', self.base)
        self.write(self.folder+'/baseline/'+SOURCE, data)

    def classify(self, body=NEW, workers=()):
        if hasattr(self, 'state'):
            self.write(self.folder+'/run.json', self.state)
        return origins.classify(self.config, [row(body)], workers)[0]

    def test_credit_requires_whole_identity_and_unambiguous_method(self):
        candidate = dict(row(), method='worker', claim='one')
        ignored = [dict(candidate, **x) for x in (dict(symbol='33:55'), dict(unit='33:55'),
                   dict(body_sha256=None), dict(status='parked'), dict(program_sha256='0'*64))]
        self.assertEqual(self.classify(workers=ignored)['method'], 'unclassified')
        self.assertEqual(self.classify(None, ignored)['claims'], [])
        hit = self.classify(workers=[candidate, candidate])
        self.assertEqual((hit['method'], hit['claims']), ('worker', ['one']))
        conflict = self.classify(workers=[candidate, dict(candidate, method='decompiler', claim='two')])
        self.assertEqual((conflict['method'], conflict['claims']), ('unclassified', []))

    def test_frozen_exact_baseline_precedes_later_claim_and_handles_cleanup(self):
        self.queue(status='exact', body=b'{ return 2; }')
        result = self.classify(workers=[dict(row(), method='worker', claim='later')])
        self.assertEqual((result['method'], result['claims']), ('reference', []))
        self.queue(status='exact', body=b'{\n    return 2; // note\n}')
        result = self.classify(b'{\n    return 2;\n}')
        self.assertEqual(result['evidence'], ['published-baseline'])
        self.write(self.folder+'/baseline/'+SOURCE, marked(NEW))
        self.assertEqual(self.classify()['method'], 'unclassified')

    def test_inherited_or_unverified_baselines_are_not_reference_credit(self):
        self.queue(status='exact', version=2, body=NEW)
        self.assertEqual(self.classify()['method'], 'unclassified')
        self.queue(body=NEW)
        self.assertEqual(self.classify()['method'], 'unclassified')

    def test_repair_requires_intact_checkpoint_and_newly_exact_body(self):
        self.queue()
        data = marked(NEW)
        check = dict(plan=digest(self.plan), results={SYMBOL: dict(state='exact', source_sha256=pin(data))})
        target = self.write(self.folder+'/checks/'+digest(check)+'.json', check)
        self.write(self.folder+'/type-stage/'+pin(data), data)
        trial = dict(status='rejected', state='exact', owners=[UNIT], snapshot=digest(check))
        self.state['type_trials'] = {'trial': trial}
        self.assertEqual(self.classify()['method'], 'unclassified')
        trial['status'] = 'accepted'
        self.assertEqual(self.classify()['method'], 'repair')
        self.assertEqual(self.classify(OLD)['method'], 'unclassified')
        target.write_text('{}')
        self.assertEqual(self.classify()['method'], 'unclassified')

    def test_decompiler_hint_needs_the_retained_exact_comparison(self):
        self.queue()
        identity = dict(PROFILE, unit=UNIT, symbol=SYMBOL)
        context = digest([identity, {}, {}])
        path = 'state/comparisons/'+context
        self.write(path+'/baseline.json', dict(identity=identity, inputs={}, baseline={}))
        data = NEW+b'\n'
        comparison = dict(state='exact')
        best = dict(state='exact', candidate=pin(data), context=context, report=digest(comparison))
        self.write(path+'/'+pin(data)+'/reference.json', comparison)
        saved = self.write(path+'/'+pin(data)+'/body', data)
        ref = dict(observation='note', rule='pointer-test')
        result = dict(status='exact', symbol=SYMBOL, best=best, retained='reference', reference=ref)
        self.state['finished'][SYMBOL] = result
        self.assertEqual(self.classify()['method'], 'unclassified')
        ref['evidence'] = best
        self.assertEqual(self.classify()['method'], 'decompiler')
        result.update(retained='worker', runs=[dict(evidence=[best])])
        self.write(path+'/'+pin(data)+'/comparison.json', comparison)
        self.assertEqual(self.classify()['method'], 'worker')
        saved.unlink()
        saved.symlink_to(self.write('different/path', data))
        self.assertEqual(self.classify()['method'], 'unclassified')

    def test_local_generator_requires_both_bodies_in_the_same_owner(self):
        serial = origins.auto_serialization
        pair = serial.PAIRS[serial.MAP]
        records = [dict(unit=f'33:{pair.owner}', symbol=f'33:{sid}', body_sha256=pin(body.encode()))
                   for (sid, _), body in zip((pair.reader, pair.writer), serial._bodies(serial.MAP))]
        self.assertEqual([r['method'] for r in origins.classify(self.config, records, [])],
                         ['mechanical', 'mechanical'])
        records[0]['unit'] = UNIT
        self.assertEqual([r['method'] for r in origins.classify(self.config, records, [])],
                         ['unclassified', 'unclassified'])

    def test_owner_completion_binds_the_input_snapshot_and_installed_output(self):
        self.queue()
        checkpoint = dict(plan=digest(self.plan), snapshot=digest(self.base), results=digest(self.base['results']))
        self.write(self.folder+'/checks/'+digest(self.base)+'.json', self.base)
        data = marked(NEW)
        self.write(SOURCE, data)
        owner = dict(PROFILE, unit=UNIT, source=SOURCE, after=dict(state='exact', source_sha256=pin(data)))
        receipt = dict(applied=False, owners={UNIT: checkpoint}, units=[owner], outputs={SOURCE: pin(data)})
        self.write('results/headers/owners-'+digest(receipt)+'.json', dict(receipt, applied=True))
        self.assertEqual(self.classify()['method'], 'mechanical')
        self.write(SOURCE, marked(OLD))
        self.assertEqual(self.classify()['method'], 'unclassified')

    def test_current_mappings_only_cover_verified_slots_and_reject_links(self):
        self.write('targets/'+PROFILE['program']+'/build.json', dict(units={UNIT: self.entry}))
        path = self.write(SOURCE, marked(NEW))
        with patch.object(origins.auto_published, 'covered', return_value={SYMBOL: UNIT}) as covered:
            self.assertEqual(origins.current_mapped(self.config, PROFILE), [row()])
            covered.return_value = {}
            self.assertEqual(origins.current_mapped(self.config, PROFILE), [])
            covered.return_value = {SYMBOL: UNIT}
            path.unlink()
            path.symlink_to(self.write('elsewhere', marked(NEW)))
            self.assertEqual(origins.current_mapped(self.config, PROFILE), [])
