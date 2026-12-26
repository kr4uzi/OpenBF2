"""Refuse synthetic stack allocation in reconstructed code before comparison or publication."""
import re

from . import source
from .config import ReconError


_ARRAY = re.compile(
    r'\b(?:(?:const|volatile|signed|unsigned)\s+)*(?:char|short|int|long|float|double|bool|'
    r'(?:std::)?u?int(?:8|16|32|64)_t|wchar_t)\s+([A-Za-z_]\w*)\s*'
    r'\[\s*(?:0[xX][0-9a-fA-F]+|[1-9]\d*)[uUlL]*\s*\]\s*(?:=\s*\{[^{};]*\}\s*)?;')
_DEAD = re.compile(r'\bif\s*\(\s*(?:\(\s*)?(?:false|0+[uUlL]*|0[xX]0+[uUlL]*)\s*\)?\s*\)')
_BRACE = re.compile(r'[{}]')


def reason(text):
    """Check bodies, never class data. Ignore comments, literals and void-only uses."""
    code = source.masked(text)
    if _DEAD.search(code):
        return 'unreachable conditional in a proposed body'
    for m in _ARRAY.finditer(code):
        depth = 0
        stop = len(code)
        for token in _BRACE.finditer(code, m.end()):
            if token[0] == '}' and not depth:
                stop = token.start()
                break
            depth += 1 if token[0] == '{' else -1
        tail = code[m.end():stop]
        name = re.escape(m[1])
        tail = re.sub(r'(?:\(\s*void\s*\)\s*\(?\s*'+name+r'\s*\)?|static_cast\s*<\s*void\s*>'
                      r'\s*\(\s*'+name+r'\s*\))\s*;', '', tail)
        if not re.search(r'\b'+name+r'\b', tail):
            return 'unused local array '+m[1]+'. Do not synthesize a stack frame. Request missing diagnostic evidence.'
    return ''


class Rejected(ReconError):
    """The marked source itself needs revision before it can enter production."""


def check(text):
    if issue := reason(text):
        raise Rejected(issue)


def marked(data):
    """Cover both fresh owner trials and replays of previously accepted private candidates."""
    text = data.decode()
    for hit in re.finditer(r'/\* recon:(\w+) \*/(.*?)/\* end:\1 \*/', text, re.S):
        check(hit[2])
