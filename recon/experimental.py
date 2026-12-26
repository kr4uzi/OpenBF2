"""Private console measurements. Never read by the matcher or the publication path."""
from collections import Counter, defaultdict
from datetime import datetime, timezone
import re

from match import ELF

from . import (auto_attribution_production as production, auto_console as console,
               auto_console_inventory, auto_console_queue as queue, build, calibration)
from .config import ReconError
from .util import atomic_bytes, digest


PATH = 'state/auto-console/dashboard.md'


def _require(ok):
    if not ok:
        raise ReconError('inconsistent console experiment evidence')


def _production(config, program, ranges):
    """Report overlap only when a validated delivery matches this dashboard and source tree."""
    try:
        match = production._dashboard(config.root)
        if match['program_sha256'] != program or match['bytes']['total'] <= 0:
            return None
        row = dict(functions=match['functions']['exact'], unique_bytes=match['bytes']['exact'],
                   total_bytes=match['bytes']['total'], overlap=None)
        events = production.events(config)
        if events and events[-1]['dashboard'] == digest(match):
            spans = [(a, b-a) for a, b in events[-1]['intervals']]
            if calibration.unique_bytes(spans) == row['unique_bytes']:
                combined = calibration.unique_bytes(spans+list(ranges.values()))
                row['overlap'] = row['unique_bytes']+calibration.unique_bytes(ranges.values())-combined
        return row
    except (AttributeError, KeyError, TypeError, ValueError, OSError, ReconError):
        return None


def _module(owner, records, symbols, ranges, missing):
    selected = console.eligible(owner)
    spans, seen, blockers = [], set(), Counter()
    matched = layouts = matched_layouts = methods = 0
    for report in records:
        offset = report['offset']
        batch = selected[offset:offset+report['classes']]
        hits = report['matches']
        gaps = set(report['unresolved_layouts'])
        numbers = {row['number'] for row in batch}
        _require(numbers.isdisjoint(seen) and gaps <= numbers and len(batch) == report['classes']
                 and report['properties'] == [{k: row[k] for k in ('number', 'name', 'result', 'hooks')}
                                              for row in batch])
        seen.update(numbers)
        layouts += len(gaps)
        blockers.update({b['code'] for b in report['admission']['blockers']})
        expected = set()
        for row in batch:
            ids = set(row['hooks'].values())
            _require(ids and len(ids) == len(row['hooks']) and ids.isdisjoint(expected))
            expected.update(ids)
            if ids <= hits.keys():
                matched += 1
                matched_layouts += row['number'] in gaps
            for hook, sid in row['hooks'].items():
                if sid not in hits:
                    missing[hook] += 1
                    continue
                symbol = symbols[sid]
                _require(sid not in ranges and symbol.kind == 2 and symbol.binding == 2
                         and symbol.size == row['sizes'][hook] == hits[sid] > 0)
                ranges[sid] = symbol.value, symbol.size
                spans.append(ranges[sid])
        _require(hits.keys() <= expected and report['exact_functions'] == len(hits))
        methods += len(expected)
    return dict(file=owner['file'], measured=len(seen), supported=len(selected), known=len(owner['classes']),
                methods=methods, matched_methods=len(spans), unique_bytes=calibration.unique_bytes(spans),
                all_methods=matched, layouts=layouts, all_with_layout_gap=matched_layouts, blockers=blockers)


def snapshot(config):
    """Use exactly the current automatic partition, excluding manual and superseded experiments."""
    if not (config.root/'state/auto-next/baseline.json').is_file():
        return None
    image = ELF.read(config.original(console.PROGRAM))
    profile = console.compiler_profile(config, image)
    owners = auto_console_inventory.inventory(config, image)
    records, pending = queue.scan(config, owners, profile)
    batches = queue.summary(records, len(records)+len(pending))
    grouped = defaultdict(list)
    for record in records:
        if record['status'] != 'compile_failed':
            _require(record['unit'] in owners and record['program_sha256'] == profile['program_sha256']
                     and record['profile'] == digest(profile)
                     and record['reference'] == config.data['reference']['commit'])
            grouped[record['unit']].append(record)
    symbols = {build.record_key(s): s for s in image.symtab}
    ranges, missing = {}, Counter()
    modules = [_module(owner, grouped[key], symbols, ranges, missing) for key, owner in owners.items()]
    modules.sort(key=lambda m: (-m['unique_bytes'], m['file']))
    keys = ('measured', 'supported', 'known', 'methods', 'matched_methods', 'all_methods',
            'layouts', 'all_with_layout_gap')
    totals = {k: sum(m[k] for m in modules) for k in keys}
    totals['unique_bytes'] = calibration.unique_bytes(ranges.values())
    return dict(totals=totals, modules=modules, missing=missing, batches=batches,
                production=_production(config, profile['program_sha256'], ranges))


