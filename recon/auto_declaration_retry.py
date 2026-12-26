"""Replay a failed isolated source with its missing, measured declaration providers."""
from functools import cached_property
from hashlib import sha256
import re

from . import (auto, auto_dedicated, auto_fragments, auto_headers, auto_id_linkage, auto_include_retry,
               build, comparison, headers, source, type_inventory)
from .config import ReconError
from .util import digest


SUFFIX = '-declarations'
_POINTERS = {
    'Scene/Object/PlayerManager.h': ('world', 'PlayerManager', 'playerManager'),
    'Game/IGame.h': ('', 'IGame', 'game'),
    'Game/IGameLogic.h': ('', 'IGameLogic', 'gameLogic'),
    'Scene/Object/ObjectTypes/Base/ObjectTemplateManager.h':
        ('world', 'ObjectTemplateManager', 'objectTemplateManager'),
}
_IDS = 'Core/Ids.h'
_ENUM = re.compile(r'(?m)^\s*enum\s+([A-Za-z_]\w*)\s*(?:\{|:\s*int\s*[;{])')
_DIAGNOSIS = re.compile(r"error: \x60\s*([A-Za-z_]\w*)\s*' (?:undeclared|was not declared|has not been declared)\b")


def _hashes(files):
    return {path: sha256(value).hexdigest() for path, value in files.items()}


def _diagnosed(plan, reason, data):
    """Match the identifier to the actual compiler line in a retained method."""
    failed = auto_fragments.failed_methods(plan, reason)
    if not failed:
        return set()
    path, = plan['units'].values()
    lines = source.masked(data.decode()).split('\n')
    pattern = r'(?m)^/checkout/'+re.escape(path)+r':(\d+):(?:\d+:)?\s*'
    names = set()
    for hit in re.finditer(pattern, reason):
        n = int(hit[1])
        if not (0 < n <= len(lines) and any(plan['fragments'][sid][0] <= n < plan['fragments'][sid][1]
                                           for sid in failed)):
            continue
        message = ' '.join(reason[hit.end():hit.end()+224].split())
        error = _DIAGNOSIS.match(message)
        if 'split_source' in plan and message.startswith("error: syntax error before \x60>' token"):
            casts = re.findall(r'\bstatic_cast\s*<\s*([A-Za-z_]\w*)\s*>', lines[n-1])
            if len(casts) == 1:
                names.add(casts[0])
        if error and re.search(r'\b'+error[1]+r'\b', lines[n-1]):
            names.add(error[1])
    return names


def _pointer(image, name, reference, installed):
    scope, kind, var = _POINTERS[name]
    declaration = r'(?m)^\s*extern\s+'+kind+r'\s*\*\s*'+var+r'\s*;\s*$'
    for raw in reference, installed:
        if len(re.findall(declaration, source.masked(raw.decode('utf-8-sig')))) != 1:
            return False
    label = '_ZN4dice3hfe'+('5world' if scope else '')+str(len(var))+var+'E'
    objects = [s for s in image.symtab if s.name == label]
    if len(objects) != 1:
        return False
    symbol, = objects
    return ((symbol.kind, symbol.binding, symbol.visibility, symbol.size) == (1, 1, 0, 4)
            and symbol.value % 4 == 0 and 0 < symbol.section < len(image.sections)
            and image.section(symbol.section).flags & 3 == 3)


