"""Follow successive compiler diagnostics in separate, bounded, private Linux queues."""
from collections import defaultdict
from hashlib import sha256
import re
import unicodedata

from . import (auto, auto_declaration_retry, auto_dedicated, auto_dependency_headers, auto_enum_projection,
               auto_fragments, auto_header_retry, auto_headers, auto_include_retry, auto_slots, auto_source_quality,
               auto_source_retry, build, comparison, source, type_inventory)
from .config import ReconError
from .util import digest


SUFFIXES = ('-dependencies', '-dependencies2', '-dependencies3')
PARENTS = {'': None, auto_header_retry.SUFFIX: 'header_retry', auto_include_retry.SUFFIX: 'include_retry',
           auto_declaration_retry.SUFFIX: 'declaration_retry', auto_source_retry.SUFFIX: 'source_retry'}
_ID = auto_headers._ID
_TYPE = r"\x60\s*(?:struct|class) ((?:"+_ID+r"::)*"+_ID+r")\s*'"
_ERROR = re.compile(r'(?m)^/checkout/(src/[^:\n]+):(\d+):(?:\d+:)?\s*error:([^\n]*(?:\n[ \t]+[^\n]*)*)')


def _started(folder):
    return any((folder/name).exists() or (folder/name).is_symlink()
               for name in ('baseline.json', 'current', 'run.json', 'checks'))


def active(base, plan=None):
    """Only contiguous siblings are eligible, including a just-offered draft."""
    stage = 0
    for i, suffix in enumerate(SUFFIXES, 1):
        sibling = base.with_name(base.name+suffix)
        if sibling.exists() or sibling.is_symlink():
            if sibling.resolve() != sibling or not sibling.is_dir() or i != stage+1:
                raise ReconError('unsafe or incomplete dependency retry '+base.name)
            stage = i
    if plan and 'dependency_retry' in plan:
        proposed = plan['dependency_retry']['stage']
        if type(proposed) is not int or not max(1, stage) <= proposed <= min(stage+1, len(SUFFIXES)):
            raise ReconError('invalid dependency retry stage '+base.name)
        stage = proposed
    if stage:
        for suffix in (*PARENTS, *SUFFIXES[:stage-1]):
            prior = base.with_name(base.name+suffix)
            if prior.exists() and _started(prior):
                raise ReconError('dependency retry would displace prior work '+base.name)
    return stage


def predecessor(unit, stage, parent, draft):
    """Every stage must extend its immediate failed predecessor."""
    if not 1 <= stage <= len(SUFFIXES):
        return False
    if stage == 1:
        suffix = parent.removeprefix(unit)
        if parent != unit+suffix or suffix not in PARENTS:
            return False
        field = PARENTS[suffix]
    else:
        if (parent != unit+SUFFIXES[stage-2] or draft.get('dependency_retry', {}).get('stage') != stage-1):
            return False
        field = 'dependency_retry'
    return {k for k in draft if k.endswith('_retry')} == ({field} if field else set())


def _forward(values, diagnostic, owner):
    path, line, message = diagnostic
    match = re.fullmatch('forward declaration of '+_TYPE, message)
    if not match or match[1] != owner or path not in values or not path.endswith(('.h', '.hh', '.hpp')):
        return False
    code = source.masked(values[path].decode('utf-8-sig'))
    lines = code.split('\n')
    *scope, short = owner.split('::')
    return (0 < line <= len(lines)
            and re.fullmatch(r'\s*(?:class|struct)\s+'+short+r'\s*;\s*', lines[line-1])
            and auto_enum_projection._scope(code, sum(len(s)+1 for s in lines[:line-1])) == tuple(scope))


