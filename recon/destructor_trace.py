"""Trace complete and deleting slots through an unambiguous primary RTTI chain."""
from contextlib import closing
from hashlib import sha256

from . import destructor_ownership as ownership, disasm, type_signatures
from .config import ReconError
from .type_evidence import unique


def _pair(table):
    name = table['name']
    type_signatures.qualified(name)
    prefix = '_ZN'+(name[5:-1] if name.startswith('_ZTVN') else name[4:])
    group = unique(table['groups'], 'destructor primary table')
    pair = []
    for variant in ('D1', 'D0'):
        slot = unique([s for s in group['slots'] if any(
            t['name'] == prefix+variant+'Ev' for t in s['targets'])], variant+' slot')
        target = unique(slot['targets'], variant+' target')
        pair.append(dict(slot=slot['index'], symbol=target['symbol']))
    if pair[1]['slot'] != pair[0]['slot']+1:
        raise ValueError('destructor slots are not in ABI order')
    return dict(name=type_signatures.qualified(name), table=table['table'], D1=pair[0], D0=pair[1])


def _witness(config, program, reader, table, slot):
    """Apply a typed deletion witness only to the interface it independently identifies."""
    if program != ownership.PROGRAM or table['name'] != '_ZTVN'+ownership.DERIVED+'E':
        return None
    methods = []
    for row in table['groups'][0]['slots'][:slot]:
        name = unique(row['targets'], 'backend target')['name']
        if not name.startswith('_ZN'+ownership.DERIVED):
            raise ValueError('unexpected receiver')
        parts, suffix = type_signatures._names(name[3+len(ownership.DERIVED):])
        if not suffix.startswith('E'):
            raise ValueError('unexpected backend method encoding')
        methods.append(unique(parts, 'method name'))
    db = disasm.open_index(config, program, expected_sha=sha256(reader.program.data).hexdigest())
    if db is None:
        return None
    with closing(db):
        return ownership.evidence(reader.program, db, methods)


def observe(config, program, reader, table):
    """A missing base table alone can never establish ownership."""
    chain = []
    result = dict(state='unresolved', introduced_by=None, chain=chain)
    try:
        while True:
            current = _pair(table)
            first = current['D1']['slot']
            if chain and first != chain[0]['D1']['slot']:
                raise ValueError('inconsistent inherited destructor index')
            chain.append(current)
            bases = table['hierarchy'][table['type']]['bases']
            if not bases:
                return dict(result, state='observed', introduced_by=current['name'])
            base = unique(bases, 'direct base')
            if base['offset'] != 0 or not base['public']:
                raise ValueError('unsupported inheritance')
            base_info = table['hierarchy'][base['type']]['name']
            parent = '_ZTV'+base_info[4:]
            if not reader.objects.get(parent):
                witness = _witness(config, program, reader, table, first)
                if witness:
                    return dict(result, state='proposed', introduced_by=current['name'],
                                witness=witness, reason='typed member deallocated directly')
                return dict(result, reason='missing base table '+parent)
            table = reader.describe(parent)
            if table['type'] != base['type'] or any(t['table'] == table['table'] for t in chain):
                raise ValueError('inconsistent or cyclic base table')
            group = unique(table['groups'], 'base primary table')
            if len(group['slots']) <= first:
                # A virtual destructor would have been inherited at its existing position.
                # Reject competing entries even in a smaller, inconsistent table.
                if any(t['name'].endswith(('D1Ev', 'D0Ev')) for s in group['slots'] for t in s['targets']):
                    raise ValueError('different destructor pair in base')
                return dict(result, state='observed', introduced_by=current['name'],
                            base_table=table['table'], base_slots=len(group['slots']))
    except (ValueError, ReconError) as error:
        return dict(result, reason=str(error))
