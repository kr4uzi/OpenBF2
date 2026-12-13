"""Registration and selection boundaries for the separate stream study."""
from types import SimpleNamespace
from unittest.mock import patch

from recon import profiles
from recon.config import Config, ReconError
from recon.util import atomic_json, file_hash
from support import RootCase


class StreamProfileTests(RootCase):
    def setUp(self):
        super().setUp()
        self.config = Config(self.root)
        self.path = self.root/'targets/bf2-linux-ia32/stream-profile.json'

        def probes(start, count, units):
            return [dict(unit=units[i % len(units)], symbol=f'33:{start+i}',
                         kind=('accessor', 'call', 'loop')[i % 3], evidence='fixture')
                    for i in range(count)]

        train = probes(200, 55, ['33:1', '33:2', '33:3'])
        revealed = probes(300, 12, ['33:4', '33:4677'])
        self.original = dict(version=2, anchors=[p['symbol'] for p in train[:12]],
                             worker_includes=['src', 'include'],
                             discovery=self.component('prior', train),
                             holdout=self.component('revealed', revealed))
        atomic_json(self.path.with_name('dice.json'), self.original)
        self.rows = train + revealed + probes(28427, 1, ['33:4509'])
        self.fresh = probes(400, 12, ['33:5', '33:6'])

    def component(self, name, rows):
        path = self.root/(name+'.json')
        units = {p['unit']: 'source'+p['unit'].split(':')[1]+'.cpp' for p in rows}
        pins = {}
        for source in units.values():
            (self.root/source).write_text('// '+source)
            pins[source] = file_hash(self.root/source)
        atomic_json(path, dict(version=1, program='bf2-linux-ia32', program_sha256='a'*64,
                               kit='gcc336-i386', language='c++', options=['-fno-pic'],
                               macros=[], includes=[], units=units, pins=pins, probes=rows,
                               axes={'settings': [['-O2'], ['-O3']]} if name in ('prior', 'train') else {}))
        return dict(path=path.name, sha256=file_hash(path))

    def freeze(self, **changes):
        doc = dict(self.original, discovery=self.component('train', self.rows),
                   holdout=self.component('fresh', self.fresh))
        doc.update(changes)
        atomic_json(self.path, doc)
        return doc

    def rejected(self, message, path=None):
        with patch.object(profiles.calibration, 'prepare') as prepare:
            report = profiles.flagsearch(self.config, path or self.path, 1)
            prepare.assert_not_called()
        self.assertEqual(report['status'], 'blocked')
        self.assertIn(message, report['reason'])

    def test_registered_scope_is_narrower_than_discovery_or_holdout(self):
        doc = self.freeze()
        first, last = (profiles.component(self.config, doc[k])[0] for k in ('discovery', 'holdout'))
        scope = profiles._registration(self.config, doc, first, last, self.path)
        self.assertEqual(scope, {'33:4509', '33:4677'})
        study = SimpleNamespace(scope=scope, discovery=SimpleNamespace(doc=first),
                                holdout=SimpleNamespace(doc=last))
        with patch.object(profiles, 'prepare', return_value=study):
            for unit in ('33:1', '33:4', '33:5'):
                for pilot in (False, True):
                    with self.assertRaisesRegex(ReconError, 'outside stream profile scope'):
                        profiles.select(self.config, self.path, '1', unit, pilot=pilot)
            with patch.object(profiles, 'ranking', return_value=({}, dict(winner='1'))), \
                    patch.object(profiles, 'locked', return_value=dict(status='measured')):
                for unit in scope:
                    with self.assertRaisesRegex(ReconError, 'validated game profile'):
                        profiles.select(self.config, self.path, '1', unit)

    def test_only_registered_sibling_and_original_declarations(self):
        doc = self.freeze()
        copied = self.root/'other.json'
        atomic_json(copied, doc)
        self.rejected('registered target plan', copied)
        self.path.unlink()
        self.path.symlink_to(copied)
        self.rejected('registered target plan')
        self.path.unlink()
        self.freeze(anchors=list(reversed(doc['anchors'])))
        self.rejected('required anchors')
        self.freeze()
        (self.root/'revealed.json').write_text('{}')
        self.rejected('changed study declaration')

    def test_no_relabelled_or_omitted_discovery_probes(self):
        for pos in (0, 55, -1):
            row = self.rows[pos]
            self.rows[pos] = dict(row, unit='33:3')
            self.freeze()
            self.rejected('retain all prior probes')
            self.rows[pos] = row
        self.rows.pop()
        self.freeze()
        self.rejected('retain all prior probes')

    def test_revealed_probes_units_and_other_controls_are_not_fresh(self):
        row = self.fresh[0]
        for owner in ('33:1', '33:4677', '33:1120', '33:3867', '33:3002', '33:1815', '33:5514'):
            self.fresh[0] = dict(row, unit=owner)
            self.freeze()
            self.rejected('reuses measured evidence')
        self.fresh[0] = dict(row, symbol=self.rows[55]['symbol'])
        self.freeze()
        self.rejected('reuses measured evidence')
