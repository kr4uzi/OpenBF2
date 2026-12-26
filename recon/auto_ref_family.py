"""Reconstruct related weak interface methods in measured Linux class owners.

The same inline-definition rule applies across classes. Always instantiate it
with the recipient's own declarations, casts, base calls and field spellings.
"""
from collections import defaultdict, deque
from itertools import chain
import posixpath
import re
from types import SimpleNamespace

from . import (auto, auto_class_examples, auto_data, auto_id_linkage, auto_interface_variants,
               auto_issue_replay, auto_owner_slice, auto_owners, auto_repair, auto_slots, auto_startup,
               auto_type_plan, auto_weak_inline, auto_weak_jobs, auto_weak_tasks, build,
               comparison, emission, source, type_declarations)
from .config import ReconError
from .util import atomic_json, digest


KIND = 'reference-family'
_PROVIDER_LIMIT = 8
_INTERFACE_MEMBERS = ('14queryInterfaceEj', '14getInterfaceIDEv', '6addRefEv')
_NAMES = {'addRef': '6addRefEv', 'getRef': '6getRefEv', 'release': '7releaseEv',
          'queryInterface': '14queryInterfaceEj', 'queryImplementation': '19queryImplementationEj'}
_LINE = re.compile(r'\b(?:BF_ASSERT\w*|__LINE__|__FILE__)\b|(?m:^[ \t]*#\s*line\b)')
_ERRORS = (*auto_type_plan._UNSUPPORTED, AttributeError, IndexError, RecursionError)


def _members(image, obj, facts, excluded, wanted=None):
    """Match unambiguous definitions, excluding thunks, hidden copies and queue slots."""
    if obj.kind != 1 or image.kind != 2:
        return
    requested = set((wanted or {}).values())
    for name in sorted(obj.functions):
        if not name.startswith('_ZN') or not (name in requested or name.endswith(tuple(_NAMES.values()))):
            continue
        qualified = auto_weak_inline.method(name)
        if not qualified or not qualified.startswith('dice::hfe::'):
            continue
        cls, member = qualified.rsplit('::', 1)
        if ('~' in member or len(obj.functions[name]) != 1 or len(image.functions.get(name, ())) != 1):
            continue
        linked, candidate = image.functions[name][0], obj.functions[name][0]
        sid = build.record_key(linked)
        if (not wanted or wanted.get(sid) != name) and (
                member not in _NAMES or not name.endswith(_NAMES[member])
                or name.startswith('_ZNK') != (member == 'queryInterface')):
            continue
        if (linked.binding != 2 or candidate.binding != 1 or sid in excluded or 'binding '+sid in facts
                or any(s.kind != 2 or not s.section or s.visibility or not 0 < s.size <= 1024
                       for s in (linked, candidate))):
            continue
        measured = 'checks function '+sid in facts or 'header_copies function '+sid in facts
        yield cls, member, sid, name, measured


def _bodies(text, names=_NAMES):
    """Use only the original unmarked definitions, including the complete namespace."""
    plain = source.masked(text)
    ranges = {}
    definitions = auto_slots._definitions(plain, ranges=ranges)
    for (name, const), seen in definitions.items():
        if len(seen) != 1 or name.rpartition('::')[2] not in names:
            continue
        args, start, end = seen[0]
        if start not in ranges:
            continue
        body = text[start:end]
        if ('/* recon:' in body or '/* end:' in body or _LINE.search(body)
                or len(body) > 2048 or '#' in body):
            continue
        yield (name, const), (args, body)


# Match only a saved decrement, the zero branch, and virtual deletion on
# the same receiver. Keep the receiver's field and destructor slot local.
_RELEASE = re.compile(
    rb'\x55\x89\xe5\x83\xec\x08\x89\x5d\xfc\x8b\x55\x08'
    rb'\x8b\x5a([\x01-\x7f])\x4b\x85\xdb\x89\x5a\1\x75\x19'
    rb'\x85\xd2\x74\x15\x8b\x02\x89\x14\x24\xff\x50([\x01-\x7f])'
    rb'\x8d\xb6\0\0\0\0\x8d\xbc\x27\0\0\0\0\x89\xd8\x8b\x5d\xfc\x89\xec\x5d\xc3')
