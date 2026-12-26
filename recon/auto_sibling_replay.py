"""Transfer one measured accessor correction across an unchanged class family."""
from collections import defaultdict
from hashlib import sha256
import re
from types import SimpleNamespace

from . import (auto, auto_class_examples as examples, auto_plan, auto_publish, auto_repair,
               auto_schedule, auto_slots, build, comparison, source, type_signatures)
from .config import ReconError
from .util import atomic_json, digest


KIND = 'sibling-body'
_LIMIT = 12
_FIELD = re.compile(r'm_([A-Za-z]\w*)|get([A-Z]\w*)\(\)', re.ASCII)
_READ = ('@', '!!@', '@!=0', '@!=false', '@?true:false', '@.get()', '*@')
_WRITE = ('v', '!!v', 'v!=0', 'v?true:false', 'v?1:0')


def _shape(body, sig):
    """Recognize a complete expression, never editable substrings or arbitrary calls."""
    if not body or len(body) > 256 or b'@' in body or not examples._example(body):
        return
    text = body.decode()
    if source.masked(text) != text:
        return
    read = re.fullmatch(r'\{\s*return\s+([^;{}]+);\s*\}', text)
    if read and not sig['parameters']:
        expr = ''.join(read[1].split())
        field = _FIELD.search(expr)
        if field and _FIELD.sub('@', expr) in _READ:
            name = field[1] or field[2][0].lower()+field[2][1:]
            return name, expr.replace(field[0], 'm_@' if field[1] else 'get@()')
    if sig['parameters'] == 'bool':
        write = re.fullmatch(r'\{\s*m_([A-Za-z]\w*)\s*=\s*([^;{}]+);\s*\}', text, re.ASCII)
        if write:
            expr = ''.join(write[2].split())
            arg = re.match(r'(?:!!)?([a-zA-Z_]\w*)', expr, re.ASCII)
            if arg and arg[1] not in ('true', 'false', 'this') and not arg[1].startswith('m_'):
                pattern = expr[:arg.start(1)]+'v'+expr[arg.end(1):]
                if pattern in _WRITE:
                    return (write[1], arg[1]), pattern


def _result(data, slot, shape):
    """Match the declared return type and require setters to copy their own argument."""
    head = data.partition(('/* recon:'+slot+' */').encode())[0][-512:].decode()
    declaration = source.masked(head).strip()
    match = re.search('(?:'+auto_slots._DEFINITION.pattern+r')$', declaration)
    if not match:
        return
    result = ''.join(declaration[match.start():match.start(1)].split())
    name, template = shape
    if isinstance(name, tuple):
        if result != 'void' or match[2].split() != ['bool', name[1]]:
            return
    elif result != 'bool' and template not in ('get@()', 'm_@', 'm_@.get()', '*m_@'):
        return
    return result


def _render(name, template):
    if isinstance(name, tuple):
        member, arg = name
        expr = template.replace('v', arg)
        statement = 'm_'+member+' = '+expr
    else:
        statement = 'return '+template.replace('@', name)
    text = statement.replace('!=', ' != ').replace('?', ' ? ').replace(':', ' : ')
    return comparison.body_bytes(('{ '+text+'; }').encode())


