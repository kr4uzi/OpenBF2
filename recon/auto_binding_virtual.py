"""Reconstruct scalar properties dispatched via a named global interface pointer."""
import re

from . import (auto_analysis, auto_console as console, auto_console_dispatch as dispatch, auto_enum_projection,
               source, type_declarations, type_signatures)


def _offsets(code, address, scalar):
    """Check both virtual calls, result storage, argument count and the entire default path."""
    if len(code) != 105 or scalar not in ('int', 'float'):
        return
    op = bytes.fromhex
    load = b'\xa1'+address.to_bytes(4, 'little')+op('8b10 890424')
    store = op('5589e5 83ec18 895dfc 8b5d08 8b5320 85d2 7431 31c0 4a 7408 8b5dfc 89ec 5dc390'
               ' 8b4324 8b08 c683 a0000000 00')+load+op('894c2404 ff92')
    read = op('31c0 ebd4 c683 a0000000 01')+load+op('ff92')
    # Both arms jump back to the same epilogue. A floating return is in ST(0).
    result = op('8d83 a4000000 d99b a4000000' if scalar == 'float' else '8983 a4000000 8d83 a4000000')
    first = len(store)
    second = first+4+len(read)
    if (code[:first] != store or code[first+4:second] != read or code[second+4:] != result+op('ebaf')):
        return
    offsets = tuple(dispatch._word(code[pos:pos+4]) for pos in (first, second))
    if offsets[0] != offsets[1] and not any(i % 4 for i in offsets):
        return tuple(i//4 for i in offsets)


def _declarations(data, name):
    """Require the full virtual sequence, including qualifiers, in a field-free interface."""
    parsed = type_declarations.analyze(data.decode('utf-8-sig'))
    declaration, = [d for d in parsed['declarations'] if d['name'] == name]
    if declaration['bases'] or declaration['fields'] or declaration['issues'] or not declaration['virtuals']:
        raise ValueError('unsupported virtual receiver declaration')
    return [{k: v for k, v in method.items() if k not in ('line', 'standalone')}
            for method in declaration['virtuals']]


def _header(available, name, headers, receiver):
    pattern = r'\bextern\s+'+re.escape(name.split('::')[-1])+r'\s*\*\s*'+receiver+r'\s*;'
    path, = [p for p, data in headers.items() if p.endswith('.h') and receiver.encode() in data
             for _ in re.finditer(pattern, source.masked(data.decode('utf-8-sig')))]
    for data in (headers[path], available[path]):
        code = source.masked(data.decode('utf-8-sig'))
        pointer, = re.finditer(pattern, code)
        if auto_enum_projection._scope(code, pointer.start()) != tuple(name.split('::')[:-1]):
            raise ValueError('different pointer scope')
    methods = _declarations(headers[path], name)
    if methods != _declarations(available[path], name):
        raise ValueError('different interface or pointer declaration')
    return path, methods


def _table(image, namespace, interface):
    """Require a concrete primary vtable with this public receiver at offset zero."""
    def encode(name):
        return ''.join(str(len(s))+s for s in (*namespace.split('::'), name))
    concrete = encode(interface[1:])
    prefix = '_ZTIN'+encode(interface)+'E'
    table = auto_analysis.declaration_index(image).describe('_ZTVN'+concrete+'E')
    graph = table['hierarchy']
    if not table['groups']:
        raise ValueError('missing primary interface')
    primary = table['groups'][0]
    parent, = [b for b in graph[table['type']]['bases'] if b['offset'] == 0]
    if (primary['subobject_offset'] or not parent['public'] or parent['type'] not in primary['types']
            or graph[parent['type']]['name'] != prefix):
        raise ValueError('unverified primary interface')
    return concrete, primary['slots']


def _pair(reference, receiver, row, methods, table, offsets):
    """Check the macro, both signatures and linked implementations at the call displacements."""
    ctype = row['result']
    concrete, entries = table
    if (not offsets or max(offsets) >= min(len(methods), len(entries))
            or any(method['name'].startswith('~') for method in methods[:max(offsets)+1])):
        return
    names = []
    for setter, i in zip((True, False), offsets):
        method = methods[i]
        name = method['name']
        if (not method['pure'] or method['access'] != 'public'
                or method['return_type'] != ('void' if setter else ctype)
                or setter and method['const']
                or not re.fullmatch(ctype+r'(?:\s+\w+)?' if setter else '', method['parameters'].strip(), re.ASCII)):
            return
        expected = ('_ZNK' if method['const'] else '_ZN')+concrete+str(len(name))+name
        expected += 'E'+(ctype[0] if setter else 'v')
        slot = entries[i]
        if (slot['byte_offset'] != 4*i or len(slot['targets']) != 1 or slot['targets'][0]['name'] != expected):
            return
        names.append(name)
    start = r'\bBF2_CONSOLE_PROPERTY\(\s*'+re.escape(row['name'])+r'\s*,\s*'
    macro = start+r'\s*,\s*'.join([ctype, receiver, *names])+r'\s*,\s*\w+\s*\)'
    if len(re.findall(start, reference, re.ASCII)) == 1 and re.search(macro, reference, re.ASCII):
        return names


def generate(image, owner, headers, rows, available):
    """Use a complete, existing C++98 interface and its project include closure."""
    space = owner['namespace']
    parts, suffix = type_signatures._names(owner['anchor'][3:])
    if suffix != 'E' or '::'.join(parts[:-1]) != space:
        raise ValueError('not a namespace pointer')
    receiver = parts[-1]
    definition = console._ANCHORS[owner['anchor']][1]
    interface, = re.findall(r'\b(I[A-Z]\w*)\* '+receiver+r';', definition, re.ASCII)
    ref = headers[console._SOURCES[owner['anchor']]]
    reference = source.masked(ref.decode('utf-8-sig'))
    ev = dispatch._Evidence(image, owner, headers, ref)
    obj = ev.symbol(owner['anchor'], 1, 4)
    if not obj or ev.symbol(obj.value, 1, 4) != obj:
        raise ValueError('ambiguous global interface')
    table = _table(image, space, interface)
    path, methods = _header(available, space+'::'+interface, headers, receiver)
    chosen, bodies = [], {}
    for row in rows:
        active = dispatch._pointer(ev, row, ev.hook(row, 'isObjectActive')[1])
        if active != dispatch._active(receiver+' != 0'):
            continue
        offsets = _offsets(ev.hook(row, 'executeObjectMethod')[1], obj.value, row['result'])
        if pair := _pair(reference, receiver, row, methods, table, offsets):
            put, get = pair
            bodies[row['number']] = active+dispatch._execute(
                row['result'], receiver+'->'+put+'(argument)', receiver+'->'+get+'()')
            chosen.append(row)
    if not 0 < len(chosen) <= 32:
        raise ValueError('no bounded virtual dispatch family')
    return chosen, bodies, path
