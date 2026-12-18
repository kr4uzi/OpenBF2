"""Rebuild compiler-blocked method fragments with missing pinned includes."""
from collections import defaultdict
from hashlib import sha256
import posixpath
import re
import unicodedata

from . import auto, auto_dedicated, auto_fragments, comparison, remote, source
from .config import ReconError
from .util import digest


SUFFIX = '-includes'
_STANDARD = {'sstream': {'ostringstream', 'istringstream', 'stringstream'}, 'string': {'string', 'wstring'},
             'iostream': {'cout', 'cerr', 'cin', 'clog'}, 'ostream': {'ostream', 'endl'},
             'istream': {'istream'}, 'vector': {'vector'}, 'map': {'map', 'multimap'}, 'list': {'list'}}
_DEFINITION = re.compile(r'\b(?:struct|class|enum)\s+([A-Za-z_]\w*)\s*(?:\{|:(?!:))')


def _direct(path, files, graph):
    """Only unconditional, literal directives from the original preamble, in order."""
    text = files[path].decode('utf-8-sig')
    lines = text.splitlines()
    for i, line in enumerate(source.masked(text).splitlines()):
        if not line.strip():
            continue
        if not re.match(r'^\s*#\s*include\b', line):
            break
        match = re.fullmatch(r'\s*#\s*include\s*(?:"([\w./-]+)"|<(\w+)>)\s*(?://.*)?', lines[i])
        if not match or lines[i].rstrip().endswith('\\'):
            break
        name, standard = match.groups()
        if standard:
            if standard in _STANDARD and standard in graph['external'][path]:
                yield '<'+standard+'>', None, _STANDARD[standard]
            continue
        if name.startswith('/') or not name.endswith(('.h', '.hpp', '.hh')):
            continue
        targets = {posixpath.normpath(name), posixpath.normpath(posixpath.join(posixpath.dirname(path), name))}
        found = files.keys() & targets
        if len(found) != 1:
            continue
        header, = found
        if header in graph['edges'][path] and remote.safe_name(header):
            yield '"'+name+'"', header, set(_DEFINITION.findall(source.masked(files[header].decode())))


def _recover(path, code, values, files, graph, pinned, cache, profile, reason):
    from . import auto_discover
    text = values[code].decode()
    uses = set(re.findall(r'\b[A-Za-z_]\w*\b', source.masked(text)))
    diagnosed = set(re.findall(r'\b[A-Za-z_]\w*\b', reason)) if reason is not None else None
    direct = list(_direct(path, files, graph))
    owners = defaultdict(set)
    for directive, header, names in direct:
        for name in names & uses:
            owners[name].add(header or directive)
    wanted = {name for name, paths in owners.items() if len(paths) == 1}
    if not wanted or (diagnosed is not None and not wanted & diagnosed):
        return
    added, result = [], values
    first, body = text.split('\n', 1)
    for directive, header, names in direct:
        if not names & wanted or directive in added or (header and 'src/'+header in result):
            continue
        if len(added) == 8:
            break
        try:
            # Enum projections synthesize headers outside the reference graph.
            # Recompute them from the original closure on every proposal.
            inputs = {k[4:] for k in result if k != code and k[4:] in files}
            if header:
                inputs.update(auto_discover.dependencies(header, graph))
            if (len(inputs) > len(values)+128 or any(h.endswith('.cpp') for h in inputs)
                    or len({unicodedata.normalize('NFC', h).casefold() for h in inputs}) != len(inputs)):
                continue
            prefix = first+'\n'+''.join('#include '+item+'\n' for item in [*added, directive])
            comparison.style(prefix, header=True)
            proposal = auto_discover._values(code[4:], prefix+body, sorted(inputs), pinned, cache,
                                             profile, files, graph, {})
            if any(proposal.get(k) != v for k, v in values.items() if k != code):
                continue
        except (ValueError, RecursionError, ReconError):
            continue
        added.append(directive)
        result = proposal
    if added:
        return added, result


def retry(base, unit, plan, values, path, files, graph, pinned, cache):
    """Re-derive every retry from the unchanged, failed enrollment and pinned blobs."""
    failure = base/'blocked.json'
    sibling = base.with_name(unit+SUFFIX)
    if not failure.is_file():
        return
    for item in (failure, base/'plan.json', base/'baseline', sibling, sibling/'plan.json'):
        if item.resolve() != item:
            raise ReconError('linked include retry '+unit)
    blocked = auto.read(failure)
    reason = blocked['reason']
    if (not auto_dedicated._enabled(plan['profile']) or 'fragments' not in plan
            or not auto_fragments.failed_methods(plan, reason)
            or not re.search(r'undefined type|incomplete type|undeclared|not declared|not a member|'
                             r'forward declaration|invalid use of incomplete', ' '.join(reason.split()))):
        return
    if (plan['version'] != 3 or plan.get('pilot') or plan.get('experiments') or plan.get('destructor_family')
            or set(plan['units']) != {unit} or blocked['status'] != 'blocked' or blocked['plan'] != digest(plan)
            or plan['reference'] != sha256(files[path]).hexdigest() or auto.read(base/'plan.json') != plan
            or any((base/name).exists() for name in ('baseline.json', 'current', 'run.json'))
            or comparison.source_inputs(base/'baseline') != plan['files']
            or {k: sha256(v).hexdigest() for k, v in values.items()} != plan['files']):
        raise ReconError('changed failed include inputs '+unit)
    try:
        result = _recover(path, plan['units'][unit], values, files, graph, pinned, cache, plan['profile'], reason)
    except UnicodeError:
        return
    if not result:
        return
    added, inputs = result
    draft = dict(plan, files={k: sha256(v).hexdigest() for k, v in inputs.items()},
                 fragments={k: [n+len(added) for n in span] for k, span in plan['fragments'].items()},
                 include_retry=dict(plan=digest(plan), failure=digest(blocked), added=added))
    draft, inputs = auto_fragments.restore(sibling, draft, inputs)
    record = sibling/'plan.json'
    if (record.exists() and auto.read(record) != draft or not record.exists()
            and any((sibling/name).exists() for name in ('baseline.json', 'run.json', 'blocked.json'))):
        raise ReconError('changed include retry enrollment '+unit)
    return draft, inputs
