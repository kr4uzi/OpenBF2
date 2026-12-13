"""Generate one C++98 class in the context of a pinned declaration snapshot."""
from collections import defaultdict
import re

from .comparison import style
from .source import masked
from .type_signatures import qualified

_WORD = r'(?:(?:unsigned )?(?:int|long)|[\w: ]+\*)'


def _definitions(text, name):
    # Only accept simple out-of-line definitions. Source spelling supplies
    # a return hypothesis because ordinary method names do not encode it.
    pattern = (r'^([\w: *&]+?)\s+'+re.escape(name)+r'::(\w+)\s*\([^(){};]*\)\s*'
               r'(const\s*)?\{([^{}]*)')
    definitions = defaultdict(list)
    for match in re.finditer(pattern, masked(text), re.M):
        body = match[4] if match.string[match.end():match.end()+1] == '}' else ''
        definitions[match[2]].append((' '.join(match[1].split()), bool(match[3]), body))
    return definitions


def _class(header, name):
    code = masked(header)
    matches = list(re.finditer(r'^class\s+'+re.escape(name)+r'\s*(?::[^;{}]+)?\{([^{}]+)\s*\};', code, re.M))
    if len(matches) != 1 or '#' in matches[0][1]:
        raise ValueError('need a unique declaration-only class for '+name)
    match = matches[0]
    members = match[1].strip()
    if not members.endswith(';'):
        raise ValueError('unterminated member')
    fields, retained, virtuals = {}, [], set()
    access = 'private'
    for statement in members[:-1].split(';'):
        line = ' '.join(statement.split())
        label = re.match(r'(private|public|protected)\s*:\s*', line)
        if label:
            access = label[1]
            line = line[label.end():]
        if line.startswith('virtual '):
            method = re.search(r'(~?\w+)\s*\([^()]*\)(?: const)?$', line)
            if access != 'public' or not method or method[1] in virtuals:
                raise ValueError('unsupported or overloaded virtual declaration '+line)
            virtuals.add(method[1])
        elif '(' in line:
            if access != 'public' or not re.fullmatch(r'[\w: *&]+\([^()]*\)(?: const)?', line):
                raise ValueError('unsupported nonvirtual declaration '+line)
            retained.append(line+';')
        else:
            field = re.fullmatch(r'('+_WORD+r') (\w+)', line)
            if access != 'private' or not field or field[2] in fields:
                raise ValueError('unsupported or duplicate member '+line)
            fields[field[2]] = field[1]
    return match.span(), fields, retained, virtuals


def fields_for(table, layout, fields, definitions):
    """Associate observed byte offsets with names through simple getter bodies."""
    result = []
    hints = dict(fields)
    occupied = {g['subobject_offset'] for g in table['groups']}
    for word in layout['fields']:
        names = set()
        for getter in word['getters']:
            variants = definitions[getter]
            if len(variants) != 1:
                raise ValueError('missing or ambiguous getter '+getter)
            body = variants[0][2]
            member = re.fullmatch(r'\s*return\s+(\w+)\s*;\s*', body)
            if not member:
                member = re.fullmatch(r'\s*return\s+static_cast<'+re.escape(variants[0][0])+
                                      r'>\(\s*(\w+)\s*\)\s*;\s*', body)
            elif member[1] not in fields:
                # A direct getter can suggest the word's type. A conversion
                # would erase this clue, so require a separate hint for casts.
                guess = variants[0][0]
                if (not re.fullmatch(_WORD, guess) or member[1] == 'this'
                        or hints.setdefault(member[1], guess) != guess):
                    raise ValueError('unsupported or ambiguous field type in '+getter)
            if not member or member[1] not in hints:
                raise ValueError('expected a single member return in '+getter)
            names.add(member[1])
        if len(names) != 1 or word['size'] != 4 or word['offset'] in occupied:
            raise ValueError('ambiguous or overlapping member at '+str(word['offset']))
        name = names.pop()
        result.append(dict(name=name, type=hints[name], offset=word['offset'], getters=word['getters'],
                           type_hint='header' if name in fields else 'getter'))
        occupied.add(word['offset'])
    if len(hints) != len(result) or hints.keys() != {r['name'] for r in result}:
        raise ValueError('fields without independent constructor and getter evidence')
    if sorted(occupied) != list(range(0, layout['minimum_size'], 4)):
        raise ValueError('unresolved layout gap')
    return sorted(result, key=lambda r: r['offset'])


