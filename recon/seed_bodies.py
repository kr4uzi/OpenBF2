"""Resolve one reference implementation against a specific original probe and file record."""
from hashlib import sha256
from pathlib import Path
import re

from . import comparison, source, type_inventory, type_reconcile, type_signatures
from .config import ReconError


def span(text, name, signature=None):
    """Only accept a unique out-of-class definition with an ordinary braced body."""
    entries = source.definitions(text).get(name, [])
    if len(entries) != 1:
        raise ValueError('missing or overloaded definition')
    start, end, params = entries[0]
    lines = text.splitlines(keepends=True)
    prefix = sum(map(len, lines[:start-1]))
    snippet = ''.join(lines[start-1:end])
    code = source.masked(snippet)
    method = name.split('::')[-1]
    names = list(re.finditer(r'::'+re.escape(method)+r'\s*\(', code))
    if not names:
        raise ValueError('expected a qualified definition')
    opening = code.find('{', names[0].end())
    closing = code.rfind('}')
    if opening < 0 or closing < opening or code[closing+1:].strip():
        raise ValueError('ambiguous body boundaries')
    declaration = re.fullmatch(r'([^()]*)\)\s*(const)?\s*', code[names[0].end():opening])
    if not declaration or re.sub(r'\s+', '', declaration[1]) != params:
        raise ValueError('ambiguous parameter list')
    if signature:
        known = set(re.findall(r'\w+(?:::\w+)+', signature['parameters']))
        expected = type_reconcile._params(signature['parameters'], signature['owner'], known)
        actual = type_reconcile._params(declaration[1], signature['owner'], known)
        if actual is None or actual != expected or bool(declaration[2]) != signature['const']:
            raise ValueError('definition differs from indexed signature')
    body = comparison.body_bytes(snippet[opening:closing+1].encode()).decode()
    return start, end, (params, declaration[2]), prefix+opening, prefix+closing+1, body


def transplant(reference, target, name, lines, signature=None):
    """Keep the candidate declaration and file order. Replace only the selected braces."""
    start, end, params, _, _, body = span(reference, name, signature)
    if (start, end) != lines:
        raise ValueError('indexed reference lines changed')
    _, _, target_params, begin, finish, original = span(target, name, signature)
    if params != target_params:
        raise ValueError('different parameter declarations')
    return target[:begin]+body+target[finish:], body, original


def indexed(db, program, target, prototype, unit, owner=None):
    """Bind one ordinary method to a unique indexed range in the owning source."""
    signature = type_signatures._parse(target.name, prototype)
    name = prototype.partition('(')[0]
    if (owner is not None and signature['owner'] != owner or signature['destructor']
            or signature['method'] == signature['owner'].split('::')[-1]):
        raise ValueError('not an ordinary method of this class')
    rows = db.execute(
        'SELECT DISTINCT file,start,end FROM reference_entries WHERE program=? AND address=? '
        'AND symbol=? AND start IS NOT NULL AND end IS NOT NULL',
        (program, hex(target.value), prototype)).fetchall()
    if len(rows) != 1:
        raise ValueError('missing or ambiguous reference body')
    path, start, end = rows[0]
    if path != 'Code/BF2/'+unit or Path(unit).suffix != '.cpp':
        raise ValueError('reference file differs from the pinned unit')
    return name, signature, path, start, end


def locate(config, state, db, case, candidate, probe, target, pinned):
    item = case.item
    owner = case.declaration['name']
    program = item.doc['program']
    if (probe['unit'] != item.plan['unit'] or probe['name'] != target.name
            or probe['symbol'] != f'{target.table}:{target.index}' or probe['address'] != target.value):
        raise ValueError('wrong function or owning unit')
    prototype = type_signatures._prototype(db, target)
    unit = item.doc['units'][probe['unit']].removeprefix(item.prefix)
    name, signature, path, start, end = indexed(state.db, program, target, prototype, unit, owner)
    file = config.reference/path
    if file.resolve() != file or not file.is_relative_to(config.reference) or file.stat().st_size > 16*1024*1024:
        raise ValueError('unsupported reference path or size')
    data = file.read_bytes()
    if data != pinned:
        raise ValueError('indexed source differs from pinned reference blob')
    text = data.decode('utf-8-sig')
    # An isolated trial may have moved the definition into the owning header.
    header = item.plan['header']
    files = [p for p in (unit, header) if name in source.definitions(candidate[p])]
    if len(files) != 1:
        raise ValueError('missing or repeated definition in trial')
    destination, = files
    revised, body, prior = transplant(text, candidate[destination], name, (start, end), signature)
    return dict(symbol=probe['symbol'], unit=probe['unit'], method=prototype, path=path,
                reference_sha256=sha256(data).hexdigest(), lines=[start, end],
                body_sha256=sha256(body.encode()).hexdigest(), destination=destination,
                changed=body != prior), revised


def options(config, state, db, case, candidate, search, symbols, checks):
    """Only inspect bounded, independently identified probes in the pinned study."""
    available, unresolved, matched = [], [], []
    item = case.item
    unit = item.doc['units'][item.plan['unit']].removeprefix(item.prefix)
    try:
        _, blobs = type_inventory.headers(config, sources=[unit])
    except ValueError as error:
        return [], [dict(unit=item.plan['unit'], reason=str(error))], []
    for key, probe in sorted(search.dice.items()):
        if probe['unit'] != item.plan['unit']:
            continue
        if checks[key]['state'] == 'exact':
            matched.append(key)
            continue
        try:
            meta, revised = locate(config, state, db, case, candidate, probe, symbols[key], blobs[unit])
            available.append((meta, revised))
        except (ValueError, ReconError) as problem:
            unresolved.append(dict(symbol=key, reason=str(problem)))
    available.sort(key=lambda pair: (not pair[0]['changed'], pair[0]['symbol']))
    return available, unresolved, matched
