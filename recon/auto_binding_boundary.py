"""Offer a missing console owner only across a fully reconstructed ordinary boundary."""
from collections import Counter
from contextlib import closing
from hashlib import sha256
from pathlib import Path
import posixpath
import re

from match.layout import derive
from match.ownership import Ownership

from . import (auto_binding_enum, auto_binding_inputs, auto_binding_module, auto_binding_subset, auto_binding_virtual,
               auto_console as console, auto_console_enroll, auto_console_inventory, auto_console_module,
               auto_console_registration, auto_enum_projection, auto_enum_streams, auto_gaps, auto_headers,
               auto_source_quality, auto_storage, build, comparison, disasm, source, type_inventory, type_signatures)
from .config import ReconError


def _registry(image, headers, space, module):
    """Require the exact factory names, class IDs, literals and an empty singleton list."""
    registry = 'Core/ModuleRegistry.cpp'
    text = auto_enum_streams._text(headers, registry)
    scope = tuple(space.split('::'))
    masked = source.masked(text)
    site, = re.finditer(r'\bvoid\s+'+module+r'::getClassList\s*\(', masked)
    if len(scope) != 2 or auto_enum_projection._scope(masked, site.start()) != scope:
        raise ValueError('different registry scope')
    text = re.sub(r'"[^"\n]*"|\s+', lambda m: m[0] if m[0].startswith('"') else '', text)
    includes = [posixpath.normpath(posixpath.join(posixpath.dirname(registry), p[1:-1]))
                for p in type_inventory._directives(headers[registry]) if re.fullmatch(r'"[^"]+"', p)]
    body, = re.findall(r'void'+module+r'::getClassList\(std::vector<ClassRegInfo>&out\)\{([^#]{1,16384}?)\}'
                       r'void'+module+r'::getSingletonList\(std::vector<SingletonRegInfo>&\)\{\}', text)
    entries = re.findall(r'out\.push_back\(ClassRegInfo\{CID_(\w+),"([\w.]+)",&\1::create\}\);', body, re.ASCII)
    if (not 1 <= len(entries) <= 32 or len(dict(entries)) != len(entries)
            or body != ''.join('out.push_back(ClassRegInfo{CID_'+n+',"'+v+'",&'+n+'::create});' for n, v in entries)):
        raise ValueError('unsupported registration sequence')
    prefix = '_ZN'+auto_binding_module._scope(space)
    module_prefix = prefix+auto_binding_module._scope(module)
    names = dict(
        classes=module_prefix+'12getClassListERSt6vectorINS0_12ClassRegInfoESaIS3_EE',
        singletons=module_prefix+'16getSingletonListERSt6vectorINS0_16SingletonRegInfoESaIS3_EE')
    factories = dict(entries)
    for name in factories:
        names[name] = prefix+auto_binding_module._scope(name)+'6createEjPNS0_5IBaseE'
        names['CID_'+name] = prefix+auto_binding_module._scope('CID_'+name)+'E'
    wanted = {v: k for k, v in names.items()}
    if len(wanted) != 2+2*len(entries):
        raise ValueError('ambiguous factory names')
    symbols, raw = {}, {}
    for symbol in image.symtab:
        if symbol.name not in wanted:
            continue
        key = wanted[symbol.name]
        constant = key.startswith('CID_')
        if (key in symbols or symbol.visibility or not 0 < symbol.section < len(image.sections)
                or symbol.kind != (1 if constant else 2) or not symbol.size
                or symbol.binding != (2 if key in factories else 1)):
            raise ValueError('ambiguous registration symbol')
        section = image.section(symbol.section)
        if (section.kind != 1 or section.flags & 7 != (2 if constant else 6)
                or constant and symbol.size != 4):
            raise ValueError('unsupported registration section')
        symbols[key] = symbol
        raw[key] = image.bytes(symbol.section, symbol.value-section.address, symbol.size)
    if names.keys() != symbols.keys() or raw['singletons'] != bytes.fromhex('5589e55dc3'):
        raise ValueError('unverified module lists')
    ids = source.masked(headers['Core/Ids.h'].decode('utf-8-sig'))
    code, declarations, records = raw['classes'], [], []
    for name, label in entries:
        cid = 'CID_'+name
        marker, = re.finditer(r'\bconst\s+unsigned\s+int\s+'+cid+r'\s*=\s*(\d+)u?\s*;', ids)
        if (auto_enum_projection._scope(ids, marker.start()) != scope
                or marker[1] != str(int.from_bytes(raw[cid], 'little'))):
            raise ValueError('different ID in factory list')
        cls, = [source.masked(headers[path].decode('utf-8-sig')) for path in includes
                if Path(path).name == name+'.h']
        block, = re.finditer(r'\bclass\s+'+name+r'\b[^;{}]*\{(.*?)^\};', cls, re.M | re.S)
        prototype, = re.finditer(r'\bstatic\s+IBase\*\s+create\(unsigned int \w+, IBase\* \w+\);', block[1])
        access = re.findall(r'\b(public|protected|private)\s*:', block[1][:prototype.start()])
        if (auto_enum_projection._scope(cls, block.start()) != scope
                or not access or access[-1] != 'public'):
            raise ValueError('unverified factory declaration')
        load = b'\xa1'+symbols[cid].value.to_bytes(4, 'little')
        store = rb'\xc7\x45.'+re.escape(symbols[name].value.to_bytes(4, 'little'))
        site, = re.finditer(rb'\xb8(.{4}).{0,31}?'+re.escape(load)+rb'.{0,31}?'+store, code, re.S)
        if auto_console_inventory._literal(image, int.from_bytes(site[1], 'little')) != label:
            raise ValueError('different registration label')
        code = code[site.end():]
        declarations.append('extern const unsigned int '+cid+';\nclass '+name+
                            '\n{\npublic:\n    static IBase* create(unsigned int, IBase*);\n};')
        records.append(f'    out.push_back(ClassRegInfo({cid}, "{label}", &{name}::create));')
    lists = ('void '+module+'::getSingletonList(std::vector<SingletonRegInfo>&) {}\n\n'
             'void '+module+'::getClassList(std::vector<ClassRegInfo>& out)\n{\n'+'\n'.join(records)+'\n}\n')
    return '\n'.join(declarations)+'\n', lists, [build.record_key(symbols[n]) for n in ('singletons', 'classes')]