def _inline(source, name, methods):
    """Try header definitions for weak virtuals. Binding alone cannot prove placement."""
    bodies = []
    for method in methods:
        pattern = (r'^[\w: *&]+?'+re.escape(name+'::'+method)+
                   r'\s*\([^(){};]*\)\s*(?:const\s*)?\{[^{}]*\}')
        matches = list(re.finditer(pattern, masked(source), re.M))
        if len(matches) != 1:
            raise ValueError('unsupported weak definition '+method)
        start, end = matches[0].span()
        bodies.append('inline '+source[start:end])
        source = source[:start]+source[end:]
    return bodies, source


def generate(header, source, evidence):
    """Regenerate virtual declarations from primary slots and fields from observed offsets."""
    table, layout = evidence['table'], evidence['layout']
    owner = qualified(table['name'])
    name = owner.split('::')[-1]
    (start, end), fields, retained, virtuals = _class(header, name)
    definitions = _definitions(source, name)
    inferred = fields_for(table, layout, fields, definitions)
    bases = []
    for edge in table['hierarchy'][table['type']]['bases']:
        if not edge['public']:
            raise ValueError('unresolved base access')
        bases.append('public ::'+qualified(table['hierarchy'][edge['type']]['name']))
    methods, slots, declared = [], [], set()
    destructors, weak = [], []
    for entry in table['groups'][0]['slots']:
        slots.append(None)
        if len(entry['targets']) != 1:
            raise ValueError('ambiguous target at slot '+str(entry['index']))
        target = entry['targets'][0]
        sig = evidence['signatures'].get(target['name'])
        if not sig or sig['state'] != 'resolved' or sig['symbol'] != target['symbol']:
            raise ValueError('unresolved primary slot '+str(entry['index']))
        if sig['owner'] != owner:
            continue  # inherited implementation
        method = sig['method']
        if sig['destructor']:
            destructors.append(sig['destructor'])
            if sig['destructor'] == 'D0':
                continue
            declaration = 'virtual ~'+name+'();'
        else:
            variants = definitions[method]
            if len(variants) != 1 or variants[0][1] != sig['const']:
                raise ValueError('missing or ambiguous return type for '+method)
            ret = variants[0][0]
            args = sig['parameters']
            if not re.fullmatch(r'[\w: *,&]*', args) or not re.fullmatch(r'\w+', method):
                raise ValueError('unsupported C++98 signature '+method)
            declaration = 'virtual '+ret+' '+method+'('+args+')'+(' const' if sig['const'] else '')+';'
            slots[-1] = dict(index=entry['index'], method=method, symbol=sig['symbol'],
                             aliases=sig['aliases'],
                             parameters=args, return_type=ret, const=sig['const'])
            if sig['weak']:
                weak.append(method)
        if method in declared:
            raise ValueError('overloaded declaration needs review '+method)
        declared.add(method)
        methods.append(declaration)
    if not virtuals <= declared or destructors not in ([], ['D1', 'D0']):
        raise ValueError('unaccounted virtual declarations or destructor variants')
    for method in declared:
        if any(re.search(r'(?<![\w~])'+re.escape(method)+r'\s*\(', line) for line in retained):
            raise ValueError('conflicting retained declaration '+method)
    lines = ['class '+name+(' : '+', '.join(bases) if bases else ''), '{', 'public:']
    lines += ['    '+line for line in retained + methods]
    lines += ['private:'] + ['    '+f['type']+' '+f['name']+';' for f in inferred]
    lines += ['};', 'typedef char check_sizeof_'+name+'[(sizeof('+name+') == '+str(layout['minimum_size'])+') ? 1 : -1];']
    bodies, source = _inline(source, name, weak)
    text = header[:start]+'\n\n'.join(['\n'.join(lines), *bodies])+header[end:]
    style(text, header=True)
    style(source, header=True)
    return text, source, dict(owner=owner, table=table['name'], slots=slots, fields=inferred, inline=weak,
                              bases=bases, retained=retained, declarations=methods,
                              added=sorted(declared-virtuals))