_SAVED = re.compile(r'\{constint(\w+)=--(m_\w+);if\((?:!\1|\1==0)\)deletethis;return\1;\}')
_SPLIT = re.compile(r'\{constint(\w+)=(m_\w+)-1;constbool(\w+)=(?:\2==1|\(\2==1\));'
                    r'\2=\1;if\(\3&&this\)deletethis;return\1;\}')


def _specialize(library, cls, code, body, declaration, measured, *, counter=False):
    """Use a matched peer class or a measured getter to constrain the release expression."""
    shape = _RELEASE.fullmatch(code)
    if not shape or shape[1][0] % 4 or shape[2][0] % 4:
        return
    compact = re.sub(r'\s+', '', body)
    match = (_SAVED if measured else _SPLIT).fullmatch(compact)
    if not match:
        return
    field = match[2]
    owners = [d for d in type_declarations.analyze(declaration)['declarations'] if d['name'] == cls]
    if len(owners) != 1 or [f['type'] for f in owners[0]['fields'] if f['name'] == field] != ['int']:
        return
    if measured:
        library.add(cls)
    elif library - {cls} or counter:
        return ('{\n    const int remaining = --'+field+';\n    if (!remaining)\n'
                '        delete this;\n    return remaining;\n}')


def _provider_groups(providers):
    """Offer bounded class batches, then halves and finally individual members.

    _prepare takes only the first untried edit. A rejected batch therefore
    consumes one trial and falls through to smaller edits on later visits.
    """
    pending = deque()
    singles = []
    for key in sorted(providers):
        names = sorted(providers[key])
        singles.extend(names)
        for i in range(0, len(names), _PROVIDER_LIMIT):
            pending.append(names[i:i+_PROVIDER_LIMIT])
    while pending:
        names = pending.popleft()
        if len(names) < 2:
            continue
        yield 'providers', names
        mid = len(names)//2
        pending.extend((names[:mid], names[mid:]))
    for sid, name in sorted(singles):
        yield 'provider '+sid, [(sid, name)]


def _event_getter(image, obj, owner, header, cls, text, declaration):
    """Move the event ID and its getter together, before any literal substitution."""
    from . import auto_reconcile
    # Moving the constant out of its anonymous namespace can shift later lines.
    if header != owner.path[:-4]+'.h' or _LINE.search(text) or re.search(r'\bDebug\s*\(', text):
        return
    record = image.file_record(int(owner.key.split(':')[1]))
    if build.record_key(record) != owner.key or record.name != cls+'.cpp':
        return
    # The current object must show the binding mismatch. The original
    # startup wrapper, constant bytes and getter load must agree on one ID.
    checks = auto_reconcile._event_checks(image, obj.data, record.index)
    scoped = [s for s in image.symtab if s.scope == record.scope]
    args = image, scoped, checks, cls, text, declaration
    return auto_startup._event_id(*args) or auto_weak_jobs.annotated_event(*args)


def carry_ids(path, header, cpp, original, updated):
    """Make newly moved ID reads visible using only a checked direct include."""
    registry = 'src/Core/Ids.h'
    if 'Core/Ids.h' not in cpp:
        return updated
    identifiers = r'\b(?:IID|CID)_\w+'
    declaration = source.masked(updated)
    introduced = set(re.findall(identifiers, declaration))
    introduced.difference_update(re.findall(identifiers, source.masked(original)))
    if not introduced:
        return updated
    code = source.masked(cpp)
    if not introduced.intersection(re.findall(identifiers, code)):
        return updated
    directive = '#include "'+posixpath.relpath(registry, posixpath.dirname(path))+'"'
    # Only literal directives from the source preamble can justify the move.
    for raw, line in zip(cpp.splitlines(), code.splitlines()):
        if not line.strip():
            continue
        if not line.startswith('#include '):
            return updated
        if raw == directive:
            break
    else:
        return updated
    first = re.search(r'(?m)^#include ', declaration)
    if not first or any('Core/Ids.h' in raw and line.startswith('#include ') for raw, line in
                        zip(updated.splitlines(), declaration.splitlines())):
        return updated
    if emission._DIAGNOSTIC.search(updated[first.start():]):
        raise ValueError('identifier include would shift a diagnostic')
    relative = posixpath.relpath(registry, posixpath.dirname(header))
    return updated[:first.start()]+'#include "'+relative+'"\n'+updated[first.start():]


