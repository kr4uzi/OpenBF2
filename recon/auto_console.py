"""Bounded reconstruction of Linux console bindings and their registration sites."""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import re

from match import ELF
from . import (auto, auto_console_inventory, auto_owners, auto_plan, build, bulk_convert, calibration,
               comparison, stream_units, type_check, type_inventory)
from .config import ReconError
from .source import masked
from .util import atomic_bytes, atomic_json, digest


MAX_CLASSES = 64
PROGRAM = auto_plan.PROGRAM
# Emit real declarations and ordinary C++ definitions that determine the
# anonymous namespace. Never synthesize an assembler name or guess a suffix.
_PORTAL = '_ZN4dice3hfe5world13portalManagerE'
_CONSTANT = '_ZN4dice3hfe5world17addConstantHelperERKSsj'
_ANCHORS = {
    _PORTAL: ('world', 'IBase* portalManager;'),
    _CONSTANT: ('world', '''void addConstantHelper(const std::string& name, unsigned int value)
{
    std::ostringstream text;
    text << value;
    io::addConstantToAllConsoles(name, text.str());
}'''),
    '_ZN4dice3hfe9gameLogicE': ('', 'class IGameLogic;\nIGameLogic* gameLogic;'),
    '_ZN4dice3hfe4gameE': ('', 'class IGame;\nIGame* game;'),
    # The reference spells this one g_hudInformationLayer and registers its address as IBase**.
    '_ZN4dice3hfe19hudInformationLayerE': ('', 'class IBase;\nIBase* hudInformationLayer;'),
    '_ZN4dice3hfe5world13objectManagerE': ('world', 'class ObjectManager;\nObjectManager* objectManager;'),
}
# The reference source which holds the registrations. Its folder is the folder of the module. An installation
# can take a module in place of the reference unit of its file record, so that unit is this source or the record
# has none.
_SOURCES = {
    _PORTAL: 'Scene/Object/WorldObjTemplPortal/ModuleWorldObjTemplPortal.cpp',
    _CONSTANT: 'Game/Objects/Game/ModuleWorldObjTemplGame.cpp',
    '_ZN4dice3hfe9gameLogicE': 'Game/GameLogic/GameLogicConsole.cpp',
    '_ZN4dice3hfe4gameE': 'Game/Main/GameConsole.cpp',
    '_ZN4dice3hfe19hudInformationLayerE': 'Game/Module.cpp',
    '_ZN4dice3hfe5world13objectManagerE': 'Scene/Object/ObjectManagerConsole.cpp',
}
# Ordinary functions of an original file which use std::ostringstream. Where a file has such a function, its
# console methods call the destructors of the string streams instead of inlining them, as the original's do, so a
# module of that file needs the function too. It follows the lifecycle methods, as in the original file. Keyed by the
# reference source of the owner: the namespace, the standard headers which the functions need, the enumerations
# they use, and per function its name in the original and its declaration without parameter names. The
# definitions come from the reference source, converted to C++98 like the reference units.
_STREAM_USERS = {
    'Game/Objects/Base/ModuleWorldObjTemplBase.cpp': ('world', ('cstdio',), ('PhysicsGripFlags',), (
        ('_ZN4dice3hfe5worldlsERSoNS1_16PhysicsGripFlagsE',
         'std::ostream& operator<<(std::ostream&, PhysicsGripFlags)'),
        ('_ZN4dice3hfe5worldrsERSiRNS1_16PhysicsGripFlagsE',
         'std::istream& operator>>(std::istream&, PhysicsGripFlags&)'))),
}
_TYPES = {'int': 'int', 'bool': 'bool', 'float': 'float', 'U32': 'unsigned int'}
_RANGE = dict(objectHasRange=7, getObjectRange=23, getObjectRangeAsString=174, checkObjectRange=7)


def _frame(owner):
    """The namespace inside dice::hfe and the definition which names the anonymous namespace.

    An owner without an anchor takes that name from its source path, so no definition may precede it.
    Its bindings lie at most one namespace below dice::hfe.
    """
    if owner['anchor'] is None:
        inner = owner['namespace'].removeprefix('dice::hfe').removeprefix('::')
        return None if '::' in inner else (inner, '')
    return _ANCHORS.get(owner['anchor'])


def _tokens(text):
    """A pattern of the tokens of a declaration: words apart, punctuation with optional blanks."""
    tokens = re.findall(r'\w+|::|\S', text, re.ASCII)
    pattern = ''
    for before, token in zip([None]+tokens, tokens):
        if before is not None:
            pattern += r'\s+' if re.match(r'\w', before) and re.match(r'\w', token) else r'\s*'
        pattern += re.escape(token)
    return pattern, tokens


