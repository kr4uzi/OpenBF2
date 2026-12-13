"""Read-only diagnostics for unresolved external storage in replayed ia32 checks."""
from collections import defaultdict

from match.ownership import Ownership


def storage(program, checks):
    """Group direct, zero-addend BSS references by original symbol, without scoring.

    Data ranges have no relocation index. Only attribute a caller when all its
    outstanding ranges are undefined and correspond to distinct field offsets.
    Gap candidates describe possible defining records, never an inferred owner.
    """
    symbols = {(s.table, s.index): s for s in program.symtab}
    definitions = defaultdict(list)
    for s in symbols.values():
        if s.binding and s.section:
            definitions[s.name].append(s)
    callers = defaultdict(lambda: defaultdict(list))
    for key, check in sorted(checks.items()):
        ranges = check.get('data_ranges', [])
        if (check.get('state') != 'unverified' or check.get('data') != 'unverified'
                or not ranges or any(r.get('section') != 'undefined' or not r.get('uninitialised')
                                     or r.get('size') != 0 for r in ranges)):
            continue
        original = check['original']
        fn = symbols[original['table'], original['index']]
        if (key != f'{fn.table}:{fn.index}' or fn.name != check['name'] or fn.kind != 2
                or fn.value != original['address'] or fn.size != check['original_size']):
            raise ValueError('inconsistent original function identity '+key)
        code = program.bytes(fn.section, fn.value-program.section(fn.section).address, fn.size)
        fields = {}
        for field in check['relocation_fields']:
            name, offset = field['candidate_target'], field['offset']
            if (field['state'] != 'equal' or field['kind'] != 'R_386_32'
                    or name != field['original_target'] or len(definitions[name]) != 1):
                continue
            obj = definitions[name][0]
            if (obj.kind == 1 and obj.binding == 1 and obj.size
                    and obj.section < len(program.sections) and program.section(obj.section).kind == 8
                    and 0 <= offset <= len(code)-4 and int.from_bytes(code[offset:offset+4], 'little') == obj.value):
                fields[offset] = (obj.table, obj.index)
        if len(fields) == len(ranges):
            for offset, target in sorted(fields.items()):
                callers[target][key].append(offset)
    if not callers:
        return {}
    ownership = Ownership(program)
    report = {}
    for target, offsets in sorted(callers.items()):
        obj = symbols[target]
        gap = next((g for g in ownership.gaps if any(
            (e['table'], e['index']) == target for e in g['entries'])), None)
        owner = ownership.certain.get(target)
        report[f'{obj.table}:{obj.index}'] = dict(
            name=obj.name, address=obj.value, size=obj.size, section=program.section(obj.section).name,
            section_index=obj.section, candidate_section='undefined', caller_offsets=dict(offsets),
            certain_owner=f'{owner[0]}:{owner[1]}' if owner else None,
            gap_symbols=[f"{e['table']}:{e['index']}" for e in gap['entries']] if gap else [],
            gap_units={f'{t}:{i}': symbols[t, i].name for t, i in gap['units']} if gap else {})
    return report
