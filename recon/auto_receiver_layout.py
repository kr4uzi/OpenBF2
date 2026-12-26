"""Reconstruct complete console receiver candidates from shared IA-32 layout evidence."""
from hashlib import sha256
from pathlib import Path
import re
from types import SimpleNamespace

from match import ELF

from . import auto_console as console, auto_console_dispatch as dispatch, build, calibration, type_probe
from .config import ReconError
from .source import masked


_ACCESS = 'GameTemplateConsoleAccess'
_FIELD = re.compile(r'm_returnValue = reinterpret_cast<(\w+Template)\*>'
                    r'\((getActiveTemplate\(CID_\1\))\)->(\w+);', re.ASCII)


def _definition(image, name, binding):
    symbol, = image.functions.get(name, ())
    if (symbol.binding != binding or symbol.kind != 2 or symbol.visibility
            or not 0 < symbol.section < len(image.sections)
            or not 0 < symbol.size <= 8192
            or image.section(symbol.section).flags & 6 != 6):
        raise ValueError('unsupported receiver symbol')
    section = image.section(symbol.section)
    return symbol.value, image.bytes(symbol.section, symbol.value-section.address, symbol.size)


def _factory(image, name, base):
    """The factory passes the allocation result to C1. C1 calls the named primary base C2."""
    prefix = dispatch._WORLD
    label = str(len(name))+name
    fn = prefix+'12ClassFactoryINS1_'+label+'EE6createEjPNS0_5IBaseE'
    address, raw = _definition(image, fn, 2)
    start, body = _definition(image, prefix+label+'C1Ev', 1)
    parent, _ = _definition(image, prefix+str(len(base))+base+'C2Ev', 1)
    op = bytes.fromhex
    # The null outer test can use any of the four observed scratch registers.
    if (len(raw) != 89 or raw[:10] != op('5589e583ec18895df88b')
            or raw[10:17] not in [op(s+'0c8975fc85'+test) for s, test in (
                ('45', 'c0'), ('4d', 'c9'), ('55', 'd2'), ('5d', 'db'))]
            or raw[17:35] != op('740d31c08b5df88b75fc89ec5dc390c70424')
            or raw[39] != 0xe8 or image.plt.get(dispatch._target(address, raw, 39)) != '_Znwj'
            or raw[44:50] != op('89042489c3e8') or dispatch._target(address, raw, 49) != start):
        raise ValueError('unverified factory allocation')
    # Both prologues load this from the first incoming argument into ebx.
    for prefix in ('5589e55383ec24', '5589e5565383ec20', '5589e583ec08895dfc',
                   '5589e583ec18895dfc', '5589e583ec28895dfc'):
        prologue = op(prefix+'8b5d08891c24e8')
        if (body.startswith(prologue) and len(body) >= len(prologue)+4
                and dispatch._target(start, body, len(prologue)-1) == parent):
            size = int.from_bytes(raw[35:39], 'little')
            if 0 < size <= 16384 and size % 4 == 0:
                return size
    raise ValueError('unverified receiver base or size')


def _bridge(reference, name, query, row, field):
    """Corroborate field ownership through the actual accessor pair and its registration."""
    cls = _ACCESS
    start, = re.finditer(r'\bstruct\s+'+cls+r'\s*\{', reference)
    spans = dispatch._members(reference, start.end())
    if not spans:
        raise ValueError('unsupported receiver access class')
    methods = '\n'.join(reference[a:c] for (a, b), (c, _) in zip(spans, spans[1:])
                        if reference[b:c].count('{') == 1)
    lookup = re.escape(query)
    receiver, = re.findall(r'\bstatic\s+'+name+r'\s*\*\s*(\w+)\(\)\s*\{\s*return\s+static_cast<'
                           +name+r'\*>\(\s*'+lookup+r'\s*\);\s*\}', methods, re.ASCII)
    t = row['result']
    if t not in ('float', 'int', 'bool'):
        raise ValueError('unsupported receiver scalar')
    member = receiver+r'\(\)->'+field
    get, = re.findall(r'\bstatic\s+'+t+r'\s+(\w+)\(\)\s*\{\s*return\s+'+member+r';\s*\}', methods, re.ASCII)
    (put, _), = re.findall(r'\bstatic\s+void\s+(\w+)\('+t+r'\s+(\w+)\)\s*\{\s*'+member+r'\s*=\s*\2;\s*\}',
                           methods, re.ASCII)
    macro = (r'\bBF2_CONSOLE_PROPERTY_FN\(\s*'+re.escape(row['name'])+r',\s*'+t+r',\s*(?:'
             +lookup+'|'+cls+'::'+receiver+r'\(\))\s*!=\s*0,\s*'+cls+'::'+get+r'\(\),\s*'
             +cls+'::'+put+r',\s*\w+\s*\)')
    if len(re.findall(macro, reference, re.ASCII)) != 1:
        raise ValueError('missing or conflicting receiver registration')
    return receiver, get, put


