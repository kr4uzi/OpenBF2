"""Bounded C++98 declaration proposals for an isolated function queue.

No request text, model-selected paths or submitted code enter a header. These are
trial inputs only. The coordinator rebuilds the full affected population and
requires fresh exact gains and preservation of all previously verified facts.
"""
from collections import defaultdict
from decimal import Decimal
from hashlib import sha256
from itertools import chain, islice
import re

from . import auto_slots, comparison, source, type_retry
from .config import ReconError


_ID = r'[a-zA-Z_][a-zA-Z_0-9]*'


def _headers(files, report):
    """Allow only dependencies with a receipt for the current header bytes."""
    headers = {}
    for path, pin in report.get('dependencies', {}).items():
        if not path.startswith('/checkout/') or not path.endswith('.h'):
            continue
        name = path.removeprefix('/checkout/')
        text = files.get(name)
        if (not re.fullmatch(r'(?:src|include)/[a-zA-Z_0-9./-]+\.h', name)
                or {'', '.', '..'}.intersection(name.split('/')) or not isinstance(text, str)
                or pin != dict(path=path, sha256=sha256(text.encode()).hexdigest())):
            return {}
        headers[name] = text
    return headers


def _span(text, row):
    """Find one simple class definition in the scope identified by the reader."""
    code = source.masked(text)
    name = row['name'].split('::')[-1]
    hits = [m for m in re.finditer(r'\b(?:struct|class)\s+'+name+r'\s*\{', code)
            if code.count('\n', 0, m.start())+1 == row['line']]
    if len(hits) != 1 or row['bases'] or row['issues']:
        return None
    depth = 1
    for brace in re.finditer('[{}]', code[hits[0].end():]):
        depth += 1 if brace[0] == '{' else -1
        if depth == 0:
            end = hits[0].end()+brace.start()
            if code[end:end+2] == '};':
                return hits[0].end(), end
            break
    return None


def _nested(owner, records, headers, request, errors, evidence):
    """Move a namespace record into its owner only with linked container evidence."""
    path, row = records[owner]
    outer = headers[path]
    span = _span(outer, row)
    if not span:
        return
    start, end = span
    scope, _, short = owner.rpartition('::')
    code = source.masked(outer)
    public = re.match(r'\s*public\s*:\s*\n(?:    struct '+_ID+r';\n)*', code[start:end])
    if not public:
        return
    for field in row['fields']:
        vector = re.fullmatch(r'std::(vector|list)<('+_ID+r')>', field['type'])
        if not vector:
            continue
        container, old = vector.groups()
        pattern = r'\bstd::'+container+r'<'+re.escape(owner)+r'::('+_ID+r')\s*[,>]'
        candidates = set(re.findall(pattern, evidence))
        if len(candidates) != 1:
            continue
        new, = candidates
        name = owner+'::'+new
        prefix = old.removesuffix(new)
        original = scope+'::'+old if scope else old
        if (not prefix or prefix == old or not short.startswith(prefix) or name in records
                or not records.get(original) or re.search(r'\b'+new+r'\b', code[start:end])):
            continue
        if not (type_retry.requested(request, name)
                or re.search(r'\b(?:struct|class)\s+'+new+r'\s*;', request)
                or re.search(r'(?<![\w:])'+re.escape(name)+r'(?![\w:])', request)
                or type_retry.missing(errors, name)):
            continue
        other, record = records[original]
        inner = headers[other]
        extent = _span(inner, record)
        if other == path or not extent or not record['fields']:
            continue
        # Keep the record body byte-for-byte. No constructors, methods,
        # nested classes or access changes are admissible in the moved type.
        members = ''.join(auto_slots._field(f) for f in record['fields'])
        opening, closing = extent
        prefix = 'struct '+old+'\n{'
        if (re.sub(r'\s+', '', members) != re.sub(r'\s+', '', source.masked(inner)[opening:closing])
                or not inner[:opening].endswith(prefix)):
            continue
        forward = '\nstruct '+old+';\n'
        member = field['type']+' '+field['name']+';'
        if (outer.count(forward) != 1 or outer.count(member) != 1
                or member not in code[start:end] or code[:start].count(forward) != 1
                or len(re.findall(r'\b'+old+r'\b', code)) != 2):
            continue
        # Preserve the old source spelling as a typedef for external callers.
        alias = re.match(r'(?:\n+typedef '+short+r'::'+_ID+r' '+_ID+r';)*', code[end+2:])
        tail = end+2+alias.end()
        insert = start+public.end()
        changed = (outer[:insert]+'    struct '+new+';\n'+outer[insert:tail]+
                   '\ntypedef '+short+'::'+new+' '+old+';'+outer[tail:])
        changed = changed.replace(forward, '\n').replace(member, member.replace('<'+old+'>', '<'+new+'>'))
        moved = inner[:opening-len(prefix)]+'struct '+short+'::'+new+'\n{'+inner[opening:]
        yield dict(kind='nested', type=name, changes={path: changed, other: moved})