def _candidate(q, image, key, items):
    path = q.plan['units'][key]
    tree = q.root/'current'
    data = build.tree_path(tree, path).read_bytes()
    if len(data) > 1024*1024 or sha256(data).hexdigest() != q.state['files'][path]:
        return
    prototypes = {i['symbol']: i['prototype'] for i in items}
    plain = source.MASK.sub(lambda m: ' ' if m[0].startswith(('/* recon:', '/* end:')) else m[0], data.decode())
    marked, slots, _ = auto_slots.map_slots(plain, prototypes)
    rebound = marked.encode()
    expected = q.plan['description']['units'][key]['bodies']
    if len(slots) < 2:
        return
    pinned = None
    patterns, targets = defaultdict(set), defaultdict(list)
    for item in items:
        sid = item['symbol']
        row = q.rows[sid]
        if sid not in slots or slots[sid] != expected.get(sid):
            continue
        sym = image.symtab[int(sid.split(':')[1])]
        if (sym.kind != 2 or build.record_key(sym) != sid or (sym.value, sym.size) != (item['address'], item['size'])
                or row.get('state') != row.get('judge_state') or not row.get('object_sha256')
                or row['source_sha256'] != q.state['files'][path]
                or row['dependencies']['/checkout/'+path]['sha256'] != row['source_sha256']):
            continue
        try:
            sig = type_signatures._parse(sym.name, item['prototype'])
            body = examples._reference(data, sid)
            current = _shape(body, sig)
            if not current or body != examples._reference(rebound, sid):
                continue
            result = _result(data, slots[sid], current)
            if not result:
                continue
            if pinned is None:
                pinned = examples._pinned(SimpleNamespace(config=q.view, source=path, plan=q.plan), prototypes)
                if not pinned:
                    return
            before = _shape(examples._reference(pinned, sid), sig)
            if not before or _result(pinned, slots[sid], before) != result:
                continue
        except examples._ERRORS:
            continue
        group = (sig['owner'], sig['parameters'], sig['const'], before[1], result,
                 row['object_sha256'], digest(row['dependencies']))
        if (row['state'] == 'exact' and row['facts'].count('binding '+sid) == 1
                and row['facts'].count('checks function '+sid) == 1):
            # A conflicting or renamed field is never a transferable correction.
            patterns[group].add(current[1] if before[0] == current[0] else None)
        elif (row['state'] == 'different' and before == current and q.policy.covered.get(sid) != key):
            targets[group].append((item, current[0], body))
    for group in sorted(targets, key=lambda g: -len(targets[g])):
        if len(patterns[group]) != 1:
            continue
        pattern, = patterns[group]
        # Never introduce a dereference or call based on another property's implementation.
        if (not pattern or pattern == group[3] or 'get@()' in pattern
                or pattern.startswith('*') or '.get()' in pattern):
            continue
        batch = targets[group][:_LIMIT]
        edited = data
        for item, name, old in batch:
            slot = slots[item['symbol']]
            start, end = (('/* '+tag+':'+slot+' */').encode() for tag in ('recon', 'end'))
            prefix, _, tail = edited.partition(start)
            inside, _, suffix = tail.partition(end)
            if inside.strip() != old:
                return
            # Preserve the surrounding indentation and line numbers of later diagnostics.
            statement = _render(name, pattern)[1:-1].strip()
            replacement = re.sub(rb'\S[^;]*;', lambda _: statement, old[1:-1], count=1)
            padding = b'\n'*(old.count(b'\n')-replacement.count(b'\n'))
            replacement = comparison.body_bytes(b'{'+replacement+padding+b'}')
            edited = prefix+start+inside.replace(old, replacement)+end+suffix
        proposal = dict(kind=KIND, type=group[0], changes={}, symbols=[i['symbol'] for i, _, _ in batch])
        stamp = digest([proposal, q.plan['profile'], q.plan['reference'], group, sha256(edited).hexdigest()])
        if stamp not in q.state.get('type_trials', {}):
            return stamp, batch[0][0], proposal, edited


def replay(q, image):
    """Attempt at most one group. Recheck all owner rows twice before installing anything."""
    plan = q.plan
    if (image is None or q.interrupted or q.replay or not q.state.get('snapshot')
            or not plan.get('reference') or plan.get('destructor_family') or auto_schedule.compiler_only(plan)
            or plan['profile'].get('program') != auto_plan.PROGRAM or auto.paused(q.view)):
        return
    for key in plan['units']:
        if q.policy.owners is not None and key not in q.policy.owners:
            continue
        items = [i for i in plan['pilot']+plan['remainder'] if i['unit'] == key]
        if not {'exact', 'different'} <= {q.rows[i['symbol']]['state'] for i in items
                                          if i['prototype'].endswith(('()', '() const', '(bool)'))}:
            continue
        try:
            candidate = _candidate(q, image, key, items)
        except examples._ERRORS:
            continue
        if not candidate:
            continue
        stamp, item, proposal, data = candidate
        row = q.rows[item['symbol']]
        if (q.root != auto_plan.folder(q.view) or auto.read(q.root/'run.json') != q.state
                or auto_publish._queue(q.view, q.root, q.state) != (plan, plan['pilot']+plan['remainder'], q.rows)
                or sha256(image.data).hexdigest() != plan['profile']['program_sha256']
                or build.dependency_hashes(q.root/'current', row['dependencies']) != row['dependencies']):
            raise ReconError('changed sibling replay checkpoint')
        unit = auto.Candidate(q.view, plan, item, row)
        if auto.paused(q.view):
            return
        trial = auto_repair._check_edits(q.view, plan, image, q.state, q.rows, stamp, item, proposal,
                                          unit, {unit.source: data})
        if trial['status'] != 'accepted':
            unit.check_inputs()
            if auto.read(q.root/'run.json') != q.state:
                raise ReconError('changed sibling trial history')
            q.state.setdefault('type_trials', {})[stamp] = trial
            atomic_json(q.root/'run.json', q.state)
        q.refresh()
        return trial
