"""Recover one independently indexed method group from a split reference source."""
from collections import defaultdict
from hashlib import sha256
from pathlib import PurePosixPath
import re

from . import (auto_dedicated, auto_fragments, auto_include_retry, build, calibration,
               comparison, type_inventory)
from .config import ReconError


def groups(units, population, indexed, prefix):
    """ELF supplies the owner. Never borrow another owner's reference file."""
    occupied = {path.casefold() for path in units.values()}
    proposed = defaultdict(dict)
    for key in units:
        for sid, item in population.get(key, {}).items():
            sites = indexed.get((item['address'], item['prototype']), ())
            if len(sites) != 1 or item.get('unit') != key or item.get('symbol') != sid:
                continue
            site, = sites
            name = site.removeprefix(prefix)
            if (name != site and name.casefold() not in occupied and type_inventory._safe(name)
                    and re.fullmatch(r'[\w+./-]+\.cpp', name, re.ASCII)):
                proposed[key, name][sid] = item['prototype']
    return proposed


def _headers(path, symbols, direct):
    sibling = path[:-4]+'.h'
    paths = {header for _, header, _ in direct if header}
    if sibling in paths:
        return [sibling]
    # An aggregate source can supply implementations for many classes.
    # Require a unique, directly included declaring header per retained class.
    owners = set()
    for prototype in symbols:
        scope = prototype.split('(', 1)[0].split('::')
        if len(scope) < 2:
            raise ValueError('unscoped aggregate member')
        owners.add(scope[-2])
    selected = [name for name in paths if PurePosixPath(name).stem in owners]
    if {PurePosixPath(name).stem for name in selected} != owners or len(selected) != len(owners):
        raise ValueError('ambiguous declaring header')
    return sorted(selected)


def _source(path, files, graph, pinned, profile, *, ordinary=False):
    raw = files[path]
    if b'#if' in raw:
        compat = 'Platform/X87Compat.h'
        raw = auto_dedicated.fragment_source(profile, raw, pinned.get(compat) if compat in graph['edges'][path]
                                             else None, split=True, ordinary=ordinary)
    return raw


def _draft(unit, path, output, selected, population, files, graph, pinned, cache, profile, ownership):
    raw = _source(path, files, graph, pinned, profile)
    files = files | {path: raw}
    fragments = auto_fragments.extract(path, raw, selected, preserve_lines=True)
    keep = auto_fragments.owned_run(ownership, unit, fragments[1])
    if not keep:
        return
    direct = list(auto_include_retry._direct(path, files, graph, expanded=True))
    headers = _headers(path, [selected[sid] for sid in keep], direct)
    result = assemble(unit, path, output, population, files, graph, pinned, cache, profile,
                      fragments, keep, direct, headers)
    if result:
        result[0]['split_source'] = dict(path=path, sha256=graph['sha256'][path])
    return result


def assemble(unit, path, output, population, files, graph, pinned, cache, profile,
             fragments, keep, direct, headers, *, external=False):
    """Use only the resolved declarations and the original source's directly included dependencies."""
    from . import auto_discover
    marked, bodies, rejected, spans = fragments
    inputs = set()
    for name in headers:
        inputs.update(auto_discover.dependencies(name, graph))
    code = 'src/'+output
    values = auto_discover._values(output, marked, sorted(inputs), pinned, cache, profile, files, graph, {})
    extra = []
    if restored := auto_include_retry._recover(path, code, values, files, graph, pinned, cache,
                                               profile, None, expanded=True, external=external):
        extra, values = restored
    # Paths in the secondary preamble were relative to a different directory.
    # Use unambiguous project includes and only spare lines before the first body.
    names = {directive: name for directive, name, _ in direct}
    directives = ['"'+name+'"' for name in headers]
    directives.extend('"'+names[d]+'"' if names[d] else d for d in extra)
    lines = marked.split('\n')
    if len(directives) >= min(start for start, _ in spans.values()) or any(lines[1:len(directives)]):
        return
    lines[:len(directives)] = ['#include '+d for d in directives]
    text = '\n'.join(lines)
    comparison.style('\n'.join(lines[:len(directives)]), header=True)
    values[code] = text.encode()
    check = type_inventory.graph({name[4:]: data if name == code else b'' for name, data in values.items()})
    expected = set(headers) | {names[d] for d in extra if names[d]}
    if check['unresolved'][output] or set(check['edges'][output]) != expected:
        return
    entry = dict(kind='source', name=PurePosixPath(output).name, source=code, option_set='candidate', bodies=bodies)
    desc = dict(version=1, defaults={}, option_sets=dict(candidate=profile['spec']), units={unit: entry})
    build.validate_description(desc)
    plan = dict(version=3, profile=profile, description=desc, units={unit: code},
                files={name: sha256(value).hexdigest() for name, value in values.items()},
                pilot=[], remainder=[population[s] for s in bodies], excluded=rejected, seeds={}, hints={},
                fragments=spans)
    if keep != bodies.keys():
        plan, values = auto_fragments.reduce_methods(plan, values, bodies.keys()-keep)
    return plan, values, sorted(bodies)


def recover(catalog, drafts, spans, ownership, profile, units, population, options, files, graph, pinned, cache):
    """Preserve every normal draft and its address ranges before considering alternatives."""
    if not ownership or not auto_dedicated._enabled(profile):
        return
    for key, path in sorted(options, key=lambda pair: (-len(options[pair]), pair)):
        if key not in catalog['skipped'] or path not in files:
            continue
        output = units[key]
        try:
            draft = _draft(key, path, output, options[key, path], population[key], files, graph, pinned,
                           cache, profile, ownership)
        except (RecursionError, ValueError, ReconError):
            continue
        if not draft:
            continue
        plan, values, projected = draft
        proposed = [(item['address'], item['size']) for item in plan['remainder']]
        if calibration.unique_bytes(spans+proposed) != sum(size for _, size in spans+proposed):
            continue
        spans.extend(proposed)
        plan.update(revision=catalog['revision'], parent=catalog['parent'], reference=graph['sha256'][output])
        catalog['units'][key] = dict(path=output, bodies=len(proposed), dependencies=len(values)-1,
                                     source_bytes=len(files[output]), source_sha256=plan['reference'],
                                     split_source=plan['split_source'])
        catalog['methods'][key] = dict(source=path, projected=projected, contiguous=sorted(plan['fragments']))
        drafts[key] = plan, values
        del catalog['skipped'][key]
