"""Read-only Linux class observations for private header proposals.

A source signature comparison covers names, parameters and const qualification.
It cannot verify return types, the meaning of a field, or a complete class.
"""
from collections import Counter, defaultdict
from contextlib import closing
from hashlib import sha256
import json
import re

from match import ELF
from . import (disasm, retail, type_catalog, type_declarations, type_inventory,
               type_layout, type_reconcile, type_signatures)
from .config import ReconError
from .type_evidence import TypeEvidence, key


class _Declarations(type_declarations._Reader):
    """Extend the scoped reference reader to include ordinary methods and constructors."""

    def member(self, pos, stop, head, row, access, body):
        super().member(pos, stop, head, row, access, body)
        if '(' not in head or re.match(r'(?:friend|typedef|template|using|operator)\b', head):
            return
        opening = pos+head.index('(')
        closing_pos = self.pairs.get(opening, stop)
        before = self.code[pos:opening].strip()
        name = re.search(r'(?<!\w)(~?[a-zA-Z_]\w*)$', before)
        if not name or 'operator' in before or closing_pos >= stop:
            return
        ctor = name[1].lstrip('~') == row['name'].split('::')[-1]
        if not ctor and not name.start():
            return
        suffix = self.code[closing_pos+1:stop]
        if body and ctor:
            suffix = suffix.partition(':')[0]
        qualifiers = re.fullmatch(r'\s*(const\b\s*)?(?:(?:override|final)\s*)*(?:=\s*(?:0|default|delete))?\s*', suffix)
        if not qualifiers:
            return
        row.setdefault('methods', []).append(dict(
            name=name[1], parameters=self.code[opening+1:closing_pos], const=bool(qualifiers[1]),
            line=self.line(pos), declaration=' '.join((self.code[pos:closing_pos+1]+suffix).split()),
            pure=bool(re.search(r'=\s*0\s*$', suffix))))


def _headers(files):
    candidates = defaultdict(list)
    failures = []
    for path, raw in sorted(files.items()):
        if not type_inventory._safe(path):
            raise ReconError('unsafe inventory path')
        if path.lower().startswith('external/') or not path.lower().endswith(type_inventory.SUFFIXES):
            continue
        try:
            reader = _Declarations(raw.decode('utf-8-sig'))
            reader.scope(0, len(reader.text))
        except (ValueError, RecursionError):
            failures.append(path)
            continue
        for row in reader.rows:
            candidates[row['name']].append(dict(row, path=path))
    return candidates, failures


def _method(name, prototype):
    if not isinstance(prototype, str) or not name.startswith('_ZN'):
        raise ValueError('missing or unsupported method')
    if not name.startswith('_ZNK'):
        parts, tail = type_signatures._names(name[3:])
        if parts and re.match(r'C[12]E', tail):
            owner = '::'.join(parts)
            start = owner+'::'+parts[-1]+'('
            params = prototype[len(start):-1]
            if (not prototype.startswith(start) or not prototype.endswith(')') or
                    (tail[3:] == 'v') != (not params) or
                    not re.fullmatch(r'[a-zA-Z0-9_: ,*&<>.()\[\]]*', params)):
                raise ValueError('inconsistent constructor')
            return dict(owner=owner, method=parts[-1], parameters=params, const=False)
    return type_signatures._parse(name, prototype)


def _methods(image, db):
    """One join on the ELF symbol identity, preserving all ABI variants."""
    symbols = {(s.table, s.index): s for s in image.symtab
               if s.kind == 2 and 0 < s.section < len(image.sections) and s.name.startswith('_ZN')}
    seen = set()
    methods = defaultdict(dict)
    owners = set()
    for raw, in db.execute("SELECT metadata FROM functions WHERE name GLOB '_ZN*'"):
        item = json.loads(raw)
        identity = item['symbol_table'], item['symbol_index']
        sym = symbols.get(identity)
        if (not sym or identity in seen or
                (sym.name, sym.value, sym.size) != (item['name'], item['address'], item['size'])):
            raise ReconError('inconsistent indexed method identity')
        seen.add(identity)
        prototype = item.get('prototype')
        try:
            parsed = _method(sym.name, prototype)
        except ValueError:
            continue
        owner = parsed['owner']
        # A qualified free function need not be a class member. Require a
        # constructor, destructor, cv-qualified member, RTTI or declaration.
        if parsed['const'] or parsed['method'].lstrip('~') == owner.split('::')[-1]:
            owners.add(owner)
        row = methods[owner].setdefault(prototype, dict(name=parsed['method'], const=parsed['const'],
                                                        parameters=parsed['parameters'], entries=[]))
        row['entries'].append(sym)
    return methods, owners