def _enums(available, enums):
    """Keep an existing opaque enum and its consumers on a single shared declaration."""
    additions, local = {}, []
    for qualified, declaration in enums.items():
        name = qualified[-1]
        sites = []
        for path, data in available.items():
            if name.encode() not in data:
                continue
            code = source.masked(data.decode())
            for site in re.finditer(r'\benum\s+'+name+r'\b', code):
                if auto_enum_projection._scope(code, site.start()) == qualified[:-1]:
                    sites.append((path, site.start()))
        if sites:
            (path, start), = sites
            old = available[path].decode()
            empty = 'enum '+name+' {};'
            if path in additions:
                raise ValueError('multiple shared enum edits')
            if old.startswith(empty, start):
                additions[path] = (old[:start]+declaration+old[start+len(empty):]).encode()
            elif old.startswith(declaration, start):
                additions[path] = available[path]
            else:
                raise ValueError('conflicting shared enum declaration')
        else:
            for space in reversed(qualified[2:-1]):
                declaration = 'namespace '+space+' {\n'+declaration+'\n}'
            local.append(declaration)
    return additions, '\n'.join(local)+'\n'


def _closure(available, roots, changes):
    from . import auto_discover
    graph = type_inventory.graph(available)
    dependencies = sorted({p for path in roots for p in auto_discover.dependencies(path, graph)})
    files = {'src/'+p: changes.get(p, available[p]) for p in dependencies}
    live = {'src/'+p for p in available}
    for path in dependencies:
        key = 'src/'+path
        auto_headers._prepare(key, files[key], live, files, dedicated=True, reuse=True)
    return files