def _operator(name, fields, op):
    if op == 'negate':
        return ('    '+name+' operator-() const\n    {\n        return '+name+
                '('+', '.join('-'+f for f in fields)+');\n    }\n')
    scale = op.startswith('*')
    arg = 'float scale' if scale else 'const '+name+'& rhs'
    inplace = op.endswith('=')
    head = '    '+name+('&' if inplace else '')+' operator'+op+'('+arg+')'
    parts = [f+' '+op+' '+('scale' if scale else 'rhs.'+f) for f in fields]
    if inplace:
        return head+'\n    {\n'+''.join('        '+p+';\n' for p in parts)+'        return *this;\n    }\n'
    return head+' const\n    {\n        return '+name+'('+', '.join(parts)+');\n    }\n'


def _local_type(name, owner, records):
    choices = [k for k in records if k.split('::')[-1] == name]
    if len(choices) == 1 and records[choices[0]]:
        scope = choices[0].rpartition('::')[0]
        if not scope or owner.startswith(scope+'::'):
            return choices[0]


def _scaled_temporary(owner, records, code, types, diagnostics, operations):
    """Recognize a diagnosed negated vector constructed from a float array."""
    error = r"error: no match for ['`]operator\s*-\s*' in '-("+_ID+r")\(([^()']{1,512})\)'"
    for name, arguments in re.findall(error, diagnostics):
        target = _local_type(name, owner, records)
        args = [a.strip() for a in arguments.split(',')]
        if not target or len(args) != len(records[target][1]['fields']) or not 2 <= len(args) <= 4:
            continue
        # GCC prints the qualified field and an arrow for a reference. Check
        # the declaring type, element type and every index before normalizing.
        parts = []
        for arg in args:
            field = re.fullmatch(rf'({_ID})->((?:{_ID}::)+)({_ID})\[(\d{{1,5}})\]', arg)
            if not field or len(types[field[1]]) != 1:
                break
            record = _local_type(types[field[1]][0], owner, records)
            if not record or record+'::' != field[2]:
                break
            members = [f for f in records[record][1]['fields'] if f['name'] == field[3]]
            extent = len(members) == 1 and re.fullmatch(r'float\[([1-9]\d{0,4})\]', members[0]['type'])
            if not extent or int(field[4]) >= int(extent[1]):
                break
            parts.append(re.escape(field[1]+'.'+field[3]+'['+field[4]+']'))
        if len(parts) != len(args):
            continue
        statement = (r'[;{}]\s*('+_ID+r')\s*=\s*-\s*'+name+r'\s*\(\s*'+r'\s*,\s*'.join(parts)+
                     r'\s*\)\s*\*\s*('+_ID+r')\s*;')
        for left, scale in re.findall(statement, code):
            if types[left] == [name] and types[scale] == ['float']:
                operations[name].update(('negate', '*'))


