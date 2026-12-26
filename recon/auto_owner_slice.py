"""Try partial files without unbound out-of-line copies of original weak members."""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import posixpath
import re

from . import auto, auto_plan, auto_slots, auto_weak_inline, headers, source, type_declarations, type_reconcile
from .config import ReconError


def _unbound(owner, missing):
    """A slotted definition or existing binding is never a removal candidate."""
    if not 0 < len(missing) <= 64 or set(missing).intersection(owner.rows):
        return False
    bindings = {'binding '+sid for sid in missing}
    return all(bindings.isdisjoint(row['facts']) for row in owner.rows.values())


def _header(path, files):
    sibling = Path(path).with_suffix('.h').name.casefold()
    header, = [name for name in files if Path(name).name.casefold() == sibling]
    return header


def applicable(owner, stamp):
    """A cache hint only. The actual proposal requires the new compiler report."""
    try:
        path = headers._path(owner.view.root, 'state/owners/blocked/'+stamp+'.json')
        if not path.is_file() or path.stat().st_size > 256*1024:
            return False
        record = auto.read(path)
        if (record['source'] != owner.path or record['status'] != 'blocked'
                or record['reason'] != 'no complete, regression-free owner'
                or not record.get('missing_weak') or not record.get('trials')):
            return False
        trial = record['trials'][0]
        missing = set(record['missing_weak']).intersection(trial['weak_differences'])
        if (trial['kind'] != 'source' or 'partial' not in trial or trial['regressions']
                or not _unbound(owner, missing)):
            return False
        # The saved task list may be truncated. Reopen only when it gives
        # enough names for a complete group of supported declarations.
        names = {t['name'] for t in trial['tasks'] if t['kind'] == 'binding' and t['state'] == 'different'
                 and t['reason'] == 'symbol binding differs' and t['evidence']['check'] == 'functions'}
        if len(names) != len(missing):
            return False
        tree = auto_plan.folder(owner.view)/'current'
        inputs = []
        for name in (owner.path, _header(owner.path, owner.state['files'])):
            file = headers._path(tree, name)
            if file.stat().st_size > 256*1024:
                return False
            data = file.read_bytes()
            if sha256(data).hexdigest() != owner.state['files'][name]:
                return False
            inputs.append(data.decode())
        return _family(*inputs, dict(enumerate(sorted(names))), set(), probe=True) is not None
    except (OSError, ValueError, TypeError, LookupError, AttributeError, RecursionError, ReconError):
        return False


def _members(report, missing):
    """Require one weak symbol and one demonstrated strong binding discrepancy per edit."""
    failed = Counter(r['name'] for r in report['checks'] if r['check'] == 'functions'
                     and r['state'] == 'different' and r.get('reason') == 'symbol binding differs')
    names = {}
    for row in report['weak_symbols']:
        symbol = row['symbol']
        sid = f"{symbol['table']}:{symbol['index']}"
        if sid in missing:
            if sid in names or row['state'] != 'different' or failed[symbol['name']] != 1:
                return
            names[sid] = symbol['name']
    if names.keys() == set(missing) and len(set(names.values())) == len(names):
        return names


def _edit(text, header, names, facts, *, preserve=False):
    """Keep declarations and every marked body. Restore checked contents inside the class."""
    ranges = {}
    code = source.masked(text)
    definitions = auto_slots._definitions(code, ranges=ranges)
    classes = type_declarations.analyze(header)['declarations']
    lines = header.splitlines(True)
    cuts, deferred, factories = [], [], []
    for sid, name in names:
        qualified = auto_weak_inline.method(name)
        if not qualified or '~' in qualified:
            return
        owner, member = qualified.rsplit('::', 1)
        const = name.startswith('_ZNK')
        # Reject overloads, aliases, constructors, preprocessor tricks and bodies sharing a slot.
        found = definitions.get((qualified, const), [])
        if len(found) != 1:
            return
        args, body, stop = found[0]
        if body not in ranges or '=' in args:
            return
        start, end, scope = ranges[body]
        if (end != stop or '::'.join(scope) != owner.rpartition('::')[0]
                or '/* recon:' in text[start:end] or '/* end:' in text[start:end]):
            return
        signature = auto_slots._DEFINITION.fullmatch(code[start:body].strip())
        if not signature or signature[1] != owner.split('::')[-1]+'::'+member:
            return
        result = ' '.join(signature[0][:signature.start(1)].split())
        decl, = [c for c in classes if c['name'] == owner]
        method, = [m for m in decl['virtuals'] if m['name'] == member]
        params = type_reconcile._params(args, qualified, set())
        if (method['pure'] or method['const'] != const or method['return_type'] != result
                or '=' in method['parameters'] or params is None
                or type_reconcile._params(method['parameters'], qualified, set()) != params):
            return
        pos = method['line']-1
        declaration = re.compile(r'\bvirtual\s+[^;{}()]+?\b'+re.escape(member)+r'\s*\(([^;{}()]*)\)'
                                 + (r'\s*const' if const else '') + r'\s*;')
        match, = declaration.finditer(source.masked(lines[pos]))
        if sid is None:
            # Cached eligibility checks never contribute an edit or a symbol identity.
            continue
        cuts.append((start, end))
        if not preserve and 'checks function '+sid not in facts and 'header_copies function '+sid not in facts:
            deferred.append(sid)
            continue
        # Byte agreement without a correct binding is insufficient for promotion,
        # but removing such a body would also lose a measured content fact.
        implementation = text[body:end]
        if re.search(r'\b(?:__LINE__|__FILE__|BF_ASSERT)\b|#', implementation):
            return
        # A factory in the first class may instantiate a class declared later
        # in this header. Keep the definition after both complete declarations.
        if re.search(r'\bnew\s', implementation):
            factory = re.fullmatch(r'\{\s*return\s+new\s+(\w+)\s*\(\s*this\s*\)\s*;\s*\}', implementation)
            if not factory or not scope or not all(re.fullmatch(r'[A-Za-z_]\w*', n) for n in scope):
                return
            product = '::'.join((*scope, factory[1]))
            if sum(c['name'] == product for c in classes) != 1:
                return
            factories.append((' '.join('namespace '+n+' {' for n in scope)+'\n'
                              'inline '+text[start:end].strip()+'\n'+' '.join('}' for _ in scope)))
            continue
        lines[pos] = (lines[pos][:match.start(1)]+args+lines[pos][match.end(1):match.end()-1]
                      +' '+implementation.replace('\n', '\n    ')+lines[pos][match.end():])
    cursor = len(text)
    for lo, hi in sorted(cuts, reverse=True):
        if hi > cursor:
            return
        text = text[:lo]+'\n'*text[lo:hi].count('\n')+text[hi:]
        cursor = lo
    header = ''.join(lines)
    if factories:
        guards = re.findall(r'(?m)^#[ \t]*(if\w*|else|elif|endif)\b', source.masked(header))
        end = re.search(r'(?m)^#endif\s*\Z', header)
        if not end or guards != ['ifndef', 'endif']:
            return
        header = header[:end.start()].rstrip()+'\n\n'+'\n\n'.join(factories)+'\n'+header[end.start():]
    return text, header, deferred


