"""Partial file annotations describe a replay. They never establish a match."""
import re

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


def providers(root):
    """A prior comparison can schedule another joint test. It cannot make that test pass."""
    from . import headers
    result = set()
    for _, row in headers.accepted_units(root):
        facts = set(row['after']['facts'])
        for fact in facts:
            if fact.startswith(('header_copies function ', 'checks function ')):
                sid = fact.rsplit(' ', 1)[1]
                if 'binding '+sid in facts:
                    result.add(sid)
    return result