def _alternatives(image, obj, owner, files, header, reference, library, wanted=None, *, providers_only=False):
    text = files[owner.path].decode()
    declaration = files[header].decode() if header else ''
    if _LINE.search(declaration):
        return
    facts = set(next(iter(owner.rows.values()))['facts'])
    candidates = list(_members(image, obj, facts, owner.rows, wanted))
    jobs = list(auto_weak_jobs.requested(image, obj, owner, facts, wanted)) if wanted else []
    if not jobs and (providers_only or not candidates):
        return
    names = {member for _, member, *_ in candidates}
    if jobs:
        names.update(auto_interface_variants.IDENTIFIERS)
    original = dict(_bodies(reference, names))
    local = dict(_bodies(text, names))
    if jobs:
        from . import auto_providers
        agreed = {name: body for name, body in local.items() if original.get(name) == body}
        yield from auto_providers.alternatives(owner, files, header, jobs, agreed, facts, _provider_groups)
        yield from auto_weak_jobs.linked(image, owner, files, jobs, agreed)
        if providers_only:
            return
        yield from auto_weak_jobs.local(owner, files, header, jobs, reference)
        yield from auto_providers.interfaces(image, obj, owner, files, header, jobs, agreed, facts, _RELEASE)
    groups = defaultdict(list)
    providers = defaultdict(list)
    rewrites = {}
    eligible = defaultdict(dict)
    counters = {}
    additions = {}
    event = re.fullmatch(r'src/Game/(?:GameEvents|Common)/(\w+Event)\.cpp', owner.path, re.ASCII)
    for cls, member, sid, name, measured in candidates:
        ident = (cls+'::'+member, name.startswith('_ZNK'))
        if ident not in original or ident not in local:
            continue
        # The reference pin confirms membership. Require the recipient's own
        # expression to agree or already have independent byte evidence.
        if not measured and local[ident] != original[ident]:
            continue
        try:
            if not auto_owner_slice._edit(text, declaration, [(None, name)], facts):
                continue
        except _ERRORS:
            continue
        if member == 'addRef' and not measured:
            # The getter and release evidence in this exact queue can survive
            # changes to the production header set and its missing-symbol list.
            additions[cls] = sid, name, local[ident][1]
        if (wanted and wanted.get(sid) == name and not measured
                and (member in auto_interface_variants.IDENTIFIERS or member in ('release', 'addRef'))
                and not re.search(r'\bDebug\s*\(', local[ident][1])):
            eligible[cls][member] = sid, name, local[ident][1]
        if wanted and wanted.get(sid) == name and member not in _NAMES:
            # A file-local event constant is invisible in the class header.
            # Never offer the plain move as a fallback for this getter.
            if (event and name == f'_ZNK4dice3hfe{len(event[1])}{event[1]}7getTypeEv'
                    and (getter := re.fullmatch(r'\{\s*return\s+(GE\w+);\s*\}', local[ident][1]))
                    and re.search(r'\bconst\s+int\s+'+getter[1]+r'\s*=', source.masked(text))):
                try:
                    pair = _event_getter(image, obj, owner, header, event[1], text, declaration)
                except _ERRORS:
                    continue
                if pair:
                    cpp, h = pair
                    yield 'event ID', [sid], {owner.path: cpp.encode(), header: h.encode()}
                continue
            # Keep speculative moves apart from measured bodies and leave
            # the special release and interface families to their own rules.
            if not re.search(r'\bDebug\s*\(', local[ident][1]):
                providers[not measured, cls].append((sid, name))
            continue
        if member == 'release':
            body = local[ident][1]
            code = auto_startup._code(image, image.functions[name][0])
            shape = _RELEASE.fullmatch(code)
            split = _SPLIT.fullmatch(re.sub(r'\s+', '', body))
            if (shape and split and shape[1][0] % 4 == 0
                    and shape[2][0] % 4 == 0 and member in eligible.get(cls, {})
                    and auto_interface_variants.same_counter(image, name, facts, cls, declaration, split[2], shape[1])):
                counters[cls] = split[2], shape[1]
            updated = _specialize(library, cls, code, body, declaration, measured, counter=cls in counters)
            if updated and text.count(body) == 1:
                rewrites[name] = body, updated
        groups['content' if measured else member].append((sid, name))
    if additions:
        try:
            yield from auto_interface_variants.increments(
                image, owner.path, header, files, facts, additions, _RELEASE)
        except _ERRORS:
            pass
    for cls, methods in eligible.items():
        try:
            yield from auto_interface_variants.proposals(
                image, obj, owner.path, header, files, facts, cls, methods, counters.get(cls))
        except _ERRORS:
            continue
    # A speculative conversion must not prevent a group of known contents
    # from restoring their weak binding. Retry groups on changed inputs only.
    standard = ('content', 'queryInterface', 'queryImplementation', 'release', 'addRef', 'getRef')
    for family, names in chain(_provider_groups(providers), ((k, groups[k]) for k in standard)):
        if not 0 < len(names) <= 16:
            continue
        current = text
        for _, name in names:
            if name in rewrites:
                before, after = rewrites[name]
                # Apply the replacement to the already verified definition only.
                gap = before.count('\n') - after.count('\n')
                if gap >= 0:
                    current = current.replace(before, after+'\n'*gap, 1)
        try:
            updated = auto_owner_slice._edit(current, declaration, names, facts, preserve=True)
        except _ERRORS:
            continue
        if not updated or updated[2]:
            continue
        cpp, h, _ = updated
        if cpp.count('\n') != text.count('\n'):
            continue
        registry = 'src/Core/Ids.h'
        if registry in files:
            try:
                h = carry_ids(owner.path, header, current, declaration, h)
            except ValueError:
                continue
        edits = {owner.path: cpp.encode(), header: h.encode()}
        if family.startswith('query') and registry in files:
            ids = {identifier for _, name in names
                   for identifier in re.findall(r'\b(?:IID|CID)_\w+',
                                                source.masked(local[auto_weak_inline.method(name),
                                                                    name.startswith('_ZNK')][1]))}
            linked = auto_id_linkage.externalize(image, files[registry], ids)
            if linked != files[registry]:
                edits[registry] = linked
        yield family, sorted(s for s, _ in names), edits


