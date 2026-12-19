"""Try file-local linkage for emitted helpers after an unstable partial replay."""
from hashlib import sha256
import re

from match import Unusable
from . import auto, auto_data, auto_plan, auto_slots, build, headers, type_declarations
from .config import ReconError
from .util import digest


_TYPE, _ID = auto_slots._TYPE, auto_slots._ID
_DATA = re.compile(rf'(?:static\s+)?(?:const\s+)?(?:(?:unsigned|signed)\s+)?{_TYPE}'
                   rf'(?:\s+const)?(?:\s*\*+\s*(?:const\s+)?|\s+)({_ID})(?:\s*\[\s*\d*\s*\])?'
                   rf'(?:\s*=\s*(?:{_TYPE}\s*\([^();{{}}]*\)|[^,;{{}}]*))?')
_INSERTION = re.compile(rf'std::ostream\s*&\s*operator\s*<<\s*\(\s*std::ostream\s*&\s*{_ID}\s*,'
                        rf'\s*({_TYPE})\s+{_ID}\s*\)')
_PRIMARY = re.compile(rf'template\s*<\s*(?:class|typename)\s+{_ID}\s*>\s*({_TYPE}\s+({_ID})\s*\([^()]*\))')
_SPECIALIZATION = re.compile(rf'template\s*<\s*>\s*{_TYPE}\s+({_ID})\s*<\s*({_TYPE})\s*>\s*\([^()]*\)')
_NEXT = re.compile(r'\S')
_DELIMITER = re.compile('[;{]')
_ERRORS = (ReconError, Unusable, OSError, ValueError, KeyError, TypeError, AttributeError)


def _rewrite(text, symbols):
    """Unwrap whole unnamed namespaces containing supported helper declarations."""
    reader = type_declarations._Reader(text)
    if reader.blocked:
        return
    code = reader.code
    edits, names, encoded = [], set(), set()
    for block in re.finditer(r'\bnamespace\s*\{', code):
        pos = block.end()
        end = reader.pairs[pos-1]
        if any(token in text[block.start():end] for token in ('#', '/* recon:', '/* end:')):
            return
        # Leave comments, literals, line numbers and every function body intact.
        edits.extend([(block.start(), block.start()+len('namespace'), ' '), (pos-1, pos, ' ')])
        templates, specializations = set(), set()
        while token := _NEXT.search(code, pos, end):
            start = token.start()
            stop = _DELIMITER.search(code, start, end)
            if not stop:
                return
            head = code[start:stop.start()].strip()
            if stop[0] == ';' and (primary := _PRIMARY.fullmatch(head)):
                # Only the primary declaration takes a storage class. Its
                # explicit specializations must keep their original spelling.
                name = primary[2]
                if name in names:
                    return
                names.add(name)
                templates.add(name)
                place = start+primary.start(1)
                edits.append((place, place, 'static '))
                pos = stop.end()
                continue
            if stop[0] == '{' and (spec := _SPECIALIZATION.fullmatch(head)):
                if spec[1] not in templates or spec.groups() in specializations:
                    return
                specializations.add(spec.groups())
                encoded.add(str(len(spec[1]))+spec[1]+'I')
                pos = reader.pairs[stop.start()]+1
                continue
            if stop[0] == ';' and re.fullmatch(rf'using\s+{_ID}(?:::{_ID})+', head):
                # Keep the type import confined to an unnamed namespace.
                edits.extend([(start, start, 'namespace { '), (stop.end(), stop.end(), ' }')])
                pos = stop.end()
                continue
            if re.search(r'\b(?:extern|typedef|using|class|struct|union|enum|template)\b', head):
                return
            if stop[0] == '{' and (printer := _INSERTION.fullmatch(head)):
                name = 'operator<<:'+printer[1]
                pos = reader.pairs[stop.start()]+1
            elif stop[0] == '{' and (decl := auto_slots._DEFINITION.fullmatch(head)):
                if decl[3] or not re.fullmatch(auto_slots._ID, decl[1]):
                    return
                name = decl[1]
                pos = reader.pairs[stop.start()]+1
            elif decl := _DATA.fullmatch(head):
                name = decl[1]
                if stop[0] == '{':
                    # A braced initializer must end the entire declaration.
                    stop = _NEXT.search(code, reader.pairs[stop.start()]+1, end)
                    if not head.endswith('=') or not stop or stop[0] != ';':
                        return
                pos = stop.end()
            else:
                return
            if name in names:
                return
            names.add(name)
            encoded.add('lsE' if name.startswith('operator<<:') else str(len(name))+name+'E')
            if not re.match(r'(?:inline\s+)?static\b', head):
                edits.append((start, start, 'static '))
        if templates != {name for name, _ in specializations}:
            return
        edits.append((end, end+1, ' '))
    if not names or not symbols:
        return
    prefixes = tuple(encoded)
    for symbol in symbols:
        # A name in a parameter type cannot identify the anonymous helper.
        tag = re.search(r'([0-9]{1,5})_GLOBAL__N_', symbol)
        if not tag or not symbol.startswith(prefixes, tag.end(1)+int(tag[1])):
            return
    chunks, cursor = [], 0
    for start, end, value in edits:
        chunks.extend((text[cursor:start], value))
        cursor = end
    return (''.join(chunks)+text[cursor:]).encode()


