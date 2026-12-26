"""Small same-class examples from the target's current compiler checkpoint."""
from hashlib import sha256
import re

from . import (auto, auto_attribution_origins as origins, auto_plan, auto_publish, auto_slots,
               auto_source_quality, build, comparison, packets, source, type_inventory, type_signatures)
from .config import ReconError


_ERRORS = (ValueError, KeyError, TypeError, OSError, AttributeError, IndexError, ReconError)
_LIMIT = 1536
_AVOID = re.compile(r'\b(?:volatile|reinterpret_cast|alloca|(?:stack)?pad(?:ding)?\d*|unused\w*|'
                    r'vtable|vftable|dummy\d*|__\w+|(?:byte|field|dword|unk)_?\d+|TODO|stub)\b|\bthis\s*[+-]\s*\d|\(\s*void\s*\)\s*\w+\s*;', re.I)


def _pinned(unit, prototypes, *, dedicated=False):
    """Use one pinned source blob. An initial queue file may already contain rewritten bodies."""
    revision = unit.config.data['reference']['commit']
    relative = unit.source.removeprefix('src/')
    if (unit.plan.get('revision') != revision or not re.fullmatch('[a-f0-9]{40}(?:[a-f0-9]{24})?', revision)
            or not unit.plan.get('reference') or not type_inventory._safe(relative) or not relative.endswith('.cpp')):
        return b''
    with type_inventory._git(unit.config, 'cat-file', 'blob', revision+':Code/BF2/'+relative) as git:
        raw = git.stdout.read(type_inventory.MAX_HEADER+1)
        if len(raw) > type_inventory.MAX_HEADER:
            raise ValueError('oversized reference')
    if sha256(raw).hexdigest() != unit.plan['reference']:
        return b''
    if dedicated and b'#if' in raw:
        # Use the same reviewed literal server branches as enrollment. Only
        # the original verified blob is eligible and unsupported guards
        # must still fail ordinary slot parsing.
        from . import auto_dedicated
        inputs = auto_dedicated.project(unit.plan['profile'], relative, {relative: raw}, {})
        raw = inputs.get(relative, raw)
    text = raw.decode('utf-8-sig').replace('\r\n', '\n')
    return auto_slots.map_slots(text, prototypes)[0].encode()


def _example(body):
    """Keep only short ordinary expressions. Never include a source comment or partial body."""
    if len(body) > 1024:
        return ''
    text = comparison.body_bytes(body).decode()
    code = source.masked(text)
    if auto_source_quality.reason(text) or _AVOID.search(code) or ';' not in code:
        return ''
    text = source.MASK.sub(lambda m: ' ' if m[0].startswith('/') else m[0], text)
    text = '\n'.join(line.strip() for line in text.splitlines() if line.strip())
    return text if len(text.encode()) <= 400 and text.count('\n') < 10 else ''


def _reference(data, sid):
    try:
        return origins._body(data, sid) if data else None
    except _ERRORS:
        return None


def _rank(target, name, changed, size, sid):
    def words(text):
        return {word.lower() for word in re.findall(r'[A-Z]?[a-z]+|[A-Z]+(?=[A-Z]|$)', text)}
    return (not changed, -len(words(target) & words(name)), size, sid)


def _context(unit):
    key, target = unit.unit, unit.item['symbol']
    root = auto_plan.folder(unit.config)
    plan, items, rows = auto_publish._queue(unit.config, root, auto.read(root/'run.json'))
    baseline = rows[target]
    if (plan != unit.plan or baseline != unit.before or plan['units'][key] != unit.source
            or baseline['source_sha256'] != unit.inputs[unit.source]
            or baseline['dependencies']['/checkout/'+unit.source]['sha256'] != baseline['source_sha256']
            or build.dependency_hashes(unit.source_root, baseline['dependencies']) != baseline['dependencies']):
        return False, []
    declarations = {i['symbol']: i['prototype'] for i in items if i['unit'] == key}
    sig = type_signatures._parse(unit.target.name, declarations[target])
    if sig['destructor'] or sig['owner'].split('::')[-1] == sig['method']:
        return False, []
    data = build.tree_path(unit.source_root, unit.source).read_bytes()
    if len(data) > 1024*1024 or sha256(data).hexdigest() != baseline['source_sha256']:
        return False, []
    # Re-bind the signatures after stripping markers. A misplaced marker must
    # never attribute one method's successful comparison to another body.
    plain = source.MASK.sub(lambda m: ' ' if m[0].startswith(('/* recon:', '/* end:')) else m[0], data.decode())
    marked, slots, _ = auto_slots.map_slots(plain, declarations)
    rebound = marked.encode()
    if target not in slots or slots[target] != unit.record['bodies'][target] or _reference(rebound, target) != unit.body():
        return False, []
    try:
        reference = _pinned(unit, declarations)
    except _ERRORS:
        reference = b''
    identical = _reference(reference, target) == unit.body()
    exact = {sid for sid, row in rows.items() if sid != target and sid in slots
             and row.get('state') == row.get('judge_state') == 'exact'
             and row.get('object_sha256') and row['object_sha256'] == baseline['object_sha256']
             and row['source_sha256'] == baseline['source_sha256'] and row['dependencies'] == baseline['dependencies']
             and row['facts'].count('binding '+sid) == row['facts'].count('checks function '+sid) == 1
             and slots[sid] == unit.record['bodies'].get(sid)}
    if not exact:
        return identical, []
    symbols = {build.record_key(s): s for s in unit.original.symtab if s.kind == 2}
    ranked = []
    for item in items:
        sid = item['symbol']
        if sid not in exact or item['unit'] != key:
            continue
        try:
            sym = symbols[sid]
            other = type_signatures._parse(sym.name, item['prototype'])
            if (other['owner'] != sig['owner'] or other['destructor']
                    or (sym.value, sym.size) != (item['address'], item['size'])):
                continue
            body = origins._body(data, sid)
            if _reference(rebound, sid) != body or not (example := _example(body)):
                continue
            old = _reference(reference, sid)
            prior = _example(old) if old and old != body else ''
            if prior == example:
                prior = ''
            label = item['prototype']
            if len(label) > 170:
                continue
            text = label+'\n'
            if prior:
                text += 'Earlier unverified spelling\n'+packets.fenced(prior, 'cpp')
            text += 'Exact in this object\n'+packets.fenced(example, 'cpp')
            ranked.append((_rank(sig['method'], other['method'], bool(prior), len(text), sid), text))
        except _ERRORS:
            continue
    return identical, [text for _, text in sorted(ranked)[:3]]


def context(unit):
    """No sibling or unverified hint may block the target or earn match credit."""
    try:
        return _context(unit)
    except _ERRORS:
        return False, []


def section(examples, available):
    title = ('## Measured methods of this class\nUse these patterns only where the target listing agrees. '
             'Return the requested body alone.\n')
    text = ''
    for example in examples:
        if len((title+text+example).encode()) <= min(available, _LIMIT):
            text += example
    return title+text if text else ''