def _definition(code, declaration):
    """(start, end) of the one definition of a function in masked text, or None.

    The declaration names the parameter types only. A definition may name each parameter.
    """
    head, _, rest = declaration.partition('(')
    if not rest.endswith(')') or '(' in rest[:-1] or ')' in rest[:-1]:
        return
    parameters = []
    for parameter in rest[:-1].split(','):
        pattern, tokens = _tokens(parameter)
        if not tokens:
            return
        parameters.append(pattern+(r'(?:\s+\w+)?' if re.match(r'\w', tokens[-1]) else r'(?:\s*\w+)?'))
    found = list(re.finditer(r'(?m)^'+_tokens(head)[0]+r'\s*\(\s*'+r'\s*,\s*'.join(parameters)+r'\s*\)\s*\{',
                             code, re.ASCII))
    if len(found) != 1:
        return
    end = bulk_convert.close(code, found[0].end()-1, '{', '}')
    return (found[0].start(), end+1) if end > 0 else None


def stream_users(image, owner, reference):
    """(standard headers, text) of the owner's functions which use the string streams outside the console classes.

    Only for an owner without an anchor in the namespace of the entry, whose original defines every function of
    the entry and whose reference source defines each of them and each enumeration once, without preprocessor
    lines. Otherwise ((), '').
    """
    entry = _STREAM_USERS.get(owner.get('source'))
    if not entry or owner['anchor'] is not None or _frame(owner) != (entry[0], ''):
        return (), ''
    _, headers, enums, functions = entry
    defined = {s.name for s in image.symtab if s.kind == 2 and s.size and s.section}
    if not {name for name, _ in functions} <= defined:
        return (), ''
    text = (reference or b'').decode('utf-8-sig')
    code = masked(text)
    spans = []
    for name in enums:
        found = list(re.finditer(r'\benum\s+'+re.escape(name)+r'\s*(?::\s*[\w: ]+?)?\s*\{[^{}]*\}\s*;', code,
                                 re.ASCII))
        if len(found) != 1:
            return (), ''
        spans.append(found[0].span())
    for _, declaration in functions:
        span = _definition(code, declaration)
        if not span:
            return (), ''
        spans.append(span)
    spans.sort()
    if any(b > c for (_, b), (c, _) in zip(spans, spans[1:])):
        return (), ''
    converted = bulk_convert.convert('\n\n'.join(text[a:b] for a, b in spans))
    # A module holds no preprocessor lines, neither of the reference nor of the conversion.
    if '#' in masked(converted):
        return (), ''
    return headers, '\n'.join(line.rstrip() for line in converted.split('\n'))+'\n'


def eligible(owner):
    """Classify a proposal by independent constructor fields, never count a size as a win."""
    frame = _frame(owner)
    if (not frame or not owner['deterministic'] or owner['namespace'] !=
            'dice::hfe'+('::'+frame[0] if frame[0] else '')):
        return []
    chosen = []
    for n, row in sorted(owner['classes'].items()):
        result = row['result']
        if (row['kind'] == 1 and row['min_args'] == 0 and row['max_args'] == 1
                and result in _TYPES and row['arguments'] == [result] and row['name']
                and row['size'] == (164 if result == 'bool' else 168)
                and _RANGE.items() <= row['sizes'].items() and 'getObjectDeltaAsString' not in row['hooks']
                and type(n) is int and 0 < n <= 99999 and n == row['number']):
            chosen.append(row)
    return chosen


def _base(headers):
    """Retain the reference's class declarations, field order and virtual slots."""
    parts = []
    for header, name, count in (('ConsoleObject', 'ConsoleObject', 22),
                                 ('ConsoleObjectBase', 'ConsoleObjectBaseImpl', 33)):
        raw = headers['Core/'+header+'.h'].decode('utf-8-sig')
        clean = re.sub(r'//[^\n]*|/\*.*?\*/', '', raw, flags=re.S)
        hit, = re.finditer(r'(?ms)^class '+name+r'\b[^;{}]*\{[^{}]*\};', clean)
        body = '\n'.join(line.rstrip() for line in hit[0].splitlines() if line.strip())
        if body.count('virtual ') != count or body.count('~'+name+'();') != 1:
            raise ReconError('unexpected console interface')
        body = body.replace('~'+name+'();', '~'+name+'() {}')
        if name == 'ConsoleObjectBaseImpl':
            # Return types are absent from ordinary Itanium method names.
            # The generated hooks return a result address and a range status.
            body = re.sub(r'\bvoid\s+executeObjectMethod\(', 'void* executeObjectMethod(', body)
            body = re.sub(r'\bvoid\s+checkObjectRange\(', 'bool checkObjectRange(', body)
        parts.append(body)
    return '\n\n'.join(parts)