class Evidence:
    """One read of production proofs per discovery, including earlier accepted header versions."""
    def __init__(self, config, image):
        self.config = config
        self.image = image

    @cached_property
    def pins(self):
        return {(name.removeprefix('/checkout/src/'), info['sha256'])
                for _, row in headers.accepted_units(self.config.root)
                for name, info in row['after']['dependencies'].items()
                if name.startswith('/checkout/src/') and info != 'kit' and info.get('path') == name}

    @cached_property
    def installed(self):
        result = {}
        for path in (self.config.root/'src').rglob('*.h'):
            name = path.relative_to(self.config.root/'src').as_posix()
            if path.resolve() == path and path.is_file() and path.stat().st_size <= type_inventory.MAX_HEADER:
                data = path.read_bytes()
                if (name, sha256(data).hexdigest()) in self.pins:
                    result[name] = data
        return result

    def providers(self, names, path, files, graph, available, *, split=False):
        enums = {}
        for directive, name, _ in auto_include_retry._direct(path, files, graph, expanded=split):
            if name not in available:
                continue
            if name == _IDS:
                registry = auto_headers._constants(auto_headers._clean(available[name])) or {}
                entries = {k: v for k, v in registry.items() if k[1] in names}
                if auto_id_linkage._declarations(self.image, entries):
                    yield directive, name
            # Existing ordinary declaration queues must keep their original provider set.
            elif (name in _POINTERS and (split or _POINTERS[name][2] != 'objectTemplateManager')
                  and _POINTERS[name][2] in names
                  and _pointer(self.image, name, files[name], available[name])):
                yield directive, name
            elif split and names:
                # A cast can fail on its closing bracket. Require one direct
                # provider of that enum in both the reference and the build.
                public = _ENUM.findall(source.masked(files[name].decode()))
                installed = _ENUM.findall(source.masked(available[name].decode()))
                for enum in names.intersection(public, installed):
                    enums.setdefault(enum, {})[name] = directive
        for enum in sorted(enums):
            providers = enums[enum]
            if len(providers) == 1:
                name, = providers
                yield providers[name], name


def _positions(data, header=False):
    """Blank file-scope lines only. Never move a source marker or a header declaration."""
    lines = data.decode().split('\n')
    cleaned = source.masked(data.decode()).split('\n')
    if header:
        first = next((i for i, line in enumerate(cleaned) if line.strip()), None)
        if first is None or first+1 >= len(lines):
            return []
        guard = re.fullmatch(r'#ifndef\s+(\w+)', cleaned[first].strip())
        if not guard or cleaned[first+1].strip().split() != ['#define', guard[1]]:
            return []
        start = first+2
    else:
        start = 1
    free = []
    for i in range(start, len(lines)):
        if not lines[i].strip():
            free.append(i)
        elif not re.match(r'\s*#include\s', cleaned[i]) and cleaned[i].strip():
            break
    if header and len(re.findall(r'(?m)^#if', '\n'.join(cleaned))) == 1:
        end = next((i for i in reversed(range(len(lines))) if cleaned[i].strip()), None)
        if (end and cleaned[end].strip() == '#endif' and not lines[end-1].strip()
                and end-1 not in free and '\n'.join(cleaned[:end-1]).rstrip().endswith('}')):
            free.append(end-1)
    return free


def _insert(code, values, directives, *, source_only=False):
    result = values.copy()
    todo = list(directives)
    paths = (code,) if source_only else (code, code[:-4]+'.h')
    for path in paths:
        if not todo or path not in values:
            break
        data = values[path]
        lines = data.split(b'\n')
        for index in _positions(data, path != code):
            if not todo:
                break
            lines[index] = ('#include '+todo.pop(0)).encode()
        result[path] = b'\n'.join(lines)
    if not todo:
        return result


def _inputs(evidence, names, code, path, values, files, graph, frozen, *, split=False):
    from . import auto_discover
    available = evidence.installed if frozen is None else frozen
    selected = {}
    for directive, provider in evidence.providers(names, path, files, graph, available, split=split):
        if 'src/'+provider not in values:
            selected.setdefault(provider, '"'+provider+'"' if split else directive)
    if not selected or len(selected) > 4:
        return
    additions = {}
    # Resolve against the private owner first. Stop at existing includes
    # rather than importing a different installed version of their closure.
    available = available | {k[4:]: v for k, v in values.items() if k.endswith('.h')}
    graph = type_inventory.graph(available)
    for name in values:
        if name.endswith('.h'):
            graph['edges'][name[4:]] = []
            graph['unresolved'][name[4:]] = []
    for provider in selected:
        for name in auto_discover.dependencies(provider, graph):
            if 'src/'+name not in values:
                additions['src/'+name] = available[name]
    if (len(additions) > 32 or
            len({p.casefold() for p in additions.keys() | values.keys()}) != len(additions)+len(values)):
        return
    # A split source was moved across directories. Rebase direct
    # providers into its spare preamble, never into another class header.
    result = _insert(code, values, selected.values(), source_only=split)
    if not result:
        return
    result.update(additions)
    if split:
        check = type_inventory.graph({name[4:]: data if name == code else b'' for name, data in result.items()})
        if check['unresolved'][code[4:]] or not selected.keys() <= set(check['edges'][code[4:]]):
            return
    # Source fragments contain reserved slot markers. Validate only the
    # new preprocessor lines there, and the complete unmarked header.
    comparison.style(''.join('#include '+item+'\n' for item in selected.values()), header=True)
    header = code[:-4]+'.h'
    if result.get(header) != values.get(header):
        comparison.style(result[header].decode(), header=True)
    return list(selected), result


