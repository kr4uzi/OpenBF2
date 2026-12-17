"""Retry a failed discovery build with a pinned map iterator spelling."""
from hashlib import sha256
import re

from . import auto, auto_slots, comparison, source
from .config import ReconError
from .util import digest


SUFFIX = '-cxx98'
_LOOP = re.compile(r'\bfor\s*\(\s*(auto)\s+(\w+)\s*=\s*(m_\w+)\.begin\(\)\s*;'
                   r'\s*\2\s*!=\s*\3\.end\(\)\s*;\s*\+\+\2\s*\)')
_TYPE = r'[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*'


def adapt(text, header, plan, reason):
    """Replace one diagnosed token in an indexed const method, using its own class."""
    code = source.masked(text)
    loop = _LOOP.search(code)
    if not loop or len(re.findall(r'\bauto\b', code)) != 1:
        return
    line = code.count('\n', 0, loop.start(1))+1
    path, = plan['units'].values()
    if (f'/checkout/{path}:{line}: error:' not in reason
            or "forbids declaration of `"+loop[2]+"' with no type" not in reason):
        return
    field = loop[3]
    methods = [(name, lo, hi) for (name, const), entries in auto_slots._definitions(code).items()
               if const for args, lo, hi in entries if not args.strip() and lo < loop.start() < hi]
    if len(methods) != 1:
        return
    name, lo, hi = methods[0]
    if (sum(i['prototype'] == name+'() const' for i in plan['remainder']) != 1
            or len(re.findall(r'\b'+field+r'\b', code[lo:hi])) != 2):
        return
    classes = [c for c in auto_slots._classes(header) if c['name'] == name.rpartition('::')[0]]
    if len(classes) != 1 or classes[0]['issues']:
        return
    types = [f['type'] for f in classes[0]['fields'] if f['name'] == field]
    if len(types) != 1 or not re.fullmatch(rf'std::map<std::string, *{_TYPE}\*, *{_TYPE}>', types[0]):
        return
    # Require an independent, explicitly typed iterator over this same member.
    if not re.search(re.escape(types[0])+r'::iterator\s+\w+\s*=\s*'+field+r'\.begin\(\)', code):
        return
    return text[:loop.start(1)]+types[0]+'::const_iterator'+text[loop.end(1):]


def _derive(root, unit):
    if not (root/'blocked.json').is_file():
        return
    blocked = auto.read(root/'blocked.json')
    reason = blocked.get('reason', '')
    if (not reason.startswith('queue build failed '+unit+' compiler exit 1\n')
            or 'forbids declaration of' not in reason):
        return
    plan = auto.read(root/'plan.json')
    tree = root/'baseline'
    if (blocked.get('status') != 'blocked' or blocked.get('plan') != digest(plan)
            or plan['version'] != 3 or set(plan['units']) != {unit} or plan['pilot']
            or plan.get('experiments') or plan.get('iterator_retry')
            or any((root/name).exists() for name in ('current', 'baseline.json', 'run.json'))
            or comparison.source_inputs(tree) != plan['files']):
        raise ReconError('changed failed compiler inputs '+unit)
    path = plan['units'][unit]
    header = path.removesuffix('.cpp')+'.h'
    if not path.endswith('.cpp') or path not in plan['files'] or header not in plan['files']:
        return
    text = adapt((tree/path).read_text(), (tree/header).read_text(), plan, reason)
    if text:
        data = text.encode()
        return dict(plan, files=plan['files'] | {path: sha256(data).hexdigest()},
                    iterator_retry=dict(plan=blocked['plan'], failure=digest(blocked))), data


def retry(root, unit):
    """Never replace a measured enrollment or silently abandon its derived sibling."""
    sibling = root.with_name(root.name+SUFFIX)
    if not ((root/'blocked.json').exists() or sibling.exists() or sibling.is_symlink()):
        return
    try:
        for path in (root/'blocked.json', root/'plan.json', root/'baseline', sibling, sibling/'plan.json'):
            if path.resolve() != path:
                raise ReconError('linked compiler retry input '+unit)
        result = _derive(root, unit)
        if sibling.exists():
            if not result or not sibling.is_dir():
                raise ReconError('orphaned compiler retry '+unit)
            record = sibling/'plan.json'
            if record.exists():
                if auto.read(record) != result[0]:
                    raise ReconError('changed compiler retry '+unit)
            elif any((sibling/name).exists() for name in ('baseline.json', 'run.json', 'blocked.json')):
                raise ReconError('missing compiler retry plan '+unit)
        return result
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        raise ReconError('malformed compiler retry inputs '+unit) from None


# Two independently identified TriggerManager files use different containers.
# Never infer an iterator type from the basename alone.
_TRIGGER_PINS = {
    'Game/Objects/Game/TriggerManager.cpp': {
        'Game/Objects/Game/TriggerManager.cpp': 'a2c8575d2a7b0a36f0696a4c7bb09de2e15250a48f93c08740cd617c8200e414',
        'Game/Objects/Game/TriggerManager.h': '51cf5d20633f72c09f25d2834a9e3682746c12f525947f8ba4d551ed360e9ca0'},
    'Animation/BoneAnimation/TriggerManager.cpp': {
        'Animation/BoneAnimation/TriggerManager.cpp': '2e0996c0d13bd03f6d3926e0c887288ae399d6b0aaa1ed2c2265d16a56ffacf5',
        'Animation/BoneAnimation/TriggerManager.h': '3de84f37ae76da3b9f28f8cf59c42148dc802eaecbf206d417b8b78c143c9303',
        'Animation/BoneAnimation/Trigger.h': '475cc0c33b58b350bb72a62ff9fd5b119346848b8ca2644e70a31f579b200c17'},
}
_BEGIN = re.compile(r'\bfor \((auto) (\w+) = ((?:trigger->)?\w+)\.begin\(\); \2 != \3\.end\(\); \+\+\2\)')


def trigger_iterators(path, files):
    pins = _TRIGGER_PINS.get(path)
    if not pins or any(sha256(files.get(name, b'')).hexdigest() != pin for name, pin in pins.items()):
        return files[path]
    text = files[path].decode('utf-8-sig')
    code = source.masked(text)
    const = [(lo,hi) for (_, cv), group in auto_slots._definitions(text).items() if cv for _,lo,hi in group]
    if path.startswith('Animation/'):
        types = {'trigger->m_children': 'std::vector<Trigger*>',
                 'm_triggers': 'std::map<std::string, Trigger*, hfe::NoCaseStringCompare>'}
    else:
        types = {'m_triggers': 'std::list<Trigger*>', 'm_activeTriggers': 'std::set<Trigger*>'}
        for name in ('invalid', 'removed', 'inactive', 'activated', 'deactivated'):
            declaration, = re.findall(r'\b(std::list<[^;\n]+>) '+name+';', code)
            types[name] = declaration
    for match in reversed(list(_BEGIN.finditer(code))):
        mutable = not any(lo < match.start() < hi for lo,hi in const)
        spelling = types[match[3]]+('::iterator' if mutable else '::const_iterator')
        text = text[:match.start(1)]+spelling+text[match.end(1):]
    return text.encode()
