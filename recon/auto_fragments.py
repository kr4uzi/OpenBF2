"""Try ordinary definitions from rejected files under their actual sibling header."""
from copy import copy, deepcopy
from hashlib import sha256
from pathlib import Path
import re

from match import Unusable
from match.ownership import Ownership
from . import auto, auto_plan, auto_slots, build, calibration, comparison, source
from .config import ReconError
from .util import atomic_bytes, atomic_json, digest


def _context(text):
    """Keep original coordinates. Never splice across a preprocessor branch."""
    code = source.masked(text)
    blocked = []
    start = depth = 0
    for directive in re.finditer(r'^[ \t]*#\s*(\w+)[^\n]*', code, re.M):
        op = directive[1]
        if op in ('if', 'ifdef', 'ifndef'):
            if not depth:
                start = directive.start()
            depth += 1
        elif op == 'endif':
            depth -= 1
            if depth < 0:
                raise ValueError('unbalanced conditional')
            if not depth:
                blocked.append((start, directive.end()))
        elif op in ('else', 'elif') and not depth:
            raise ValueError('orphan conditional')
        elif op not in ('include', 'else', 'elif', 'define', 'undef', 'pragma', 'error'):
            raise ValueError('unknown preprocessor context')
        if op not in ('if', 'ifdef', 'ifndef', 'elif', 'else', 'endif'):
            blocked.append(directive.span())
    if depth:
        raise ValueError('unfinished conditional')
    # Do not let an inactive arm open or close an enclosing scope.
    for lo, hi in blocked:
        for arm in re.split(r'(?m)^[ \t]*#[^\n]*', code[lo:hi]):
            balance = 0
            for brace in re.finditer(r'[{}]', arm):
                balance += 1 if brace[0] == '{' else -1
                if balance < 0:
                    raise ValueError('conditional scope')
            if balance:
                raise ValueError('conditional scope')
    plain = re.sub(r'^[ \t]*#[^\n]*',lambda m: ' '*len(m[0]),code,flags=re.M)
    return plain, blocked


def extract(path, raw, selected, *, failed_lines=(), preserve_lines=False):
    """Extract complete out-of-line methods only. Re-resolve every signature after isolation."""
    if not re.fullmatch(r'[\w+./-]+\.cpp',path,re.ASCII):
        raise ValueError('unsupported source path')
    text = raw.decode('utf-8-sig').replace('\r\n','\n')
    if re.search(r'/\* (?:recon|end):|\\[ \t]*\n|\?\?[=/\x27()!<>-]',text):
        raise ValueError('unsupported source token')
    clean, blocked = _context(text)
    ranges = {}
    auto_slots._definitions(clean, ranges=ranges)
    # Resolve overloads in the entire translation unit before discarding anything.
    marked, _, _ = auto_slots.map_slots(clean, selected)
    candidates = {}
    pos = shift = 0
    for tag in re.finditer(r'/\* (recon|end):slot_(\d+)_(\d+) \*/',marked):
        if tag[1] == 'recon':
            pos = tag.start() - shift
            candidates[pos] = tag[2]+':'+tag[3]
        shift += len(tag[0])+1
    chunks = ['#include "'+Path(path).stem+'.h"\n']
    spans = {}
    line = 2
    for pos, sid in candidates.items():
        if pos not in ranges:
            continue
        lo, hi, scopes = ranges[pos]
        if any(lo < b and a < hi for a,b in blocked):
            continue
        if failed_lines:
            # Use coordinates from the whole source, including the signature.
            first = text.count('\n', 0, lo)+1
            last = first+text.count('\n', lo, hi)
            if any(first <= n <= last for n in failed_lines):
                continue
        body = text[lo:hi]
        code = source.masked(body)
        if re.search(r'\b(?:auto|decltype|constexpr|noexcept|override|final|static_assert|thread_local)\b',code):
            continue
        for hit in reversed(list(re.finditer(r'\bnullptr\b',code))):
            body = body[:hit.start()]+'0'+body[hit.end():]
        try:
            comparison.style(body)
        except ReconError:
            continue
        block = ''.join('namespace '+n+' {\n' for n in scopes)+body+'\n'+'}\n'*len(scopes)
        if preserve_lines:
            # Leave every retained definition on its original line, including assertions.
            first = text.count('\n', 0, lo)+1
            if first < line:
                continue
            chunks.append('\n'*(first-line))
            line = first
            block = ''.join('namespace '+n+' { ' for n in scopes)+body+' }'*len(scopes)+'\n'
        spans[sid] = [line,line+block.count('\n')]
        line = spans[sid][1]
        chunks.append(block)
    if not spans:
        raise ValueError('no isolated methods')
    text = ''.join(chunks)
    comparison.style(text,header=True)
    marked, slots, rejected = auto_slots.map_slots(text,selected)
    if slots.keys() != spans.keys():
        raise ValueError('changed isolated method identity')
    return marked, slots, rejected, spans


