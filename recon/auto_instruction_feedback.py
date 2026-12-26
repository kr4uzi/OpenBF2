"""Private, per-function retry guidance. No advice is a comparison receipt."""
from hashlib import sha256

from . import auto_instruction_input, auto_instruction_score, auto_plan, auto_similarity
from .config import ReconError
from .util import digest


_ERRORS = (OSError, ValueError, LookupError, TypeError, AttributeError, ReconError, RecursionError)


def start(compare, listing):
    """The input listing must belong to this exact original, symbol and address."""
    try:
        unit = compare.unit
        if (unit.program == auto_plan.PROGRAM and unit.target.size <= 32768
                and unit.original.kind == 2 and sha256(unit.original.data).hexdigest() == unit.profile['program_sha256']):
            rows = auto_similarity._instructions(unit.original, unit.target, listing,
                                                   minimum=1, maximum=auto_instruction_score.LIMIT)
            if rows:
                return Guide(unit.config.root, unit.unit, unit.target.name, rows, compare.context)
    except _ERRORS:
        return None


class Guide:
    def __init__(self, root, key, name, rows, context):
        self.root, self.key, self.name = root, key, name
        self.rows, self.context = rows, context
        self._objects = {}
        self._observed = {}

    def _score(self, report):
        if (report.get('state') != 'different' or report.get('judge_state') != 'different'
                or report.get('regressions') or not 0 <= report['percentage'] < 100):
            return
        stamp = digest([report['object_sha256'], report['source_sha256'], report['dependencies']])
        if stamp not in self._objects:
            actual = auto_instruction_input.instructions(self.root, self.key, report, self.name)
            self._objects[stamp] = auto_instruction_score.align(self.rows, actual)
        return self._objects[stamp]

    def advice(self, report):
        """Missing or incomplete object evidence cannot justify a new retry."""
        try:
            return self._score(report)
        except _ERRORS:
            return None

    def current(self, baseline):
        advice = self.advice(baseline)
        return advice.text if advice else ''

    def _key(self, evidence):
        return evidence['context'], evidence['candidate'], evidence['report'], evidence['percentage']

    def observe(self, evidence, report):
        """Called immediately after compilation, outside the request accounting lock."""
        try:
            if (evidence['context'] == self.context and 'type_retry' not in evidence
                    and evidence['state'] == report['state'] == 'different'
                    and evidence['percentage'] == report['percentage'] and digest(report) == evidence['report']):
                if advice := self._score(report):
                    self._observed[self._key(evidence)] = advice
        except _ERRORS:
            pass

    def _advice(self, evidence):
        try:
            if evidence and evidence['state'] == 'different' and 'type_retry' not in evidence:
                return self._observed.get(self._key(evidence))
        except _ERRORS:
            return None

    def feedback(self, evidence):
        advice = self._advice(evidence)
        return '\n'+advice.text+'\n' if advice else ''

    def choose(self, preferred, attempts):
        """Pick only a prompt example. Never change which result the judge retains."""
        first = self._advice(preferred)
        if not first:
            return preferred
        selected = preferred
        # The byte percentage and alignment each contribute up to 1000.
        # Keep the existing winner on ties, partial coverage and saved jobs
        # whose comparisons were made before this guidance was available.
        best = 10*preferred['percentage']+first.score
        for row in attempts:
            if not row or row.get('state') != 'different':
                continue
            advice = self._advice(row)
            if not advice:
                return preferred
            value = 10*row['percentage']+advice.score
            if value > best:
                best, selected = value, row
        return selected
