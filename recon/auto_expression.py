"""Small local body trials. Only project known operations onto checked C++ declarations."""
from hashlib import sha256
import json
import re

from . import auto_plan, auto_slots, build, comparison, rea, source
from .config import ReconError


_NAME = r'[a-zA-Z_][a-zA-Z_0-9]*'
_TYPE = rf'(?:unsigned (?:char|short|int)|{_NAME}(?:::{_NAME})*\**)'
_NUMBER = r'(?:0x[0-9a-f]{1,8}|0|[1-9][0-9]{0,8}|-1)'
_WIDTH = {'bool': 1, 'char': 1, 'unsigned char': 1, 'short': 2, 'unsigned short': 2,
          'int': 4, 'unsigned int': 4}
_LIMIT = {'char': 127, 'unsigned char': 255, 'short': 32767, 'unsigned short': 65535,
          'int': 65535, 'unsigned int': 65535}
_SCALARS = {'undefined1': 1, 'char': 1, 'undefined2': 2, 'short': 2,
            'undefined4': 4, 'int': 4, 'uint': 4}
_LOCATION = rf'\*\(({"|".join(_SCALARS)}) \*\)\(param_1 \+ ({_NUMBER})\)'


def _literal(kind, number):
    value = int(number, 0)
    if kind == 'bool' and value in (0, 1):
        return 'true' if value else 'false'
    if kind.endswith('*') and value == 0:
        return '0'
    if kind in _LIMIT and (0 if kind.startswith('unsigned ') else -1) <= value <= _LIMIT[kind]:
        return str(value)
    raise ValueError('unsupported scalar')


def _member(fields, offset, width):
    field, = [f for f in fields if f['offset'] == offset]
    kind = field['type']
    if (not re.fullmatch(_TYPE, kind) or not re.fullmatch(r'm_[a-zA-Z0-9_]+', field['name'])
            or (4 if kind.endswith('*') else _WIDTH.get(kind)) != width):
        raise ValueError('unusable member')
    return kind, field['name']


def _expression(code, returns, argument, fields, const):
    """Match the whole procedure body. Neither names nor expressions come from the listing."""
    if match := re.fullmatch(rf'return ({_NUMBER});', code):
        return 'constant', ['return '+_literal(returns, match[1])+';']
    if not argument:
        if match := re.fullmatch(r'return '+_LOCATION+r';', code):
            kind, name = _member(fields, int(match[2], 0), _SCALARS[match[1]])
            if returns == kind:
                return 'member-return', ['return '+name+';']
        match = re.fullmatch(rf'return \*\(int \*\)\(\*param_1 \+ ({_NUMBER})\) != 0;', code)
        if match and returns == 'bool':
            kind, name = _member(fields, 0, 4)
            offset = int(match[1], 0)
            if kind.endswith('**') and 0 <= offset <= 252 and not offset % 4:
                return 'pointer-test', [f'return {name}[{offset//4}] != 0;']
        return
    if returns != 'void' or const:
        return
    param_type, param = argument
    sentinel = re.fullmatch(r'if \(param_2 == -1\) \{ param_2 = (?:0xff|255); \} '
                            +_LOCATION+r' = \(char\)param_2; return;', code)
    if sentinel and sentinel[1] == 'char' and param_type == 'int':
        kind, name = _member(fields, int(sentinel[2], 0), 1)
        if kind == 'unsigned char' and name != param:
            return 'sentinel-byte', [f'if ({param} == -1)', f'    {param} = 255;',
                                     f'{name} = static_cast<unsigned char>({param});']
        return
    store = re.fullmatch('(?:'+_LOCATION+' = 0; )?'+_LOCATION+' = param_2; return;', code)
    if not store:
        return
    offset, width = int(store[4], 0), _SCALARS[store[3]]
    kind, name = _member(fields, offset, width)
    if kind != param_type or name == param:
        return
    assignment = f'{name} = {param};'
    if not store[1]:
        return 'member-store', [assignment]
    # Two independent scalar stores may be scheduled in reverse order.
    pos, size = int(store[2], 0), _SCALARS[store[1]]
    scalar, flag = _member(fields, pos, size)
    if flag not in (name, param) and (pos+size <= offset or offset+width <= pos):
        return 'member-reset', [assignment, flag+' = '+_literal(scalar, '0')+';']


