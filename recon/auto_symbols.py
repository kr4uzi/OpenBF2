"""Reconcile scheduled functions and gaps against one fixed ELF symbol inventory."""
from collections import Counter
from hashlib import sha256

from match.layout import derive
from . import auto_evidence, auto_plan, auto_weak_slots, calibration
from .config import ReconError
from .util import atomic_json, digest

PATH = auto_evidence.FOLDER+'/linux-symbols.json'


def classify(layout, catalog, scheduled, weak):
    """Each symbol has exactly one scheduling disposition. None grants production credit."""
    projected = {sid for v in catalog.get('methods', {}).values() for sid in v['projected']}
    contiguous = {sid for v in catalog.get('methods', {}).values() for sid in v['contiguous']}
    weak_sites = {sid:unit for unit,items in weak.items() for sid in items}
    known = {}
    for unit in scheduled:
        for item in scheduled[unit]['functions']:
            sid = item['symbol']
            if sid in known:
                raise ReconError('overlapping scheduled symbol '+sid)
            known[sid] = unit
    symbols = {}
    counts = Counter()
    for r in layout:
        sid = f"{r['symbol_table']}:{r['symbol_index']}"
        owner = f"{r['unit_table']}:{r['unit_index']}" if r['unit_index'] else None
        if sid in symbols:
            raise ReconError('duplicate original symbol '+sid)
        if sid in known and owner is None:
            from . import auto_gaps
            candidate = catalog.get('units', {}).get(known[sid], {})
            if (not candidate.get('provisional_owner') or not auto_gaps.candidate(
                    r, known[sid], candidate['path'].rsplit('/', 1)[-1])
                    or sid not in catalog['methods'][known[sid]]['contiguous']):
                raise ReconError('inconsistent provisional symbol '+sid)
            reason = 'provisional_owner'
        elif sid in known:
            if known[sid] != owner or not r['size'] or r['binding'] not in ('local', 'global'):
                raise ReconError('inconsistent scheduled symbol '+sid)
            reason = 'scheduled'
        elif not r['size']:
            reason = 'zero_size'
        elif r['binding'] == 'weak':
            reason = 'weak_with_reference' if sid in weak_sites else 'weak'
        elif not owner:
            reason = 'ambiguous_owner' if r['unit_candidates'] else 'unassigned'
        elif sid in projected:
            reason = 'compiler_omission' if sid in contiguous else 'file_boundary'
        elif owner in catalog['skipped']:
            reason = 'file_blocked'
        elif owner in scheduled:
            reason = 'no_body_slot'
        else:
            reason = 'outside_pool'
        counts[reason] += 1
        symbols[sid] = dict(address=r['address'], size=r['size'], binding=r['binding'],
                            owner=owner, disposition=reason)
        if reason == 'provisional_owner':
            symbols[sid]['candidate'] = known[sid]
        if r['emitted_index']:
            symbols[sid]['emitted'] = f"{r['symbol_table']}:{r['emitted_index']}"
    if known.keys()-symbols.keys() or weak_sites.keys()-symbols.keys():
        raise ReconError('unknown symbol in scheduling evidence')
    return symbols, dict(counts)


def record(config, profile, image, catalog, scheduled, *, queues=()):
    from . import auto_discover, auto_predecessors
    if (profile['program'] != auto_plan.PROGRAM or image.kind != 2
            or sha256(image.data).hexdigest() != profile['program_sha256']):
        raise ReconError('wrong original for symbol inventory')
    layout, _, _ = derive(image)
    files = {k:v['path'] for group in ('units','skipped') for k,v in catalog[group].items()}
    weak = auto_weak_slots.candidates(config, image, profile, files, auto_discover.index(config))
    symbols, counts = classify(layout, catalog, scheduled, weak)
    spans = [(r['address'], r['size']) for r in layout if r['size']]
    totals = dict(file_bytes=len(image.data),
                  executable_bytes=sum(s.size for s in image.sections if s.flags & 4 and s.kind != 8),
                  symbols=len(symbols), sized_starts=len({a for a,_ in spans}),
                  function_bytes=calibration.unique_bytes(spans))
    doc = dict(version=1, program=profile['program'], program_sha256=profile['program_sha256'],
               reference=catalog['revision'], totals=totals, dispositions=counts, symbols=symbols,
               skipped=catalog['skipped'], sources=files)
    checksum = digest(doc)
    atomic_json(auto_evidence._path(config, PATH), dict(doc, checksum=checksum))
    return dict(path=PATH, checksum=checksum, totals=totals, dispositions=counts,
                predecessors=auto_predecessors.record(config, profile, layout, queues))
