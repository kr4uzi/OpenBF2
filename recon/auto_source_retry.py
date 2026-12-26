"""Rebuild failed fragments with diagnosed declarations from their own pinned source."""
from collections import defaultdict
from hashlib import sha256
import re

from . import (auto, auto_declaration_retry, auto_dedicated, auto_fragments, auto_include_retry,
               auto_slots, build, comparison, source)
from .config import ReconError
from .util import digest


SUFFIX = '-sources'
_SPACE = re.compile(r'namespace(?:\s+([A-Za-z_]\w*))?')
_STORAGE = re.compile(r'(?:(?:static|extern|const|unsigned|signed)\s+)*'
                      r'(?:\w+::)*\w+(?:\s*\*+\s*(?:const\s+)?|\s+)'
                      r'([A-Za-z_]\w*)\s*(?:=\s*[^;{}]+)?')
_LOCATION = re.compile(r'\b(?:__LINE__|__FILE__|BF_ASSERT\w*|Debug)\b')
_PARENTS = ('include_retry', 'declaration_retry', 'header_retry')


def _blocks(text):
    """Inspect free functions and declarations at namespace scope, never a method's locals."""
    if re.search(r'/\* (?:recon|end):|\\[ \t]*\n|\?\?[=/\x27()!<>-]', text):
        raise ValueError('unsupported local source')
    code, blocked = auto_fragments._context(text)
    if re.search(r'''["']|/\*|<%|%>|%:''', code):
        raise ValueError('incomplete local source token')
    stack, pairs = [], {}
    for brace in re.finditer(r'[{}]', code):
        if brace[0] == '{':
            stack.append(brace.start())
        elif stack:
            pairs[stack.pop()] = brace.end()
        else:
            raise ValueError('unbalanced source')
    if stack:
        raise ValueError('unbalanced source')
    start, scopes = 0, []
    for hit in re.finditer(r'[{};]', code):
        if hit.start() < start:
            continue
        prefix = code[start:hit.start()]
        lo = start+len(prefix)-len(prefix.lstrip())
        head = prefix.strip()
        start = hit.end()
        if hit[0] == '}':
            if not scopes:
                raise ValueError('unexpected namespace end')
            scopes.pop()
            continue
        if hit[0] == '{':
            if space := _SPACE.fullmatch(head):
                scopes.append(space[1])
                continue
            start = pairs[hit.start()]
            method = auto_slots._DEFINITION.fullmatch(head)
            if (not method or '::' in method[1]
                    or None not in scopes and not re.match(r'(?:inline\s+)?static\b', head)):
                continue
            name = method[1]
        else:
            variable = _STORAGE.fullmatch(head)
            if (not variable or None not in scopes and not re.match(r'(?:static|extern|const)\b', head)
                    or head.startswith('extern ') and '=' in head):
                continue
            name = variable[1]
        if any(lo < b and a < start for a, b in blocked):
            continue
        body = text[lo:start]
        if _LOCATION.search(code[lo:start]):
            continue
        yield name, tuple(scopes), text.count('\n', 0, lo), body


def _helpers(text, diagnosed):
    """Collect complete overload groups and their transitive file-local prerequisites."""
    groups = defaultdict(list)
    for name, scopes, first, body in _blocks(text):
        groups[name].append((scopes, first, body))
    todo = set(diagnosed).intersection(groups)
    chosen = set()
    while todo:
        name = todo.pop()
        if name in chosen:
            continue
        if len({scopes for scopes, _, _ in groups[name]}) != 1:
            raise ValueError('ambiguous file-local declaration')
        chosen.add(name)
        for _, _, body in groups[name]:
            comparison.style(body)
            todo.update(groups.keys() & set(re.findall(r'\b[A-Za-z_]\w*\b', source.masked(body))))
    blocks = sorted((first, scopes, body) for name in chosen for scopes, first, body in groups[name])
    if len(blocks) > 24 or sum(len(body) for _, _, body in blocks) > 32768:
        raise ValueError('too many local dependencies')
    return sorted(chosen), blocks


