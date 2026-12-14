"""Cross-platform identity hints for three nonvirtual classes, independent of matching.

Encode the public declarations from the pinned headers in both ABIs. A Windows
name must agree in full, including access, calling convention and return type.
The linked Itanium names omit ordinary return types. Neither this association
nor a unique Linux definition establishes an address or a match on Windows.
"""
from collections import Counter, defaultdict
from contextlib import closing, nullcontext
from hashlib import sha256
import re

from match import ELF
from match.layout import derive
from . import disasm, type_declarations, type_inventory, type_signatures
from .util import file_hash


PROGRAM = 'bf2-linux-ia32'
HEADERS = {'Vote': 'Game/GameServer/Vote.h', 'ActionBuffer': 'Game/GameLogic/ActionBuffer.h',
           'Mat3': 'Math/Mat3.h'}
# Deliberately small vocabulary. Substitution indices depend on the nested
# owner and on whether the method name consumes an MSVC name slot.
_RETURNS = {'': '@', 'void': 'X', 'int': 'H', 'float': 'M', 'bool': '_N',
            'Mat3&': 'AAU123@', 'Mat3': '?AU012@', 'ActionBufferEntry*': 'PAVActionBufferEntry@23@',
            'std::vector<int>&': 'AAV?$vector@HV?$allocator@H@std@@@std@@'}
# Windows encoding, Itanium encoding and expanded parameter spelling.
_ARGS = {
    'int': ('H', 'i', 'int'), 'unsigned int': ('I', 'j', 'unsigned int'), 'float': ('M', 'f', 'float'),
    'const Mat3&': ('ABU123@', 'RKS1_', 'dice::hfe::Mat3 const&'),
    'const PlayerAction&': ('ABVPlayerAction@23@', 'RKNS0_12PlayerActionE', 'dice::hfe::PlayerAction const&'),
    'PlayerAction&': ('AAVPlayerAction@23@', 'RNS0_12PlayerActionE', 'dice::hfe::PlayerAction&'),
    'std::string': ('V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@', 'Ss',
                    'std::basic_string<char, std::char_traits<char>, std::allocator<char> >'),
}


class _Declarations(type_declarations._Reader):
    """Use the catalog's scope, access, directive and balanced-delimiter checks."""

    def member(self, pos, stop, head, row, access, body):
        super().member(pos, stop, head, row, access, body)
        if access == 'public' and not body and '(' in head:
            row.setdefault('methods', []).append((self.line(pos), ' '.join(head.split())))


def _encode(short, head):
    decl = re.fullmatch(r'(?:(.+?) )?(~?\w+|operator\*)\(([^()]*)\)( const)?', head)
    if not decl or (ret := decl[1] or '') not in _RETURNS:
        return
    method, const = decl[2], bool(decl[4])
    args = []
    for param in decl[3].split(',') if decl[3] else ():
        arg = param.strip()
        if arg not in _ARGS:
            arg = re.sub(r' [A-Za-z_]\w*$', '', arg)
        if arg not in _ARGS:
            return
        args.append(arg)

    kind, prefix, variants = 'method', '?'+method+'@', {'': str(len(method))+method}
    win = ''.join(_ARGS[arg][0] for arg in args)
    elf = ''.join(_ARGS[arg][1] for arg in args)
    if method in (short, '~'+short):
        if ret or args or const:
            return
        if method == short:
            kind, prefix, codes = 'constructor', '??0', ('C1', 'C2', 'C3')
        else:
            kind, prefix, codes = 'destructor', '??1', ('D0', 'D1', 'D2')
        variants = {code: code for code in codes}
    elif method == 'operator*':
        if (short, ret, args, const) != ('Mat3', 'Mat3', ['const Mat3&'], True):
            return
        prefix, variants, win = '??D', {'': 'ml'}, 'ABU012@'
    elif not ret or ret == 'Mat3' or method.startswith('~'):
        return
    elif 'const Mat3&' in args or ret == 'Mat3&':
        if short != 'Mat3' or ret != 'Mat3&' or args not in (['const Mat3&'], ['const Mat3&']*2):
            return
        if len(args) == 2:
            win, elf = 'ABU123@0', 'RKS1_S3_'
    elif any('PlayerAction' in arg for arg in args) or ret == 'ActionBufferEntry*':
        if short != 'ActionBuffer' or args not in (['const PlayerAction&'], ['PlayerAction&']):
            return
    owner = 'dice::hfe::'+short
    windows = prefix+short+'@hfe@dice@@'+('QBE' if const else 'QAE')+_RETURNS[ret]+(win+'@Z' if win else 'XZ')
    stem = ('_ZNK' if const else '_ZN')+'4dice3hfe'+str(len(short))+short
    symbols = {stem+code+'E'+(elf or 'v'): variant for variant, code in variants.items()}
    prototype = owner+'::'+method+'('+', '.join(_ARGS[arg][2] for arg in args)+')'+(' const' if const else '')
    stack = None if ret == 'Mat3' or 'std::string' in args else 4*len(args)
    return windows, symbols, dict(owner=owner, method=method, kind=kind, prototype=prototype,
                                  return_type=ret, stack_bytes=stack)


