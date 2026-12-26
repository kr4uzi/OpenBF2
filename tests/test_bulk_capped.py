"""The functions which the rule of the judge caps: decided by the judge's own comparison, kept by object."""
from concurrent.futures import ProcessPoolExecutor
import json
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match import ELF, Unusable
from match.unit import UnitJudge
from match_fixtures import Writer, u32
from recon import bulk, bulk_capped, bulk_rows, judge_hosts
import local_judges


def images(**options):
    """A program whose function f reads the uninitialised object shared at 0x4000, and an object of the file
    a.cpp with f and g. The object refers to shared without defining it, or defines it in its own .bss. Its f
    agrees with the original's in its instructions, or starts with one more. The dynamic linker writes into
    shared, so that its name does not establish the reference (docs/match.md); without that write it does."""
    return tuple(ELF(data) for data in files(**options))


def files(*, defined=False, agree=True, written=True, binding=1, extra=None):
    """The bytes of the program and the object of images(). binding: that of the object's symbol shared;
    extra(program, object) adds symbols."""
    p, o = Writer(2), Writer(1)
    for w in (p, o):
        w.symbol('a.cpp', kind=4, binding=0, section=0xfff1)
    pt = p.section('.text', b'\xa1'+u32(0x4000)+b'\xc3'+b'\xb8'+u32(7)+b'\xc3', flags=6, address=0x1000)
    pb = p.section('.bss', b'', kind=8, size=8, flags=3, address=0x4000, align=4)
    p.symbol('f', 0x1000, 6, section=pt)
    p.symbol('g', 0x1006, 6, section=pt)
    p.symbol('shared', 0x4000, 4, kind=1, section=pb)
    lead = b'' if agree else b'\x90'
    ot = o.section('.text', lead+b'\xa1'+u32(0)+b'\xc3'+b'\xb8'+u32(7)+b'\xc3', flags=6)
    o.symbol('f', 0, 6+len(lead), section=ot)
    o.symbol('g', 6+len(lead), 6, section=ot)
    if defined:
        ob = o.section('.bss', b'', kind=8, size=4, flags=3, align=4)
        shared = o.symbol('shared', 0, 4, binding=binding, kind=1, section=ob)
    else:
        shared = o.symbol('shared', 0, 0, binding=binding, kind=0, section=0)
    if extra:
        extra(p, o)
    o.relocation(ot, [(1+len(lead), shared, 1)])
    if written:
        p.relocation(pb, [(0x4000, 0, 1)], name='.rel.dyn')
    return p.build(), o.build()


class Members(unittest.TestCase):
    def test_an_object_of_another_file_caps_the_function_which_agrees(self):
        program, candidate = images()
        self.assertEqual(bulk_capped.members(program, candidate, 1, {}), {('f', 0x1000)})

    def test_a_function_whose_instructions_differ_is_capped_as_it_would_be_once_they_agree(self):
        program, candidate = images(agree=False)
        self.assertEqual(bulk_capped.members(program, candidate, 1, {}), {('f', 0x1000)})

    def test_the_class_follows_the_judges_deciding_function(self):
        for agree in (True, False):
            program, candidate = images(agree=agree)
            with self.subTest(agree=agree), patch.object(UnitJudge, 'uninitialised_verified', return_value=True):
                self.assertEqual(bulk_capped.members(program, candidate, 1, {}), set())

    def test_an_object_of_the_units_own_record_is_no_cap(self):
        program, candidate = images()
        shared, = [s for s in program.symtab if s.name == 'shared']
        scope = program.file_record(1).scope
        owners = {(shared.table, shared.index): dict(unit_basis='record', unit_table=scope[0], unit_index=scope[1])}
        self.assertEqual(bulk_capped.members(program, candidate, 1, owners), set())
        # Without a certain owner the object counts as another file's.
        owners = {(shared.table, shared.index): dict(unit_basis='ambiguous', unit_table=scope[0], unit_index=scope[1])}
        self.assertEqual(bulk_capped.members(program, candidate, 1, owners), {('f', 0x1000)})

    def test_an_object_which_the_unit_defines_is_left_to_the_unit_judge(self):
        for agree in (True, False):
            for binding in (1, 0):
                program, candidate = images(defined=True, agree=agree, binding=binding)
                with self.subTest(agree=agree, binding=binding):
                    self.assertEqual(bulk_capped.members(program, candidate, 1, {}), set())

    def test_a_reference_which_the_name_establishes_is_no_cap(self):
        for agree in (True, False):
            program, candidate = images(written=False, agree=agree)
            with self.subTest(agree=agree):
                self.assertEqual(bulk_capped.members(program, candidate, 1, {}), set())
        # A local object of the name in the unit's object is other storage; the name still establishes the
        # reference.
        def beside(p, o):
            storage = o.section('.bss', b'', kind=8, size=4, flags=3, align=4)
            o.symbol('shared', 0, 4, binding=0, kind=1, section=storage)
        program, candidate = images(written=False, extra=beside)
        self.assertEqual(bulk_capped.members(program, candidate, 1, {}), set())

    def test_a_reference_which_fails_a_condition_of_the_name_stays_a_cap(self):
        def twice(p, o):
            p.symbol('shared', 0x4000, 4, binding=2, kind=1, section=2)
        cases = dict(written=dict(written=True), definitions=dict(written=False, extra=twice),
                     local_reference=dict(written=False, binding=0))
        for case, options in cases.items():
            for agree in (True, False):
                program, candidate = images(agree=agree, **options)
                with self.subTest(case=case, agree=agree):
                    self.assertEqual(bulk_capped.members(program, candidate, 1, {}), {('f', 0x1000)})


