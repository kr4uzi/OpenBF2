"""Recover missing original weak members from a measured consumer's own class.

An original file record identifies an emission site. A reference translation
unit can combine that class and its consumer. Only the private object, source
and declaration together may justify an alternative compiler trial.
"""
from collections import defaultdict
import re

from . import (auto_data, auto_interface_reads, auto_interface_variants, auto_owner_slice, auto_slots,
               auto_startup, auto_type_plan, auto_weak_inline, auto_weak_jobs, build, source)


def local(image, owner, names):
    """Match requested methods to the exact object that produced this queue receipt."""
    if (not names or not owner.state.get('snapshot') or owner.plan['units'].keys() != {owner.key}
            or owner.plan.get('pilot') or owner.plan.get('experiments') or owner.plan.get('destructor_family')):
        return {}
    row = next(iter(owner.rows.values()))
    try:
        obj = auto_data._cached(owner.view.root, owner.key, row)
        return {sid: name for sid, name, _, _, actual, _ in
                auto_weak_jobs.requested(image, obj, owner, set(row['facts']), names)
                if actual.binding == 1}
    except auto_type_plan._UNSUPPORTED:
        return {}


def _in_source(text, names):
    """Use inline only for a class declared in the same source file, leaving line numbers intact."""
    ranges = {}
    definitions = auto_slots._definitions(source.masked(text), ranges=ranges)
    starts = set()
    for _, name in names:
        qualified = auto_weak_inline.method(name)
        (_, body, _), = definitions[qualified, name.startswith('_ZNK')]
        start, _, _ = ranges[body]
        if re.match(r'(?:inline|static|extern)\b', text[start:]):
            return
        starts.add(start)
    if len(starts) == len(names):
        for start in sorted(starts, reverse=True):
            text = text[:start]+'inline '+text[start:]
        return text


def _related(owner, files, header, jobs, agreed, facts, *, matched):
    """Find a single matching declaration for a class other than the consumer."""
    text = files[owner.path].decode()
    for sid, name, qualified, _, actual, measured in jobs:
        key = qualified, name.startswith('_ZNK')
        if (measured != matched or actual.binding != 1 or key not in agreed or 'binding '+sid in facts
                or re.search(r'\bDebug\s*\(', agreed[key][1])):
            continue
        cls, member = qualified.rsplit('::', 1)
        if not measured and member not in auto_interface_variants.IDENTIFIERS and member != 'addRef':
            continue
        if member.startswith('~') or owner.path.endswith('/'+cls.split('::')[-1]+'.cpp'):
            # The sibling class and destructor pairs already have their own rules.
            continue
        # The class may be file-local or declared in a private included header.
        # Demand the method's exact scope, signature and virtual declaration.
        sibling = '/'+cls.split('::')[-1]+'.h'
        sources = {owner.path} | {p for p in files if p.startswith('src/') and p.endswith(sibling)}
        if header:
            sources.add(header)
        paths = []
        for path in sorted(sources):
            data = files[path].decode()
            if path != owner.path and re.search(r'\b(?:__LINE__|__FILE__|BF_ASSERT\w*|Debug)\b|(?m:^\s*#\s*line\b)', data):
                continue
            try:
                if auto_owner_slice._edit(text, data, [(None, name)], facts):
                    paths.append(path)
            except auto_type_plan._UNSUPPORTED:
                continue
        if len(paths) == 1:
            yield paths[0], cls, member, sid, name, agreed[key][1]


def alternatives(owner, files, header, jobs, agreed, facts, groups):
    """Offer one definition group, splitting rejected groups on subsequent visits."""
    text = files[owner.path].decode()
    requests = defaultdict(list)
    for path, cls, _, sid, name, _ in _related(owner, files, header, jobs, agreed, facts, matched=True):
        requests[path, cls].append((sid, name))

    for (path, cls), members in sorted(requests.items(), key=lambda pair: -len(pair[1])):
        for _, names in groups({cls: members}):
            try:
                if path == owner.path:
                    cpp = _in_source(text, names)
                    if not cpp:
                        continue
                    edits = {path: cpp.encode()}
                else:
                    pair = auto_owner_slice._edit(text, files[path].decode(), names, facts, preserve=True)
                    if not pair or pair[2]:
                        continue
                    cpp, h, _ = pair
                    edits = {owner.path: cpp.encode(), path: h.encode()}
                if cpp.count('\n') == text.count('\n'):
                    yield 'provider functions', sorted(s for s, _ in names), edits
            except auto_type_plan._UNSUPPORTED:
                continue


