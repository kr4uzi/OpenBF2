"""Check inherited dispatch in the objects that emitted it, keeping each unit's verdicts separate."""
from types import SimpleNamespace

from match.layout import derive

from . import calibration, type_catalog, type_check, type_ledger, types
from .type_signatures import qualified
from .util import atomic_json


def validate(target):
    if 'bases' not in target:
        return
    bases = target['bases']
    if not isinstance(bases, list) or not 1 <= len(bases) <= 16:
        raise ValueError('expected 1-16 base classes')
    names = {target['class']}
    for spec in bases:
        calibration.fields(spec, 'class unit')
        if (not all(calibration.text(v) for v in spec.values()) or spec['class'] in names
                or spec['unit'] == target['unit']):
            raise ValueError('expected distinct ancestors with their own translation units')
        names.add(spec['class'])


def pairs(evidence):
    """Use the linked instruction reader's verified adjustments and direct jump targets only."""
    result = {}
    for link in evidence['layout'].get('thunks', []):
        sig = evidence['signatures'].get(link['target_name'], {})
        position = link['offset'], link['slot']
        if position in result:
            raise ValueError('ambiguous adjustment evidence')
        if (sig.get('state') == 'resolved' and not sig.get('aliases') and
                sig.get('symbol') == link['target']):
            result[position] = dict(link, owner=sig['owner'])
    return result


def inherited(child, base, owner, unit, probes):
    """Constrain the join to one primary ancestor and file-record-resolved symbols."""
    result = []
    for position, row in child.items():
        if row['owner'] != owner:
            continue
        parent = base.get(position)
        if parent != row:
            raise ValueError('different ancestor slot or adjustment for '+row['name'])
        for key, name, binding in (('symbol', 'name', 'weak'), ('target', 'target_name', 'global')):
            entry = probes.get(row[key])
            if not entry or (entry['unit'], entry['name'], entry['binding']) != (unit, row[name], binding):
                raise ValueError('expected pinned original definition in '+unit+' for '+row[key])
        result.append(row)
    if not result:
        raise ValueError('no verified inherited thunk pairs for '+owner)
    return result


def shared_slots(child, parent, owner, unit, originals):
    """An override, a namesake or an unlocated weak copy cannot fill an inherited slot."""
    child_slots = child['table']['groups'][0]['slots']
    parent_slots = parent['table']['groups'][0]['slots']
    shared = {}
    for a, b in zip(child_slots, parent_slots):
        if a != b or len(a['targets']) != 1:
            continue
        target, = a['targets']
        if 'this_adjustment' in target:
            continue
        key, name = target['symbol'], target['name']
        original = originals.get(key)
        if (not original or original['name'] != name or original['address'] != a['address']
                or original['binding'] not in ('global', 'weak')):
            continue
        index = original['emitted_index'] if original['binding'] == 'weak' else original['unit_index']
        if not index or str(original['symbol_table'])+':'+str(index) != unit:
            continue
        signatures = [e['signatures'].get(name, {}) for e in (child, parent)]
        if all(s.get('state') == 'resolved' and s['owner'] == owner and s['symbol'] == key
               and not s.get('aliases') for s in signatures):
            shared[key] = dict(name=name, slot=a['index'], unit=unit, binding=original['binding'])
    return shared


def prepare(context, item, specs, projection):
    if not specs:
        return []
    search, doc = context.search, context.doc
    child = pairs(item.evidence)
    table = item.evidence['table']
    primary = {qualified(table['hierarchy'][s]['name']): s for s in table['groups'][0]['types'][1:]}
    rows, _, _ = derive(search.program)
    originals = {str(r['symbol_table'])+':'+str(r['symbol_index']): r for r in rows}
    parents = []
    for spec in specs:
        owner, unit = spec['class'], spec['unit']
        info = context.catalog.record['tables'].get(owner, {})
        header = info.get('header')
        if owner not in primary or unit not in doc['units'] or header not in item.sources:
            raise ValueError('missing pinned primary ancestor or owner for '+owner)
        evidence = types.inspect(context.config, doc['program'], info['name'])
        if (evidence['original'] != item.evidence['original'] or evidence['table']['type'] != primary[owner]
                or evidence['table']['table'] != info['symbol']):
            raise ValueError('ancestor identity differs for '+owner)
        source = item.sources[header].encode()
        _, declarations, _ = type_catalog.declarations({header: source})
        rows = declarations.get(owner, [])
        if len(rows) != 1 or rows[0]['issues']:
            raise ValueError('ambiguous or unsupported pinned declaration for '+owner)
        reconciliation, dependencies = projection(item.sources, rows[0], evidence)
        observed = pairs(evidence)
        links = inherited(child, observed, owner, unit, search.dice)
        shared = shared_slots(item.evidence, evidence, owner, unit, originals)
        if any(link['target'] not in shared for link in links):
            raise ValueError('unconfirmed normal target ownership for '+owner)
        plan = dict(version=1, snapshot=item.plan['snapshot'], unit=unit, table=info['name'], header=header)
        record = dict(plan=plan, owner=owner, evidence=evidence, links=links, projected=dependencies, shared=shared,
                      reconciliation=reconciliation)
        parent = SimpleNamespace(config=item.config, plan=plan, doc=doc, prefix=item.prefix,
                                 sources=item.sources, evidence=evidence, interface={'partial': True})
        parents.append(SimpleNamespace(item=parent, record=record, declaration=rows[0], converted=item.sources))
    return parents