def _signature(owner, method, known):
    params = type_reconcile._params(method['parameters'], owner+'::'+method['name'], known)
    if params is not None:
        return method['name'], method['const'], tuple(params)


def _slots(reader, table, names):
    if not table:
        return []
    rows = []
    for group in reader.describe(table['name'])['groups']:
        for slot in group['slots']:
            targets = [t.get('target_name', t['name']) for t in slot['targets']]
            rows.append(dict(offset=group['subobject_offset'], index=slot['index'],
                             symbols=[t['symbol'] for t in slot['targets']],
                             targets=[names.get(n, n) for n in targets]))
    return rows


_LOADS = {b'\x0f\xb6': (1, 'zero extend'), b'\x0f\xb7': (2, 'zero extend'),
          b'\x0f\xbe': (1, 'sign extend'), b'\x0f\xbf': (2, 'sign extend'),
          b'\xd9': (4, 'floating load'), b'\xdd': (8, 'floating load')}


def _access(code):
    """Accept a complete load or address calculation, never a second indirection."""
    if read := type_layout._getter(code):
        return read['offset'], 4, 'word load'
    if not code.startswith(b'\x55\x89\xe5\x8b\x45\x08\x5d') or not code.endswith(b'\xc3'):
        return
    opcode = code[7:9] if code[7] == 15 else code[7:8]
    if opcode in _LOADS:
        # All supported encodings require /0 and a memory operand based on eax.
        operand = type_layout._operand(code, 7+len(opcode), 0)
        if operand and operand[1] == len(code)-1:
            return operand[0], *_LOADS[opcode]
    # Adding a displacement without dereferencing gives no member width.
    if (len(code) == 13 and code[7] == 5) or (len(code) == 11 and code[7:9] == b'\x83\xc0'):
        offset = int.from_bytes(code[-5:-1] if len(code) == 13 else code[-2:-1], 'little', signed=True)
        if 0 < offset < 65536:
            return offset, None, 'address'


def _getters(image, methods, entries):
    """Keep access observations separate from any reference field type or name."""
    words = defaultdict(list)
    for prototype, method in methods.items():
        if (not method['name'].startswith('get') or method['parameters'] or
                len(method['entries']) != 1):
            continue
        sym, = method['entries']
        section = image.section(sym.section)
        if (entries[sym.value] != 1 or not 0 < sym.size <= 64 or
                section.kind != 1 or section.flags & 6 != 6):
            continue
        code = image.bytes(sym.section, sym.value-section.address, sym.size)
        if access := _access(code):
            words[access].append(prototype)
    return [dict(offset=offset, size=size, access=op, getters=sorted(words[offset, size, op]))
            for offset, size, op in sorted(words, key=lambda k: (k[0], k[1] or 0, k[2]))]


def _comparison(owner, decl, methods, slots, known):
    by_key = defaultdict(list)
    uncertain = set()
    for m in (decl or {}).get('methods', []):
        sig = _signature(owner, m, known)
        if sig is None:
            uncertain.add(m['name'])
        else:
            by_key[sig].append(m)
    virtual = {s['targets'][0] for s in slots if len(s['targets']) == 1}
    observed, missing, used = [], [], set()
    for prototype, item in sorted(methods.items()):
        sig = _signature(owner, item, known)
        source = by_key.get(sig, [])
        line = source[0]['line'] if len(source) == 1 else None
        if sig is None or len(source) > 1:
            uncertain.add(item['name'])
        elif not source and item['name'] not in uncertain and decl:
            missing.append(prototype)
        if source:
            used.add(sig)
        observed.append(dict(prototype=prototype, symbols=sorted(key(s) for s in item['entries']),
                             virtual=True if prototype in virtual else None, header_line=line))
    extra = sorted(m['declaration'] for sig, variants in by_key.items() for m in variants
                   if sig not in used and m['name'] not in uncertain and not m['pure'])
    return observed, missing, extra, sorted(uncertain)


def _overrides(rows):
    """Link replaced base slots only when owner, signature and subobject correspond."""
    targets = {r['name']: {(s['offset'], s['index']): s['targets'][0] for s in r['slots']
                           if len(s['targets']) == 1} for r in rows}
    for row in rows:
        owner = row['name']
        for slot in row['slots']:
            if len(slot['targets']) != 1:
                continue
            method, = slot['targets']
            if not method.startswith(owner+'::'):
                continue
            signature = method[len(owner)+2:]
            for base in row['bases']:
                location = slot['offset']-base['offset'], slot['index']
                prior = targets.get(base['name'], {}).get(location)
                if prior and prior != method and prior.endswith('::'+signature):
                    slot['replaces'] = prior
                    break


