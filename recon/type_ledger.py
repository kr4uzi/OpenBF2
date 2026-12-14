"""Content-addressed, target-specific observations. Never a publication receipt."""
from . import build, calibration, type_check
from .type_signatures import qualified
from .util import atomic_json, digest, file_hash


def properties(evidence, interface, unit):
    """Separate linked observations from corroboration by compiled definitions."""
    table, layout = evidence['table'], evidence['layout']
    details = type_check.type_checks(evidence, unit)
    missing = set(details['open_types'])

    def matched(sid):
        return type_check.supported(unit, sid)

    def type_pair(name):
        return not missing.intersection((name, '_ZTS'+name[4:]))

    bases = []
    for sid, node in table['hierarchy'].items():
        for edge in node['bases']:
            parent = table['hierarchy'][edge['type']]
            bases.append(dict(edge, derived=sid, name=parent['name'],
                              corroborated=type_pair(node['name']) and type_pair(parent['name'])))
    hints = {r['symbol']: r for r in interface.get('slots', []) if r}
    table_match = table['name'] not in missing
    groups = []
    pairs = {row['symbol']: row for row in layout.get('thunks', [])}
    for group in table['groups']:
        offset, slots = group['subobject_offset'], []
        for slot in group['slots']:
            row = dict(slot, identified=False, target_supported=False, return_hint=None)
            if len(slot['targets']) == 1:
                entry, = slot['targets']
                thunk = 'this_adjustment' in entry
                signature = evidence['signatures'].get(entry.get('target_name', entry['name']), {})
                target = signature.get('symbol')
                unique = (signature.get('state') == 'resolved' and bool(target)
                          and not signature.get('aliases') and (thunk or entry['symbol'] == target))
                row.update(identified=unique, target=target, prototype=signature.get('prototype'),
                           return_hint=hints.get(target, {}).get('return_type'),
                           target_supported=unique and table_match and matched(target))
                if thunk:
                    paired = pairs.get(entry['symbol'])
                    row.update(thunk_supported=matched(entry['symbol']), pair=paired)
                    row['target_supported'] &= (row['thunk_supported'] and entry['this_adjustment'] == -offset
                                                and ('thunks' not in layout or bool(paired and
                                                     paired['target'] == target)))
            slots.append(row)
        groups.append(dict(offset=offset, types=group['types'], slots=slots, address_point=group['address_point'],
                           constructor_supported=offset not in details['unconfirmed_vptr_offsets']))
    members = {f['offset']: f for f in interface.get('fields', [])}
    fields = []
    for field in layout['fields']:
        access = [dict(r, supported=matched(r['symbol'])) for r in field['evidence']]
        fields.append(dict(offset=field['offset'], size=field['size'], accesses=access,
                           hint=members.get(field['offset']),
                           corroborated=details['fields'][str(field['offset'])]['corroborated']))
    size = dict(lower_bound=layout['minimum_size'], allocations=details['allocations'],
                compiled_size=layout['minimum_size'] if interface and not interface.get('partial') else None,
                conflicting=any(not r['agrees'] for r in details['allocations']))
    return dict(table_supported=table_match, classes=table['hierarchy'], bases=bases, groups=groups,
                fields=fields, size=size, methods=details['methods'], open_methods=details['open_methods'],
                open_types=details['open_types'], lifetime=details['lifetime'],
                vptr_writes=layout['vptr_writes'], binding_conflicts=details['binding_conflicts'],
                ambiguities=layout['ambiguities'], open_slots=layout.get('open_slots', []),
                limitations=layout.get('limitations', []))


def persist(item, search, measurement, units, *, proposal=None, failures=()):
    """Bind each property to the sources, compiler, objects and independent judge."""
    owner = item.plan['unit']
    evidence = item.evidence
    interface = item.interface if proposal else {}
    prop = properties(evidence, interface, units[owner])
    key = '/checkout/'+item.prefix+item.plan['header']
    consumers = sorted(n for n, r in measurement['builds'].items() if key in r['dependencies'])
    if owner not in consumers or units.keys() != item.doc['units'].keys():
        raise ValueError('missing type owner, header or pinned unit')
    objects = {n: dict(sha256=r['sha256'], dependencies=digest(r['dependencies']),
                       facts=digest(units[n]['facts']), state=units[n]['unit_state'])
               for n, r in measurement['builds'].items()}
    record = dict(version=1, scope='isolated', program=evidence['program'], original=evidence['original'],
                  baseline=search.fingerprint, plan=item.plan, proposal=proposal,
                  compiler=search.inputs['compiler_sha256'], judge=search.inputs['judge_sha256'],
                  spec=measurement['spec'], objects=objects, evidence=digest(evidence),
                  owner=qualified(evidence['table']['name']), properties=prop,
                  header=dict(consumers=consumers, sha256=measurement['builds'][owner]['dependencies'][key]['sha256'],
                              failures=list(failures), publication='unreviewed'))
    identity = digest(record)
    folder = build.tree_path(item.config.root, 'state/types/ledger')
    if folder.resolve() != folder:
        raise ValueError('linked type ledger directory')
    path = folder/(identity+'.json')
    if path.is_symlink() or path.exists() and file_hash(path) != identity:
        raise ValueError('changed type ledger')
    if not path.exists():
        atomic_json(path, record)
    return dict(ledger=str(path.relative_to(item.config.root)), ledger_sha256=identity,
                table_supported=prop['table_supported'], groups=len(prop['groups']),
                observed_fields=len(prop['fields']), supported_fields=sum(r['corroborated'] for r in prop['fields']),
                supported_methods=sum(type_check.supported(units[owner], s) for s in prop['methods']),
                methods=len(prop['methods']),
                paired_thunks=sum(bool(s.get('pair')) for g in prop['groups'] for s in g['slots']),
                supported_thunks=sum(s.get('thunk_supported', False) for g in prop['groups'] for s in g['slots']))


def audit(item):
    """Compare a pinned snapshot even when gaps preclude generating a whole class."""
    search = calibration.prepare(item.config, item.doc, [])
    folder = build.tree_path(item.config.root, 'state/types/audits/'+digest([item.plan, search.fingerprint]))
    if folder.resolve() != folder:
        raise ValueError('linked type audit')
    measurement, objects = type_check.baseline(item, search, folder)
    units = {n: type_check.facts(search.program, obj, n, item.evidence) for n, obj in objects.items()}
    result = persist(item, search, measurement, units)
    return dict(result, status='observed', scope='isolated', table=item.plan['table'], units=len(units))
