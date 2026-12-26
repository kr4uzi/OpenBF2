"""Reconcile a virtual integer getter already moved into a production header."""
from hashlib import sha256
import re

from . import (auto, auto_data, auto_headers, auto_issue_replay, auto_owners, auto_reconcile,
               auto_repair, auto_returns, auto_startup, auto_type_plan, auto_weak_inline,
               comparison, headers, source, type_declarations)
from .util import atomic_json, digest


_KIND = 'inline-getter'
_GETTER = re.compile(rb'\bvirtual +int +\w+\(\)(?: const)?( \{ return (0|[1-9][0-9]{0,9}); \})')


def _getter(header, live):
    """Only one standalone declaration may differ, in its own class scope."""
    original = header.encode()
    hits = [m for m in _GETTER.finditer(live) if live[:m.start(1)]+b';'+live[m.end():] == original]
    if len(hits) != 1:
        return
    hit, = hits
    value = int(hit[2])
    line = live.count(b'\n', 0, hit.start())+1
    parsed = type_declarations.analyze(header)
    if parsed['issues'] or value >= 1 << 31:
        return
    matches = [(cls, method) for cls in parsed['declarations']
               for method in cls['virtuals'] if method['line'] == line]
    if len(matches) != 1:
        return
    (cls, method), = matches
    if (cls['issues'] or sum(c['name'] == cls['name'] for c in parsed['declarations']) != 1
            or not method['standalone'] or method['pure'] or method['parameters']
            or method['return_type'] != 'int'
            or sum(m['name'] == method['name'] for m in cls['virtuals']) != 1):
        return
    name = cls['name']+'::'+method['name']
    symbol = ('_ZNK' if method['const'] else '_ZN')+''.join(str(len(s))+s for s in name.split('::'))+'Ev'
    if auto_weak_inline.method(symbol) == name:
        return symbol, value


def _edits(owner, files, header, live, symbol, queued):
    edits = {header: live[header]}
    text = files[owner.path].decode()
    if owner.path == header[:-2]+'.cpp':
        # The declaring file also has to lose its unmarked out-of-line copy.
        moved = auto_weak_inline.move(text, queued, symbol)
        if not moved or moved[1].encode() != live[header]:
            return
        edits[owner.path] = moved[0].encode()
        owner.clean(edits[owner.path])
    elif source.definitions(text).get(auto_weak_inline.method(symbol)):
        return
    _, _, after = auto_reconcile.prepare(owner.path, files | edits, live, dedicated=True, config=owner.view)
    if not after['conflicts'] and header in after['reused']:
        return edits


def candidate(q):
    """Reproduce the conflict on today's inputs, independently of any old rejection."""
    try:
        policy, current = q.policy, q.state['files']
        live = policy.sources
        # A partial file on disk alone does not establish a provider.
        covered = set(policy.covered.values())
        possible = {r['source'][:-4]+'.h' for k, r in (policy.mapped | policy.partial).items()
                    if k in covered and r['source'].endswith('.cpp')}
        possible = {p for p in possible & current.keys() & live.keys()
                    if current[p] != policy.live[p] and _GETTER.search(live[p])}
        if not possible or not (checked := auto_issue_replay.checked_owner(q)):
            return
        owner, files = checked
        _, _, overlay = auto_reconcile.prepare(owner.path, files, live, dedicated=True, config=q.view)
        conflicts = overlay['conflicts']
        if len(conflicts) != 1:
            return
        header, = conflicts
        if (header not in possible or conflicts[header] != 'incompatible existing header'
                or current[header] != q.plan['files'][header] or '/checkout/'+header not in owner.dependencies
                or sha256(live[header]).hexdigest() != policy.live[header]
                or headers._path(q.view.root, header).read_bytes() != live[header]):
            return
        queued = auto_headers._prepare(header, files[header], files.keys() | live.keys(),
                                       files.keys()-{owner.path}, dedicated=True, reuse=False)
        getter = _getter(queued, live[header])
        if not getter:
            return
        symbol, value = getter
        cls = auto_weak_inline.method(symbol).split('::')[-2]
        if not header.endswith('/'+cls+'.h'):
            return
        edits = _edits(owner, files, header, live, symbol, queued)
        if not edits:
            return
        comparison.style(live[header].decode(), header=True)
        key = digest([_KIND, digest(q.plan), owner.dependencies, auto_owners.hashes(edits)])
        if key not in q.state.get('type_trials', {}):
            item = next(i for s, i in owner.items.items() if q.rows[s]['state'] == 'exact')
            return key, item, header, symbol, value, edits
    except (*auto_type_plan._UNSUPPORTED, AttributeError, RecursionError):
        return


def replay(q, image):
    """Check the weak constant in the original before spending a whole-file trial."""
    if image is None or auto.paused(q.view) or not (prepared := candidate(q)):
        return
    key, item, header, name, value, edits = prepared
    try:
        auto_type_plan._identity(q.plan, image)
        symbol, = image.functions[name]
        expected = b'\x55\xb8'+value.to_bytes(4, 'little')+b'\x89\xe5\x5d\xc3' if value else auto_returns.FALSE
        if symbol.binding != 2 or symbol.visibility or auto_startup._code(image, symbol) != expected:
            return
        if q.plan['units'][item['unit']] in edits:
            obj = auto_data._cached(q.view.root, item['unit'], q.rows[item['symbol']])
            definition, = obj.functions[name]
            if obj.kind != 1 or definition.binding != 1 or not definition.section:
                return
    except (*auto_type_plan._UNSUPPORTED, AttributeError):
        return
    proposal = dict(kind=_KIND, type=auto_weak_inline.method(name), changes={header: edits[header].decode()})
    unit = auto.Candidate(q.view, q.plan, item, q.rows[item['symbol']])
    trial = auto_repair._check_edits(q.view, q.plan, image, q.state, q.rows, key, item, proposal, unit, edits)
    if trial['status'] != 'accepted':
        q.state.setdefault('type_trials', {})[key] = trial
        atomic_json(q.root/'run.json', q.state)
    q.refresh()
    return trial
