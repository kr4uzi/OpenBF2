"""Small C++98 expression families. Only a recipient's own tokens can be substituted."""
from collections import Counter
from dataclasses import dataclass
from hashlib import sha256
import re

from . import auto_class_examples, auto_sibling_replay, auto_source_quality, build, comparison, source
from .util import atomic_json, digest, dumps


@dataclass(frozen=True)
class Rewrite:
    family: str
    before: str
    after: str
    body: bytes

    @property
    def rule(self):
        return '/'.join((self.family, self.before, self.after))


_ID = r'[A-Za-z_]\w*'
_ACCESS = _ID+r'(?:\[\d+\]|(?:->|\.)'+_ID+r')*'
_CHECK = re.compile(r'\bif\s*\(\s*(!?)('+_ACCESS+r')\s*(?:(==|!=)\s*(0|1|true|false))?\s*\)', re.ASCII)
_BOOLEAN = re.compile(r'\breturn\s+('+_ACCESS+r')\s*(!=|==)\s*0\s*;', re.ASCII)
_TERMINAL = re.compile(r'\bif\s*\(\s*('+_ACCESS+r')\s*\)\s*return\s+('+_ACCESS+
                       r'|-?\d+)\s*;\s*return\s+('+_ACCESS+r'|-?\d+)\s*;', re.ASCII)
_CHOICE = re.compile(r'\breturn\s+('+_ACCESS+r')\s*\?\s*('+_ACCESS+r'|-?\d+)\s*:\s*('+
                     _ACCESS+r'|-?\d+)\s*;', re.ASCII)
_SUM = re.compile(r'(?<=[(=])\s*('+_ID+r')\[(\d+)\]\s*\+\s*\1\[(\d+)\](?=\s*(?:[);]|[<>]=?))', re.ASCII)
_STEP = re.compile(r'\bfor\s*\([^;{}]*;[^;{}]*;\s*(\+\+('+_ID+r')|('+_ID+r')\+\+)\s*\)', re.ASCII)
_CAST = re.compile(r'(?<=[=( ])(?:static_cast<((?:unsigned )?(?:short|int|char))>\(('+_ID+
                   r')\)|\(((?:unsigned )?(?:short|int|char))\)\s*('+_ID+r'))(?=\s*[,;)])', re.ASCII)
_UNSAFE = re.compile(r'\b(?:BF_ASSERT\w*|Debug|volatile|__\w+|asm|alloca|reinterpret_cast|goto)\b|#')


def _sites(text):
    """Recognize complete sites in code only. Never copy a donor's field, type or literal."""
    code = source.masked(text)
    for m in _BOOLEAN.finditer(code):
        subject, op = m.groups()
        expr = subject+' '+op+' 0'
        forms = {'comparison': m[0],
                 'selection': 'return '+subject+(' ? true : false;' if op == '!=' else ' ? false : true;'),
                 'negation': 'return '+('!!' if op == '!=' else '!')+subject+';'}
        if not re.search(r'\bresult\b', code) and code[:m.start()].strip() == '{':
            forms['local'] = 'const bool result = '+expr+'; return result;'
        yield m.span(), 'boolean', 'comparison', forms
    for m in _CHECK.finditer(code):
        neg, value, op, rhs = m.groups()
        if neg and op or value in ('true', 'false', 'this'):
            continue
        if not op or rhs == '0':
            negative = bool(neg) or op == '=='
            forms = {'truth': 'if ('+('!' if negative else '')+value+')',
                     'zero': 'if ('+value+(' == 0)' if negative else ' != 0)')}
            yield m.span(), 'predicate', 'zero' if op else 'truth', forms
        else:
            expr = value+' '+op+' '+rhs
            forms = {'literal': m[0], 'reversed': 'if ('+rhs+' '+op+' '+value+')'}
            if code[:m.start()].strip() == '{' and not re.search(r'\bcondition\b', code):
                forms['local'] = 'const bool condition = '+expr+'; if (condition)'
            yield m.span(), 'predicate', 'literal', forms
    for name, pattern in (('selection', _CHOICE), ('guard', _TERMINAL)):
        for m in pattern.finditer(code):
            if code[m.end():].strip() != '}' or code[:m.start()].strip() != '{':
                continue
            value, yes, no = m.groups()
            yield m.span(), 'return', name, {
                'selection': f'return {value} ? {yes} : {no};',
                'guard': f'if ({value}) return {yes}; return {no};'}
    for m in _SUM.finditer(code):
        value, a, b = m.groups()
        if a != b:
            order = 'ascending' if int(a) < int(b) else 'descending'
            other = 'descending' if order == 'ascending' else 'ascending'
            yield m.span(), 'indexed-sum', order, {order: m[0], other: f'{value}[{b}] + {value}[{a}]'}
    for m in _STEP.finditer(code):
        name = m[2] or m[3]
        yield m.span(1), 'iteration', 'prefix' if m[2] else 'postfix', {
            'prefix': '++'+name, 'postfix': name+'++'}
    for m in _CAST.finditer(code):
        kind, operand = m[1] or m[3], m[2] or m[4]
        yield m.span(), 'scalar-cast', 'static' if m[1] else 'ordinary', {
            'static': f'static_cast<{kind}>({operand})', 'ordinary': f'({kind}){operand}'}


