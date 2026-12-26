"""Private compiler inference needs independent controls and cannot mutate a plan."""
from copy import deepcopy
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_options as options
from recon.config import ReconError


class Settings(unittest.TestCase):
    def setUp(self):
        self.items = [dict(symbol=str(i), size=i+10) for i in range(4)]
        self.rows = {i['symbol']: dict(source_sha256='src', dependencies={}, facts=['x'], object_sha256='obj',
                                      state='exact' if n<2 else 'different') for n,i in enumerate(self.items)}

    def test_require_two_improvements_with_no_sibling_regressions_and_no_tie(self):
        after = deepcopy(self.rows)
        def trial():
            return dict(options=['-O2'], **options.score(self.rows, after, self.items))
        after['2']['state']='exact'
        self.assertIsNone(options.select([trial()]))
        after['3']['state']='exact'
        self.assertEqual(options.select([trial()]), ['-O2'])
        self.assertIsNone(options.select([trial(),trial()]))
        after['0']['facts']=[]
        self.assertIsNone(options.select([trial()]))
        after['0']['dependencies']={'extra': 'kit'}
        with self.assertRaisesRegex(ReconError, 'inputs'):
            trial()

    def test_compile_uses_private_settings_without_changing_production(self):
        spec = dict(options=['-O2','-DDEDICATED=1'], includes=['src'])
        profile = dict(spec=spec)
        plan = dict(profile=profile, description=dict(units={'u':dict(option_set='candidate')},
                                                     option_sets={'candidate':spec}))
        original = deepcopy(plan)
        variants = options.alternatives(profile)
        self.assertEqual(len(variants), 2)
        self.assertFalse(options.alternatives(dict(spec=variants[0])))
        q = SimpleNamespace(view=None, plan=plan, root=Path('test'))
        with patch.object(options.auto_plan, 'measure') as call:
            options._measure(q, None, 'u', variants[0], self.items)
            measured = call.call_args.args[1]
            self.assertEqual(measured['description']['option_sets']['candidate'], variants[0])
            self.assertEqual(measured['experiments'], {'u':variants[0]})
        self.assertEqual(plan, original)