def _retains(original, marked, slots):
    """Keep earlier bodies and preserve the location of line-sensitive expressions."""
    for marker in slots.values():
        left, right = '/* recon:'+marker+' */ ', ' /* end:'+marker+' */'
        if any(text.count(left) != 1 or text.count(right) != 1 or text.index(left) >= text.index(right)
               for text in (original, marked)):
            return False
        old = original.split(left, 1)[1].split(right, 1)[0]
        new = marked.split(left, 1)[1].split(right, 1)[0]
        if (old != new or _LOCATION.search(source.masked(old))
                and original.count('\n', 0, original.index(left)) != marked.count('\n', 0, marked.index(left))):
            return False
    return True


def _restore(plan, original, path, raw, diagnosed):
    """Place retained code at the reference line. Reject a changed body or moved assertion."""
    text = raw.decode('utf-8-sig').replace('\r\n', '\n')
    names, blocks = _helpers(text, diagnosed)
    if not blocks:
        return
    unit, = plan['units']
    targets = {i['symbol']: i['prototype'] for i in plan['remainder']}
    marked, slots, _, spans = auto_fragments.extract(path, raw, targets, preserve_lines=True)
    if slots != plan['description']['units'][unit]['bodies']:
        raise ValueError('different local selection')
    if not _retains(original, marked, slots):
        raise ValueError('changed retained method')
    lines = marked.split('\n')
    directives = re.findall(r'(?m)^#include [^\n]+$', original)
    if (not directives or directives[0] != lines[0] or len(directives) >= len(lines)
            or any(lines[1:len(directives)])):
        raise ValueError('no room for original includes')
    lines[:len(directives)] = directives
    for first, scopes, body in blocks:
        prefix = ''.join('namespace '+(s+' ' if s else '')+'{ ' for s in scopes)
        block = (prefix+body+' }'*len(scopes)).split('\n')
        end = first+len(block)
        if end > len(lines) or any(lines[first:end]):
            raise ValueError('overlapping local helper')
        lines[first:end] = block
    candidate = '\n'.join(lines)
    unmarked = candidate
    for marker in slots.values():
        unmarked = unmarked.replace('/* recon:'+marker+' */ ', '').replace(' /* end:'+marker+' */', '')
    comparison.style(unmarked, header=True)
    if auto_slots.map_slots(unmarked, targets) != (candidate, slots, {}):
        raise ValueError('ambiguous local helper')
    needed = set()
    for _, _, body in blocks:
        clean = source.masked(body)
        needed.update(re.findall(r'\b[A-Z][A-Za-z_0-9]*\b', clean))
        calls = set(re.findall(r'\b([a-z]\w*)\s*\(', clean))
        for functions in auto_include_retry._C.values():
            needed.update(calls & functions)
    return names, candidate.encode(), spans, needed - set(names)


def _proposal(plan, values, names, path, files, graph, pinned, cache, *, support):
    """Resolve the diagnostic only within the pinned source and its literal include preamble."""
    unit, = plan['units']
    code = plan['units'][unit]
    raw = files[path]
    if b'#if' in raw:
        compat = 'Platform/X87Compat.h'
        try:
            raw = auto_dedicated.fragment_source(
                plan['profile'], raw, pinned.get(compat) if compat in graph['edges'][path] else None)
        except (ValueError, ReconError):
            pass
    helpers, added = [], []
    if 'fragments' in plan and 'split_source' not in plan:
        try:
            restored = _restore(plan, values[code].decode(), path, raw, names)
        except (ValueError, RecursionError, ReconError):
            restored = None
        if restored:
            helpers, data, fragments, needed = restored
            if support:
                names = names | needed
            plan = dict(plan, fragments=fragments)
            values = values | {code: data}
        recovered = auto_include_retry._recover(path, code, values, files | {path: raw}, graph, pinned,
                                                 cache, plan['profile'], None, expanded=True,
                                                 declarations=names)
        if recovered:
            directives, candidate = recovered
            # Use only spare lines in the preamble. In particular a compact
            # fragment cannot acquire a shifted line-sensitive assertion.
            placed = auto_declaration_retry._insert(code, values, directives, source_only=True)
            if placed:
                added = directives
                values = candidate | {code: placed[code]}
    return plan, values, helpers, added


