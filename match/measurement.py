"""Private, process-local analysis for one complete build manifest."""
from copy import deepcopy
from dataclasses import dataclass
from types import MappingProxyType

from . import discard, unit
from .layout import derive, derive_objects
from .linker import linker_sections, owned_symbols, symbol_basis
from .ownership import Ownership
from .runtime import RuntimeProofCache


@dataclass(frozen=True)
class _Layout:
    basis: object
    functions: tuple
    units: tuple
    summary: dict
    data: tuple
    owners: object

    @classmethod
    def read(cls, program):
        functions, units, summary = derive(program)
        data = tuple(derive_objects(program))
        owners = {(r['symbol_table'], r['symbol_index']): r for r in data}
        return cls(program, tuple(functions), tuple(units), summary, data, MappingProxyType(owners))


class Measurement:
    """One fixed ELF image. Never retain analysis between calls to measure."""

    def __init__(self, program):
        self.program = program
        self.base = _Layout.read(program)
        self._owned = owned_symbols(self.base.functions, self.base.data)
        self._scoped = None
        self._ownership = None
        self.runtime = RuntimeProofCache()
        self._sources = {}
        self._others = {}

    def layout(self, appended):
        if not appended:
            return self.base
        key = frozenset(appended)
        if self._scoped is None or self._scoped[0] != key:
            self._scoped = key, _Layout.read(symbol_basis(self.program, key))
        return self._scoped[1]

    def linker_sections(self, objects, *, appended=()):
        # Candidate definitions can remove individual linker exemptions.
        # The program-owned set always comes from the unfiltered program.
        return linker_sections(self.program, objects, appended=appended, _owned=self._owned)

    def ownership(self, layout, sections):
        # Bound memory even for manifests with many distinct input masks.
        previous = self._ownership
        if previous is None or previous[0] is not layout or previous[1] != sections:
            value = Ownership(layout.basis, linker_made=sections)
            value.certain = MappingProxyType(value.certain)
            self._ownership = layout, frozenset(sections), value
        return self._ownership[2]

    def source(self, obj, index, appended, runtime):
        # ELF instances are private to the manifest. A report supplied by a
        # caller never enters this table. Keep the witness, not the whole Unit.
        key = obj, index, frozenset(appended), runtime
        if key not in self._sources:
            judge, report, _ = unit.run_unit(self.program, obj, index, appended=appended,
                                             runtime=runtime, _measurement=self)
            self._sources[key] = report, discard.Witness.capture(judge)
        report, witness = self._sources[key]
        return deepcopy(report), witness

    def other(self, obj, index, appended):
        key = obj, index, frozenset(appended)
        if key not in self._others:
            self._others[key], _ = unit.compare_other(self.program, obj, file_record=index,
                                                      appended=appended, _measurement=self)
        return deepcopy(self._others[key])

    def supply(self, obj, index, appended, runtime, report, witness):
        # Only for match.plain: the result of source() for this object, judged by another
        # process with the same judge. A result in the table stays. A report given to
        # check_boundaries never comes here.
        self._sources.setdefault((obj, index, frozenset(appended), runtime), (report, witness))

    def supply_other(self, obj, index, appended, report):
        self._others.setdefault((obj, index, frozenset(appended)), report)