def retry(evidence, base, unit, plan, values, path, files, graph):
    """Derive one sibling from a failed base or failed include retry, never a measured queue."""
    sibling = base.with_name(unit+SUFFIX)
    registered = (sibling/'plan.json').is_file()
    failure = base/'blocked.json'
    if not (failure.is_file() or registered or sibling.is_symlink()):
        return
    for target in (failure, base/'plan.json', base/'baseline', sibling, sibling/'plan.json', sibling/'baseline'):
        if target.resolve() != target:
            raise ReconError('linked declaration retry '+unit)
    if not failure.is_file():
        raise ReconError('missing declaration retry parent '+unit)
    blocked = auto.read(failure)
    code = plan['units'][unit]
    names = _diagnosed(plan, blocked['reason'], values[code])
    if not names or not auto_dedicated._enabled(plan['profile']):
        if registered:
            raise ReconError('orphaned declaration retry '+unit)
        return
    if (base.name != unit+(auto_include_retry.SUFFIX if 'include_retry' in plan else '')
            or plan['version'] != 3 or plan.get('pilot') or plan.get('experiments') or plan.get('destructor_family')
            or set(plan['units']) != {unit} or blocked['status'] != 'blocked' or blocked['plan'] != digest(plan)
            or plan['reference'] != sha256(files[path]).hexdigest() or auto.read(base/'plan.json') != plan
            or any((base/name).exists() for name in ('baseline.json', 'current', 'run.json'))
            or comparison.source_inputs(base/'baseline') != plan['files'] or _hashes(values) != plan['files']):
        raise ReconError('changed failed declaration inputs '+unit)
    provider_path = path
    if 'split_source' in plan:
        split = plan['split_source']
        provider_path = split['path']
        if (code != 'src/'+path or provider_path == path or provider_path not in files
                or sha256(files[provider_path]).hexdigest() != split['sha256']):
            raise ReconError('changed split declaration inputs '+unit)
    frozen = None
    if registered:
        # A later publication may extend the registry. Verify the exact earlier
        # bytes against the original production receipts instead of drifting.
        tree = sibling/'baseline'
        saved = auto.read(sibling/'plan.json')
        if comparison.source_inputs(tree) != saved['files']:
            raise ReconError('changed declaration baseline '+unit)
        frozen = {}
        for name, pin in saved['files'].items():
            if name in values:
                continue
            if not name.startswith('src/') or (name[4:], pin) not in evidence.pins:
                raise ReconError('unknown declaration provider '+unit)
            frozen[name[4:]] = build.tree_path(tree, name).read_bytes()
    try:
        proposal = _inputs(evidence, names, code, provider_path, values, files, graph, frozen,
                           split='split_source' in plan)
    except (ValueError, RecursionError, ReconError):
        proposal = None
    if not proposal:
        if registered:
            raise ReconError('changed declaration projection '+unit)
        return
    added, inputs = proposal
    record = dict(plan=digest(plan), failure=digest(blocked), parent=base.name, providers=added)
    draft = dict(plan, files=_hashes(inputs), declaration_retry=record)
    draft.pop('include_retry', None)
    draft, inputs = auto_fragments.restore(sibling, draft, inputs)
    if (registered and saved != draft or not registered and any(
            (sibling/name).exists() for name in ('baseline.json', 'run.json', 'blocked.json'))):
        raise ReconError('changed declaration enrollment '+unit)
    return draft, inputs