def inventory(config, *, headers=None):
    """Return deterministic observations without writes, builds or model requests."""
    revision, files = type_inventory.headers(config) if headers is None else headers
    if revision != config.data['reference']['commit']:
        raise ReconError('changed reference revision')
    image, pin = retail._original(config, retail.LINUX, ELF)
    db = disasm.open_index(config, retail.LINUX, expected_sha=pin)
    if db is None:
        raise ReconError('missing Linux class disassembly index')
    with closing(db):
        candidates, owners = _methods(image, db)
    declarations, failures = _headers(files)
    reader = TypeEvidence(image)
    tables, unsupported = type_catalog.linked(reader)
    bases = {name: table['bases'] for name, table in tables.items()}
    # Abstract classes can supply hierarchy evidence without a complete table.
    for symbol in sorted(reader.objects):
        if not symbol.startswith('_ZTI'):
            continue
        try:
            name = type_signatures.qualified(symbol)
            if name in bases or len(reader.objects[symbol]) != 1:
                continue
            info, = reader.objects[symbol]
            tree = reader.hierarchy(info)
            bases[name] = [dict(name=type_signatures.qualified(tree[b['type']]['name']),
                                offset=b['offset'], public=b['public']) for b in tree[key(info)]['bases']]
        except ValueError:
            continue
    linked = owners | bases.keys()
    classes = linked | declarations.keys()
    derived = defaultdict(set)
    for child, parents in bases.items():
        for parent in parents:
            derived[parent['name']].add(child)
    known = set(classes)
    names = {}
    for owner in classes:
        for prototype, item in candidates.get(owner, {}).items():
            known.update(re.findall(r'\w+(?:::\w+)+', item['parameters']))
            for s in item['entries']:
                names[s.name] = prototype
    entries = Counter(s.value for s in image.symtab if s.kind == 2 and s.section)
    rows = []
    for owner in sorted(classes):
        choices = declarations.get(owner, [])
        decl = choices[0] if len(choices) == 1 else None
        header = decl['path'] if decl else None
        methods = candidates.get(owner, {})
        table = tables.get(owner)
        slots = _slots(reader, table, names)
        fields = _getters(image, methods, entries)
        observations, missing, extra, unresolved = _comparison(owner, decl, methods, slots, known)
        issues = []
        if not decl:
            issues.append('ambiguous declaration' if choices else 'missing declaration')
        else:
            issues.extend(decl['issues'])
            if owner in bases:
                actual = [(b['name'], b['public'], False) for b in bases[owner]]
                proposed = [(type_reconcile._lookup(owner, b['name'], known), b['public'], b['virtual'])
                            for b in decl['bases']]
                if actual != proposed:
                    issues.append('different direct bases')
        if not table and decl and decl['virtuals']:
            issues.append('no supported virtual table')
        if any(len(s['targets']) != 1 for s in slots):
            issues.append('ambiguous or unnamed virtual targets')
        if unresolved:
            issues.append('unsupported parameter comparisons')
        if not fields:
            issues.append('no simple getter observations')
        rows.append(dict(name=owner, header=header, header_sha256=sha256(files[header]).hexdigest() if header else None,
                         linked=owner in linked or bool(methods), methods=observations,
                         bases=bases.get(owner, []), derived=sorted(derived[owner]), slots=slots, fields=fields,
                         missing=missing, extra=extra, unresolved=unresolved, issues=issues))
    _overrides(rows)
    summary = dict(classes=len(rows), linked=sum(r['linked'] for r in rows), tables=len(tables),
                   unreadable_headers=len(failures), unsupported_tables=len(unsupported),
                   paired=sum(bool(r['linked'] and r['header']) for r in rows),
                   slots=sum(len(r['slots']) for r in rows), methods=sum(len(r['methods']) for r in rows),
                   method_symbols=sum(len(m['symbols']) for r in rows for m in r['methods']),
                   compared=sum(m['header_line'] is not None for r in rows for m in r['methods']),
                   replaced_slots=sum('replaces' in s for r in rows for s in r['slots']),
                   missing=sum(len(r['missing']) for r in rows), getter_offsets=sum(len(r['fields']) for r in rows))
    return dict(version=1, program=retail.LINUX, program_sha256=pin, revision=revision,
                scope='advisory signature and layout observations only', summary=summary, classes=rows)