def _strings(image, calls, table):
    """Require successive std::string constructors with distinct read-only names."""
    names = []
    for address, fields, _ in calls:
        pointer = fields.get(('arg', 0))
        if not isinstance(pointer, int) or not table.value <= pointer < table.value+table.size:
            continue
        label = auto_console_inventory._literal(image, fields.get(('arg', 4)))
        if (image.plt.get(address) != auto_console_registration._STRING
                or pointer != table.value+4*len(names) or not label or label in names
                or not re.fullmatch('[A-Z][a-z]{2,13}', label)):
            raise ValueError('unsupported local string table')
        names.append(label)
    if len(names)*4 != table.size or len(names) != 27:
        raise ValueError('incomplete local string table')
    return names


def _families(config, image, units):
    """Keep the original initializer listing from the same layout as the binding inventory."""
    if image.kind != 2:
        raise ReconError('console inventory requires an executable')
    db = disasm.open_index(config, console.PROGRAM, expected_sha=sha256(image.data).hexdigest())
    if db is None:
        raise ReconError('missing registration listing')
    with closing(db):
        layout = derive(image)[0]
        families = auto_console_inventory._collect(image, db, layout, units=units)
        for key, family in families.items():
            init, = [r for r in layout if r['name'] == auto_console_inventory._INIT and r['binding'] == 'local'
                     and r['unit_basis'] == 'record' and f"{r['unit_table']}:{r['unit_index']}" == key]
            family['initializer'] = init, auto_console_inventory._instructions(db, image, init)
    return families


def _storage(image, owner, headers, reg):
    """Recover the real global pointer and name array preceding the registered list."""
    scope = tuple(map(int, owner['unit'].split(':')))
    anonymous = owner['namespace']+'::'+owner['anonymous']
    label = '_ZN'+auto_binding_module._scope(anonymous+'::'+reg['list_name'])+'E'
    anchor, = [s for s in image.symtab if s.name == owner['anchor']]
    head, = [s for s in image.symtab if s.name == label and s.scope == scope]
    prefix = sorted((s for s in image.symtab if s.kind == 1 and s.section == anchor.section
                     and anchor.value <= s.value <= head.value), key=lambda s: s.value)
    first, other, stream, table, last = prefix
    section = image.section(anchor.section)
    if (first != anchor or last != head or head.section != anchor.section
            or section.name != '.bss' or section.kind != 8 or section.flags & 7 != 3
            or anchor.binding != 1 or anchor.size != 4 or head.size != 4
            or anchor.value < section.address or head.value+head.size > section.address+section.size
            or other.binding != 1 or other.size != 4 or other.value != anchor.value+4
            or stream.name != '_ZSt8__ioinit' or stream.size != 1 or stream.value != other.value+4
            or table.name != auto_storage.SQUADS or table.size != 108 or table.value < stream.value+stream.size
            or table.value+table.size != head.value
            or any(s.binding or s.scope != scope for s in (stream, table, head))):
        raise ValueError('unverified list storage order')
    parts, suffix = type_signatures._names(other.name[3:])
    if not other.name.startswith('_ZN') or suffix != 'E' or '::'.join(parts[:-1]) != owner['namespace']:
        raise ValueError('ambiguous global pointer')
    ref = source.masked(headers[console._SOURCES[owner['anchor']]].decode('utf-8-sig'))
    pointer, = re.finditer(r'\bextern IBase\* '+parts[-1]+r';', ref)
    if auto_enum_projection._scope(ref, pointer.start()) != tuple(parts[:-1]):
        raise ValueError('undeclared global pointer')
    init, listing = owner['initializer']
    if reg['registration'].get(init['name']) != f"{init['symbol_table']}:{init['symbol_index']}":
        raise ValueError('different console initializer')
    names = _strings(image, auto_console_registration._calls(listing, init['address']), table)
    return ('IBase* '+parts[-1]+';\nstatic const std::string defaultSquadNames[] = {\n    "'
            +'", "'.join(names)+'"\n};\n')


