"""Receipt-bound type priorities, linked structural hints and isolated trial inputs."""
from collections import defaultdict
from contextlib import closing
from functools import lru_cache
from hashlib import sha256
import re
import sqlite3
from types import SimpleNamespace

from match import ELF, Unusable
from . import (auto_analysis, auto_plan, auto_returns, auto_serialization, auto_slots, auto_types, build,
               comparison, disasm, retail_calls, type_camera, type_evidence, type_layout,
               type_reconcile, type_signatures, type_variants)
from .config import ReconError


_UNSUPPORTED = (ReconError, ValueError, KeyError, TypeError, OSError, sqlite3.Error, Unusable)
_HEADER = re.compile(r'/checkout/((?:src|include)/[A-Za-z_0-9./-]+\.h)')
_CONTAINER = re.compile(r'std::(vector|list|map|set)<((?:[a-zA-Z_]\w*::)*[a-zA-Z_]\w*\*?)\s*[,>]', re.ASCII)


def _owner(item):
    method = auto_slots._PROTOTYPE.fullmatch(item.get('prototype', ''))
    return method[1].rpartition('::')[0] if method else ''


def _dependencies(row):
    for path, pin in row.get('dependencies', {}).items():
        match = _HEADER.fullmatch(path)
        if (match and not {'', '..', '.'}.intersection(match[1].split('/'))
                and isinstance(pin, dict) and pin.get('path') == path
                and re.fullmatch('[0-9a-f]{64}', pin.get('sha256') or '')):
            yield match[1], pin['sha256']


def rank(plan, current):
    """Additional translation units sharing an owner's declaration or event base.

    Count distinct owners per identical header, never the number of methods
    or system includes. The caller may supply an interleaved population.
    """
    items = plan['pilot']+plan['remainder']
    consumers = defaultdict(set)
    dependencies = {}
    for item in items:
        sid = item['symbol']
        dependencies[sid] = list(_dependencies(current.get(sid, {})))
        for pin in dependencies[sid]:
            consumers[pin].add(item['unit'])
    result = {}
    for item in items:
        short = _owner(item).split('::')[-1]
        sid = item['symbol']
        result[sid] = max((len(consumers[pin])-1 for pin in dependencies[sid]
                           if pin[0].endswith('/'+short+'.h') or
                           pin[0] == auto_returns.BASE and short.endswith('Event')), default=0)
    return result


@lru_cache(maxsize=64)
def _parse(text):
    return auto_slots._classes(text)


def _classes(headers):
    records = defaultdict(list)
    for path, text in headers.items():
        if len(text) > 128*1024:
            raise ValueError('oversized declaration input')
        for decl in _parse(text):
            records[decl['name']].append(dict(decl, path=path))
    return {name: choices[0] for name, choices in records.items()
            if len(choices) == 1 and 'unresolved file context' not in choices[0]['issues']}


def _inputs(plan, item, row, files):
    path = plan['units'][item['unit']]
    source = files[path]
    checksum = sha256(source.encode()).hexdigest()
    name = '/checkout/'+path
    if (not path.endswith('.cpp') or row['source_sha256'] != checksum
            or row['dependencies'][name] != dict(path=name, sha256=checksum)):
        raise ValueError('source receipt differs')
    headers = auto_types._headers(files, row)
    classes = _classes(headers)
    if _owner(item) not in classes:
        raise ValueError('missing or ambiguous declaration')
    return headers, classes


def _identity(plan, image):
    profile = plan['profile']
    if (profile['program'] != auto_plan.PROGRAM
            or sha256(image.data).hexdigest() != profile['program_sha256']
            or profile['program_sha256'] != auto_serialization.PROGRAM_SHA):
        raise ValueError('unsupported type evidence program')


def _linked(config, image, item):
    symbol = type_evidence.unique([s for s in image.symtab if s.kind == 2
                                   and s.value == item['address'] and s.size == item['size']
                                   and type_evidence.key(s) == item['symbol']], 'linked method')
    db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=auto_serialization.PROGRAM_SHA)
    if db is None:
        raise ValueError('missing linked function index')
    with closing(db):
        calls = retail_calls.linux_calls(image, db, symbol)
        fn = disasm.read_function(db, symbol.name)
        if (item['unit'] != f"{fn['unit_table']}:{fn['unit_index']}"
                or item['prototype'] != fn['prototype']):
            raise ValueError('indexed type owner differs')
        return symbol, calls, fn['listing']


