"""Compiler-bound dependency metadata for new automatic worker packets."""
import re


_ID = re.compile(r'[1-9][0-9]{0,9}:[1-9][0-9]{0,9}')
_HASH = re.compile(r'[0-9a-f]{64}')
_HEADER = re.compile(r'(src|include|third_party)/(?:[A-Za-z0-9_][A-Za-z0-9_.+-]*/)*'
                     r'[A-Za-z0-9_][A-Za-z0-9_.+-]*\.(h|hpp|inl|hh)')
_FIELDS = {'issue', 'provider', 'header', 'sha256', 'unit'}


def verified(notes, row):
    """Bind coordinator-selected findings to the recipient's compiler stamps."""
    deps = row.get('dependencies') if isinstance(row, dict) else None
    if not isinstance(deps, dict) or not isinstance(notes, list):
        return []
    result = []
    for note in notes:
        if (not isinstance(note, dict) or note.keys() - {'previous_sha256'} != _FIELDS
                or not all(isinstance(v, str) for v in note.values())):
            continue
        header = note['header']
        previous = note.get('previous_sha256', note['sha256'])
        if (len(header) > 160 or '..' in header or not _HEADER.fullmatch(header)
                or not all(_ID.fullmatch(note[k]) for k in ('provider', 'unit'))
                or not all(_HASH.fullmatch(v) for v in (note['issue'], note['sha256'], previous))):
            continue
        path = '/checkout/'+header
        stamp = deps.get(path)
        if (stamp == dict(path=path, sha256=note['sha256'])
                or stamp == dict(path=path, sha256=previous)):
            result.append(note.copy())
    return result


def hints(config, item, row):
    """No worker messages, declarations or code. Show at most three distinct findings."""
    by_symbol = getattr(config, 'issue_notes', None)
    sid = item.get('symbol')
    if not isinstance(by_symbol, dict) or not isinstance(sid, str) or not _ID.fullmatch(sid):
        return ''
    lines = []
    notes = verified(by_symbol.get(sid), row)
    # New consumers can see prior successes with precisely their version.
    # This context is independent of the retry decision for parked jobs.
    for note in verified(getattr(config, 'issue_knowledge', []), row):
        if note['provider'] != sid and row['dependencies']['/checkout/'+note['header']]['sha256'] == note['sha256']:
            notes.append(note)
    for note in notes:
        header = note['header']
        current = row['dependencies']['/checkout/'+header]['sha256']
        status = ('same compiled header' if current == note['sha256'] else
                  f"verified in provider only, your build uses prior {current[:12]}")
        line = (f"// Issue {note['issue'][:12]} provider {note['provider']} unit {note['unit']} "
                f"{header} {note['sha256'][:12]} ({status}).\n")
        if line not in lines:
            lines.append(line)
        if len(lines) == 3:
            break
    return ('// Dependency hints only. Use current declarations or request changes.\n'
            + ''.join(lines)) if lines else ''
