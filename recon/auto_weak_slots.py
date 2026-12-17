"""Inventory weak copies with a checked emission site and a pinned source hint.

A kept copy identifies where a weak symbol was emitted. These are diagnostic
candidates only. Queue and publication eligibility still require independent
ownership checks.
"""
from collections import Counter, defaultdict
from contextlib import closing
from hashlib import sha256
import json
from pathlib import PurePosixPath

from match.layout import derive
from . import auto_plan, disasm
from .config import ReconError


def candidates(config, image, profile, units, rows):
    """Return indexed weak symbols by emitting record, separate from the work queue."""
    from .auto_discover import PREFIX

    if not units or not rows:
        return {}
    if (profile['program'] != auto_plan.PROGRAM or image.kind != 2
            or sha256(image.data).hexdigest() != profile['program_sha256']):
        raise ReconError('changed weak inventory program')

    layout, records, _ = derive(image)
    files = Counter(record['file'] for record in records)
    starts = Counter(r['address'] for r in layout)
    eligible = {}
    for r in layout:
        if (r['binding'] != 'weak' or r['unit_basis'] not in ('bounded', 'anchored')
                or not r['emitted_index'] or r['unit_candidates'] or not r['size']
                or starts[r['address']] != 1 or files[r['emitted_in']] != 1
                or not r['name'] or len(image.functions[r['name']]) != 1):
            continue
        symbol, = image.functions[r['name']]
        section = image.section(symbol.section)
        if (section.kind == 8 or section.flags & 6 != 6 or symbol.value < section.address
                or symbol.value + symbol.size > section.address + section.size):
            continue
        unit = f"{r['symbol_table']}:{r['emitted_index']}"
        path = units.get(unit)
        if not path or not path.endswith('.cpp') or PurePosixPath(path).name != r['emitted_in']:
            continue
        eligible[r['address']] = unit, path, r

    if not eligible:
        return {}
    db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=profile['program_sha256'])
    if db is None:
        return {}
    result = defaultdict(dict)
    with closing(db):
        for ident, name, address, metadata in db.execute(
                "SELECT id, name, address, metadata FROM functions WHERE coverage=1 AND failure=''"):
            if address not in eligible:
                continue
            unit, path, linked = eligible[address]
            item = json.loads(metadata)
            prototype = item.get('prototype')
            if (not isinstance(prototype, str) or not prototype or item.get('alias') != 'false'
                    or name != linked['name'] or ident != disasm.function_id(auto_plan.PROGRAM, linked)
                    or any(item.get(k) != (str(v) if k == 'emitted_index' else v) for k, v in linked.items())
                    or rows.get((address, prototype)) != {PREFIX+path}):
                continue
            sid = f"{linked['symbol_table']}:{linked['symbol_index']}"
            result[unit][sid] = dict(unit=unit, symbol=sid, prototype=prototype,
                                     address=address, size=linked['size'])
    return dict(result)