class Cache(unittest.TestCase):
    def setUp(self):
        self.folder = Path(self.enterContext(tempfile.TemporaryDirectory()))
        builds = {k: dict(status='ok', folder=self.folder/k, object_sha256=k*4) for k in 'uv'}
        units = {k: dict(record='33:1', origin='reference') for k in 'uv'}
        self.snapshot = SimpleNamespace(builds=builds, units=units)

    def capped(self):
        return bulk_capped.Capped(self.snapshot, Path('/absent'), self.folder)

    def test_members_are_judged_once_per_object_and_judge(self):
        with patch.object(bulk_capped.Capped, '_local', side_effect=lambda item: [['f', 16]]) as local:
            self.assertEqual(self.capped().of('u'), dict(f=16))
            self.assertEqual(local.call_count, 1)
            capped = self.capped()
            capped.load(['u', 'v'])
            self.assertEqual((capped.of('u'), capped.of('v'), local.call_count), (dict(f=16), dict(f=16), 2))
            saved = json.loads((self.folder/bulk_capped.CACHE).read_bytes())
            self.assertEqual(sorted(saved['units']), ['u', 'v'])
            # Another judge judges every object again.
            with patch.object(bulk_capped.build, 'judge_hash', return_value='other'):
                self.capped().load(['u', 'v'])
            self.assertEqual(local.call_count, 4)
            self.capped().load(['u', 'v'])
            self.assertEqual(local.call_count, 6)
            # A new object of one unit is judged alone.
            self.snapshot.builds['u']['object_sha256'] = 'new'
            self.capped().load(['u', 'v'])
            self.assertEqual(local.call_count, 7)

    def test_an_object_which_cannot_be_judged_has_no_members_and_is_not_kept(self):
        with patch.object(bulk_capped.Capped, '_local', return_value=None):
            capped = self.capped()
            self.assertEqual(capped.of('u'), {})
            self.assertEqual(capped.unjudged, {'u'})
        self.assertEqual(json.loads((self.folder/bulk_capped.CACHE).read_bytes())['units'], {})

    def test_only_the_functions_which_the_planner_could_offer_are_judged(self):
        self.snapshot.scores = dict(u=[['f', 1, 10, 'different', 50.], ['g', 2, 10, 'exact', 100.],
                                       ['', 3, 10, 'different', 50.], ['_ZNSt3fooEv', 4, 10, 'different', 50.]])
        self.snapshot.exact = {2: 10}
        items = []
        with patch.object(bulk_capped.Capped, '_local', side_effect=lambda item: items.append(item) or []):
            self.capped().load(['u'])
        self.assertEqual(items, [(str(self.folder/'u/unit.o'), 1, ['f'])])
        # A snapshot without scores judges every function.
        del self.snapshot.scores
        self.assertIsNone(self.capped()._offerable('u'))

    def test_a_pass_with_an_open_judge_pool_judges_there_from_two_objects_on(self):
        class Pool:
            def __init__(self):
                self.items = []

            def map(self, function, items):
                self.items += list(items)
                return [[] for _ in self.items]
        pool = Pool()
        with patch.object(bulk_capped.Capped, '_local', side_effect=AssertionError('judged here')), \
                patch('recon.bulk._shared', pool):
            self.capped().load(['u', 'v'])
        self.assertEqual([item[0] for item in pool.items], [str(self.folder/'u/unit.o'), str(self.folder/'v/unit.o')])

    def test_without_a_folder_nothing_is_written(self):
        capped = bulk_capped.Capped(self.snapshot, Path('/absent'))
        with patch.object(bulk_capped.Capped, '_local', return_value=[]):
            self.assertEqual(capped.of('u'), {})
        self.assertFalse((self.folder/bulk_capped.CACHE).exists())


