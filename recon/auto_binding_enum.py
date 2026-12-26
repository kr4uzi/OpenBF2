"""Corroborate paired enum stream operators on the way to a console file boundary."""
from collections import Counter
import re

from . import (auto_binding_module, auto_console_dispatch as dispatch, auto_console_inventory,
               auto_enum_projection, auto_enum_streams, auto_source_quality, build, comparison, cpp_lex, source)


def _literal(image, code):
    if len(code) == 5 and 0xb8 <= code[0] <= 0xba:
        return auto_console_inventory._literal(image, dispatch._word(code[1:]))


def _writer(image, fn, code, cases):
    """Match every switch destination, including holes that go straight to the return."""
    op = bytes.fromhex
    if (len(code) < 32 or code[12:20] != op('8b450c 8b5d08 83f8') or code[21] != 0x77
            or code[23:26] != op('ff2485') or max(cases) != code[20] or max(cases) >= 128):
        raise ValueError('unsupported enum output switch')
    outside = 23+code[22]
    if (code[outside:outside+2] != op('89d8') or code[outside-5] != 0xe8
            or image.plt.get(dispatch._target(fn.value, code, outside-5))
            != '_ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKc'):
        raise ValueError('unsupported enum insertion or default')
    address, size = dispatch._word(code[26:30]), 4*(max(cases)+1)
    table, = [image.bytes(index, address-s.address, size) for index, s in enumerate(image.sections)
              if s.name.startswith('.rodata') and s.kind == 1 and s.flags & 7 == 2
              and s.address <= address and address+size <= s.address+s.size]
    for i in range(size//4):
        offset = dispatch._word(table[4*i:4*i+4])-fn.value
        if not 0 <= offset < len(code) or (offset != outside if i not in cases else
                _literal(image, code[offset:offset+5]) != cases[i]):
            raise ValueError('different enum switch destination')


def _reader(image, fn, code, tokens, fallback):
    """Trace each short-circuit comparison to the word store through the output reference."""
    op = bytes.fromhex
    if (len(code) < 54 or code[18:21] != op('8b750c') or code[24:27] != op('8b7d08')
            or code[42:50] != op('895c2404 893c24 e8') or image.plt.get(dispatch._target(fn.value, code, 49))
            != '_ZStrsIcSt11char_traitsIcESaIcEERSt13basic_istreamIT_T0_ES7_RSbIS4_S5_T1_E'):
        raise ValueError('unsupported token extraction')

    def check_store(pos, value):
        if pos < 0 or code[pos:pos+6] != op('c706')+value.to_bytes(4, 'little'):
            raise ValueError('different enum assignment')

    pos = 54
    for i, (token, value) in enumerate(tokens):
        if (pos < 0 or pos+19 > len(code) or code[pos:pos+3] != op('891c24')
                or _literal(image, code[pos+3:pos+8]) != token
                or code[pos+8:pos+13] != bytes([0x89, 0x44+8*(code[pos+3]-0xb8), 0x24, 4, 0xe8])
                or image.plt.get(dispatch._target(fn.value, code, pos+12)) != '_ZNKSs7compareEPKc'):
            raise ValueError('unsupported enum token comparison')
        pos += 17
        if pos+4 <= len(code) and code[pos:pos+2] == op('85c0') and code[pos+2] in (0x74, 0x75):
            target = pos+4+int.from_bytes(code[pos+3:pos+4], 'little', signed=True)
            match, pos = (target, pos+4) if code[pos+2] == 0x74 else (pos+4, target)
        elif i+1 == len(tokens) and code[pos] == 0xeb:
            # One spelling can have the same value as the fallback.
            match = pos = pos+2+int.from_bytes(code[pos+1:pos+2], 'little', signed=True)
        else:
            raise ValueError('unsupported enum comparison branch')
        check_store(match, value)
    check_store(pos, fallback)


def _cases(name, fields, out, read):
    """Accept only a literal switch and matching sequence of token tests."""
    writer = re.fullmatch(r'\{ switch \(static_cast<int>\('+fields[0]+r'\)\) \{ (.*?) default: break; '
                          r'\} return out; \}', ' '.join(out.split()))
    reader = re.fullmatch(r'\{ std::string token; in >> token; (.*?) else '+fields[1]
                          +r' = static_cast<'+name+r'>\((\d{1,3})\); return in; \}', ' '.join(read.split()))
    if not writer or not reader:
        raise ValueError('unsupported enum stream operators')
    entries = auto_enum_streams._cases({}, name, writer[1].replace('out <<', 'stream <<'), read)
    if (not entries or len(entries) > 64 or len(set(dict(entries).values())) != len(entries)
            or any(t in cpp_lex.KEYWORDS or '__' in t or t in name.split('::') for t, _ in entries)
            or writer[1] != ' '.join(f'case {n}: out << "{t}"; break;' for t, n in entries)):
        raise ValueError('unsupported output labels')
    tests, tokens = reader[1].split(' else '), []
    fallback = int(reader[2])
    if len(tests) != len(entries) or fallback.bit_length() > max(dict(entries).values()).bit_length():
        raise ValueError('unsupported fallback range')
    for test, (label, value) in zip(tests, entries):
        match = re.fullmatch(r'if \((.*)\) '+fields[1]+r' = static_cast<'+name+r'>\('+str(value)+r'\);', test)
        aliases = match and re.findall(r'token == "([A-Za-z0-9_]+)"', match[1])
        if (not aliases or aliases[0] != label
                or match[1] != ' || '.join('token == "'+s+'"' for s in aliases)):
            raise ValueError('different stream aliases')
        tokens.extend((s, value) for s in aliases)
    if len(dict(tokens)) != len(tokens):
        raise ValueError('duplicate enum token')
    return entries, tokens, fallback


def generate(image, owner, headers, path, header):
    """Keep the original namespace, overloads and verified order of the linked definitions."""
    text = auto_enum_streams._text(headers, path)
    declarations = source.masked(headers[header].decode('utf-8-sig'))
    scope = tuple(owner['namespace'].split('::'))
    code = source.masked(text)
    starts = Counter(s.value for s in image.symtab if s.kind == 2 and s.section and s.size)
    names = re.findall(r'^std::ostream& operator<<\(std::ostream& out, ((?:\w+::)*\w+) \w+\)', text, re.M | re.ASCII)
    if not 1 <= len(names) <= 8 or len(set(names)) != len(names):
        raise ValueError('missing or ambiguous stream operators')
    enums, definitions = {}, []
    for name in names:
        parts = name.split('::')
        full = (*scope, *parts)
        opaque = r'\benum\s+'+parts[-1]+r'\s*:\s*int\s*;'
        if sum(auto_enum_projection._scope(declarations, m.start()) == full[:-1]
               for m in re.finditer(opaque, declarations)) != 1:
            raise ValueError('missing or ambiguous int enum declaration')
        suffix = 'NS0_'+auto_binding_module._scope(name)+'E'
        fields, bodies, functions = [], [], []
        for method, stream, ref, symbol in (('ostream', 'out', '', 'lsERSo'), ('istream', 'in', '&', 'rsERSiR')):
            tag = 'std::'+method+'&'
            prefix = tag+' operator'+('>>' if ref else '<<')+'('+tag+' '+stream+', '+name+ref+' '
            hit, = re.finditer(r'^'+re.escape(prefix)+r'(\w+)\)\s*(\{.*?^\})', text, re.M | re.S | re.ASCII)
            prototype = prefix+hit[1]+');'
            if (len(hit[2]) > 8192 or declarations.count(prototype) != 1
                    or auto_enum_projection._scope(declarations, declarations.index(prototype)) != scope
                    or auto_enum_projection._scope(code, hit.start()) != scope):
                raise ValueError('different stream declaration')
            comparison.style(hit[2])
            auto_source_quality.check(hit[2])
            label = '_ZN'+auto_binding_module._scope(owner['namespace'])+symbol+suffix
            fn = auto_enum_streams._linked(image, starts, label, hit[2])
            functions.append(fn)
            fields.append(hit[1])
            bodies.append(hit[2])
            definitions.append((fn, hit[0]))
        entries, tokens, fallback = _cases(name, fields, *bodies)
        for fn, verify, args in zip(functions, (_writer, _reader), (({v: k for k, v in entries},), (tokens, fallback))):
            data = image.bytes(fn.section, fn.value-image.section(fn.section).address, fn.size)
            verify(image, fn, data, *args)
        enums[full] = 'enum '+parts[-1]+'\n{\n'+',\n'.join(f'    {t} = {n}' for t, n in entries)+'\n};'
    definitions.sort(key=lambda pair: pair[0].value)
    return enums, '\n\n'.join(body for _, body in definitions), [build.record_key(fn) for fn, _ in definitions]
