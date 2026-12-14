"""Check constant virtual returns in isolated owners before spending on body edits."""
import re

from . import auto_types, source


BASE = 'src/Game/Common/GameEvent.h'
TRUE = bytes.fromhex('55 b8 01 00 00 00 89 e5 5d c3')
METHOD = re.compile(r'dice::hfe::([A-Za-z_]\w*Event)::executeClient\(\)', re.ASCII)
DECL = re.compile(r'\bvirtual\s+(void)\s+executeClient\s*\(\s*\)\s*;')


def _constant(image, cls, item=None):
    symbols = image.functions.get(f'_ZN4dice3hfe{len(cls)}{cls}13executeClientEv', [])
    if len(symbols) != 1:
        return False
    symbol, = symbols
    if (symbol.size != len(TRUE) or not symbol.section
            or item and (item['symbol'] != f'{symbol.table}:{symbol.index}'
                         or item['address'] != symbol.value or item['size'] != symbol.size)):
        return False
    section = image.section(symbol.section)
    return section.flags & 6 == 6 and image.bytes(symbol.section, symbol.value-section.address, symbol.size) == TRUE


def _declarations(text, expected):
    code = source.masked(text)
    hits = list(DECL.finditer(code))
    if len(hits) != len(expected):
        return None
    for hit, cls in reversed(list(zip(hits, expected))):
        base = '' if cls == 'GameEvent' else r'\s*:\s*public\s+GameEvent'
        if not re.search(r'\bclass\s+'+cls+base+r'\s*\{[^}]*$', code[:hit.start()].replace('{}', '')):
            return None
        start, end = hit.span(1)
        text = text[:start]+'bool'+text[end:]
    return text


def propose(plan, image, files, current, item):
    """Require matching original base and override, marked empty body and header family."""
    match = METHOD.fullmatch(item['prototype'])
    if not match or len(plan['units']) != 1 or current['state'] != 'different':
        return None
    cls = match[1]
    unit = plan['units'][item['unit']]
    path = unit.removesuffix('.cpp')+'.h'
    if not unit.endswith('/'+cls+'.cpp') or not unit.startswith('src/Game/GameEvents/'):
        return None
    headers = auto_types._headers(files, current)
    if BASE not in headers or path not in headers:
        return None
    marker = plan['description']['units'][item['unit']]['bodies'][item['symbol']]
    text = files[unit]
    signature = re.compile(r'\b(void)\s+'+cls+r'::executeClient\s*\(\s*\)\s*'
                           r'/\* recon:'+re.escape(marker)+r' \*/\s*(\{\s*\})\s*/\* end:'+re.escape(marker)+r' \*/')
    hits = list(signature.finditer(text))
    if len(hits) != 1:
        return None
    derived = _declarations(headers[path], [cls])
    common = _declarations(headers[BASE], ['GameEvent', 'PostRemoteEvent'])
    if not common or not derived or not _constant(image, 'GameEvent') or not _constant(image, cls, item):
        return None
    hit, = hits
    definition = text[:hit.start(1)]+'bool'+text[hit.end(1):hit.start(2)]+'{ return true; }'+text[hit.end(2):]
    return dict(kind='virtual-return', type='dice::hfe::GameEvent::executeClient',
                changes={BASE: common, path: derived}, definition=definition,
                unresolved=['return type inferred from constant and related methods'])