def class_header(path, files):
    """Use the same unique basename as the owner proposal, preserving the actual path."""
    try:
        header = auto_owner_slice._header(path, files)
    except ValueError:
        return
    if header.startswith('src/') and header.endswith('.h'):
        return header


def _provider_copies(q, jobs, wanted):
    """Keep measured strong copies and bound weak ID reads needing only the registry."""
    current = {task['symbol'] for task in jobs}
    copies = {}
    for sid, name in (wanted or {}).items():
        if sid not in current:
            continue
        if all(facts.count('checks function '+sid) == 1 and 'header_copies function '+sid not in facts
               and 'binding '+sid not in facts for facts in (row['facts'] for row in q.rows.values())):
            copies[sid] = name
        elif (auto_weak_inline.method(name) or '').rpartition('::')[2] in auto_interface_variants.IDENTIFIERS:
            if all(facts.count('binding '+sid) == 1 and 'checks function '+sid not in facts
                   and 'header_copies function '+sid not in facts for facts in (row['facts'] for row in q.rows.values())):
                copies[sid] = name
    return copies


def _linked_group(image, obj, owner, files, header, reference, wanted):
    """Try compatible dispatches and counters together before independent fallbacks.

    Reparse the same receiver declarations after each move. A second edit
    must consume the first one's registry and preserve its method bodies.
    No intermediate file or comparison is installed.
    """
    pending = {sid: name for sid, name in wanted.items() if name.endswith(_INTERFACE_MEMBERS)}
    if not 2 <= len(pending) <= _PROVIDER_LIMIT or not any(
            name.endswith('14queryInterfaceEj') for name in pending.values()):
        return
    grouped = []
    edits = {}
    steps = 0
    while pending:
        options = _alternatives(image, obj, owner, files | edits, header, reference, set(), pending)
        for family, members, changes in options:
            if (family in ('linked interface dispatch', 'linked local dispatch',
                           'counter increment', 'local counter increment')
                    and members and set(members) <= pending.keys()):
                steps += 1
                edits.update(changes)
                grouped.extend(members)
                for sid in members:
                    del pending[sid]
                break
        else:
            break
    if steps > 1 and auto_interface_variants.REGISTRY in edits:
        yield 'linked interface group', sorted(grouped), edits


