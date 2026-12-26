"""Recover external linkage for identifiers read from the original's constant data.

An external declaration is only a compiler proposal. The existing independent
object and joint comparisons must still verify every reference and consumer.
"""
from collections import Counter, defaultdict
import re

from match import ELF
from . import auto_headers, source
from .config import ReconError


_ID = re.compile(r'(?:CID|IID)_[A-Za-z0-9_]+')
_LINE = re.compile(r'(?m)^[ \t]*(const[ \t]+unsigned[ \t]+int[ \t]+((?:CID|IID)_\w+)'
                   r'[ \t]*=[ \t]*[a-zA-Z0-9]+[ \t]*;)[ \t]*\r?$')


def _declarations(image, entries):
    """Match namespace-qualified identifiers, never just a common short name or value."""
    if not isinstance(image, ELF) or image.kind != 2:
        return {}
    wanted = {}
    for key, (kind, literal, _) in entries.items():
        scope, name = key
        if (scope[:2] == ('dice', 'hfe') and _ID.fullmatch(name)
                and kind == 'unsigned int' and literal is not None):
            nested = ''.join(str(len(s))+s for s in (*scope, name))
            wanted['_ZN'+nested+'E'] = key, int(literal.rstrip('uU'), 0)
    if not wanted:
        return {}
    matches = defaultdict(list)
    for symbol in image.symtab:
        if symbol.name in wanted:
            matches[symbol.name].append(symbol)
    result = {}
    for name, symbols in matches.items():
        key, value = wanted[name]
        if len(symbols) != 1:
            continue
        sym = symbols[0]
        if ((sym.kind, sym.binding, sym.visibility, sym.size) != (1, 1, 0, 4)
                or sym.value % 4 or not 0 < sym.section < len(image.sections)):
            continue
        section = image.section(sym.section)
        if (section.kind != 1 or section.flags != 2 or image.relocated(sym.value, 4)
                or image.at(sym.value, 4)[0] != sym.section):
            continue
        data = image.bytes(sym.section, sym.value-section.address, 4)
        if int.from_bytes(data, 'little') == value:
            result[key] = ('unsigned int', None, 'extern const unsigned int '+key[1]+';')
    return result


def align(image, registry, current):
    """Let old queues reuse a published extern only with the same original evidence."""
    try:
        candidates = {key: entry for key, entry in registry.items() if key in current
                      and current[key][:2] == ('unsigned int', None) and entry[1] is not None}
        return registry | _declarations(image, candidates)
    except (AttributeError, LookupError, TypeError, ValueError):
        return registry


def externalize(image, data, used):
    """Replace only requested standalone declarations in a staged identifier header."""
    try:
        registry = auto_headers._constants(auto_headers._clean(data))
        if not registry:
            return data
        counts = Counter(name for _, name in registry)
        candidates = {key: entry for key, entry in registry.items()
                      if key[1] in used and counts[key[1]] == 1}
        changed = _declarations(image, candidates)
        if not changed:
            return data
        original = data.decode()
        edits = {key[1]: key for key in changed}
        updated = original
        expected = registry.copy()
        for match in reversed(list(_LINE.finditer(source.masked(original)))):
            key = edits.get(match[2])
            start, end = match.span(1)
            if (key and original[start:end] == match[1]
                    and ' '.join(match[1].split()) == registry[key][2]):
                updated = updated[:start]+changed[key][2]+updated[end:]
                expected[key] = changed[key]
        proposed = updated.encode()
        if auto_headers._constants(auto_headers._clean(proposed)) == expected:
            return proposed
    except (AttributeError, LookupError, TypeError, ValueError, ReconError):
        pass
    return data