def _diagnosed(plan, reason, values):
    """Require a retained source location and either a visible token or the paired forward declaration."""
    path, = plan['units'].values()
    raw = values[path].decode().split('\n')
    slots = next(iter(plan['description']['units'].values()))['bodies']
    lines = source.masked(values[path].decode()).split('\n')
    names = auto_declaration_retry._diagnosed(plan, reason, values[path])
    members = set()
    types = defaultdict(set)
    failed = auto_fragments.failed_methods(plan, reason)
    errors = [(m[1], int(m[2]), ' '.join(m[3].split())) for m in _ERROR.finditer(reason)]
    for i, (filename, line, message) in enumerate(errors):
        if filename != path or not 0 < line <= len(lines):
            continue
        text = lines[line-1]
        if not any(plan['fragments'][sid][0] <= line < plan['fragments'][sid][1] for sid in failed):
            # A retained helper may itself need the class of a diagnosed extern pointer.
            if re.fullmatch(r"syntax error before \x60\*\s*' token", message):
                pointer = re.fullmatch(r'(?:namespace \w+ \{ )*extern +('+_ID+r') *\* +('+_ID+r');(?: \})*', text)
                if pointer and pointer[2] in names and pointer[2] in plan.get('source_retry', {}).get('helpers', ()):
                    names.add(pointer[1])
            continue
        member = auto_declaration_retry._DIAGNOSIS.match('error: '+message)
        if member and re.search(r'(?:->|\.)\s*'+member[1]+r'\b', text):
            members.add(member[1])
        incomplete = re.fullmatch(r'invalid use of (?:undefined|incomplete) type '+_TYPE, message)
        if incomplete and i+1 < len(errors):
            owner = incomplete[1]
            short = owner.split('::')[-1]
            # GCC reports an out-of-line method's opening brace when the
            # declaring class itself is incomplete.
            opening = any(item['prototype'].split('(', 1)[0].rpartition('::')[0] == owner
                          and item['symbol'] in failed and '/* recon:'+slots[item['symbol']]+' */'
                          in raw[line-1] for item in plan['remainder'])
            if ((opening or re.search(r'\b'+short+r'\b|->|\.', text))
                    and _forward(values, errors[i+1], owner)):
                types[short].add(owner)
        aggregate = re.match(r"aggregate \x60std::("+_ID+r") \w+' has incomplete type\b", message)
        space = re.fullmatch(r"namespace \x60\s*("+_ID+r")\s*' undeclared", message)
        if (match := aggregate or space) and re.search(r'\b'+match[1]+r'\b', text):
            names.add(match[1])
    return names-members, types, names & members


def _preamble(data):
    """Skip balanced include-only branches. Never infer that a conditional include is active."""
    text = data.decode('utf-8-sig').replace('\r\n', '\n')
    if re.search(r"\\[ \t]*\n|\?\?[=/(')<!>\-]|%:", text):
        raise ValueError('unsupported include preamble')
    includes, branches = [], []
    for raw, line in zip(text.split('\n'), source.masked(text).split('\n'), strict=True):
        if not line.strip():
            continue
        if re.match(r'^\s*#\s*include\b', line):
            if not branches:
                includes.append(raw)
        elif re.fullmatch(r'\s*#\s*(?:if|ifdef|ifndef)\s+[\w !&|()=]+', line):
            branches.append(False)
        elif branches and re.fullmatch(r'\s*#\s*endif\s*', line):
            branches.pop()
        elif branches and not branches[-1] and re.fullmatch(r'\s*#\s*else\s*', line):
            branches[-1] = True
        elif not (branches and not branches[-1] and re.fullmatch(r'\s*#\s*elif [\w !&|()=]+', line)):
            break
    if branches:
        raise ValueError('incomplete include preamble')
    return '\n'.join(includes).encode()


def _providers(path, files, graph, names, types):
    """Reject ambiguous short names even if one of the corresponding headers would not convert."""
    direct = list(auto_include_retry._direct(path, files | {path: _preamble(files[path])}, graph,
                                             declarations=names, external=True))
    origins = defaultdict(set)
    for directive, provider, found in direct:
        for name in found & (names | types.keys()):
            origins[name].add(provider or directive)
    for directive, provider, found in direct:
        wanted = {name for name in found & origins.keys() if len(origins[name]) == 1}
        if provider and wanted:
            # A reference extern alone cannot stand in for the measured
            # declaration and storage proofs used by the earlier retry.
            text = source.masked(files[provider].decode())
            wanted.difference_update(var for _, _, var in auto_include_retry._PROVIDER.findall(text) if var)
        if wanted:
            yield directive, provider, wanted


def _place(plan, values, path, directive):
    """Prefer spare lines. Never move a line-sensitive definition in a compact fragment."""
    inserted = auto_declaration_retry._insert(path, values, [directive], source_only=True)
    if inserted:
        return plan, inserted[path]
    text = values[path].decode()
    if auto_dependency_headers.LOCATION.search(source.masked(text)) or not text.startswith('#include '):
        raise ValueError('no room for dependency')
    lines = text.split('\n')
    first = next((i for i, line in enumerate(lines) if not line.startswith('#include ')), len(lines))
    if first >= min(a for a, _ in plan['fragments'].values()):
        raise ValueError('invalid dependency location')
    lines.insert(first, '#include '+directive)
    spans = {sid: [a+1, b+1] for sid, (a, b) in plan['fragments'].items()}
    return dict(plan, fragments=spans), '\n'.join(lines).encode()