def _getter_dispatch(image, obj, owner, files, header, reference):
    """A private getter can expose a conflict before the next production trial.

    An installed registry change can invalidate the last owner comparison.
    Derive the outstanding strong definitions afresh from this queue's
    own checked object. Never manufacture a missing-provider task.
    """
    local = re.compile(rb'(?m)^[ \t]*extern unsigned int (IID_\w+);[ \t]*$')
    names = set(local.findall(files[header]))
    if not names or not owner.rows:
        return
    first = next(iter(owner.rows.values()))['facts']
    if any(row['state'] != 'exact' or row['facts'] != first for row in owner.rows.values()):
        return
    facts = set(first)
    symbols = {build.record_key(image.functions[name][0]): name for name in obj.functions
               if name.endswith(_INTERFACE_MEMBERS)
               and len(image.functions.get(name, ())) == 1}
    pending = {sid: name for sid, name, _, _, actual, measured in
               auto_weak_jobs.requested(image, obj, owner, facts, symbols)
               if actual.binding == 1 and not measured and 'binding '+sid not in facts}
    if not 1 <= len(pending) <= _PROVIDER_LIMIT:
        return
    options = chain(_linked_group(image, obj, owner, files, header, reference, pending),
                    _alternatives(image, obj, owner, files, header, reference, set(), pending))
    for family, members, edits in options:
        if (family in ('linked interface group', 'linked interface dispatch') and header in edits
                and (names.difference(local.findall(edits[header]))
                     or edits[header].count(b'::getInterfaceID()') > files[header].count(b'::getInterfaceID()'))):
            yield family, members, edits


