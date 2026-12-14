"""Advisory procedure ranges from the pinned PE export table and reachable code.

An export names an entry, not its extent. The bounded decoder can propose
an extent for comparison, never replace the matcher's procedure database.
"""
from bisect import bisect_right
from collections import Counter
from hashlib import sha256
import struct

from match.pe import PE
from . import correspondence, extract, inventory, retail_calls
from .media import open_regular
from .retail_event import require
from .util import dumps


def original(config, program):
    """Open a registered PE or the editor diagnostic paired with the client."""
    if program == correspondence.EDITOR:
        size, stamp = extract.read_lock(config.root/'targets/sources/editor.lock')[program]
        path = config.root/config.data['sources']['editor']['output']/program
    else:
        spec = config.data['programs'].get(program)
        require(spec and spec['root'] in ('editor', 'windows'), 'expected a registered Windows image')
        rows = [row for row in inventory.read_reference(config) or ()
                if row['root'] == spec['root'] and row['file'].casefold() == spec['file'].casefold()
                and row['format'] == 'PE' and row['bits'] == '32']
        require(len(rows) == 1, 'missing or ambiguous PE inventory record')
        size, stamp = int(rows[0]['size']), rows[0]['sha256']
        path = config.original(program)
    require(0 < size <= 32 << 20, 'unsupported Windows image size')
    with open_regular(path.parent, path.name) as stream:
        raw = stream.read(size+1)
    require(len(raw) == size and sha256(raw).hexdigest() == stamp, 'changed Windows image')
    return PE(raw)


def _ordinals(pe):
    """Include unnamed ordinal targets when rejecting aliases and overlaps."""
    start, size = pe._directory(0)
    if not start:
        return Counter()
    count, _, addresses = struct.unpack_from('<20x3I', pe.read_range(start, 40))
    if not count:
        return Counter()
    entries = struct.iter_unpack('<I', pe.read_range(addresses, 4*count))
    return Counter(rva for rva, in entries if rva and not start <= rva < start+size)


def inspect(pe, program):
    ordinals = _ordinals(pe)
    entries = sorted(ordinals)
    names = Counter(pe.exports.values())
    exports = {}
    require(len(names) <= 4096, 'too many addresses for bounded export discovery')
    for name, rva in sorted(pe.exports.items()):
        if not any(base <= rva < base+len(data) for base, data in pe.code):
            continue
        row = exports[name] = dict(rva=rva, size=None, state='entry', reason='', calls=[])
        if names[rva] != 1 or ordinals[rva] != 1:
            row.update(state='ambiguous', reason='shared export address')
            continue
        try:
            flow = retail_calls.trace(pe, rva)
            end = rva+flow['size']
            require(flow['covered'] == flow['size'], 'unreached bytes in range')
            next_index = bisect_right(entries, rva)
            require(next_index == len(entries) or entries[next_index] >= end,
                    'another export inside range')
            require(all(not rva < target < end for _, target in flow['calls']),
                    'interior direct call target')
        except ValueError as error:
            row['reason'] = str(error)
            continue
        row.update(state='bounded', size=flow['size'], stack_bytes=flow['stack_bytes'],
                   instructions=flow['instructions'],
                   calls=[dict(site_rva=site, target_rva=target) for site, target in flow['calls']])
    states = Counter(row['state'] for row in exports.values())
    summary = dict(code=len(exports), data=len(pe.exports)-len(exports),
                   bounded=states['bounded'], entry=states['entry'], ambiguous=states['ambiguous'],
                   direct_calls=sum(len(row['calls']) for row in exports.values()))
    return dict(program=program, program_sha256=sha256(pe.data).hexdigest(), scope='provisional',
                exports=exports, summary=summary)


def identify(config, program):
    return inspect(original(config, program), program)


def hints(report):
    """Encode supported ranges only. The checker verifies the PE digest again."""
    functions = {name: dict(rva=row['rva'], size=row['size'],
                            evidence='Unique executable export and contiguous bounded return flow')
                 for name, row in report['exports'].items() if row['state'] == 'bounded'}
    require(functions, 'no bounded named exports')
    return dumps(dict(version=1, program_sha256=report['program_sha256'], functions=functions)).encode()