def _include(plan, values, directive, provider, wanted, types, files, graph, pinned, cache):
    from . import auto_discover
    path, = plan['units'].values()
    if directive in type_inventory._directives(values[path]) or provider and 'src/'+provider in values:
        return
    comparison.style('#include '+directive+'\n', header=True)
    revised, data = _place(plan, values, path, directive)
    previous = {k[4:]: v for k, v in values.items() if k != path}
    inputs = previous.keys() | (set(auto_discover.dependencies(provider, graph)) if provider else set())
    if (len(inputs) > len(previous)+128 or any(h.endswith('.cpp') for h in inputs)
            or len({unicodedata.normalize('NFC', h).casefold() for h in inputs}) != len(inputs)):
        return
    required = {name for short in wanted for name in types.get(short, ())}
    if (required and not provider) or any(len(types.get(short, ())) > 1 for short in wanted):
        return
    # Keep every previously enrolled declaration, including those from measured
    # provider queues. A new private header must still pass ordinary conversion.
    local = cache
    if provider and provider not in pinned:
        if provider not in cache:
            cache[provider] = auto_discover.header_draft(plan['profile'], provider, files[provider], graph)
        if cache[provider][2]:
            if not wanted.intersection(auto_include_retry._DEFINITION.findall(source.masked(files[provider].decode()))):
                return
            context = [*values.values(), *(files[key] for key in inputs-previous.keys()-{provider})]
            raw = auto_dependency_headers.project(files[provider], context)
            local = cache | {provider: auto_discover.header_draft(plan['profile'], provider, raw, graph)}
    result = auto_discover._values(path[4:], data.decode(), sorted(inputs), pinned | previous, local,
                                   plan['profile'], files, graph, {})
    if any(result.get(key) != value for key, value in values.items() if key != path) or result[path] != data:
        return
    if required or local is not cache:
        classes = [row['name'] for row in auto_slots._classes(result['src/'+provider].decode())]
        if (any(classes.count(owner) != 1 for owner in required)
                or not wanted.intersection(name.split('::')[-1] for name in classes)):
            return
    projected = type_inventory.graph({k[4:]: v for k, v in result.items()})
    if (provider and provider not in projected['edges'][path[4:]]
            or not provider and directive[1:-1] not in projected['external'][path[4:]]
            or set(auto_discover.dependencies(path[4:], projected)) != {k[4:] for k in result}):
        return
    if local is not cache:
        # A later addition must still check any opaque declarations in
        # this conversion and its transitive dependencies.
        cache.update(local)
    return revised, result


def _receiver(plan, values, names, reason):
    """For an undeclared call, bind a sole pointer argument to the exact original prototype."""
    path, = plan['units'].values()
    lines = source.masked(values[path].decode()).split('\n')
    for error in _ERROR.finditer(reason):
        line = int(error[2])
        message = auto_declaration_retry._DIAGNOSIS.match('error: '+' '.join(error[3].split()))
        if error[1] != path or not message or message[1] not in names or not 0 < line <= len(lines):
            continue
        calls = list(re.finditer(r'\b('+_ID+r')\s*->\s*'+message[1]+r'\s*\(', lines[line-1]))
        if len(calls) != 1 or lines[line-1][:calls[0].start()].rstrip().endswith(('.', '->', '::')):
            continue
        receiver = calls[0][1]
        for item in plan['remainder']:
            start, end = plan['fragments'][item['symbol']]
            if not start <= line < end:
                continue
            prototype = auto_slots._PROTOTYPE.fullmatch(item['prototype'])
            if not prototype or not re.fullmatch(auto_slots._TYPE+r'\*', prototype[2]):
                continue
            block = '\n'.join(lines[start-1:end-1])
            group = auto_slots._definitions(block).get((prototype[1], bool(prototype[3])), ())
            if len(group) != 1:
                continue
            params, opening, closing = group[0]
            formal = re.fullmatch(r'\s*('+auto_slots._TYPE+r')\s*\*\s*'+receiver+r'\s*', params)
            name = prototype[2][:-1]
            if (not formal or not ('::'+name).endswith('::'+formal[1])
                    or re.search(r'\b'+receiver+r'\s*(?:[;=]|[({])', block[opening:closing])):
                continue
            short = name.split('::')[-1]
            for header, data in values.items():
                if not header.endswith('.h') or short.encode() not in data:
                    continue
                text = source.masked(data.decode())
                for forward in re.finditer(r'\b(?:class|struct)\s+'+short+r'\s*;', text):
                    if auto_enum_projection._scope(text, forward.start()) == tuple(name.split('::')[:-1]):
                        yield short, name, message[1]
                        break


def _argument(plan, values, reason, path, files, graph, pinned, cache, names):
    """Legacy compilers can report an undeclared method on an incomplete parameter type."""
    for short, owner, method in sorted(set(_receiver(plan, values, names, reason))):
        types = {short: {owner}}
        for directive, provider, wanted in _providers(path, files, graph, set(), types):
            if not provider:
                continue
            try:
                revised = _include(plan, values, directive, provider, wanted, types, files, graph, pinned, cache)
                if revised:
                    classes = auto_slots._classes(revised[1]['src/'+provider].decode())
                    if any(row['name'] == owner and any(v['name'] == method for v in row['virtuals'])
                           for row in classes):
                        step = dict(directive=directive, names=[short], provider=provider,
                                    reference=graph['sha256'][provider], member=method, receiver=owner)
                        return *revised, [step]
            except (ValueError, RecursionError, ReconError):
                continue


