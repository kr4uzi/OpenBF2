"""Fixed output-section rule for contents supplied by the dynamic linker step."""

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
    inputs = {s.name for obj in objects for s in obj.sections if s.flags & 2}
    return {i for i, s in enumerate(program.sections)
            if s.flags & 2 and LINKER_SECTIONS.get(s.name) == s.kind and s.name not in inputs}


def linker_symbols(program, sections):
    return [s for s in program.symtab if s.section in sections]