def _property(number, ctype, methods):
    # Generate C++98 directly. No token pasting, line directives or compiler-specific syntax.
    return f'''class ConsoleClass{number} : public ConsoleObjectBaseImpl
{{
public:
{methods}    virtual std::string getReturnValueAsString() const
    {{
        if (m_hasReturnValue)
        {{
            std::ostringstream out;
            out << m_returnValue;
            return out.str();
        }}
        return std::string();
    }}
    virtual void setArgFromString(int index, const std::string& value)
    {{
        if (index == 1)
        {{
            static {ctype} arg;
            std::istringstream input(value);
            input >> arg;
            m_args[0] = reinterpret_cast<std::string*>(&arg);
        }}
    }}
    virtual bool objectHasRange() const {{ return false; }}
    virtual std::pair<const void*, const void*> getObjectRange() const
    {{
        return std::pair<const void*, const void*>(0, 0);
    }}
    virtual std::pair<std::string, std::string> getObjectRangeAsString() const
    {{
        return std::pair<std::string, std::string>(std::string(), std::string());
    }}
    virtual bool checkObjectRange(bool) {{ return false; }}
private:
    {ctype} m_returnValue;
}};
static ConsoleClass{number} consoleObject{number};
'''


def source(owner, selected, base, *, registration=None, dispatch=('', {}), lifecycle=('', ''), bound=MAX_CLASSES,
           includes=()):
    allowed = eligible(owner)
    if (not 1 <= len(selected) <= bound or len({r['number'] for r in selected}) != len(selected)
            or not all(row in allowed for row in selected)):
        raise ReconError('invalid console binding selection')
    if not all(re.fullmatch('[a-z]+', name, re.ASCII) for name in includes):
        raise ReconError('invalid standard header')
    inner, anchor = _frame(owner)
    reg = registration or {}
    preamble, methods = dispatch
    declarations, modules = lifecycle
    for cls, field in (('ConsoleObject', 'members'), ('ConsoleObjectBaseImpl', 'base_members')):
        if members := reg.get(field):
            pos = base.index('public:\n', base.index('class '+cls))+len('public:\n')
            base = base[:pos]+members+base[pos:]
    text = ('#include <string>\n#include <utility>\n#include <sstream>\n#include <iostream>\n'
            '#include <list>\n#include <vector>\n'+''.join(f'#include <{name}>\n' for name in includes)+
            'namespace dice { namespace hfe {\n'+base+'\n'+reg.get('declarations', '')+declarations)
    if owner['anchor'] == _PORTAL:
        text += 'class IBase;\n'
    if owner['anchor'] == _CONSTANT:
        text += 'namespace io { void addConstantToAllConsoles(const std::string&, const std::string&); }\n'
    if inner:
        text += 'namespace '+inner+' {\n'
    text += preamble+'\n'+anchor+'\nnamespace {\n'+reg.get('preamble', '')
    for row in selected:
        n = row['number']
        text += reg.get('before', {}).get(n, '')
        body = reg.get('constructors', {}).get(n, '')+methods.get(n, '')
        text += _property(n, _TYPES[row['result']], body+'\n' if body else '')
    text += '}\n'+modules+('}\n' if inner else '')+'} }\n'
    comparison.style(text, header=True)
    return text.encode()


def expand(config, image, owner, selected, headers, *, bound=MAX_CLASSES):
    from . import auto_console_dispatch, auto_console_module, auto_console_registration
    ref = headers[owner.get('source') or _SOURCES[owner['anchor']]]
    reg = auto_console_registration.plan(config, image, owner, selected)
    preamble, methods, gaps = auto_console_dispatch.generate(image, owner, selected, headers, ref)
    decl, modules, ordinary = auto_console_module.lifecycle(image, owner, headers, reg['list_name'])
    decl, modules, lists = auto_console_module.registry(image, owner, headers, decl, modules)
    includes, users = stream_users(image, owner, ref)
    data = source(owner, selected, _base(headers), registration=reg, dispatch=(preamble, methods),
                  lifecycle=(decl, modules+users), bound=bound, includes=includes)
    coverage = dict(constructors=len(reg['constructors']), unresolved_layouts=len(gaps),
                    active=sum('isObjectActive(' in code for code in methods.values()),
                    dispatch=sum('executeObjectMethod(' in code for code in methods.values()))
    details = dict(coverage=coverage, lifecycle=ordinary, lists=lists, initializers=reg['registration'],
                   registration_blockers={str(k): v for k, v in reg['unsupported'].items()},
                   unresolved_layouts=sorted(gaps))
    return data, details


