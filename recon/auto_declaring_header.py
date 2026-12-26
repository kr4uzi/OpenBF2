"""Resolve skipped ordinary methods through the directly included declaring class."""
from pathlib import PurePosixPath
import re

from . import (auto_dedicated, auto_fragments, auto_gaps, auto_headers, auto_include_retry, auto_slots,
               auto_split_sources, calibration, source)
from .config import ReconError


def _header(prototypes, direct):
    owners = {proto.split('(', 1)[0].rpartition('::')[0] for proto in prototypes}
    if len(owners) != 1 or not all(owners):
        raise ValueError('no unique declaring class')
    owner, = owners
    short = owner.split('::')[-1]
    matches = {path for _, path, names in direct if path and short in names}
    if len(matches) != 1:
        raise ValueError('no unique directly included declaration')
    return owner, matches.pop()


def _constants(fragments, keep, direct, pinned):
    """Retain a directly included, constant-only pinned header used by a kept definition."""
    marked, _, _, spans = fragments
    lines = marked.split('\n')
    words = set()
    for sid in keep:
        start, end = spans[sid]
        words.update(re.findall(r'\b[A-Za-z_]\w*\b', source.masked('\n'.join(lines[start-1:end-1]))))
    for _, name, _ in direct:
        if name not in pinned:
            continue
        try:
            constants = auto_headers._constants(auto_headers._clean(pinned[name]))
        except (ValueError, ReconError):
            # Other pinned includes need not be constant registries.
            continue
        if constants and any(identifier in words for _, identifier in constants):
            yield name


def _remaining(inventory, units, files):
    # Give every prior projection priority over newly recognized guards.
    for key in sorted(inventory['skipped']):
        if units[key][:-4]+'.h' not in files:
            yield key, False
    guards = {guard.encode() for guard in auto_dedicated._ORDINARY}
    for key in sorted(inventory['skipped']):
        path = units[key]
        if path[:-4]+'.h' in files and inventory['skipped'][key].get('methods') != 'conditional scope':
            continue
        if any(line.strip() in guards for line in files.get(path, b'').splitlines()):
            yield key, True


def _draft(key, path, group, selected, trial, files, graph, pinned, cache, profile, ownership, *, ordinary=False):
    raw = auto_split_sources._source(path, files, graph, pinned, profile, ordinary=ordinary)
    files = files | {path: raw}
    fragments = auto_fragments.extract(path, raw, selected, preserve_lines=True)
    keep = auto_fragments.owned_run(ownership, key, fragments[1])
    if trial:
        keep &= auto_gaps.adjoining(ownership, key, keep)
    if not keep:
        return
    direct = list(auto_include_retry._direct(path, files, graph, expanded=True, external=ordinary))
    owner, header = _header([selected[s] for s in keep], direct)
    if ordinary:
        from . import auto_local_helpers
        fragments = auto_local_helpers.retain(raw, owner, fragments, selected, keep)
    headers = [header, *dict.fromkeys(_constants(fragments, keep, direct, pinned))]
    proposed = auto_split_sources.assemble(key, path, path, group, files, graph, pinned, cache, profile,
                                          fragments, keep, direct, headers, external=ordinary)
    if not proposed:
        return
    plan, values, projected = proposed
    # Require the complete qualified type exactly once in the converted closure.
    definitions = [name for name, data in values.items() if name != 'src/'+path
                   for row in auto_slots._classes(data.decode('utf-8-sig'))
                   if row['name'] == owner]
    if definitions != ['src/'+header]:
        return
    plan['declaring_header'] = header
    return plan, values, projected


def _indexed(key, path, group, rows):
    from . import auto_discover
    return {sid: item['prototype'] for sid, item in group.items()
            if item['unit'] == key and item['symbol'] == sid
            and rows.get((item['address'], item['prototype'])) == {auto_discover.PREFIX+path}}


def recover(profile, image, ownership, records, population, rows, units, provisional, files, pinned, projected):
    """Consider only skipped records after all original and alternate source claims."""
    if (not auto_dedicated._enabled(profile)
            or auto_dedicated._conditions(profile['spec']) != auto_dedicated._LINUX_SERVER):
        return ownership
    inventory, drafts, graph, cache, spans = projected
    for key, ordinary in _remaining(inventory, units, files):
        path = units[key]
        if (key in drafts or key in inventory['units'] or path not in files
                or PurePosixPath(path).name != records[key]):
            continue
        group = population.get(key, {})
        selected = _indexed(key, path, group, rows)
        trial = not selected and key in provisional
        if trial:
            group = provisional[key]
            selected = _indexed(key, path, group, rows)
        if not selected:
            continue
        if ownership is None:
            ownership = auto_fragments.Ownership(image)
        try:
            proposal = _draft(key, path, group, selected, trial, files, graph, pinned, cache, profile, ownership,
                              ordinary=ordinary)
        except (ValueError, RecursionError, ReconError):
            continue
        if not proposal:
            continue
        plan, values, methods = proposal
        new = [(i['address'], i['size']) for i in plan['remainder']]
        if calibration.unique_bytes(spans+new) != sum(size for _, size in spans+new):
            continue
        spans.extend(new)
        plan.update(revision=inventory['revision'], parent=inventory['parent'], reference=graph['sha256'][path])
        entry = dict(path=path, bodies=len(new), dependencies=len(values)-1, source_bytes=len(files[path]),
                     source_sha256=plan['reference'], declaring_header=plan['declaring_header'])
        if trial:
            entry['provisional_owner'] = True
            plan['provisional_owner'] = key
        inventory['units'][key] = entry
        inventory['methods'][key] = dict(source=path, projected=methods, contiguous=sorted(plan['fragments']))
        drafts[key] = plan, values
        del inventory['skipped'][key]
    return ownership