def expand(config, image, owner, headers, target, module, available):
    """Every selected method and additional ordinary definition needs independent support."""
    path = console._SOURCES[owner['anchor']]
    chosen, bodies, interface = auto_binding_virtual.generate(
        image, owner, headers, console.eligible(owner), available)
    reg = auto_console_registration.plan(config, image, owner, chosen)
    decl, modules, lifecycle = auto_console_module.lifecycle(image, owner, headers, reg['list_name'])
    if list(lifecycle.values()) != [owner['namespace']+'::'+module+'::close()']:
        raise ValueError('unexpected module lifecycle')
    factories, lists, registry = _registry(image, headers, owner['namespace'], module)
    enums, operators, symbols = auto_binding_enum.generate(image, owner, headers, path, target[:-4]+'.h')
    changes, local = _enums(available, enums)
    registry_header = 'Core/ClassManager.h'
    if auto_console_module._declarations(headers | {registry_header: available[registry_header]})[0] != decl:
        raise ValueError('different shared class server interface')
    roots = [interface, registry_header, *sorted(changes)]
    files = _closure(available, roots, changes)
    base, marker, rest = decl.partition('class IModule :')
    if not marker or 'class IClassServer\n' not in base:
        raise ValueError('ambiguous module registry')
    preamble = ''.join('#include "'+posixpath.relpath(p, posixpath.dirname(target))+'"\n' for p in roots)
    data = preamble.encode()+console.source(
        owner, chosen, console._base(headers), registration=reg, dispatch=('', bodies),
        lifecycle=(marker+rest+factories+local, modules+'\n'+lists+'\n'+operators+'\n'))
    anchor = (console._ANCHORS[owner['anchor']][1]+'\n').encode()
    if data.count(anchor) != 1:
        raise ValueError('ambiguous storage anchor')
    data = data.replace(anchor, anchor+_storage(image, owner, headers, reg).encode())
    comparison.style(data.decode(), header=True)
    coverage = dict(constructors=len(reg['constructors']), unresolved_layouts=0,
                    active=sum('isObjectActive(' in body for body in bodies.values()),
                    dispatch=sum('executeObjectMethod(' in body for body in bodies.values()))
    details = dict(coverage=coverage, lifecycle=lifecycle, initializers=reg['registration'],
                   registration_blockers=sorted(reg['unsupported']), unresolved_layouts=[])
    return chosen, data, details, files, [*lifecycle, *registry, *symbols]


def _interval(image, ownership, gaps, owner, symbols):
    """Keep the indexed close farthest from the anchor so its claim needs every intervening definition."""
    key = owner['unit']
    scope = list(map(int, key.split(':')))
    required = set(symbols)
    if not symbols or len(required) != len(symbols) or not required <= gaps.keys():
        raise ValueError('incomplete ordinary interval')
    adjacent = [g for g in ownership.gaps if g['after'] == scope and
                [f"{e['table']}:{e['index']}" for e in g['entries'][-len(symbols):]] == symbols]
    if len(adjacent) != 1 or auto_gaps.adjoining(ownership, key, required) != required:
        raise ValueError('unconfirmed ordinary boundary')
    starts = Counter(s.value for s in image.symtab if s.kind == 2 and s.section)
    items = {}
    for sid in symbols:
        row, prototype = gaps[sid]
        fn, = image.functions.get(row['name'], ())
        if (not auto_gaps.candidate(row, key, owner['file']) or starts[row['address']] != 1
                or fn.binding != 1 or build.record_key(fn) != sid
                or fn.size != row['size'] or fn.value != row['address']):
            raise ValueError('ambiguous interval target')
        items[sid] = dict(unit=key, symbol=sid, address=row['address'], prototype=prototype, size=row['size'])
    return items