def _measure(config, image, owner, profile, data, selected, details):
    from . import auto_console_admit
    key, name = owner['unit'], owner['file']
    if (not re.fullmatch(r'[A-Za-z0-9_]+\.cpp', name)
            or image.file_record(int(key.split(':')[1])).name != name):
        raise ReconError('invalid console file identity')
    path = 'src/'+name
    runtime = auto_owners.RUNTIME
    desc = dict(version=1, defaults={}, option_sets=dict(candidate=profile['spec']), units={
        key: dict(kind='source', name=name, source=path, option_set='candidate'),
        runtime: dict(kind='library', source='', name='crtstuff.c', option_set='candidate',
                      input=stream_units.runtime_input(config))})
    with calibration.workspace(config) as work:
        rows = auto_owners.compile_tree(config, Path(work), {path: data}, desc, profile, {key, runtime})
        judge, report, _, _ = auto_owners.compare(image, rows, key, {})
        facts = type_check.unit_facts(judge, report, None)
        observed = _score(selected, facts)
        exact = observed['matches']
        spans = [(s.value, s.size) for s in image.symtab if build.record_key(s) in exact]
        if len(spans) != len(exact) or calibration.unique_bytes(spans) != observed['exact_bytes']:
            raise ReconError('overlapping or missing console symbols')
        admission = auto_console_admit.preflight(config, image, owner, profile, data, selected, rows,
                                                judge, report, coverage=details['coverage'])
        verified = [sid for sid in details['initializers'].values() if type_check.supported(facts, sid)]
        return dict(object_sha256=rows[key]['sha256'], unit_state=report['state'], admission=admission,
                    verified_initializers=verified, report_sha256=digest(report), **observed)


def _score(selected, facts):
    matches, counts = {}, Counter()
    for row in selected:
        for hook, sid in row['hooks'].items():
            if type_check.supported(facts, sid):
                if sid in matches:
                    raise ReconError('overlapping console hook')
                matches[sid] = row['sizes'][hook]
                counts[hook] += 1
    return dict(matches=matches, by_hook=dict(counts), exact_functions=len(matches),
                exact_bytes=sum(matches.values()))


def compiler_profile(config, image):
    plan = auto.read(config.root/'state/auto-next/plan.json')
    profile = plan['profile']
    if (profile['status'] != 'candidate' or profile['program'] != PROGRAM
            or profile['program_sha256'] != sha256(image.data).hexdigest()
            or build.judge_hash() != profile['judge_sha256']
            or auto.read(config.root/'state/auto-next/baseline.json')['plan'] != digest(plan)):
        raise ReconError('changed console compiler inputs')
    return profile


def compile_batch(config, image, owner, profile, selected, offset):
    revision, headers = type_inventory.headers(config, sources=[_SOURCES[owner['anchor']], 'Core/ModuleRegistry.cpp'])
    try:
        data, details = expand(config, image, owner, selected, headers)
    except (ValueError, KeyError) as error:
        raise ReconError('incompatible reference console declarations') from error
    measured = _measure(config, image, owner, profile, data, selected, details)
    result = dict(status='measured', scope='private', unit=owner['unit'], classes=len(selected), offset=offset,
                  properties=[dict(number=row['number'], name=row['name'], result=row['result'],
                                   hooks=row['hooks']) for row in selected],
                  reference=revision, profile=digest(profile), program_sha256=profile['program_sha256'],
                  source_sha256=sha256(data).hexdigest(), **details, **measured)
    folder = build.tree_path(config.root, 'state/auto-console/'+digest(result))
    if folder.resolve() != folder:
        raise ReconError('linked console experiment')
    atomic_bytes(folder/owner['file'], data)
    atomic_json(folder/'measurement.json', result)
    return result


def run(config, unit=None, limit=None, *, offset=0):
    if type(offset) is not int or offset < 0 or offset and not limit:
        raise ReconError('invalid console binding offset')
    if limit is not None and (type(limit) is not int or not 1 <= limit <= MAX_CLASSES or not unit):
        raise ReconError('console compilation requires a unit and a bound from 1 to 64')
    image = ELF.read(config.original(PROGRAM))
    owners = auto_console_inventory.inventory(config, image)
    if unit and unit not in owners:
        raise ReconError('no bounded console inventory for this unit')
    if limit is None:
        result = dict(status='inventory', owners={k: dict(file=o['file'], classes=len(o['classes']),
                    deterministic=o['deterministic'], properties=len(eligible(o)),
                    bytes=sum(sum(v['sizes'].values()) for v in o['classes'].values()))
                for k, o in owners.items() if not unit or k == unit})
        if not unit and hasattr(config, 'root') and (config.root/'state/auto-next/baseline.json').exists():
            from . import auto_console_queue
            records, pending = auto_console_queue.scan(config, owners, compiler_profile(config, image))
            result['automatic'] = auto_console_queue.summary(records, len(records)+len(pending))
        return result
    owner = owners[unit]
    selected = eligible(owner)[offset:offset+limit]
    if not selected:
        raise ReconError('no supported console properties with a reproducible namespace')
    return compile_batch(config, image, owner, compiler_profile(config, image), selected, offset)