def _arithmetic(owner, records, headers, errors, failed_body):
    """Bind both operands of a diagnosed expression to simple local declarations."""
    if not failed_body or len(failed_body) > 65536:
        return
    try:
        code = source.masked(comparison.body_bytes(failed_body.encode()).decode())
    except ReconError:
        return
    if re.search(r'\b(?:struct|class|typedef|using)\b', code):
        return
    types = defaultdict(list)
    declaration = r'(?:^|[;{}])\s*(?:const\s+)?('+_ID+r')(?:\s*&\s*|\s+)('+_ID+r')\s*(?=[;=(])'
    for typ, var in re.findall(declaration, code):
        if typ not in ('return', 'throw', 'delete'):
            types[var].append(typ)
    operations = defaultdict(set)
    error = (r"error: no match for ['`]operator\s*([+*-]=?)\s*' in '("+_ID+r")\s*\1\s*("+_ID+r")'")
    diagnostics = ' '.join(errors['diagnostics'].split())
    for op, left, right in re.findall(error, diagnostics):
        if (len(types[left]) != 1 or types[right] != (['float'] if op.startswith('*') else types[left])
                or not re.search(r'\b'+left+r'\s*'+re.escape(op)+r'\s*'+right+r'\b', code)):
            continue
        operations[types[left][0]].add(op)
    # A float literal's spelling in the diagnostic may use scientific notation.
    number = r'[+-]?\d{1,12}\.\d{1,12}(?:[eE][+-]?\d{1,3})?'
    literal = r"error: no match for ['`]operator\s*\*=\s*' in '("+_ID+r")\s*\*=\s*("+number+r")'"
    for left, value in re.findall(literal, diagnostics):
        source_values = re.findall(r'[;{}]\s*'+left+r'\s*\*=\s*('+number+r')[fF]\s*;', code)
        if len(types[left]) == 1 and any(Decimal(v) == Decimal(value) for v in source_values):
            operations[types[left][0]].add('*=')
    _scaled_temporary(owner, records, code, types, diagnostics, operations)
    for name, ops in operations.items():
        target = _local_type(name, owner, records)
        if not target:
            continue
        path, row = records[target]
        text = headers[path]
        span = _span(text, row)
        if not span or row['virtuals']:
            continue
        fields = [f['name'] for f in row['fields']]
        if (fields not in [list('xy'), list('xyz'), list('xyzw')]
                or any(f['type'] != 'float' or f['access'] != 'public' for f in row['fields'])):
            continue
        region = source.masked(text)[slice(*span)]
        spellings = {'-' if op == 'negate' else op for op in ops}
        if (re.search(r'\b(?:private|protected)\s*:', region)
                or any(re.search(r'\boperator\s*'+re.escape(op)+r'\s*\(', source.masked(text)) for op in spellings)):
            continue
        if any(not op.endswith('=') for op in ops):
            params = r'\s*,\s*'.join([r'float\s+'+_ID]*len(fields))
            if not re.search(r'\b'+name+r'\s*\(\s*'+params+r'\s*\)', region):
                continue
        methods = ''.join(_operator(name, fields, op) for op in sorted(ops))
        changed = text[:span[1]]+'\n'+methods+text[span[1]:]
        yield dict(kind='arithmetic', type=target, changes={path: changed})


def proposals(files, item, report, *, request='', diagnostics=(), evidence=(), failed_body=''):
    """Produce at most two speculative changes. Callers must gate every trial.

    Evidence is the original indexed callee prototypes, diagnostics and failed_body
    are from the same attempted compilation. Include the failed body only when
    evaluating an arithmetic proposal. Never publish any of these edits directly.
    """
    match = auto_slots._PROTOTYPE.fullmatch(item['prototype'])
    if not match or report.get('state') == 'exact':
        return []
    owner = match[1].rpartition('::')[0]
    headers = _headers(files, report)
    records = auto_slots._records(headers.items())
    if not records.get(owner):
        return []
    errors = dict(state='compile_failed', diagnostics='\n'.join(d[:4096] for d in islice(diagnostics, 3)))
    names = '\n'.join(v[:2048] for v in islice(evidence, 128))
    result = []
    for proposal in chain(_nested(owner, records, headers, request[:4096], errors, names),
                          _arithmetic(owner, records, headers, errors, failed_body)):
        try:
            for text in proposal['changes'].values():
                comparison.style(text, header=True)
        except ReconError:
            continue
        result.append(proposal)
        if len(result) >= 2:
            break
    return result