def _evidence(config, image, records, owner):
    name = '_ZTVN'+''.join(str(len(n))+n for n in owner.split('::'))+'E'
    table = records.describe(name)
    layout = (type_camera.observe(config, auto_plan.PROGRAM, image, table)
              if name == type_camera.CAMERA else type_layout.infer(image, table))
    signatures = type_signatures.signatures(config, auto_plan.PROGRAM, image, table)
    return dict(table=table, layout=layout, signatures=signatures)


def _format(owner, item, classes, evidence, calls, limit):
    """One bounded comment per observation. Avoid raw source, comments or diagnostics."""
    lines = ['Unverified type hints for '+owner+'. Linked positions do not establish returns or ownership.']
    if evidence:
        result = type_reconcile.compare(classes[owner], classes, evidence)
        offsets = [b['name']+'+'+hex(b['offset'])+('' if b['agrees'] else ' (declaration differs)')
                   for b in result['bases'] if b['name']]
        if offsets:
            lines.append('RTTI direct bases '+', '.join(offsets))
        groups = result['groups']
        lines.append('Table '+result['table']+' positional agreements '+', '.join(
            f"+{g['offset']:#x} {g['matched']}/{g['observed']}" for g in groups))
        for g in groups:
            for slot in g['slots']:
                if slot.get('symbol') == item['symbol'] and slot.get('parameters') is not None:
                    lines.append(f"Linked +{g['offset']:#x} slot {slot['index']} {slot['method']}("
                                 +', '.join(slot['parameters'])+')'+(' const' if slot['const'] else ''))
        writes = sorted({w['variant'] for g in groups for w in g['vptr_writes']})
        if writes:
            lines.append('Observed table address stores in '+', '.join(writes))
        for field in result['fields'][:8]:
            lines.append(f"Storage +{field['offset']:#x} width {field['size']} via "
                         +', '.join(field['getters'])+' '
                         +(field['field'] if field['agrees'] else '(unconfirmed member)'))
        if any(b['name'] == 'dice::hfe::GameEvent' for b in result['bases']):
            lines.append('Check the inherited GameEvent table including IBase and the inline registry ID width.')
    observed = sorted({(kind, name) for call in calls.values() for kind, name in _CONTAINER.findall(call)})
    for kind, name in observed[:4]:
        lines.append(f'Indexed call mentions std::{kind} first argument {name}. Member association open.')
    for field in classes[owner]['fields']:
        spelling = field['type']
        if (spelling.startswith(('std::vector<', 'std::map<', 'std::list<', 'std::set<'))
                and re.fullmatch('[A-Za-z_0-9:<>, *]+', spelling)):
            lines.append('Unverified header member '+spelling+' '+field['name'])
    if len(lines) < 2:
        return ''
    result = ''
    for line in lines:
        if line.isascii() and line.isprintable() and len(result)+len(line)+4 <= limit:
            result += '// '+line+'\n'
        elif not result:
            return ''
    return result if result.count('\n') > 1 else ''


def hints(config, plan, item, row, *, limit=1400, image=None):
    """Optional context only. Missing, stale or unsupported evidence abstains."""
    try:
        root = auto_plan.folder(config)/'current'
        paths = {plan['units'][item['unit']]} | {p for p, _ in _dependencies(row)}
        files = {p: build.tree_path(root, p).read_bytes().decode() for p in paths}
        _, classes = _inputs(plan, item, row, files)
        if image is None:
            image = ELF.read(config.original(auto_plan.PROGRAM))
        _identity(plan, image)
        _, _, listing = _linked(config, image, item)
        owner = _owner(item)
        evidence = (_evidence(config, image, auto_analysis.declaration_index(image), owner)
                    if classes[owner]['virtuals'] or classes[owner]['bases'] else None)
        return _format(owner, item, classes, evidence, listing.get('callee_prototypes', {}), min(limit, 4096))
    except _UNSUPPORTED:
        return ''


def _diagnose(headers, owner, evidence):
    classes = _classes(headers)
    return type_reconcile.compare(classes[owner], classes, evidence)


def _agreements(result):
    return {(g['offset'], s['index'], s['symbol']) for g in result['groups']
            for s in g['slots'] if s['agrees']}