def _declarations(files):
    found = defaultdict(list)
    for short, path in HEADERS.items():
        if path not in files:
            continue
        reader = _Declarations(files[path].decode('utf-8-sig'))
        reader.scope(0, len(reader.text))
        owners = [row for row in reader.rows if row['name'] == 'dice::hfe::'+short]
        for row in owners:
            if row['issues'] or row['bases'] or row['virtuals']:
                continue
            for line, head in row.get('methods', []):
                if encoded := _encode(short, head):
                    windows, symbols, entry = encoded
                    found[windows].append((symbols, dict(entry, header=path, line=line), len(owners)))
    return found


def _observe(entry, symbols, image, db, rows, aliases):
    issues, candidates = [], []
    ambiguous = invalid = False
    for name, variant in symbols.items():
        definitions = image.functions.get(name, [])
        if len(definitions) > 1:
            ambiguous = True
            issues.append('multiple definitions of '+name)
        for symbol in definitions:
            key = f'{symbol.table}:{symbol.index}'
            record = rows.get(key)
            if (not record or not symbol.size or symbol.binding not in (1, 2)
                    or image.section(symbol.section).flags & 6 != 6 or image.section(symbol.section).kind != 1):
                issues.append(key+' unsupported definition')
                invalid = True
                continue
            try:
                prototype = type_signatures._prototype(db, symbol)
                if prototype != entry['prototype']:
                    raise ValueError('indexed prototype differs from declaration')
            except ValueError as error:
                issues.append(key+' '+str(error))
                invalid = True
                continue
            if aliases[symbol.value] > 1:
                ambiguous = True
                issues.append(key+' aliased address')
            weak = record['binding'] == 'weak'
            index = record['emitted_index' if weak else 'unit_index']
            unit = f'{symbol.table}:{index}' if index != '' else ''
            if not unit:
                issues.append(key+' unresolved file record')
            elif weak:
                issues.append(key+' weak emission does not establish ownership')
            candidates.append(dict(symbol=key, name=name, prototype=prototype, variant=variant,
                                   unit=unit, file=record['emitted_in' if weak else 'unit'],
                                   basis=record['unit_basis'], binding=record['binding'],
                                   size=symbol.size, address=symbol.value))

    state = 'unique'
    if ambiguous:
        state = 'ambiguous'
    elif invalid:
        state = 'unresolved'
    elif not candidates:
        state = 'missing'
        issues.append('no named Linux definition for this declaration')
    elif entry['kind'] != 'method':
        state = 'variants'
        issues.append('no ABI variant selected across platforms')
    return dict(entry, state=state, candidates=candidates, issues=issues)


def map_methods(config, names=None, image=None):
    """Map only the decorated name keys. No Windows RVA, bytes or order are used."""
    path = config.original(PROGRAM)
    image = image or ELF.read(path)
    original = sha256(image.data).hexdigest()
    if image.kind != 2 or original != file_hash(path):
        raise ValueError('expected the configured linked Linux original')
    revision, files = type_inventory.headers(config)
    headers = {path: sha256(files[path]).hexdigest() for path in HEADERS.values() if path in files}
    declarations = _declarations(files)
    rows = {f"{r['symbol_table']}:{r['symbol_index']}": r for r in derive(image)[0]}
    aliases = Counter(r['address'] for r in rows.values())
    methods = {}
    index = disasm.open_index(config, PROGRAM, expected_sha=original)
    with closing(index) if index is not None else nullcontext() as db:
        for name in sorted(declarations if names is None else set(names)):
            choices = declarations.get(name, [])
            if len(choices) != 1 or choices[0][2] != 1:
                methods[name] = dict(state='ambiguous' if choices else 'unresolved',
                                     owner='', method='', kind='', prototype='', return_type='',
                                     stack_bytes=None, header='', line=None, candidates=[],
                                     issues=['multiple declarations' if choices else
                                             'no supported pinned declaration with this decoration'])
                continue
            symbols, entry, _ = choices[0]
            methods[name] = _observe(entry, symbols, image, db, rows, aliases)
    counts = Counter(row['state'] for row in methods.values())
    summary = {state: counts[state] for state in ('unique', 'variants', 'missing', 'ambiguous', 'unresolved')}
    return dict(program=PROGRAM, original=original, revision=revision, headers=headers,
                summary=dict(summary, total=len(methods)), methods=methods)