def layouts(image, owner, headers, rows):
    """Join all methods, even those split across separate console measurements."""
    source = headers[console._SOURCES[owner['anchor']]]
    reference = masked(source.decode('utf-8-sig'))
    _, methods, gaps = dispatch.generate(image, owner, rows, headers, source)
    targets = {}
    for row in rows:
        number = row['number']
        match = _FIELD.search(methods.get(number, ''))
        if number in gaps and match:
            name, query, field = match.groups()
            targets.setdefault(name, []).append((row, query, field))
    declarations = dispatch._layouts(headers, targets)
    for name in sorted(targets):
        try:
            path, = [p for p in headers if p.startswith('Game/Objects/') and Path(p).name == name+'.h']
            header = masked(headers[path].decode('utf-8-sig'))
            base, = re.findall(r'\bclass\s+'+name+r'\s*:\s*public\s+(\w+)\s*\{', header, re.ASCII)
            if 'friend struct '+_ACCESS+';' not in header:
                continue
            size = _factory(image, name, base)
            fields, _ = declarations[name]
            chosen = []
            for row, query, field in targets[name]:
                (offset, t), = [(k, v[0]) for k, v in fields.items() if v and v[1] == field and not v[2]]
                if (offset < 4 or t != row['result'] or offset+(1 if t == 'bool' else 4) > size
                        or t != 'bool' and offset % 4):
                    raise ValueError('invalid receiver field')
                receiver, get, put = _bridge(reference, name, query, row, field)
                chosen.append(dict(row=row, query=query, field=field, offset=offset, receiver=receiver,
                                   get=get, put=put))
            if (len(chosen) < 2 or len({i['field'] for i in chosen}) != len(chosen)
                    or len({i['receiver'] for i in chosen}) != 1
                    or len({i[n] for i in chosen for n in ('get', 'put')}) != 2*len(chosen)):
                continue
            yield dict(name=name, base=base, path=path, size=size, bindings=chosen)
        except (ValueError, KeyError):
            continue


