"""Read-only diagnostics for external BSS references in the automatic pilot.

Run python3 -B -m recon.auto_data to replay the saved consumer objects. A
linked address and an undefined reference cannot establish the defining
object's contribution. The report never supplies facts to the comparison.
"""
from collections import defaultdict
from hashlib import sha256

from match import ELF
from match.unit import run_unit

from . import assessment, auto, auto_plan, build, comparison
from .config import Config, ReconError
from .util import digest, dumps


def _require(condition, reason):
    if not condition:
        raise ReconError('automatic storage: '+reason)


def _location(judge, symbol):
    """Show every possible owner in the judge's section-specific gap."""
    image = judge.p
    key = (symbol.table, symbol.index)
    gaps = [gap for gap in judge.ownership.gaps if any(
        (s['table'], s['index']) == key for s in gap['entries'])]
    _require(len(gaps) == 1 and key not in judge.ownership.certain, 'expected an unresolved ownership gap')
    gap = gaps[0]
    owners = {f'{t}:{i}': image.file_record(i).name for t, i in gap['units']}
    return dict(name=symbol.name, address=symbol.value, size=symbol.size, section=symbol.section,
                section_name=image.section(symbol.section).name, possible_units=owners,
                before=gap['before'], after=gap['after'],
                gap_symbols=[f"{s['table']}:{s['index']}" for s in gap['entries']])


def _target(image, obj, rel, address):
    """Return the BSS target or None for a checked read-only companion."""
    ref = rel.symbol
    _require((ref.kind, ref.binding, ref.visibility, ref.section, ref.size, ref.value) == (0, 1, 0, 0, 0, 0)
             and [s for s in obj.symbols if s.name == ref.name] == [ref],
             'expected a unique undefined external')
    linked = [s for s in image.symbols if s.name == ref.name]
    _require(len(linked) == 1 and linked[0] in image.symtab, 'ambiguous linked identity')
    target = linked[0]
    _require((target.kind, target.binding, target.visibility, target.size, target.value) == (1, 1, 0, 4, address)
             and 0 < target.section < len(image.sections) and not image.relocated(address, 4),
             'unsupported linked storage')
    section = image.section(target.section)
    readonly = (section.name, section.kind, section.flags) == ('.rodata', 1, 2)
    _require((readonly or (section.kind, section.flags) == (8, 3)) and address % 4 == 0
             and section.address <= address <= section.address+section.size-4,
             'expected aligned writable BSS or read-only data')
    _require(not any(s is not section and s.flags & 2 and s.size
                     and s.address < address+4 and s.address+s.size > address for s in image.sections),
             'overlapping linked sections')
    _require(not any(s is not target and s.kind != 3 and s.section == target.section
                     and s.value < address+4 and s.value+max(1, s.size) > address for s in image.symbols),
             'overlapping linked storage')
    # The judge records equal named operands for both, but only BSS has
    # an uninitialised range to attribute to a possible defining unit.
    return None if readonly else target