def _checked_text(unit, name):
    path = build.tree_path(unit.source_root, name)
    if path.resolve() != path or not path.is_file() or path.stat().st_size > 128*1024:
        raise ValueError('unusable declaration input')
    data = path.read_bytes()
    pin = sha256(data).hexdigest()
    key = '/checkout/'+name
    if unit.inputs[name] != pin or unit.before['dependencies'][key] != dict(path=key, sha256=pin):
        raise ValueError('changed declaration input')
    return data.decode()


def _propose(unit):
    item, target = unit.item, unit.target
    sha = unit.profile['program_sha256']
    if (unit.profile['program'] != auto_plan.PROGRAM or item['unit'] != unit.unit
            or item['symbol'] != f'{target.table}:{target.index}' or item['address'] != target.value
            or item['size'] != target.size or not 0 < target.size <= 96 or unit.before['state'] != 'different'):
        return
    path = rea.path(unit.config, sha, item['symbol'])
    if path.resolve() != path or not path.is_file() or path.stat().st_size > 1 << 20:
        return
    record = rea.validate(json.loads(path.read_bytes()), sha, item)
    listing = record['normalized_result']
    if not isinstance(listing, str) or len(listing) > 2048 or not listing.isascii():
        return
    proc = re.fullmatch(r'(void|bool|int|uint|undefined[124]|char|short) '+re.escape(target.name)
                        +r'\s*\((void|int \*?param_1(?:,(?:int|undefined4) param_2)?)\) \{ (.+) \}',
                        ' '.join(listing.split()))
    if not proc or sha256(unit.original.data).hexdigest() != sha:
        return
    method = auto_slots._PROTOTYPE.fullmatch(item['prototype'])
    if not method:
        return
    owner, _, name = method[1].rpartition('::')
    marker = unit.record['bodies'][item['symbol']]
    text = _checked_text(unit, unit.source)
    decl = auto_slots.declarations(text, marker, '').splitlines()
    if not owner or decl[0] != '// Target '+method[1]:
        return
    short = re.escape(owner.split('::')[-1]+'::'+name)
    signature = re.fullmatch(rf'({_TYPE}) {short}\((?:({_TYPE}) ({_NAME}))?\)( const)?;', decl[1])
    if not signature or bool(signature[4]) != bool(method[3]) or bool(signature[2]) != bool(method[2]):
        return
    argument = signature.groups()[1:3] if signature[2] else None
    if bool(argument) != ('param_2' in proc[2]) or (signature[1] == 'void') != (proc[1] == 'void'):
        return
    if argument and not (method[2] == argument[0] or method[2].endswith('::'+argument[0])):
        return
    fields = []
    if proc[2] != 'void':
        if not unit.source.endswith('.cpp'):
            return
        header = _checked_text(unit, unit.source[:-4]+'.h')
        entry, = [r for r in auto_slots._classes(header) if r['name'] == owner]
        if entry['issues']:
            return
        fields = entry['fields']
    expression = _expression(proc[3], signature[1], argument, fields, signature[4])
    if expression:
        rule, lines = expression
        # Direct offsets are bytes only when the decompiler used an integer
        # receiver. The pointer test explicitly loads a word before indexing.
        if ('*param_1' in proc[2]) != (rule == 'pointer-test'):
            return
        body = comparison.body_bytes(('{\n    '+'\n    '.join(lines)+'\n}').encode())
        if ''.join(source.masked(unit.body().decode()).split()) != ''.join(body.decode().split()):
            return dict(observation=record['evidence_id'], rule=rule), body


def propose(unit):
    """An absent, malformed, stale or unsupported cache entry grants no trial."""
    try:
        return _propose(unit)
    except (AttributeError, LookupError, OSError, ReconError, RecursionError, TypeError, ValueError):
        return
