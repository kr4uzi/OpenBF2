"""Partial file annotations describe a replay. They never establish a match."""
from functools import lru_cache
from hashlib import sha256
import json
import re

from match import ELF, Unusable
from match.unit import TYPE_DATA

from . import source, type_check
from .config import ReconError


def _require(condition):
    if not condition:
        raise ReconError('owner: inconsistent partial source markers')


def mark(text, key, slots, partial):
    """Add comments without moving an include, assertion or __LINE__ to another line."""
    _require(isinstance(partial, dict) and partial.keys() < slots.keys()
             and re.fullmatch(r'[1-9]\d*:[1-9]\d*', key, re.ASCII) and '/* RECON:' not in text)
    marks = [m[0] for m in source.MASK.finditer(text) if m[0].startswith(('/* recon:', '/* end:'))]
    _require(len(marks) == 2*len(slots) and len(set(slots.values())) == len(slots))
    for sid, slot in slots.items():
        _require(re.fullmatch(r'[1-9]\d*:[1-9]\d*', sid, re.ASCII) and slot == 'slot_'+sid.replace(':', '_'))
        start, end = (f'/* {tag}:{slot} */' for tag in ('recon', 'end'))
        _require(marks.count(start) == marks.count(end) == text.count(start) == text.count(end) == 1
                 and marks.index(start) % 2 == 0 and marks.index(start)+1 == marks.index(end))
        if sid in partial:
            _require(partial[sid] in ('different', 'unverified'))
            text = text.replace(start, f'/* RECON: {partial[sid]} {sid} */ '+start)
    return f'/* RECON: partial {key} */ '+text


def validate_marks(text, key, slots, partial):
    try:
        stripped = re.sub(r'/\* RECON: (?:partial|different|unverified) [0-9]+:[0-9]+ \*/ ', '', text)
        return mark(stripped, key, slots, partial) == text
    except (ReconError, TypeError, AttributeError, ValueError):
        return False


def classify(judge, report, results):
    """An incomplete unit may contribute independently verified, bound definitions."""
    if report['state'] != 'incomplete' or not results:
        return None
    facts = type_check.unit_facts(judge, report, None)
    pending = {}
    for sid, row in results.items():
        if row['unit_state'] != 'incomplete':
            return None
        if row['state'] == 'exact':
            if (not type_check.supported(facts, sid)
                    or row['facts'].count('checks function '+sid) != 1
                    or row['facts'].count('binding '+sid) != 1):
                return None
        elif row['state'] in ('unverified', 'different'):
            pending[sid] = row['state']
        else:
            return None
    return pending if len(pending) < len(results) else None


def improves(previous, pending):
    """Only newly supported slots or completion justify replacing an existing file."""
    return previous is None or pending is None or pending.keys() < previous.keys()


def weak_differences(report):
    """Collect weak copies which need a verified definition in a separate object."""
    return sorted({str(row['symbol']['table'])+':'+str(row['symbol']['index'])
                   for row in report.get('weak_symbols', ()) if row['state'] == 'different'})


class WeakSymbols:
    """Resolve named object comparisons back to unambiguous original symbol IDs."""
    def __init__(self, image):
        self.program = sha256(image.data).hexdigest()
        self.functions, self.objects = set(), {}
        seen = set()
        for s in image.symtab:
            if not (0 < s.section < len(image.sections)):
                continue
            sid = f'{s.table}:{s.index}'
            if s.kind == 2 and s.binding == 2 and s.size:
                self.functions.add(sid)
            elif s.kind == 1 and s.name:
                if s.name in seen:
                    self.objects.pop(s.name, None)
                elif s.binding == 2 and s.size:
                    check = ('types' if s.name.startswith(TYPE_DATA) else
                             'bss' if image.section(s.section).kind == 8 else 'data')
                    self.objects[s.name] = (sid, check, s.size, s.value)
                seen.add(s.name)

    def object(self, check, details):
        try:
            row = json.loads(details)
            sid, expected, size, address = self.objects[row['name']]
            align = row['alignment']
            if (check == expected and type(row['size']) is int and row['size'] == size
                    and type(align) is int and align > 0 and not align & (align-1) and not address % align):
                return sid
        except (ValueError, KeyError, TypeError, RecursionError):
            return


def bound(facts, symbols):
    """Content and binding must have been measured together in one comparison."""
    facts = set(facts)
    for fact in facts:
        if not fact.startswith(('header_copies ', 'checks ')):
            continue
        check, _, detail = fact.split(' ', 1)[1].partition(' ')
        if check == 'function' and (not symbols or detail in symbols.functions):
            sid = detail
        elif symbols and check in ('types', 'bss', 'data'):
            sid = symbols.object(check, detail)
        else:
            continue
        if sid and 'binding '+sid in facts:
            yield sid


@lru_cache(maxsize=1)
def _original(path, identity):
    return WeakSymbols(ELF(path.read_bytes()))


def providers(root, image=None):
    """A prior comparison can schedule another joint test. It cannot make that test pass."""
    from . import auto_plan
    from .config import Config
    symbols = WeakSymbols(image) if image is not None else None
    if symbols is None:
        try:
            path = Config(root).original(auto_plan.PROGRAM)
            st = path.stat()
            symbols = _original(path, (st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns))
        except (OSError, ReconError, Unusable):
            pass
    return accepted(root, symbols)


def accepted(root, symbols):
    """Keep distinct receipts pinned to the same executable as the requesting unit."""
    from . import auto_plan, headers
    result, seen = set(), set()
    for _, row in headers.accepted_units(root):
        if (row.get('program', auto_plan.PROGRAM) != auto_plan.PROGRAM
                or symbols and row.get('program_sha256') != symbols.program):
            continue
        facts = row['after']['facts']
        pin = row['after'].get('facts_sha256')
        if pin and pin in seen:
            continue
        seen.add(pin)
        result.update(bound(facts, symbols))
    return result
