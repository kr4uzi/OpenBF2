"""Deterministic prompt assignment and text-free observations for automatic IA-32 jobs."""
from hashlib import sha256
import re

from .auto_plan import PROGRAM
from .config import ReconError
from .util import digest


EXPERIMENT = 'assembly-diff-v1'
TREATMENT = (
    'Find the first mismatching instruction in the comparison. Use the original listing to check '
    'operand width, signedness, branch direction, call arguments and temporary lifetimes there. '
    'Preserve the matching prefix. Change one source expression that explains the difference. '
    'Treat decompiler guesses as hints. Return only the requested section.\n')
# Hash the same framing that compose uses. Variable evidence and the treatment
# must not split control and treatment into different template cohorts.
PREFIX = '{rules}\nShared context:\n{context}\n'
HANDOFF = '\nPrior candidate and evidence:\n'
HEADING = '## {label}\n'
FEEDBACK = '{title}:\n{candidate}Compare differences:\n'
OMITTED = '{title} omitted: request byte limit.\nCompare differences:\n'


def _hash(text):
    return sha256(text.encode()).hexdigest()


def assignment(program_sha256, symbol, percent):
    """A function stays in the same bucket across owners, retries and tiers."""
    if type(percent) is not int or not 0 <= percent <= 50:
        raise ReconError('invalid automatic prompt experiment allocation')
    bucket = int(digest([EXPERIMENT, program_sha256, symbol]), 16) % 100
    arm = 'treatment' if bucket < percent else 'control' if bucket < 2*percent else 'ordinary'
    return dict(version=1, experiment=EXPERIMENT, arm=arm, percent=percent, bucket=bucket)


def freeze(config, unit, symbol):
    facts = getattr(config, 'automatic_prompt_facts', {}).get(symbol, {})
    fresh = facts.get('fresh', True) and getattr(config, 'publication_pilot', None) is False
    percent = config.data['run'].get('prompt_experiment_percent', 0) if fresh else 0
    pending = facts.get('open_dependencies', getattr(config, 'automatic_dependencies', {}).get(symbol))
    return dict(assignment(unit.profile['program_sha256'], symbol, percent), size=unit.target.size,
                open_dependencies=pending, indirect=facts.get('indirect'))


def validate(record, unit, symbol):
    """Never reallocate a saved claim from today's settings."""
    if not isinstance(record, dict) or unit.program != PROGRAM:
        raise ReconError('invalid automatic prompt experiment')
    expected = assignment(unit.profile['program_sha256'], symbol, record.get('percent'))
    for field in ('open_dependencies', 'indirect'):
        count = record.get(field)
        if count is not None and (type(count) is not int or count < 0):
            raise ReconError('invalid automatic prompt complexity')
        expected[field] = count
    if record != dict(expected, size=unit.target.size):
        raise ReconError('changed automatic prompt experiment')


def variant(record):
    return TREATMENT if record and record['arm'] == 'treatment' else ''


def evidence(packet):
    """Read emitted sections, ignoring omitted sections and headings inside source fences."""
    flags = dict(assembly=False, ghidra=False, reference=False, types=False, headers=False)
    section = fence = ''
    for line in packet.splitlines():
        if fence:
            if line == fence:
                fence = ''
            elif section == 'Declarations' and (
                    line.startswith(('// Partial header hints for ', '// Partial field hints for '))
                    or re.match(r'^// \S+\.h declares ', line)):
                flags['headers'] = True
            continue
        if line.startswith('## '):
            section = line[3:]
            continue
        if line == 'Omitted due to the packet byte limit.':
            section = ''
            continue
        if line.startswith('// Isolated compiler measurements of candidate declarations.'):
            flags['headers'] = flags['types'] = True
        if line.startswith('// Unverified class observations.') or section == 'Linked Linux ia32 virtual slots':
            flags['types'] = True
        if line.startswith('```'):
            fence = line[:len(line)-len(line.lstrip('`'))]
            if section == 'Listing':
                flags['assembly'] = True
            if section == 'Unverified decompiler observations':
                flags['ghidra'] = True
            if section in ('Reference', 'Unverified reference hint', 'Unverified reference body',
                           'Measured current body from pinned reference'):
                flags['reference'] = True
            if section == 'Declarations':
                flags['types'] = True
    return flags


def observation(record, settings, rules, request, packet):
    """Record the exact composed prompt digest before the pending send is durable."""
    extra = variant(record)
    return dict(record, effort=settings.get('effort'), rules_sha256=_hash(rules+extra),
                template_sha256=digest([rules, PREFIX, HANDOFF, HEADING, FEEDBACK, OMITTED]),
                variant_sha256=_hash(extra), prompt_sha256=_hash(request), evidence=evidence(packet))
