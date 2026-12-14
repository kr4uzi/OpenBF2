"""Keep a typed worker's source tree private until the owner and its consumers replay."""
from contextlib import contextmanager
from hashlib import sha256
from pathlib import Path

from . import assessment, auto, auto_interfaces as interface, auto_plan, auto_repair, build, calibration, comparison, loop
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest


class Typed(auto.Candidate):
    def __init__(self, tree, *args):
        self.tree = tree
        super().__init__(*args)

    def source_root_for(self, config):
        return self.tree


def inputs(config, plan, state):
    root = auto_plan.folder(config)/'current'
    if (comparison.source_inputs(root) != state['files']
            or auto.read(root/'targets'/auto_plan.PROGRAM/'build.json') != plan['description']):
        raise ReconError('changed interface worker inputs')
    files = {name: build.tree_path(root, name).read_bytes() for name in state['files']}
    if {k: sha256(v).hexdigest() for k, v in files.items()} != state['files']:
        raise ReconError('changed interface worker files')
    return files


@contextmanager
def candidate(config, plan, state, item, before):
    if (item['symbol'] != interface.CALLER or plan['units'][item['unit']] != interface.CAMERA
            or '/checkout/'+interface.ADAPTER not in before['dependencies']):
        raise ReconError('unexpected interface worker target')
    files = inputs(config, plan, state)
    changes = interface.isolated(config, files)
    with calibration.workspace(config) as folder:
        tree = Path(folder)/'typed'
        for name, data in (files | changes).items():
            atomic_bytes(build.tree_path(tree, name), data)
        atomic_json(tree/'targets'/auto_plan.PROGRAM/'build.json', plan['description'])
        unit = Typed(tree, config, plan, item, before)
        unit.task['declarations'] += (
            '// Partial IGeometry. Use only public named operations. Other slot signatures are unknown.\n'
            + changes[interface.ADAPTER].decode())
        unit.measure()
        if (assessment.regressions(before, unit.before)
                or unit.before['source_sha256'] != unit.inputs[unit.source]
                or unit.before['dependencies']['/checkout/'+interface.ADAPTER]['sha256']
                != unit.inputs[interface.ADAPTER]):
            raise ReconError('typed caller lost evidence or compiled different inputs')
        yield unit, changes


def run(config, plan, state, item, before, queue):
    with candidate(config, plan, state, item, before) as (unit, changes):
        report = loop._solve(config, unit.task, unit, pilot=True, both=False, approval=None, queue=queue)
        if report['status'] != 'exact':
            return report
        # A fresh, exact source may already have the correct body. Otherwise
        # resolve the engine comparison, never the worker's writable copy.
        body = unit.body()
        if report.get('best'):
            body, verified = auto_repair.saved(config, plan['profile'], item, report['best'])
            if verified['state'] != 'exact' or sha256(unit.body(body)).hexdigest() != verified['source_sha256']:
                raise ReconError('changed typed body comparison')
        unit.check_inputs()
        if interface.isolated(config, inputs(config, plan, state)) != changes:
            raise ReconError('changed interface inputs during dispatch')
        proposal = dict(kind='virtual-interface', type='dice::hfe::geom::IGeometry',
                        changes={interface.ADAPTER: changes[interface.ADAPTER].decode()},
                        unresolved=['unobserved slots, field layout and discarded return types'])
        root = auto_plan.folder(config)
        current = auto.latest(root, auto.read(root/'baseline.json'), state)
        key = digest([proposal, state['files'], sha256(body).hexdigest()])
        trial = auto_repair.check(config, plan, unit.original, state, current, key, item, proposal, body,
                                  typed=(unit, report))
        if trial['status'] != 'accepted':
            state.setdefault('type_trials', {})[key] = trial
            return dict(report, status='parked', reason=trial['reason'], action='typed caller rejected')
        return report