def _proposal(plan, values, reason, path, files, graph, pinned, cache):
    names, types, members = _diagnosed(plan, reason, values)
    if not names and not types and not members:
        return
    steps = []
    for directive, provider, wanted in _providers(path, files, graph, names, types):
        try:
            proposal = _include(plan, values, directive, provider, wanted, types, files, graph, pinned, cache)
        except (ValueError, RecursionError, ReconError):
            continue
        if proposal:
            plan, values = proposal
            steps.append(dict(directive=directive, names=sorted(wanted), provider=provider,
                              reference=graph['sha256'][provider] if provider else None))
            if len(steps) == 4:
                break
    if not steps and members and (typed := _argument(plan, values, reason, path, files, graph, pinned, cache, members)):
        plan, values, steps = typed
    if steps:
        code, = plan['units'].values()
        auto_source_quality.marked(values[code])
        return plan, values, steps


def _derive(parent, sibling, stage, unit, draft, values, path, files, graph, pinned, cache):
    record = sibling/'plan.json'
    failure = parent/'blocked.json'
    for name in (parent, failure, parent/'plan.json', parent/'baseline', sibling, record, sibling/'baseline'):
        if name.resolve() != name:
            raise ReconError('linked compiler dependency '+unit)
    if not failure.is_file():
        return
    blocked = auto.read(failure)
    reason = blocked['reason']
    if (draft.get('version') != 3 or draft.get('pilot') or 'fragments' not in draft
            or set(draft['units']) != {unit} or any(k in draft for k in (
                'iterator_retry', 'boundary_retry', 'extension_retry', 'console_family', 'experiments',
                'destructor_family', 'split_source')) or not auto_dedicated._enabled(draft['profile'])
            or auto_dedicated._conditions(draft['profile']['spec']) != auto_dedicated._LINUX_SERVER
            or not auto_fragments.failed_methods(draft, reason)):
        return
    if (not predecessor(unit, stage, parent.name, draft) or sibling != parent.with_name(unit+SUFFIXES[stage-1])
            or blocked['status'] != 'blocked' or blocked['plan'] != digest(draft)
            or draft['reference'] != sha256(files[path]).hexdigest()
            or auto.read(parent/'plan.json') != draft
            or _started(parent)
            or comparison.source_inputs(parent/'baseline') != draft['files']
            or auto_declaration_retry._hashes(values) != draft['files']):
        raise ReconError('changed failed dependency inputs '+unit)
    try:
        proposal = _proposal(draft, values, reason, path, files, graph, pinned, cache)
    except (ValueError, RecursionError, ReconError):
        return
    if not proposal:
        return
    plan, inputs, steps = proposal
    revised = {k: v for k, v in plan.items() if not k.endswith('_retry')}
    receipt = dict(stage=stage, plan=digest(draft), parent=parent.name, failure=digest(blocked), additions=steps)
    revised.update(files=auto_declaration_retry._hashes(inputs), dependency_retry=receipt)
    if revised['files'] == draft['files']:
        return
    build.validate_description(revised['description'])
    revised, inputs = auto_fragments.restore(sibling, revised, inputs)
    if record.is_file():
        if auto.read(record) != revised or comparison.source_inputs(sibling/'baseline') != revised['files']:
            raise ReconError('changed dependency retry '+unit)
    elif _started(sibling) or (sibling/'blocked.json').exists() or (sibling/'blocked.json').is_symlink():
        raise ReconError('missing dependency retry plan '+unit)
    return revised, inputs


def retry(parent, unit, draft, values, path, files, graph, pinned, cache):
    """Offer one new sibling at most. Reconstruct each earlier result in order from its pinned failure."""
    history = []
    cache = cache.copy()  # An owner-specific header conversion cannot leak to unrelated files.
    for stage, suffix in enumerate(SUFFIXES, 1):
        sibling = parent.with_name(unit+suffix)
        if not ((parent/'blocked.json').exists() or sibling.exists() or sibling.is_symlink()):
            break
        result = _derive(parent, sibling, stage, unit, draft, values, path, files, graph, pinned, cache)
        if not result:
            if sibling.exists() or sibling.is_symlink():
                raise ReconError('orphaned dependency retry '+unit)
            break
        draft, values = result
        history.append(draft['dependency_retry'])
        parent = sibling
    if history:
        return draft, values, history