def safe_body(body):
    if not body or len(body) > 4096:
        return
    text = comparison.body_bytes(body).decode()
    if not (_UNSAFE.search(text) or auto_source_quality.reason(text)):
        return text


_ITERATOR = re.compile(
    r'\bfor[ \t]*\([ \t]*(?P<type>std::vector<'+_ID+r'\*?>::(?:const_)?iterator)[ \t]+'
    r'(?P<it>'+_ID+r')[ \t]*=[ \t]*(?P<range>'+_ACCESS+r')\.begin\(\)\s*;\s*'
    r'(?P=it)\s*!=\s*(?P=range)\.end\(\)\s*;\s*\+\+(?P=it)\s*\)', re.ASCII)


def _iterators(text):
    """Split vector iterator declarations together at the end of their own blocks.

    Each loop must be a complete statement and the last use of its name.
    Keep the assignment immediately before the loop condition, including
    for an inner iterator whose range depends on an outer one.
    """
    code = source.masked(text)
    edits = []
    for m in _ITERATOR.finditer(code):
        prefix, tail = code[:m.start()].rstrip(), code[m.end():].lstrip()
        name = m['it']
        if (not prefix.endswith(('{', '}', ';')) or prefix.count('(') != prefix.count(')')
                or re.search(r'\b'+name+r'\b', prefix, re.ASCII)
                or re.search(r'\b'+name+r'\b', m['range'], re.ASCII)
                or text[m.start():m.end()] != m[0]):
            return
        if tail.startswith('{'):
            level = 0
            for i, char in enumerate(tail):
                level += (char == '{') - (char == '}')
                if not level:
                    tail = tail[i+1:]
                    break
            else:
                return
        else:
            body, sep, tail = tail.partition(';')
            if not sep or '{' in body or '}' in body:
                return
        if not tail.lstrip().startswith('}') or re.search(r'\b'+name+r'\b', tail, re.ASCII):
            return
        replacement = m['type']+' '+name+'; '+text[m.start():m.start('type')]
        edits.append((m.start(), m.start('it'), replacement))
    if not edits or len(edits) != len(re.findall(r'\bfor\s*\(', code)):
        return
    for start, end, value in reversed(edits):
        text = text[:start]+value+text[end:]
    candidate = comparison.body_bytes(text.encode())
    if not auto_source_quality.reason(candidate.decode()):
        return Rewrite('vector-iterator', 'initializer', 'assignment', candidate)


def variants(body):
    """One local change per comparison. Never move a comment or shift a following line."""
    text = safe_body(body)
    if not text:
        return
    seen = set()
    if split := _iterators(text):
        seen.add(split.body)
        yield split
    for (lo, hi), family, before, forms in _sites(text):
        old = text[lo:hi]
        if source.masked(old) != old:
            continue
        for after, new in forms.items():
            if before == after:
                continue
            replacement = new+'\n'*old.count('\n')
            candidate = comparison.body_bytes((text[:lo]+replacement+text[hi:]).encode())
            if (candidate == body or candidate in seen or candidate.count(b'\n') != body.count(b'\n')
                    or auto_source_quality.reason(candidate.decode())):
                continue
            seen.add(candidate)
            yield Rewrite(family, before, after, candidate)
            if len(seen) == 12:
                return


def _accessor(item, data, body):
    """Use only the grammar of a complete, typed boolean getter or setter."""
    prototype = item['prototype']
    match = re.fullmatch(r'(.+)::\w+\((bool)?\)( const)?', prototype, re.ASCII)
    if not match:
        return
    signature = dict(parameters=match[2] or '')
    shape = auto_sibling_replay._shape(body, signature)
    if not shape or not safe_body(body):
        return
    slot = 'slot_'+item['symbol'].replace(':', '_')
    name, template = shape
    result = auto_sibling_replay._result(data, slot, shape)
    if isinstance(name, tuple):
        if result != 'void' or match[3]:
            return
        family = 'set-bool'
    else:
        if result != 'bool' or '.' in template or '*' in template or '(' in template:
            return
        family = 'read-bool' if match[3] else 'read-mutable-bool'
    return family, template, name, match[1]