def _prepare(q, image):
    jobs = auto_weak_tasks.current(q)
    key = q.view.pool_unit
    path = q.plan['units'][key]
    if key in q.policy.partial or not any(r['state'] == 'exact' for r in q.rows.values()):
        auto_weak_tasks.outcome(jobs, 'waiting', 'requires a new owner with a measured exact body')
        return
    wanted = None
    if q.state.get('snapshot') and getattr(q.policy, 'weak_snapshots', {}).get(key) == q.state['snapshot']:
        wanted = q.policy.weak_members.get(key)
    header = class_header(path, q.state['files'])
    installed = {p.casefold() for p in q.policy.live}
    providers_only = not header or header.casefold() in installed
    inferred = False
    if providers_only:
        # A related class can have its own private declaration even when the
        # consumer has no writable sibling. ID linkage alone needs no class edit.
        wanted = _provider_copies(q, jobs, wanted)
        registry = auto_interface_variants.REGISTRY
        # A changed merge policy invalidates old owner observations. A bound
        # copy with a demonstrable immediate can still justify its own trial.
        if (not wanted and not jobs and q.state.get('snapshot') and header in q.policy.live
                and registry in q.policy.live and registry in q.state['files']
                and key not in getattr(q.policy, 'weak_members', {})
                and key not in getattr(q.policy, 'weak_snapshots', {})):
            wanted = auto_weak_jobs.bound_ids(image, q.rows, key, q.plan['profile'].get('program_sha256'))
            inferred = bool(wanted)
        sibling = path.rsplit('/', 1)[-1][:-4].casefold()+'.h'
        if not wanted or not header and any(p.rsplit('/', 1)[-1].casefold() == sibling for p in q.state['files']):
            auto_weak_tasks.outcome(jobs, 'waiting', 'requires a unique private sibling header')
            return
    auto_weak_tasks.outcome(jobs, 'waiting', 'requires pinned source and measured compiler inputs')
    # Avoid reading caches for every queue on each pass.
    data = build.tree_path(q.root/'current', path).read_bytes()
    if len(data) > 1024*1024 or not wanted and not any(('::'+name+'(').encode() in data for name in _NAMES):
        return
    checked = auto_issue_replay.checked_owner(q)
    if not checked:
        return
    owner, files = checked
    if header and header not in files:
        return
    auto_type_plan._identity(q.plan, image)
    obj = auto_data._cached(q.view.root, key, next(iter(owner.rows.values())))
    if inferred:
        wanted = auto_weak_jobs.embedded_ids(image, obj, owner, wanted)
        if not 1 <= len(wanted) <= _PROVIDER_LIMIT:
            return
    unit = SimpleNamespace(config=q.view, source=path, plan=q.plan)
    prototypes = {s: i['prototype'] for s, i in owner.items.items()}
    try:
        raw = auto_class_examples._pinned(unit, prototypes, dedicated=True)
    except ValueError:
        # The original file record can differ from the reference only in case.
        # The exact reference blob digest and slot projection are still mandatory.
        if not header:
            raise
        alternate = header[:-2]+'.cpp'
        if alternate == path or alternate.casefold() != path.casefold():
            raise
        unit.source = alternate
        raw = auto_class_examples._pinned(unit, prototypes, dedicated=True)
    if not raw:
        return
    if not hasattr(q.policy, 'release_templates'):
        q.policy.release_templates = set()
    options = _alternatives(image, obj, owner, files, header, raw.decode(), q.policy.release_templates, wanted,
                            providers_only=providers_only)
    if wanted and not providers_only:
        options = chain(_linked_group(image, obj, owner, files, header, raw.decode(), wanted), options)
    elif (not providers_only and not jobs and key not in getattr(q.policy, 'weak_members', {})
          and key not in getattr(q.policy, 'weak_snapshots', {})
          and auto_interface_variants.REGISTRY in q.policy.live and auto_interface_variants.REGISTRY in files):
        options = chain(_getter_dispatch(image, obj, owner, files, header, raw.decode()), options)
    fallback = None
    scanned = set()
    for family, members, edits in options:
        scanned.update(members)
        registry = auto_interface_variants.REGISTRY
        try:
            registry_only = (family == 'linked weak IDs' and registry in q.policy.live
                             and edits.keys() == {path, registry} and edits[path] == files[path])
            if providers_only and any(p.casefold() in installed for p in edits
                                      if not registry_only or p != registry):
                auto_weak_tasks.outcome(jobs, 'waiting', 'requires private provider inputs', members=members)
                continue
            if family.startswith('linked ') and registry in q.policy.live:
                merged = auto_interface_variants.project_registry(
                    image, files, edits[registry], q.policy.sources[registry])
                if not merged:
                    auto_weak_tasks.outcome(jobs, 'waiting', 'incompatible identifier registry', members=members)
                    continue
                edits[registry] = merged
            if any(p in q.policy.live and q.policy.sources.get(p) != value
                   and not (family.startswith('linked ') and p == registry) for p, value in edits.items()):
                auto_weak_tasks.outcome(jobs, 'waiting', 'incompatible installed inputs', members=members)
                continue
            stamp = digest([KIND, q.plan['profile'], key, owner.dependencies, members, auto_owners.hashes(edits)])
            if stamp in q.state.get('type_trials', {}):
                auto_weak_tasks.outcome(jobs, 'tried', 'unchanged compiler inputs and proposal',
                                        members=members, attempt=stamp)
                continue
            owner.clean(edits[path])
            changes = {p: v.decode() for p, v in edits.items() if p != path}
            for h in changes.values():
                comparison.style(h, header=True)
        except ReconError:
            auto_weak_tasks.outcome(jobs, 'waiting', 'incompatible source or header', members=members)
            continue
        item = next(i for s, i in owner.items.items() if q.rows[s]['state'] == 'exact')
        proposal = dict(kind=KIND, type=family, members=members, changes=changes)
        if not wanted or any(sid in wanted for sid in members):
            pending = [task for task in jobs if task['symbol'] not in scanned]
            auto_weak_tasks.outcome(pending, 'pending', 'another member selected for this comparison')
            return stamp, item, proposal, edits
        if fallback is None:
            fallback = stamp, item, proposal, edits
    unsupported = [task for task in jobs if task['symbol'] not in scanned]
    auto_weak_tasks.outcome(unsupported, 'waiting', 'no supported repair for the measured member')
    return fallback


def replay(q, image):
    """Only queue the resulting source after two matching, regression-free builds."""
    try:
        if image is None or auto.paused(q.view) or not (prepared := _prepare(q, image)):
            return
    except _ERRORS:
        return
    stamp, item, proposal, edits = prepared
    jobs = auto_weak_tasks.current(q)
    unit = auto.Candidate(q.view, q.plan, item, q.rows[item['symbol']])
    kwargs = {}
    if proposal['type'] == 'provider functions':
        names = q.policy.weak_members[item['unit']]
        kwargs['providers'] = {s: names[s] for s in proposal['members']}
    trial = auto_repair._check_edits(q.view, q.plan, image, q.state, q.rows, stamp, item, proposal, unit, edits,
                                     **kwargs)
    if trial['status'] != 'accepted':
        trial['members'] = proposal['members']
        q.state.setdefault('type_trials', {})[stamp] = trial
        atomic_json(q.root/'run.json', q.state)
    auto_weak_tasks.outcome(jobs, trial['status'], proposal['type'], members=proposal['members'], attempt=stamp)
    q.refresh()
    return trial