def _base(headers, classes, owner, evidence):
    """One public zero-offset edge missing from an otherwise simple declaration."""
    table = evidence['table']
    candidates = []
    for node in table['hierarchy'].values():
        name = type_signatures.qualified(node['name'])
        decl = classes.get(name)
        if not decl or decl['bases'] or len(node['bases']) != 1:
            continue
        edge, = node['bases']
        base = type_signatures.qualified(table['hierarchy'][edge['type']]['name'])
        if (edge['offset'] != 0 or not edge['public'] or base not in classes
                or not classes[base]['virtuals'] or classes[base]['issues']
                or name.rpartition('::')[0] != base.rpartition('::')[0]):
            continue
        path = decl['path']
        old = headers[path]
        span = auto_types._span(old, decl)
        if span:
            index = span[0]-1
            before = old[:index].rstrip()
            change = before+' : public '+base.split('::')[-1]+old[len(before):]
            candidates.append((name, base, {path: change}))
    if len(candidates) != 1:
        return
    name, base, changes = candidates[0]
    prior = type_reconcile.compare(classes[owner], classes, evidence)
    after = _diagnose(headers | changes, owner, evidence)
    if _agreements(prior) < _agreements(after) and all(b['agrees'] for b in after['bases']):
        return dict(kind='rtti-base', type=name, changes=changes,
                    unresolved=['RTTI supports '+base+' at offset zero. Object size and lifetime remain open.'])


def _order(headers, classes, owner, evidence):
    """Retain the declaration reader's access and signature restrictions."""
    decl = classes[owner]
    path = decl['path']
    prior = type_reconcile.compare(decl, classes, evidence)
    if (prior['issues'] or any(g['issues'] for g in prior['groups'])
            or all(g['matched'] == g['observed'] for g in prior['groups'])):
        return
    log = dict(skipped=[], order=[])
    context = SimpleNamespace(evidence=evidence, plan={'header': path})
    methods = type_variants._methods(context, decl, prior, log['skipped'])
    text = type_variants._order(headers[path], methods, log)
    if log['order'] and _agreements(prior) < _agreements(_diagnose(headers | {path: text}, owner, evidence)):
        return dict(kind='virtual-order', type=owner, changes={path: text},
                    unresolved=['Moved only unambiguous declarations. Virtual return types remain open.'])


def proposals(config, plan, image, current, files):
    """At most eight linked trials, separating readers that need a typed helper.

    Consumers must rebuild all affected owners, require fresh exact gains,
    preserve previous evidence, and replay before accepting any change.
    """
    from . import auto_type_events
    try:
        _identity(plan, image)
    except _UNSUPPORTED:
        return
    records = None
    weights = rank(plan, current)
    seen = set()
    items = []
    for item in plan['pilot']+plan['remainder']:
        state = current.get(item['symbol'], {}).get('state')
        if _owner(item) and (state == 'different' or state == 'exact' and auto_type_events.cleanup_target(item)):
            items.append(item)

    def priority(item):
        method = item['prototype']
        return current[item['symbol']]['state'] != 'exact', -weights[item['symbol']], '::deSerialize(' not in method, '::serialize(' not in method

    for item in sorted(items, key=priority):
        try:
            row = current[item['symbol']]
            owner = _owner(item)
            reader = '::deSerialize(' in item['prototype']
            key = owner, tuple(sorted(_dependencies(row))), reader
            if key in seen:
                continue
            if len(seen) >= 8:
                return
            headers, classes = _inputs(plan, item, row, files)
            if not classes[owner]['virtuals'] and not classes[owner]['bases']:
                continue
            symbol, calls, _ = _linked(config, image, item)
            seen.add(key)
            if records is None:
                records = auto_analysis.declaration_index(image)
            evidence = _evidence(config, image, records, owner)
            original = type_reconcile.compare(classes[owner], classes, evidence)
            if not any(s.get('symbol') == item['symbol'] for g in original['groups'] for s in g['slots']):
                continue
            base = _base(headers, classes, owner, evidence)
            exact = row['state'] == 'exact'
            event = auto_type_events.propose(plan, item, files, headers, evidence, symbol,
                                             calls, image, base, exact=exact)
            if not event and (reader or exact):
                continue
            proposal = event or base or _order(headers, classes, owner, evidence)
            if proposal:
                for text in proposal['changes'].values():
                    comparison.style(text, header=True)
                yield item, proposal
        except _UNSUPPORTED:
            continue