def place_includes(path, original, candidate, count):
    """Use only spare preamble lines. Never displace a projected assertion."""
    lines = candidate[path].split(b'\n')
    start = count + 1
    if len(lines) < start + count or any(lines[start:start+count]):
        return original
    return candidate | {path: b'\n'.join(lines[:start] + lines[start+count:])}


RECEIPT = 'method-selection.json'


def owned_run(ownership, unit, symbols):
    """Keep a contiguous run on the proper side of each gap in file attribution.

    This is a forecast for an incomplete input. Only the unit matcher sees
    the strong definitions actually emitted by the compiler.
    """
    key = tuple(map(int, unit.split(':')))
    ids = {tuple(map(int, sid.split(':'))):sid for sid in symbols}
    chosen = {sid for ident,sid in ids.items() if ownership.certain.get(ident) == key}
    for gap in ownership.gaps:
        if gap['id']['kind'] != 2 or list(key) not in gap['units']:
            continue
        side = ownership.side(gap,key)
        entries = gap['entries']
        runs = []
        for i,entry in enumerate(entries):
            sid = ids.get((entry['table'],entry['index']))
            if not sid:
                continue
            if not runs or runs[-1][-1][0]+1 != i:
                runs.append([])
            runs[-1].append((i,sid))
        valid = [run for run in runs if ownership.valid(side,[i for i,_ in run],len(entries))]
        chosen.update(sid for _,sid in max(valid,key=len,default=[]))
    return chosen


def reduce_methods(plan, values, rejected):
    """Select only whole original blocks, never code or addresses from a receipt."""
    spans = plan['fragments']
    if not rejected or not rejected < spans.keys():
        raise ReconError('invalid isolated method selection')
    draft = deepcopy(plan)
    unit, = draft['units']
    path = draft['units'][unit]
    lines = values[path].decode().split('\n')
    for sid in rejected:
        start, end = spans[sid]
        lines[start-1:end-1] = [''] * (end-start)
        draft['excluded'][sid] = 'unavailable in isolated method build'
        del draft['description']['units'][unit]['bodies'][sid]
        del draft['fragments'][sid]
    data = '\n'.join(lines).encode()
    draft['remainder'] = [i for i in draft['remainder'] if i['symbol'] not in rejected]
    draft['files'][path] = sha256(data).hexdigest()
    build.validate_description(draft['description'])
    return draft, values | {path:data}


def restore(root, plan, values):
    path = root/RECEIPT
    if path.resolve() != path:
        raise ReconError('linked method selection')
    if not path.exists():
        return plan, values
    record = auto.read(path)
    if (not isinstance(record, dict) or record.get('draft') != digest(plan)
            or not isinstance(record.get('omit'), list)
            or not all(isinstance(k,str) for k in record['omit'])):
        raise ReconError('stale isolated method selection')
    candidate, inputs = reduce_methods(plan, values, set(record['omit']))
    if record != dict(draft=digest(plan), omit=sorted(set(record['omit'])), selected=digest(candidate)):
        raise ReconError('changed isolated method selection')
    return candidate, inputs


def failed_lines(plan, message):
    """Use front-end errors in this source only, never link errors, warnings or headers."""
    unit, = plan['units']
    if not message.startswith('queue build failed '+unit+' compiler exit 1\n'):
        return set()
    pattern = r'(?m)^/checkout/'+re.escape(plan['units'][unit])+r':(\d+):(?:\d+:)?\s*error:'
    return {int(m[1]) for m in re.finditer(pattern,message)}


def failed_methods(plan, message):
    errors = failed_lines(plan, message)
    return {sid for sid,(a,b) in plan['fragments'].items() if any(a<=i<b for i in errors)}


def select(config, plan, values, image, root):
    """Probe a new partial file before freezing it. Preserve every already frozen owner."""
    if ('fragments' not in plan or (root/RECEIPT).exists() or (root/'plan.json').exists()
            or (root/'baseline').exists()):
        return
    config = copy(config)
    config.selecting_methods = True
    trial, inputs = plan, values
    rejected = set()
    ownership = Ownership(image)
    unit, = plan['units']
    for _ in range(5):
        with calibration.workspace(config) as folder:
            tree = Path(folder)/'tree'
            for name,data in inputs.items():
                atomic_bytes(build.tree_path(tree,name),data)
            try:
                auto_plan.measure(config,trial,image,tree,trial['remainder'],assisted=True)
            except comparison.CompileError as error:
                bad = failed_methods(trial,str(error))
                if not bad:
                    return
                keep = owned_run(ownership,unit,trial['fragments'].keys()-bad)
                if not keep:
                    return
                rejected = plan['fragments'].keys()-keep
                trial, inputs = reduce_methods(plan, values, rejected)
                continue
            except Unusable:
                return
        if rejected:
            atomic_json(root/RECEIPT,dict(draft=digest(plan),omit=sorted(rejected),selected=digest(trial)))
            plan.update(trial)
            values.update(inputs)
        return