def _draft(config, origin, image, family, headers, target, module, live, ownership, gaps, index, spans,
           inventory, profile):
    from . import auto_discover
    root = auto_discover.pool(config)/'units'/family['unit']
    available, prior = auto_binding_inputs.inputs(config, origin, root, live)
    if prior is None and ('src/'+target).casefold() in {p.casefold() for p in live}:
        raise ValueError('console source already present')
    selected, data, details, files, symbols = expand(config, image, family, headers, target, module, available)
    pin = auto_binding_inputs.freeze(origin, prior, available, files)
    items = _interval(image, ownership, gaps, family, symbols)
    spans = spans+[(item['address'], item['size']) for sid, item in items.items() if sid not in details['lifecycle']]
    marked, slots, ordinary, proposed = auto_console_enroll.proposal(
        family, selected, data, details, items, index, spans, partial=True)
    auto_source_quality.marked(marked)
    key, code = family['unit'], 'src/'+target
    files[code] = marked
    entry = dict(kind='source', name=family['file'], source=code, option_set='candidate', bodies=slots)
    desc = dict(version=1, defaults={}, option_sets=dict(candidate=profile['spec']), units={key: entry})
    build.validate_description(desc)
    source_path = console._SOURCES[family['anchor']]
    subset = dict(reference=source_path, total=len(family['classes']), numbers=[r['number'] for r in selected],
                  hooks=sorted(s for r in selected for s in r['hooks'].values()))
    plan = dict(version=3, parent=inventory['parent'], revision=inventory['revision'], profile=profile,
                description=desc, units={key: code}, files={p: sha256(v).hexdigest() for p, v in files.items()},
                pilot=[], remainder=ordinary, excluded={}, seeds={}, hints={}, provisional_owner=key,
                reference=sha256(headers[source_path]).hexdigest(), console_family=key, console_subset=subset,
                console_interval=symbols, console_headers=pin)
    return plan, files, proposed


def discover(config, image, records, gaps, index, excluded, inventory, drafts, profile, spans, ownership, live):
    """Only try unscheduled modules with an independently indexed close in a layout gap."""
    if profile.get('program') != console.PROGRAM or '-DDEDICATED=1' not in profile['spec']['options']:
        return
    counts = Counter(name.casefold() for name in records.values())
    paths = {path.casefold() for plan, _ in drafts.values() for path in plan['files']}
    candidates = {}
    for reference, (name, module) in auto_binding_subset.ALIASES.items():
        target = auto_binding_subset.destination(reference, name)
        if counts[name.casefold()] != 1 or ('src/'+target).casefold() in paths:
            continue
        for key, filename in records.items():
            if key in drafts or key in excluded or filename != name:
                continue
            if any(prototype.endswith('::'+module+'::close()')
                   and index.get((row['address'], prototype)) == {'Code/BF2/Core/ModuleRegistry.cpp'}
                   and auto_gaps.candidate(row, key, name) for row, prototype in gaps.values()):
                candidates[key] = reference, target, module
    if not candidates:
        return
    spans = spans+[(item['address'], item['size']) for plan, _ in drafts.values()
                   if plan.get('console_family') for item in plan['remainder']]
    owners = _families(config, image, set(candidates))
    for key in sorted(owners):
        family = owners[key]
        reference, target, module = candidates[key]
        if (family['file'] != records[key] or console._SOURCES.get(family['anchor']) != reference
                or not console.eligible(family)):
            continue
        try:
            origin = auto_binding_inputs.repository(config)
            revision, headers = type_inventory.headers(origin, sources=[reference, 'Core/ModuleRegistry.cpp'])
            if revision != inventory['revision']:
                raise ValueError('changed console reference')
            ownership = ownership or Ownership(image)
            plan, files, proposed = _draft(config, origin, image, family, headers, target, module, live, ownership,
                                           gaps, index, spans, inventory, profile)
        except (ValueError, KeyError, ReconError) as error:
            inventory['skipped'][key] = dict(path=reference, reason=str(error)[:300])
            continue
        inventory['skipped'].pop(key, None)
        inventory['units'][key] = dict(path=reference, bodies=len(plan['remainder']), dependencies=len(files)-1,
                                       source_bytes=len(headers[reference]), source_sha256=plan['reference'],
                                       console_family=len(plan['console_subset']['numbers']), provisional_owner=True)
        drafts[key] = plan, files
        spans = proposed
