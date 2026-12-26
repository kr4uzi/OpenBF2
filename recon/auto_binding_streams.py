"""Re-express only the differing generated console conversions using the pinned macros."""
from collections import defaultdict
import re
from textwrap import dedent, indent

from . import auto_console_inventory, build, type_inventory


def macros(data):
    """Recognize the two audited replacements. Do not copy arbitrary preprocessing directives."""
    text = data.decode('utf-8-sig')
    definitions = {}
    for name in ('BF2_CC_CONVERT', 'BF2_CC_RETURN_AS_STRING'):
        found = re.findall(r'(?m)^#define '+name+r'(?:\(T, oneBasedIndex\))?[ \t]+\\\r?\n'
                           r'((?:[^\n]*\\\r?\n)*[^\n]*)', text)
        if len(found) != 1:
            return
        definitions[name] = dedent(re.sub(r'[ \t]*\\\r?\n', '\n', found[0])).rstrip()
    reader, writer = definitions.values()
    if (re.sub(r'\s+', '', reader) != 'if(index==(oneBasedIndex)){staticTs;std::istringstreamin(value);'
            '::dice::hfe::ConsoleArgumentSlot<T>slot(s);in>>slot.target();slot.commit(!in.fail());'
            'm_args[(oneBasedIndex)-1]=reinterpret_cast<std::string*>(&s);}'
            or re.sub(r'\s+', '', writer) != 'virtualstd::stringgetReturnValueAsString()const{if(!m_hasReturnValue)'
            'returnstd::string();std::ostringstreamout;out<<m_returnValue;returnout.str();}'):
        return
    # The modern scalar specialization adds a stream-failure test. The
    # shipped library extracts into persistent storage directly instead.
    reader = re.sub(r'(?m)^.*(?:ConsoleArgumentSlot|slot\.commit).*\n', '', reader)
    # The static name is part of the linked storage symbol on this ABI.
    reader = reader.replace('slot.target()', 's').replace('oneBasedIndex', '1')
    return re.sub(r'\bs\b', 'arg', reader), writer


def _edits(text, classes, templates):
    """Keep already matching readers and writers in the same class unchanged."""
    updates = []
    for number, methods in classes.items():
        name = 'ConsoleClass'+str(number)
        parts = re.findall(r'(?ms)^class '+name+r' : public ConsoleObjectBaseImpl\n\{.*?^\};', text)
        if len(parts) != 1:
            return
        old, = parts
        new = old
        field = re.findall(r'(?m)^    (int|bool|unsigned int|float) m_returnValue;$', old)
        if len(field) != 1:
            return
        if 'getReturnValueAsString' in methods:
            if templates:
                new = re.sub(r'(?ms)^    virtual std::string getReturnValueAsString\(\) const\n    \{.*?^    \}',
                             lambda _: indent(templates[1], '    '), new)
            else:
                new = new.replace('return out.str();', 'std::string result = out.str();\n            return result;')
        if 'setArgFromString' in methods:
            if templates:
                body = indent(re.sub(r'\bT\b', field[0], templates[0]), '        ')
                new = re.sub(r'(?ms)(^    virtual void setArgFromString\([^\n]*\n    \{\n).*?(?=^    \})',
                             lambda m: m[1]+body+'\n', new)
            else:
                new = new.replace('std::istringstream input(value);', 'std::istringstream input;\n'
                                  '            input.str(value);')
        if new != old:
            updates.append((old, new))
    for old, new in updates:
        text = text.replace(old, new, 1)
    if updates:
        return text.encode()


def proposals(owner, image, data, missing):
    if owner.plan.get('console_family') != owner.key:
        return
    if 'console_subset' not in owner.plan:
        from . import auto_binding_module
        yield from auto_binding_module.proposals(owner, image, data, missing)
    classes = defaultdict(set)
    namespaces = set()
    for symbol in image.symtab:
        if symbol.kind != 2 or symbol.binding != 2 or build.record_key(symbol) not in missing:
            continue
        label = auto_console_inventory._parse(symbol.name)
        if not label or label[-1] not in ('getReturnValueAsString', 'setArgFromString'):
            continue
        space, anon, number, method = label
        namespaces.add((space, anon))
        classes[number].add(method)
    if len(namespaces) != 1:
        return
    revision, headers = type_inventory.headers(owner.view, prefix='Code/BF2/Core')
    if revision != owner.plan['revision']:
        return
    templates = macros(headers.get('ConsoleObjectMacro.h', b''))
    for variant, expressions in (('reference', templates), ('named', None)):
        if variant == 'reference' and not templates:
            continue
        candidate = _edits(data.decode(), classes, expressions)
        if candidate:
            yield dict(kind='console-conversion', changes={owner.path: candidate},
                       reason='Recheck '+variant+' stream expressions for differing console methods.')
