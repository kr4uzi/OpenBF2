"""Fixed output-section rule for contents supplied by the dynamic linker step."""
from .layout import derive, derive_objects

# A name AND its ELF section type must agree. Ordinary code/data is never inferred.
LINKER_SECTIONS = {
    '.dynamic': 6, '.got': 1, '.got.plt': 1, '.plt': 1, '.interp': 1,
    '.hash': 5, '.gnu.hash': 0x6ffffff6, '.dynsym': 11, '.dynstr': 3,
    '.gnu.version': 0x6fffffff, '.gnu.version_d': 0x6ffffffd,
    '.gnu.version_r': 0x6ffffffe,
    '.rel.dyn': 9, '.rel.plt': 9, '.rel.bss': 9,
    '.rela.dyn': 4, '.rela.plt': 4, '.rela.bss': 4,
}


def linker_sections(program, objects=()):
    objects = tuple(objects)
    inputs = {s.name for obj in objects for s in obj.sections if s.flags & 2}
    definitions = {s.name for obj in objects for s in obj.symtab if s.name and s.section != 0}
    candidates = {i for i, s in enumerate(program.sections)
                  if s.flags & 2 and LINKER_SECTIONS.get(s.name) == s.kind and s.name not in inputs}
    if not candidates:
        return candidates
    # Ownership comes from the program even when the owning input is missing.
    layout, _, _ = derive(program)
    owned = {(r['symbol_table'], r['symbol_index']) for r in layout+derive_objects(program)
             if (r['emitted_index'] if r['binding'] == 'weak' else r['unit_index']) != ''}
    return candidates - {s.section for s in program.symtab
                         if s.scope is not None or (s.table, s.index) in owned or s.name in definitions}


def linker_symbols(program, sections):
    return [s for s in program.symtab if s.section in sections]
