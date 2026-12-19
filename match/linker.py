"""Fixed output-section rule for contents supplied by the dynamic linker step."""
from .layout import derive, derive_objects
import copy

# A name AND its ELF section type must agree. Ordinary code/data is never inferred.
LINKER_SECTIONS = {
    '.dynamic': 6, '.got': 1, '.got.plt': 1, '.plt': 1, '.interp': 1,
    '.hash': 5, '.gnu.hash': 0x6ffffff6, '.dynsym': 11, '.dynstr': 3,
    '.gnu.version': 0x6fffffff, '.gnu.version_d': 0x6ffffffd,
    '.gnu.version_r': 0x6ffffffe,
    '.rel.dyn': 9, '.rel.plt': 9, '.rel.bss': 9,
    '.rela.dyn': 4, '.rela.plt': 4, '.rela.bss': 4,
}

# These are linker definitions, rather than definitions from startup objects.
LINKER_NAMES = frozenset(('_DYNAMIC', '_GLOBAL_OFFSET_TABLE_',
    '__preinit_array_start', '__preinit_array_end',
    '__init_array_start', '__init_array_end', '__fini_array_start', '__fini_array_end'))


def last_scope_symbols(program):
    records = [s for s in program.symtab if s.kind == 4]
    if not records:
        return []
    return [s for s in program.symtab if s.scope == records[-1].scope and
            s.binding == 0 and s.kind in (0, 1, 2) and s.name and s.section]


def appended_symbols(program, obj, contributions):
    """Object absence or an unlocated input span cannot prove an exclusion."""
    if any(c['start'] is None for c in contributions):
        return []
    definitions = {s.name for s in obj.symtab if s.section and s.kind != 4}
    locals_ = last_scope_symbols(program)
    local_definitions = {s.name for s in obj.symtab if s.binding == 0 and s.section and s.kind != 4}
    last_defined = max((s.index for s in locals_ if s.name in local_definitions), default=-1)
    return [s for s in locals_ if s.index > last_defined and s.name not in definitions and
            not any((c['start'] <= s.value < c['start']+c['size'] or
                     s.size and s.value < c['start']+c['size'] and s.value+s.size > c['start'])
                    for c in contributions)]


def symbol_basis(program, appended):
    """Appended locals retain their identities, but cannot anchor file ownership."""
    basis = copy.copy(program)
    basis.symtab = [s for s in program.symtab if (s.table, s.index) not in appended]
    return basis


def report_appended(report):
    return {(r['symbol']['table'], r['symbol']['index']) for r in report['checks']
            if r.get('kind') == 'appended' and r['state'] == 'boundary'}


def appended_context(program, objects, others=(), other_records=(), *, _measurement=None):
    from .unit import compare_unit, compare_other
    records = [s for s in program.symtab if s.kind == 4]
    if not records:
        return set()
    last = records[-1]
    if last.index in objects:
        if _measurement is not None:
            return report_appended(_measurement.source(objects[last.index], last.index, (), None)[0])
        return report_appended(compare_unit(program, objects[last.index], file_record=last.index)[0])
    for n, obj in enumerate(others):
        selected = other_records[n] if other_records else None
        files = [s.name for s in obj.symtab if s.kind == 4]
        if selected == last.index or selected is None and files == [last.name]:
            if _measurement is None:
                report, _ = compare_other(program, obj, file_record=selected)
            else:
                report = _measurement.other(obj, selected, ())
            if report['unit'] and report['unit']['index'] == last.index:
                return report_appended(report)
    return set()


def localized_symbols(program, obj, scope):
    """Only hidden/internal global or weak definitions can have become local."""
    result = {}
    globals_ = {p.name for p in program.symtab if p.binding in (1, 2) and p.section}
    locals_ = last_scope_symbols(program)
    for s in obj.symtab:
        if (s.binding not in (1, 2) or s.visibility not in (1, 2) or not s.section
                or s.name in globals_):
            continue
        matches = [p for p in locals_ if p.name == s.name and p.kind == s.kind and
                   p.scope != scope and 0 < p.section < len(program.sections)]
        if len(matches) == 1:
            result[s.index] = matches[0]
    return result


def owned_symbols(layout, data_layout):
    return frozenset((r['symbol_table'], r['symbol_index']) for rows in (layout, data_layout) for r in rows
                     if (r['emitted_index'] if r['binding'] == 'weak' else r['unit_index']) != '')


def linker_sections(program, objects=(), *, appended=(), _owned=None):
    objects = tuple(objects)
    inputs = {s.name for obj in objects for s in obj.sections if s.flags & 2}
    definitions = {s.name for obj in objects for s in obj.symtab if s.name and s.section != 0}
    candidates = {i for i, s in enumerate(program.sections)
                  if s.flags & 2 and LINKER_SECTIONS.get(s.name) == s.kind and s.name not in inputs}
    if not candidates:
        return candidates
    # Ownership comes from the program even when the owning input is missing.
    owned = _owned if _owned is not None else owned_symbols(derive(program)[0], derive_objects(program))
    appended = set(appended)
    return candidates - {s.section for s in program.symtab
                         if (s.table, s.index) not in appended and
                         (s.scope is not None or (s.table, s.index) in owned or s.name in definitions)}


def linker_symbols(program, sections):
    return [s for s in program.symtab if s.section in sections]