def tally(checks, parents, child_table):
    """Count each verified external definition once, without changing any local verdict."""
    thunks = set(checks['open_thunks'])
    methods = set(checks['open_methods'])
    inherited_thunks, inherited_methods = set(), set()
    for parent in parents:
        if not child_table or not parent['table_supported']:
            continue
        inherited_methods.update(parent['supported_shared'])
        for link in parent['links']:
            if link['thunk_supported']:
                inherited_thunks.add(link['symbol'])
    return dict(thunks=checks['thunks'], local_thunks=checks['thunks']-len(thunks),
                inherited_thunks=sorted(inherited_thunks & thunks), open_thunks=sorted(thunks-inherited_thunks),
                methods=len(checks['methods']), local_methods=len(checks['methods'])-len(methods),
                inherited_methods=sorted(inherited_methods & methods), open_methods=sorted(methods-inherited_methods))


def inspect_links(links, facts, checks):
    def supported(key):
        return checks[key]['state'] == 'exact' and type_check.supported(facts, key)

    return [dict(row, thunk_supported=supported(row['symbol']), target_supported=supported(row['target']),
                 thunk_probe=checks[row['symbol']]['state'], target_probe=checks[row['target']]['state'])
            for row in links]


def compare(context, case, after, proposal, folder, checks, child_table, diagnostic, positions):
    """Keep the base comparisons bound to the same run, pins, objects and judge as the child."""
    search = context.search
    rows = []
    for parent in case.parents:
        item, record = parent.item, parent.record
        unit = item.plan['unit']
        sub = folder/'bases'/item.plan['table']
        if sub.resolve() != sub:
            raise ValueError('linked ancestor output')
        # Only unchanged parent headers may use the pinned declaration analysis.
        deps = after[0]['builds'][unit]['dependencies']
        child_deps = after[0]['builds'][case.item.plan['unit']]['dependencies']
        for path in record['projected']:
            key = '/checkout/'+item.prefix+path
            pin = item.doc['pins'][item.prefix+path]
            if (case.item.proposed[path] != item.sources[path] or
                    any(files.get(key, {}).get('sha256') != pin for files in (deps, child_deps))):
                raise ValueError('ancestor header not shared unchanged by both units '+path)
        layout = diagnostic(parent, search, sub)
        item.proposed = case.item.proposed
        result, units = type_check.compare(item, search.program, context.before, after, observer=context.observe)
        if layout.get('error'):
            result['failures'].append(layout['error'])
        else:
            result['failures'].extend(layout['conflicts'])
        links = inspect_links(record['links'], units[unit], after[0]['checks'])
        shared = sorted(key for key, slot in record['shared'].items()
                        if type_check.supported(units[unit], key)
                        and units[unit]['functions'][key]['name'] == slot['name']
                        and (key not in after[0]['checks'] or after[0]['checks'][key]['state'] == 'exact'))
        ledger = type_ledger.persist(item, search, after[0], units, proposal=proposal, failures=result['failures'])
        atomic_json(sub/'comparison.json', dict(result, proposal=proposal, baseline=search.fingerprint, links=links))
        rows.append(dict(ledger, unit=unit, owner=record['owner'], links=links, layout=layout, supported_shared=shared,
                         positions=positions(record['reconciliation']), issues=record['reconciliation']['issues'],
                         failures=result['failures'], open_types=result['type_checks']['open_types'],
                         vptr_writes=len(item.evidence['layout']['vptr_writes']),
                         unconfirmed_vptr_offsets=result['type_checks']['unconfirmed_vptr_offsets']))
    return dict(bases=rows, **tally(checks, rows, child_table))