def _anonymous(root, key, rows, path, pin):
    row = next(iter(rows.values()))
    deps = row['dependencies']
    name = '/checkout/'+path
    if (deps.get(name) != dict(path=name, sha256=pin)
            or any(r['source_sha256'] != pin or r['dependencies'] != deps
                   or r['object_sha256'] != row['object_sha256'] for r in rows.values())):
        raise ReconError('inconsistent helper comparison inputs')
    obj = auto_data._cached(root, key, row)
    if obj.kind != 1:
        raise ReconError('expected a relocatable helper object')
    return [s.name for s in obj.symtab if 0 < s.section < len(obj.sections)
            and s.kind in (1, 2) and '_GLOBAL__N_' in s.name]


def _unstable(owner, policy):
    """Use exactly the current promotion key. Historical reasons alone are insufficient."""
    from . import auto_advance, auto_promote, auto_storage
    rules, storage, _ = auto_promote._rules()
    _, _, stamp = auto_promote._inputs(owner, policy.live, auto_advance.COMPLETION_TRIALS,
                                       rules, storage, auto_storage.parked(owner))
    root = owner.view.root
    path = headers._path(root, 'state/owners/blocked/'+stamp+'.json')
    if not path.is_file() or path.stat().st_size > 256*1024:
        return False
    detail = auto.read(path)
    objects = detail.get('unstable_objects')
    if (detail.get('status') != 'blocked' or detail.get('source') != owner.path
            or detail.get('reason') != 'owner: different partial objects from identical inputs'
            or detail.get('exact') != owner.exact or detail.get('total') != len(owner.rows)
            or not isinstance(objects, list) or len(objects) != 2 or objects[0] == objects[1]
            or not all(re.fullmatch('[0-9a-f]{64}', pin) for pin in objects)):
        return False
    # Older rejections have only the pair of hashes. Never contradict a byte diagnostic.
    if 'unstable_difference' in detail:
        diff = detail['unstable_difference']
        if (diff['text_changed'] is not False or diff['renamed_symbols'] <= 0
                or diff['renamed_anonymous_symbols'] != diff['renamed_symbols']):
            return False
    desc = dict(units=policy.mapped | policy.partial)
    return auto_promote._unchanged(path, desc, root, policy.live)


def candidate(q):
    """Find a new source proposal only for a frozen, unpublished discovery owner."""
    from . import auto_owners, auto_schedule
    plan, policy, key = q.plan, q.policy, getattr(q.view, 'pool_unit', None)
    if (not key or not (q.view.root/'state/owners/blocked').is_dir()
            or q.interrupted or q.replay or auto_schedule.INTERRUPTED.intersection(q.state)
            or not q.state.get('snapshot') or plan['units'].keys() != {key} or plan.get('pilot')
            or plan.get('experiments') or plan.get('destructor_family') or plan['profile'] != policy.profile
            or not policy.scope or policy.scope.get(key) != plan['units'][key] or key in policy.mapped
            or key in policy.partial or policy.owners is not None and key not in policy.owners):
        return
    items = {i['symbol']: i for i in plan['remainder']}
    owner = auto_owners.Owner(q.view, q.state, plan, key, items, q.rows)
    try:
        record = plan['description']['units'][key]
        if (not owner.exact or owner.path in policy.live or q.root != auto_plan.folder(q.view)
                or not owner.path.endswith('.cpp') or record['kind'] != 'source' or record['source'] != owner.path
                or items.keys() != q.rows.keys() or any(i['unit'] != key for i in items.values())
                or not _unstable(owner, policy)):
            return
        owner.verify()
        tree = q.root/'current'
        if build.dependency_hashes(tree, owner.dependencies) != owner.dependencies:
            return
        symbols = _anonymous(q.view.root, key, q.rows, owner.path, q.state['files'][owner.path])
        if not symbols:
            return
        data = _rewrite(build.tree_path(tree, owner.path).read_bytes().decode(), symbols)
        if data:
            owner.clean(data)  # Re-derive every marked slot before offering a trial.
            trial = digest(['local-linkage', digest(plan), owner.dependencies, sha256(data).hexdigest()])
            if trial not in q.state.get('type_trials', {}):
                item = next(i for s, i in items.items() if q.rows[s]['state'] == 'exact')
                return trial, item, data
    except _ERRORS:
        return


def removed(root, key, path, data, before, after):
    """Require a changed object with the same includes and no emitted anonymous helpers."""
    pin = sha256(data).hexdigest()
    name = '/checkout/'+path
    prior = next(iter(before.values()))
    row = next(iter(after.values()))
    try:
        return (prior['object_sha256'] != row['object_sha256']
                and row['dependencies'] == prior['dependencies'] | {name: dict(path=name, sha256=pin)}
                and not _anonymous(root, key, after, path, pin))
    except _ERRORS:
        return False