def probe(config, profile, files, layout):
    """Measure all fields together using the exact candidate header closure."""
    name, path = layout['name'], layout['path']
    owner = 'dice::hfe::world::'+name
    text = files['src/'+path].decode('utf-8-sig')
    if not re.search(r'\bclass\s+'+name+r'\s*:\s*public\s+'+layout['base']+r'\s*\{', masked(text)):
        raise ValueError('changed receiver inheritance')
    offsets = {i['field']: i['offset'] for i in layout['bindings']}
    fields = [dict(name=f) for f in offsets]
    header, unit, used, missing = type_probe._source(path, text, owner, dict(name=owner, fields=fields))
    temporary = 'src/ReconProbeLayout.cpp'
    if missing or temporary in files:
        raise ValueError('unsupported receiver fields')
    copies = files | {'src/'+path: header.encode(), temporary: unit.encode()}
    spec = profile['spec']
    with calibration.workspace(config) as tmp:
        root, work = Path(tmp)/'tree', Path(tmp)/'output'
        work.mkdir()
        for p, data in copies.items():
            dest = build.tree_path(root, p)
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(data)
        includes = [arg for n in spec['includes'] for arg in ('-I', '/checkout/'+n)]
        command = [spec['compiler'], *spec['options'], *includes, '-MD', '-MF', 'unit.d', '-MT',
                   'unit.o', '-c', '/checkout/'+temporary, '-o', 'unit.o']
        result = build.compile_step(SimpleNamespace(root=root, kit_config=config), spec['kit'], command, work)
        if result.returncode:
            if result.returncode != 1:
                raise ReconError('receiver layout compiler unavailable')
            raise ValueError('receiver layout compilation failed')
        deps = build.dependency_hashes(root, build.dependencies((work/'unit.d').read_text()))
        project = {r['path'].removeprefix('/checkout/'): r['sha256'] for r in deps.values() if r != 'kit'}
        if (not {temporary, 'src/'+path} <= project.keys() or not project.keys() <= copies.keys()
                or any(sha256(copies[k]).hexdigest() != h for k, h in project.items())):
            raise ReconError('unexpected receiver layout dependencies')
        obj = ELF.read(work/'unit.o')
        if type_probe._read(obj, owner, used) != (layout['size'], offsets):
            raise ValueError('compiled receiver layout disagrees with linked accesses')
        return dict(size=layout['size'], offsets=offsets, object_sha256=sha256(obj.data).hexdigest())


def expand(config, image, owner, headers, layout, selected, files):
    """Replace one projection with real header declarations and the validated access bridge."""
    from . import auto_console_registration as registration, auto_console_module as module
    name = layout['name']
    reg = registration.plan(config, image, owner, selected)
    reference = headers[console._SOURCES[owner['anchor']]]
    preamble, methods, gaps = dispatch.generate(image, owner, selected, headers, reference)
    if gaps != {i['row']['number'] for i in layout['bindings']}:
        raise ValueError('inconsistent receiver projections')
    preamble, count = re.subn(r'(?ms)^class '+name+r'\n\{\npublic:\n    // unresolved layout:.*?^\};\n',
                              '', preamble)
    if count != 1 or 'unresolved layout' in preamble:
        raise ValueError('unresolved receiver declarations')
    first = layout['bindings'][0]
    lookup = first['receiver']
    lines = ['struct '+_ACCESS, '{', f'    static {name}* {lookup}()',
             '    {', f"        return static_cast<{name}*>({first['query']});", '    }']
    for binding in layout['bindings']:
        row = binding['row']
        t, n = row['result'], row['number']
        field = lookup+'()->'+binding['field']
        get, put = binding['get'], binding['put']
        lines.extend([f'    static {t} {get}() {{ return {field}; }}',
                      f'    static void {put}({t} value) {{ {field} = value; }}'])
        methods[n] = (dispatch._active(binding['query']+' != 0')
                      +dispatch._execute(t, _ACCESS+'::'+put+'(argument)', _ACCESS+'::'+get+'()'))
    preamble += '\n'.join(lines+['};', ''])
    declarations, modules, lifecycle = module.lifecycle(image, owner, headers, reg['list_name'])
    if 'src/Core/ClassManager.h' in files:
        # The complete include closure already supplies IClassServer.
        prefix, _, _ = declarations.partition('class IModule :')
        if not prefix.startswith('struct ClassRegInfo;') or 'class IClassServer\n' not in prefix:
            raise ValueError('ambiguous class registry')
        declarations = declarations[len(prefix):]
    data = console.source(owner, selected, console._base(headers), registration=reg,
                          dispatch=(preamble, methods), lifecycle=(declarations, modules))
    data = ('#include "'+layout['path']+'"\n').encode()+data
    coverage = dict(constructors=len(reg['constructors']), unresolved_layouts=0,
                    active=sum('isObjectActive(' in s for s in methods.values()),
                    dispatch=sum('executeObjectMethod(' in s for s in methods.values()))
    return data, dict(coverage=coverage, lifecycle=lifecycle, initializers=reg['registration'],
                      registration_blockers=sorted(reg['unsupported']), unresolved_layouts=[])