def retry(parent, unit, draft, values, path, files, graph, pinned, cache, expansion):
    """Keep the original failed queue and its diagnostic. Never displace a measured result."""
    sibling = parent.with_name(unit+SUFFIX)
    failure = parent/'blocked.json'
    if not (failure.exists() or sibling.exists() or sibling.is_symlink()):
        return
    for item in (parent, failure, parent/'plan.json', parent/'baseline', sibling,
                 sibling/'plan.json', sibling/'baseline'):
        if item.resolve() != item:
            raise ReconError('linked source retry '+unit)
    if not failure.is_file():
        if sibling.exists():
            raise ReconError('orphaned source retry '+unit)
        return
    blocked = auto.read(failure)
    reason = blocked['reason']
    if (not auto_dedicated._enabled(draft['profile']) or 'fragments' not in draft
            or any(k in draft for k in ('boundary_retry', 'iterator_retry', 'console_family',
                                         'experiments', 'destructor_family', 'source_retry'))
            or not auto_fragments.failed_methods(draft, reason)):
        return
    code = draft['units'][unit]
    if (draft['version'] != 3 or draft.get('pilot') or set(draft['units']) != {unit}
            or blocked['status'] != 'blocked' or blocked['plan'] != digest(draft)
            or draft['reference'] != sha256(files[path]).hexdigest()
            or auto.read(parent/'plan.json') != draft
            or any((parent/name).exists() for name in ('baseline.json', 'current', 'run.json', 'checks'))
            or comparison.source_inputs(parent/'baseline') != draft['files']
            or auto_declaration_retry._hashes(values) != draft['files']):
        raise ReconError('changed source retry inputs '+unit)
    names = auto_declaration_retry._diagnosed(draft, reason, values[code])
    if expansion:
        candidate, projected = expansion
        if (candidate.get('provisional_owner') != draft.get('provisional_owner')
                or candidate['units'] != draft['units'] or candidate['reference'] != draft['reference']
                or any(item not in candidate['remainder'] for item in draft['remainder'])
                or not _retains(values[code].decode(), projected[code].decode(),
                                draft['description']['units'][unit]['bodies'])):
            expansion = None
    proposal, inputs = expansion or (draft, values)
    saved = auto.read(sibling/'plan.json') if (sibling/'plan.json').is_file() else None
    support = saved is None or saved.get('source_retry', {}).get('support') is True
    try:
        proposal, inputs, helpers, added = _proposal(proposal, inputs, names, path, files, graph,
                                                    pinned, cache, support=support)
    except (ValueError, RecursionError, ReconError):
        return
    if not (helpers or added or expansion):
        return
    record = dict(plan=digest(draft), parent=parent.name, failure=digest(blocked), helpers=helpers, added=added)
    if support:
        record['support'] = True
    revised = {k: v for k, v in proposal.items() if k not in _PARENTS}
    revised.update(files=auto_declaration_retry._hashes(inputs), source_retry=record)
    build.validate_description(revised['description'])
    revised, inputs = auto_fragments.restore(sibling, revised, inputs)
    if (sibling/'plan.json').exists():
        if auto.read(sibling/'plan.json') != revised:
            raise ReconError('changed source retry '+unit)
    elif any((sibling/name).exists() for name in ('baseline.json', 'run.json', 'blocked.json')):
        raise ReconError('missing source retry plan '+unit)
    return revised, inputs