def _family(text, header, names, facts, *, preserve=False, probe=False):
    """One source destructor may explain several unbound ABI entries."""
    variants, methods = {}, []
    for sid, name in sorted(names.items()):
        destructor = re.fullmatch(r'(_ZN.+)D([012])Ev', name)
        if not destructor:
            methods.append((None if probe else sid, name))
            continue
        if not (qualified := auto_weak_inline.method(name)) or '::~' not in qualified:
            return
        variants.setdefault(destructor[1], set()).add(destructor[2])
    if not methods:
        return
    for prefix, entries in variants.items():
        # Require both deleting and complete variants and one empty definition.
        # The existing mover also rejects marked bodies and overloaded declarations.
        if not {'0', '1'} <= entries:
            return
        moved = auto_weak_inline.move(text, header, prefix+'D1Ev')
        if not moved:
            return
        text, header = moved
    return _edit(text, header, methods, facts, preserve=preserve)


def propose(owner, changes, files, report, missing, *, preserve=False):
    """Propose one group only on new files. No trial here can authorize a match."""
    try:
        if not _unbound(owner, missing) or not (names := _members(report, missing)):
            return
        header = _header(owner.path, files)
        facts = {f for row in owner.rows.values() for f in row['facts']}
        original = files[header].decode()
        result = _family(changes[owner.path].decode(), original, names, facts, preserve=preserve)
        if result is None:
            return
        source_text, header_text, deferred = result
        edits = {owner.path: source_text.encode()}
        if header_text != original:
            if header not in changes:
                return
            # Carry over an existing direct dependency of the source when moving
            # identifier reads. A new dependency cannot be introduced by a trial.
            registry = 'src/Core/Ids.h'
            if (registry in files and re.search(r'\b(?:IID|CID)_\w+', source.masked(header_text))
                    and 'Core/Ids.h' not in header_text):
                include = posixpath.relpath(registry, posixpath.dirname(owner.path))
                if '#include "'+include+'"' in changes[owner.path].decode().splitlines():
                    relative = posixpath.relpath(registry, posixpath.dirname(header))
                    header_text = re.sub(r'(?m)^#include ', '#include "'+relative+'"\n#include ',
                                         header_text, count=1)
            edits[header] = header_text.encode()
        reason = 'Recheck virtual members with original weak linkage.'
        if deferred:
            reason += ' Deferred definitions '+', '.join(deferred)+'.'
        return dict(kind='inline-family' if preserve else 'weak-members', reason=reason, changes=edits)
    except (ValueError, TypeError, LookupError, AttributeError, RecursionError, ReconError):
        return

def alternatives(owner, image, changes, files, expected, report, missing):
    """Keep linked adjustor thunks by testing all implementations as one family first."""
    from . import auto_headers, auto_id_linkage
    for preserve in ((True, False) if len(missing) >= 3 else (False,)):
        option = propose(owner, changes, files, report, missing, preserve=preserve)
        if not option:
            continue
        edits = option['changes']
        try:
            for name in edits.keys() - {owner.path}:
                auto_headers._includes(name, edits[name].decode(), files.keys(), expected)
        except ReconError:
            continue
        registry = 'src/Core/Ids.h'
        if preserve and registry in changes:
            identifiers = {word for path, data in edits.items() if path != owner.path
                           for word in re.findall(r'\b(?:IID|CID)_\w+', source.masked(data.decode()))}
            linked = auto_id_linkage.externalize(image, changes[registry], identifiers)
            if linked != changes[registry]:
                edits[registry] = linked
                option['reason'] += ' Use linked read-only identifiers.'
        yield option