class Objects(local_judges.Objects):
    """The program of images() and its objects in files, for the judge processes of a pass: f is capped where the
    object refers to shared, in agreeing instructions or not, and not where it defines it; the last is no object."""
    KINDS = (dict(), dict(agree=False), dict(defined=True))

    def __init__(self, root):
        self.root = Path(root).resolve()
        self.program = self.root/'program'
        self.program.write_bytes(files()[0])
        self.items = []
        for number, data in enumerate([files(**kinds)[1] for kinds in self.KINDS]+[b'not an object']):
            folder = self.root/'objects'/str(number)
            folder.mkdir(parents=True)
            (folder/'unit.o').write_bytes(data)
            self.items.append((str(folder/'unit.o'), 1, None))
        self.key = self.root/'key'
        self.key.write_text('')

    def capped(self):
        """The members of every object by Capped.load of a pass, as the round after accepted replies judges them."""
        builds = {str(n): dict(status='ok', folder=Path(path).parent, object_sha256=str(n))
                  for n, (path, _, _) in enumerate(self.items)}
        snapshot = SimpleNamespace(builds=builds, units={k: dict(record='33:1', origin='reference') for k in builds})
        capped = bulk_capped.Capped(snapshot, self.program, self.root/'cache')
        with patch.object(bulk_capped.Capped, '_local', side_effect=AssertionError('judged in the process of the pass')):
            capped.load(sorted(builds))
        return [None if k in capped.unjudged else capped.units[k] for k in sorted(builds)]


class LocalJudges(unittest.TestCase):
    """The capped class is judged in the local judge processes of the pass, never on a judge host."""

    def setUp(self):
        self.objects = Objects(self.enterContext(tempfile.TemporaryDirectory()))
        self.expected = self.objects.expected(bulk_capped._judged)
        self.assertEqual(self.expected, [[['f', 0x1000]], [['f', 0x1000]], [], None])
        self.members = [None if rows is None else {name: address for name, address in rows} for rows in self.expected]

    def test_the_processes_of_the_pass_hold_the_original_and_its_measurement(self):
        with local_judges.scoring(self.objects.config()) as shared:
            self.assertIsInstance(shared, ProcessPoolExecutor)
            self.assertEqual(bulk.map_locally(bulk_capped._judged, self.objects.items), self.expected)
            self.assertEqual(self.objects.capped(), self.members)
        self.assertEqual(self.objects.scores(), [])

    def test_with_judge_hosts_the_capped_class_never_reaches_a_host_and_saves_no_score(self):
        with local_judges.scoring(self.objects.config(hosts=True)) as shared:
            self.assertIsInstance(shared, judge_hosts.Dispatcher)
            host, = shared.hosts
            self.assertEqual((host.dropped, host.greeted), (None, 1))
            self.assertEqual(self.objects.capped(), self.members)
            self.assertEqual((shared.runs, host.count, shared.audited, shared.copies), (0, 0, 0, 0))
        self.assertEqual(self.objects.scores(), [])

    def test_without_judge_processes_of_a_pass_enough_objects_open_a_pool_of_their_own(self):
        with patch.object(bulk_capped, 'POOL', len(self.objects.items)), \
                patch.multiple(bulk_rows, _original=None, _names=None, _measurement=None):
            self.assertIsNone(bulk._shared)
            self.assertEqual(self.objects.capped(), self.members)

    def test_a_judge_process_reads_the_original_and_the_measurement_of_its_load(self):
        original, measurement = object(), SimpleNamespace(base=SimpleNamespace(owners=object()))
        with patch.multiple(bulk_rows, _original=original, _measurement=measurement), \
                patch.object(bulk_capped, 'members', side_effect=Unusable('stop')) as members:
            self.assertIsNone(bulk_capped._judged(self.objects.items[0]))
        self.assertIs(members.call_args.args[0], original)
        self.assertIs(members.call_args.args[3], measurement.base.owners)

    def test_the_local_judge_needs_the_judge_processes_of_a_pass(self):
        with self.assertRaisesRegex(RuntimeError, 'scoring'):
            bulk.map_locally(bulk_capped._judged, self.objects.items)


if __name__ == '__main__':
    unittest.main()
