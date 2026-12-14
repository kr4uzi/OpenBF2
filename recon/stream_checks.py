"""A release assertion hypothesis for the isolated ia32 stream proposal."""
from hashlib import sha256


SOURCE = 'IO/Stream/MemStream.cpp'
HEADER = 'Core/Debug.h'
SOURCE_PIN = '6273656e7c8efef34baff04854640b4e6769d4e28deab474490f89e665e11a8f'
HEADER_PIN = '7809a84248c6d3e575fbeefae5b174ae86381c57b9522262f1a68d99b7560e0d'

# Translate the editor predicates into the names in the pinned definition.
# The release switch and the macro expansion remain hypotheses.
CHECKS = {
    'read': 'm_buffer && dest != 0',
    'write': 'm_buffer && src != 0',
    'setMaxSize': '!m_buffer',
    'beginRead': 'm_buffer && dest != 0',
    'endRead': 'result != 0',
    'beginWrite': 'm_buffer && src != 0',
    'endWrite': 'result != 0',
}


def expressions(text):
    """Keep unsigned comparisons, the short read and the two growth amounts."""
    count = '''    unsigned int count = m_size - m_position;
    if (m_position + n <= m_size)
        count = n;'''
    growth = '''        unsigned int grown = m_maxSize + 2 * n;
        if (m_maxSize >= n)
            grown = 2 * m_maxSize;
        setMaxSize(grown);'''
    if text.count(count) != 1 or text.count(growth) != 1:
        raise ValueError('unexpected stream count or growth calculation')
    text = text.replace(count, '    const unsigned int count = m_position + n <= m_size ? n : m_size - m_position;')
    return text.replace(growth, '''        if (m_maxSize < n)
            setMaxSize(m_maxSize + 2 * n);
        else
            setMaxSize(2 * m_maxSize);''')


def assertions(text):
    include = '#include "MemStream.h"'
    if text.count(include) != 1 or 'streamChecks' in text or 'Core/Debug.h' in text:
        raise ValueError('unexpected stream includes or existing checks')
    text = text.replace(include, include+'''
#include "../../Core/Debug.h"

// Candidate release policy for diagnostics observed in the editor.
static const bool streamChecks = false;''')
    for method, predicate in CHECKS.items():
        name = 'MemStream::'+method+'('
        if text.count(name) != 1:
            raise ValueError('missing or repeated stream method '+method)
        start = text.index('\n', text.index(name))
        if not text.startswith('\n{\n', start):
            raise ValueError('unexpected stream definition '+method)
        start += 2
        end = text.index('\n}', start)
        if 'MemStream::' in text[start:end]:
            raise ValueError('incomplete stream definition '+method)
        if method in ('read', 'write'):
            # Both editor methods return early on a zero count, before
            # testing the buffer and before the write capacity check.
            early = '\n    if (!n)\n        return 0;'
            if not text.startswith(early, start, end):
                raise ValueError('unexpected stream zero-count return')
            start += len(early)
        check = ('\n    if (streamChecks && !('+predicate+'))\n'
                 '        Debug(DebugTypeAssert, __FILE__, __LINE__, "'+predicate+'");')
        text = text[:start]+check+text[start:]
    return text


def candidate(sources, *, checks=True, branches=True):
    """Allow either factor to be held fixed for the isolated comparison."""
    for name, pin in ((SOURCE, SOURCE_PIN), (HEADER, HEADER_PIN)):
        if name not in sources or sha256(sources[name].encode()).hexdigest() != pin:
            raise ValueError('changed stream diagnostic input '+name)
    text = sources[SOURCE]
    if branches:
        text = expressions(text)
    if checks:
        text = assertions(text)
    return text
