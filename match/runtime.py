"""Resolve an ELF32 runtime marker from a separately judged startup input."""

from copy import deepcopy

HANDLE = '__dso_handle'


def select_runtime(objects, others=(), records=()):
    """Joint checks need one unambiguous provider, selected by original file record."""
    inputs = [*objects.items(), *zip(records, others)]
    definitions = [(i, obj) for i, obj in inputs for s in obj.symtab if s.name == HANDLE and s.section]
    if len(definitions) == 1 and definitions[0][0] is not None:
        return definitions[0]
    return None


def _one(rows):
    rows = list(rows)
    return rows[0] if len(rows) == 1 else None


class RuntimeProofCache:
    """Keep independent provider evidence within one measurement of fixed inputs."""

    def __init__(self):
        self._proofs = []

    def _proof(self, program, index, obj):
        # A measurement normally has just one provider. Retain the images and
        # compare by identity so an equal-looking input still gets its own check.
        for image, record, provider, proof in self._proofs:
            if image is program and record == index and provider is obj:
                return deepcopy(proof)
        proof = _provider_proof(program, index, obj)
        self._proofs.append((program, index, obj, deepcopy(proof)))
        return proof


def runtime_proof(program, candidate, file_record, runtime, *, cache=None):
    """A zero-sized hidden definition needs an independent anchor and exact input bytes."""
    if runtime is None or program.kind != 2:
        return None
    index, obj = runtime
    ref = _one(s for s in candidate.symbols if s.name == HANDLE)
    if (index == file_record or ref is None or ref.binding != 1 or ref.kind not in (0, 1)
            or ref.size or ref.value or ref.section or ref.visibility):
        return None
    if cache is not None and type(index) is int:
        return cache._proof(program, index, obj)
    return _provider_proof(program, index, obj)


def _provider_proof(program, index, obj):
    from .unit import run_unit
    definition = _one(s for s in obj.symbols if s.name == HANDLE)
    linked = _one(s for s in program.symbols if s.name == HANDLE)
    if (definition is None or linked is None or definition.binding != 1 or linked.binding != 0
            or definition.kind != 1 or linked.kind != 1 or definition.visibility != 2 or linked.visibility != 2
            or definition.size or linked.size or definition.value or linked.value % 4
            or not 0 < definition.section < len(obj.sections) or not 0 < linked.section < len(program.sections)
            or program.relocated(linked.value, 8) or HANDLE in program.copy_objects or HANDLE in program.plt.values()):
        return None
    for image, marker in ((obj, definition), (program, linked)):
        if any(s.section == marker.section and s.kind != 3 and s is not marker
               and s.value < marker.value+4 and s.value+max(1, s.size) > marker.value for s in image.symbols):
            return None
    section = obj.section(definition.section)
    output = program.section(linked.section)
    if (section.name != '.data' or output.name != '.data' or section.kind != 1 or output.kind != 1
            or section.flags != 3 or output.flags != 3 or section.size != 8
            or obj.bytes(definition.section, 0, 8) != bytes(4)+b'\x04\0\0\0'):
        return None
    # The second word must have its own local identity in the selected input.
    # A matching hidden name alone cannot locate the first word.
    scope = program.file_record(index).scope
    pointer = _one(s for s in obj.symtab if s.name == 'p.0')
    anchor = _one(s for s in program.symtab if s.name == 'p.0' and s.scope == scope)
    rel = _one(obj.relocations.get(definition.section, ()))
    if (pointer is None or anchor is None or pointer.binding or anchor.binding
            or pointer.kind != 1 or anchor.kind != 1 or pointer.size or anchor.size
            or pointer.section != definition.section or anchor.section != linked.section
            or pointer.value != 4 or anchor.value != linked.value+4
            or rel is None or rel.offset != 4 or rel.kind != 1 or rel.symbol.kind != 3
            or rel.symbol.value or not 0 < rel.symbol.section < len(obj.sections)
            or obj.section(rel.symbol.section).name != '.dtors' or obj.section(rel.symbol.section).size != 4):
        return None
    # Compare the provider without a provider of its own. The remaining runtime
    # code may be incomplete. Both defining contributions must stand alone.
    judge, report, _ = run_unit(program, obj, index)
    found = judge.localized_comparisons.get(definition.index)
    if (not found or found['state'] != 'exact' or judge.localized.get(definition.index) is not linked
            or judge.pairs.get(pointer.index) is not anchor):
        return None
    spans = []
    for i in (definition.section, rel.symbol.section):
        span = _one(c for c in report['contributions'] if c['input_section'] == i)
        if (not span or span['state'] != 'exact' or span['offset'] or span['size'] != obj.section(i).size
                or span['basis'] != 'named object' or span['output_section'] != obj.section(i).name):
            return None
        spans.append(span)
    if spans[0]['start'] != linked.value or spans[0]['section'] != linked.section:
        return None
    end = _one(c['section_end'] for c in report['checks'] if 'section_end' in c)
    if not end or end['source_section'] != definition.section or end['input_section'] != rel.symbol.section:
        return None
    return dict(unit=report['unit'], object_sha256=report['object_sha256'], symbol=found['symbol'],
                data=spans[0], dtors=spans[1], section_end=end)