def _local_interfaces(image, obj, path, files, facts, cls, methods, release_pattern):
    """Keep definitions and the declaration of a source-local class in the same file."""
    text = files[path].decode()
    if method := methods.get('addRef'):
        updated = auto_interface_variants._inline_release(
            image, facts, cls, text, method, release_pattern, local=True)
        if updated and (cpp := _in_source(updated, [method[:2]])) and cpp.count('\n') == text.count('\n'):
            yield 'local counter increment', [method[0]], {path: cpp.encode()}
    registry = auto_interface_variants.REGISTRY
    query = methods.get('queryInterface')
    if not query or registry not in files:
        return
    dispatch = auto_interface_reads.dispatch(image, obj, cls, query, files, text, text, facts, files[registry])
    if not dispatch:
        return
    replacement, staged, linked = dispatch
    original = query[2]
    if staged != text or text.count(original) != 1:
        return
    if text.count('\n'+original) == 1 and replacement.count('\n') == original.count('\n')+1:
        original, replacement = '\n'+original, ' '+replacement
    if replacement.count('\n') != original.count('\n'):
        return
    staged = text.replace(original, replacement)
    options = [[query[:2]]]
    getter = methods.get('getInterfaceID')
    if getter and getter[1].endswith('14getInterfaceIDEv'):
        load = auto_startup._code(image, image.functions[getter[1]][0])
        word = re.fullmatch(r'\{\s*return\s+(IID_\w+)\s*;\s*\}', getter[2])
        if (word and re.search(r'\b'+word[1]+r'\b', query[2])
                and re.fullmatch(rb'\x55\xa1....\x89\xe5\x5d\xc3', load, re.S)
                and auto_interface_reads._object(image, (tuple(cls.split('::')[:-1]), word[1]),
                                                 int.from_bytes(load[2:6], 'little'))):
            options.insert(0, [query[:2], getter[:2]])
    for members in options:
        if (cpp := _in_source(staged, members)) and cpp.count('\n') == text.count('\n'):
            yield 'linked local dispatch', sorted(sid for sid, _ in members), {path: cpp.encode(), registry: linked}


def interfaces(image, obj, owner, files, header, jobs, agreed, facts, release_pattern):
    """Try the same verified counter and ID proposals in a related class's own header."""
    related = defaultdict(dict)
    for path, cls, member, sid, name, body in _related(owner, files, header, jobs, agreed, facts, matched=False):
        if path != header:
            related[path, cls][member] = sid, name, body
    for (path, cls), methods in related.items():
        try:
            if path == owner.path:
                yield from _local_interfaces(image, obj, path, files, facts, cls, methods, release_pattern)
                continue
            if 'addRef' in methods:
                yield from auto_interface_variants.increments(
                    image, owner.path, path, files, facts, {cls: methods['addRef']}, release_pattern)
            yield from auto_interface_variants.proposals(
                image, obj, owner.path, path, files, facts, cls, methods, None)
        except auto_type_plan._UNSUPPORTED:
            continue


def comparison_before(image, original, measured, requested):
    """Align the category of a newly bound weak function for a private comparison.

    Both check lists use the same function judge. A formerly strong copy of
    a weak member outside the original file changes lists once binding agrees.
    No saved result is changed. All other facts still have to survive.
    """
    if image.kind != 2 or not 1 <= len(requested) <= 8 or requested.keys() & original.keys():
        return original
    aligned = {}
    for member, name in requested.items():
        definitions = image.functions.get(name, ())
        if len(definitions) != 1:
            return original
        symbol, = definitions
        if (symbol.kind != 2 or symbol.binding != 2 or symbol.visibility or not symbol.section
                or not symbol.size or build.record_key(symbol) != member):
            return original
        check = 'checks function '+member
        copy = 'header_copies function '+member
        binding = 'binding '+member
        for sid, row in original.items():
            before, after = row['facts'], measured[sid]['facts']
            if (before.count(check) != 1 or copy in before or binding in before
                    or check in after or after.count(copy) != 1 or after.count(binding) != 1):
                return original
        aligned[check] = copy
    return {sid: dict(row, facts=[aligned.get(f, f) for f in row['facts']]) for sid, row in original.items()}