def _label(name):
    return name if re.fullmatch(r'[a-zA-Z0-9._-]+', name) else 'unknown'


def render(report):
    lines = ['# Linux IA-32 console experiments', '',
             'These private compiler trials contribute no credit to verified progress.', '']
    if report is None:
        return '\n'.join(lines+['No automatic compiler baseline is available yet.', ''])
    measured, batches, installed = report['totals'], report['batches'], report['production']
    amount = measured['unique_bytes']
    lines += [f"**{amount:,} unique bytes** matched in {measured['matched_methods']:,} of "
              f"{measured['methods']:,} tested methods.",
              f"Measured {batches['measured']} of {batches['batches']} batches, with "
              f"{batches['failed']} compilation failures and {batches['remaining']} pending.", '']
    if installed:
        total = installed['total_bytes']
        lines += ['| Scope | Methods or functions | Unique bytes | Share of server function bytes |',
                  '| --- | ---: | ---: | ---: |',
                  f"| Console trials | {measured['matched_methods']:,} | {amount:,} | {amount/total:.2%} |",
                  f"| Verified server | {installed['functions']:,} | {installed['unique_bytes']:,} | "
                  f"{installed['unique_bytes']/total:.2%} |", '',
                  f"Both shares use the same {total:,} unique function bytes in the original server."]
        overlap = installed['overlap']
        if overlap is not None:
            lines += [f"Of the experimental bytes, {overlap:,} overlap production and "
                      f"{amount-overlap:,} lie outside its verified ranges."]
        else:
            lines += ['Overlap is unknown without a matching production snapshot.']
    else:
        lines += ['No matching production dashboard is available. Overlap is unknown.']
    lines += ['', '## Properties by source file', '',
              f"Measured {measured['measured']:,} of {measured['supported']:,} supported properties "
              f"from {measured['known']:,} identified bindings.",
              f"All tested methods matched for **{measured['all_methods']:,}** properties. "
              f"Of these, **{measured['all_with_layout_gap']:,}** still have unresolved layout information.",
              'A matching set of methods alone cannot prove class layout, registration or file ownership.', '',
              '| File | Tested / supported | Matched methods | Unique bytes | All methods matched | Layout gaps |',
              '| --- | ---: | ---: | ---: | ---: | ---: |']
    for m in report['modules']:
        if m['supported']:
            lines.append(f"| {_label(m['file'])} | {m['measured']} / {m['supported']} | "
                         f"{m['matched_methods']:,} / {m['methods']:,} | {m['unique_bytes']:,} | "
                         f"{m['all_methods']} | {m['layouts']} |")
    lines += ['', '## Methods still unmatched', '']
    lines += [f"- `{_label(k)}` ({n:,})" for k, n in report['missing'].most_common()] or ['None recorded.']
    lines += ['', '## Admission blockers at measurement', '',
              'Counts show affected batches. A batch can have several blockers.', '']
    lines += [f"- **{_label(m['file'])}** — " + ', '.join(
        f"{_label(k).replace('_', ' ')} ({n})" for k, n in sorted(m['blockers'].items()))
        for m in report['modules'] if m['blockers']] or ['None recorded.']
    return '\n'.join(lines+[''])


def dashboard(config):
    path = build.tree_path(config.root, PATH)
    if path.resolve() != path or path.is_symlink():
        raise ReconError('linked experimental dashboard')
    try:
        text = render(snapshot(config))
    except (AttributeError, KeyError, TypeError, ValueError, IndexError) as error:
        raise ReconError('invalid console dashboard inputs') from error
    text += '\nUpdated '+datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M UTC')+'.\n'
    atomic_bytes(path, text.encode())
    return text