def transfer(library, item, data, body):
    """Prefer a unique measured pattern on another class. Rebind the field and argument."""
    key = _accessor(item, data, body)
    if not key:
        return
    family, before, name, owner = key
    forms = {entry['accessor']['template'] for entry in library.examples
             if entry['owner'] != item['unit'] and entry.get('accessor', {}).get('family') == family
             and entry['accessor']['class'] != owner}
    if len(forms) != 1 or before in forms:
        return
    after, = forms
    rendered = auto_sibling_replay._render(name, after)
    # Keep the recipient's indentation and line budget intact.
    inside = re.sub(rb'\S[^;]*;', lambda m: rendered[1:-1].strip(), body[1:-1], count=1)
    padding = b'\n'*(body.count(b'\n')-inside.count(b'\n'))
    return Rewrite(family, before, after, comparison.body_bytes(b'{'+inside+padding+b'}'))


def _evidence(q, item, row, data):
    """Count verified idioms and directed changes separately. Stored data contains no source."""
    sid, owner = item['symbol'], item['unit']
    path = q.plan['units'][owner]
    if (row.get('state') != 'exact' or row.get('judge_state') != 'exact' or not row.get('object_sha256')
            or row.get('facts', []).count('checks function '+sid) != 1
            or row['facts'].count('binding '+sid) != 1
            or row.get('source_sha256') != q.state['files'][path]
            or row['dependencies'].get('/checkout/'+path, {}).get('sha256') != row['source_sha256']):
        return
    body = auto_class_examples._reference(data, sid)
    text = safe_body(body)
    if not text:
        return
    forms = {family+'/'+form for _, family, form, _ in _sites(text)}
    rules = set()
    if q.plan.get('files', {}).get(path) != row['source_sha256']:
        old = build.tree_path(q.root/'baseline', path).read_bytes()
        if sha256(old).hexdigest() != q.plan['files'][path]:
            return
        original = auto_class_examples._reference(old, sid)
        if original and original != body:
            rules.update(v.rule for v in variants(original) if v.body == body)
    for trial in q.state.get('type_trials', {}).values():
        if (trial.get('kind') == 'expression' and trial.get('status') == 'accepted'
                and trial.get('symbol') == sid and trial.get('candidate') == sha256(body).hexdigest()):
            rules.add(trial['type'])
    accessor = _accessor(item, data, body)
    if forms or rules or accessor:
        record = dict(symbol=sid, owner=owner, object=row['object_sha256'], source=row['source_sha256'],
                      forms=sorted(forms), changes=sorted(rules))
        if accessor:
            family, template, _, cls = accessor
            record['accessor'] = dict(family=family, template=template, **{'class': cls})
        return record


class Library:
    """Rank the fixed grammar by matches in independent files, with no transfer of evidence."""

    def __init__(self, examples):
        self.examples = examples
        self.totals, self.owners = Counter(), Counter()
        for row in examples:
            for rule in row['forms']+row['changes']:
                self.totals[rule] += 1
                self.owners[row['owner'], rule] += 1

    def rank(self, owner, rewrite):
        def count(rule):
            return self.totals[rule] - self.owners[owner, rule]
        learned = count(rewrite.rule)
        if rewrite.family in ('set-bool', 'read-bool', 'read-mutable-bool', 'vector-iterator'):
            learned += 1
        return learned, count(rewrite.family+'/'+rewrite.after)


def learn(queues, sources):
    """Derive the private index again from checked receipts, including newly verified matches."""
    examples = []
    for q in queues:
        for item in q.plan['pilot']+q.plan['remainder']:
            data = sources.get((q.root, item['unit']))
            if not data:
                continue
            try:
                entry = _evidence(q, item, q.rows[item['symbol']], data)
            except auto_class_examples._ERRORS:
                continue
            if entry:
                examples.append(entry)
    return Library(sorted(examples, key=lambda x: (x['owner'], x['symbol'])))


def persist(q, library):
    folder = getattr(q.view, 'queue_root', q.view.root/'state')
    path = build.tree_path(folder, 'auto-transformations.json')
    content = dict(version=1, profile=digest(q.plan['profile']), examples=library.examples)
    if not path.exists() or path.read_bytes() != dumps(content).encode():
        atomic_json(path, content)