def inspect_unit(image, obj, unit, items, *, runtime=None):
    """Use the unit judge, since a caller may also reference local BSS."""
    from . import auto_analysis
    measurement = auto_analysis.for_image(image)
    extra = {} if measurement is None else dict(_measurement=measurement)
    judge, report, _ = run_unit(image, obj, int(unit.split(':')[1]), runtime=runtime, **extra)
    _require(build.record_key(judge.record) == unit, 'unexpected caller unit')
    layout = {(r['symbol_table'], r['symbol_index']): r for r in judge.layout}
    globals_, callers = {}, {}
    for task, saved in items:
        key = task['symbol']
        target = assessment.resolve(image, unit, key, layout=layout)
        _require(task['unit'] == unit and task['address'] == target.value and task['size'] == target.size
                 and saved['object_sha256'] == report['object_sha256'], 'changed caller or object')
        actual = assessment.from_report(image, obj, target, judge, report, runtime=runtime)
        _require(actual['state'] == 'unverified' and actual['percentage'] == 100
                 and all(saved.get(k) == v for k, v in actual.items()), 'changed consumer comparison')
        matches = [r['function'] for r in report['checks'] if r.get('function', {}).get('name') == target.name]
        _require(len(matches) == 1 and matches[0]['data'] == 'unverified', 'ambiguous consumer')
        result = matches[0]
        ranges = result['data_ranges']
        _require(ranges and all(r == dict(section='undefined', offset=0, size=0,
                                           alignment=None, uninitialised=True) for r in ranges),
                 'additional data requires independent investigation')
        fn = obj.function(target.name)
        refs, seen = [], set()
        for field in result['relocation_fields']:
            offset = field['offset']
            if field['kind'] != 'R_386_32' or field['state'] != 'equal':
                continue
            rels = [r for r in obj.relocations.get(fn.section, ()) if r.offset == fn.value+offset]
            _require(len(rels) == 1 and rels[0].kind == 1, 'ambiguous relocation')
            rel = rels[0]
            if rel.symbol.section:
                continue
            _require(offset not in seen and 0 <= offset <= target.size-4
                     and obj.bytes(fn.section, rel.offset, 4) == bytes(4)
                     and field['candidate_target'] == field['original_target'] == rel.symbol.name,
                     'unexpected relocation target or addend')
            seen.add(offset)
            place = target.value+offset
            _require(not image.relocated(place, 4), 'relocated consumer operand')
            raw = image.bytes(target.section, place-image.section(target.section).address, 4)
            original = _target(image, obj, rel, int.from_bytes(raw, 'little'))
            if original is None:
                continue
            sid = build.record_key(original)
            globals_[sid] = _location(judge, original)
            refs.append(dict(symbol=sid, offset=offset, consumer_symbol=build.record_key(rel.symbol)))
        _require(len(refs) == len(ranges), 'cannot attribute all pending data')
        callers[key] = dict(unit=unit, name=target.name, address=target.value, size=target.size,
                            object_sha256=report['object_sha256'], state=actual['state'],
                            percentage=actual['percentage'], references=refs)
    return callers, globals_


class MissingReceipt(ReconError):
    """The measured source, dependencies and object have no matching cache entry."""


def _cached(root, unit, row):
    receipt = dict(source=row['source_sha256'], dependencies=row['dependencies'], sha256=row['object_sha256'])
    base = root/'cache/comparison'/auto_plan.PROGRAM/'objects'/unit.replace(':', '-')
    for path in sorted(base.glob('*/receipt.json')):
        obj = path.with_name('unit.o')
        if path.resolve() == path and obj.resolve() == obj and auto.read(path) == receipt:
            data = obj.read_bytes()
            _require(sha256(data).hexdigest() == receipt['sha256'], 'changed cached object')
            return ELF(data)
    raise MissingReceipt('missing matching comparison receipt for '+unit)


def diagnose(config):
    """Reproduce current observations without compiling or changing queue state."""
    root = auto_plan.folder(config)
    plan, base, state = (auto.read(root/(name+'.json')) for name in ('plan', 'baseline', 'run'))
    profile = plan['profile']
    _require(profile['program'] == auto_plan.PROGRAM and profile['judge_sha256'] == build.judge_hash()
             and digest(plan) == base['plan'] and digest(base) == state['baseline']
             and not state.get('pending'), 'changed or pending queue')
    results = auto.latest(root, base, state)
    sources = comparison.source_inputs(root/'current')
    _require(sources == state['files'], 'changed source tree')
    data = config.original(auto_plan.PROGRAM).read_bytes()
    _require(sha256(data).hexdigest() == profile['program_sha256'], 'changed original')
    image = ELF(data)
    groups = defaultdict(list)
    for task in plan['pilot']+plan['remainder']:
        row = results[task['symbol']]
        if row['state'] == 'unverified' and row['percentage'] == 100:
            unit = task['unit']
            _require(row['source_sha256'] == sources[plan['units'][unit]]
                     and build.dependency_hashes(root/'current', row['dependencies']) == row['dependencies'],
                     'changed consumer inputs')
            groups[unit].append((task, row))
    callers, globals_ = {}, {}
    for unit, items in groups.items():
        obj = _cached(config.root, unit, items[0][1])
        functions, variables = inspect_unit(image, obj, unit, items)
        _require(all(globals_.get(k, v) == v for k, v in variables.items()), 'conflicting ownership evidence')
        callers.update(functions)
        globals_.update(variables)
    _require(sources == comparison.source_inputs(root/'current') and auto.read(root/'run.json') == state,
             'queue changed during diagnosis')
    return dict(scope='diagnostic only', program_sha256=profile['program_sha256'], plan=base['plan'],
                snapshot=state.get('snapshot'), callers=callers, globals=globals_,
                limitation='Undefined references give no defining allocation, alignment or ownership proof.')


if __name__ == '__main__':
    print(dumps(diagnose(Config('.'))), end='')
