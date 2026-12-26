"""Private instruction differences for the weak member requested by a specialist."""
from contextlib import closing
from hashlib import sha256
import sqlite3

from . import auto_instruction_input, auto_instruction_score, auto_plan, auto_similarity, build, disasm
from .config import ReconError


def _samples(expected, actual, advice):
    # The first reference sample can just show an unlinked address in an
    # object. Also show when an aligned memory read became an immediate.
    text = advice.text
    if advice.counts.get('reference', 0) > 1:
        target = list(map(auto_instruction_score._Instruction, expected))
        candidate = list(map(auto_instruction_score._Instruction, actual))
        for kind, a, b in auto_instruction_score._align(target, candidate):
            if (kind == 'reference' and a.reference and not a.args.startswith('$')
                    and not b.reference and b.args.startswith('$')):
                pair = auto_instruction_score._label(a)+' -> '+auto_instruction_score._label(b)
                extra = '\nreference to immediate: '+pair
                if len(text)+len(extra) > 1280:
                    break
                if pair not in text:
                    text += extra
    return text[:1280]


def differences(config, profile, image, unit, member, row):
    """The measured row identifies the object. Its score belongs to a different function."""
    try:
        if (profile['program'] != auto_plan.PROGRAM or image.kind != 2
                or sha256(image.data).hexdigest() != profile['program_sha256']):
            return
        table, index = map(int, member.split(':'))
        target = image.tables[table][index]
        if (build.record_key(target) != member or target.binding != 2 or target.visibility
                or not 0 < target.size <= 1024 or image.function(target.name) != target):
            return
        db = disasm.open_index(config, auto_plan.PROGRAM, expected_sha=profile['program_sha256'])
        if db is None:
            return
        with closing(db):
            listing = disasm.read_function(db, target.name)
        if not listing:
            return
        expected = auto_similarity._instructions(image, target, listing, minimum=1, maximum=160)
        if not expected:
            return
        # The original emitter can be another file. Look up the compiled copy
        # in the consumer's freshly measured object by its unique mangled name.
        actual = auto_instruction_input.instructions(config.root, unit, row, target.name)
        advice = auto_instruction_score.align(expected, actual)
        if advice:
            return _samples(expected, actual, advice)
    except (OSError, sqlite3.Error, ValueError, TypeError, LookupError, AttributeError, RecursionError, ReconError):
        return
