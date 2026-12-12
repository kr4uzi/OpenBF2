"""Ordered stages declare their inputs and durable outputs before doing work."""
from dataclasses import dataclass
from .config import ReconError
from .identify import identify_program
from .reference import build_index, index_inputs
from .util import file_hash


@dataclass(frozen=True)
class Stage:
    name: str
    inputs: object
    action: object
    gate: bool = False
    outputs_exist: object = lambda config: True
    outputs: object = lambda config: []


def registered(config, test_mode=False):
    if test_mode:
        def seed(c, state):
            settings = c.data['testing']
            for i in range(settings.get('jobs', 1)):
                deps = [('fake', f'job-{i-1}')] if settings.get('dependencies', False) and i else []
                state.enqueue('fake', f'job-{i}', dependencies=deps)
            state.rebuild()
            return 'test queue created'
        return [Stage('test-seed', lambda c: c.data['testing'], seed, config.data['testing'].get('gate', False))]

    def originals(c):
        if not c.data.get('programs'):
            raise ReconError('programs: no programs configured for identify')
        return {'programs': c.data['programs'],
                'files': {name: file_hash(c.original(name)) for name in sorted(c.data['programs'])}}

    def identify_all(c, state):
        for name in sorted(c.data['programs']):
            identify_program(c, name)
        return 'original identities written to targets/'

    def missing(name, explanation):
        def action(c, state):
            raise ReconError(f'{name}: not implemented; missing {explanation}')
        return Stage(name, lambda c: {}, action)

    def prove_all(c, state):
        from .toolchains import names, prove
        selected = names(c)
        if not selected:
            raise ReconError('prove-toolchains: no locks configured')
        for name in selected:
            if prove(c, name):
                raise ReconError(f'{name}: toolchain proof failed')
        return 'identity and compiler-owned-code proofs passed; proofs 3 and 4 outstanding'

    def proof_inputs(c):
        from .toolchains import names, folder
        return {'schema': 1, 'originals': originals(c), 'toolchains': {
            name: {file: file_hash(folder(c, name)/file) for file in ('lock', 'expect.toml')}
            for name in names(c)}}

    def proofs_exist(c):
        from .toolchains import names
        return all((c.root/'toolchains'/name/'proof.md').is_file() for name in names(c))

    from . import inventory, symbols

    return [Stage('reference', index_inputs, build_index, gate=True),
            Stage('identify', originals, identify_all,
                  outputs_exist=lambda c: all((c.root / 'targets' / n / 'identify.json').is_file() for n in c.data.get('programs', {})),
                  outputs=lambda c: [f'targets/{n}/identify.json' for n in sorted(c.data.get('programs', {}))]),
            Stage('inventory', inventory.inputs, inventory.inventory,
                  outputs_exist=lambda c: all((c.root/p).is_file() for p in inventory.outputs(c)), outputs=inventory.outputs),
            Stage('symbols', symbols.inputs, symbols.symbols, outputs_exist=symbols.outputs_exist, outputs=symbols.outputs),
            missing('analyse', 'Ghidra export, splitter and program ties'),
            Stage('prove-toolchains', proof_inputs, prove_all, gate=True,
                  outputs_exist=proofs_exist),
            missing('find-options', 'compiler option search'),
            missing('skeleton', 'source and header integration'),
            missing('match', 'match tests and model adapters'),
            missing('link', 'whole-program reconstruction')]
