"""Two equivalent C++98 spellings of the participation and expiry checks."""
import re


def variants(text):
    """Keep the unit intact and retain the short circuit around the clock call."""
    pattern = (r'(?m)^bool Vote::voteComplete\(\)\n\{\n[^\n]+\n'
               r'(?P<test>(?P<indent> +)if \((?P<condition>(?P<sum>(?P<against>\w+\[1\])'
               r' \+ (?P<support>\w+\[0\])) >= \w+)\)\n +return true;\n'
               r' +return (?P<expiry>\w+ && !\w+\(\));)\n\}')
    found = list(re.finditer(pattern, text))
    if len(found) != 1:
        raise ValueError('expected one participation threshold in voteComplete')
    match, = found
    indent = match['indent']
    before, after = text[:match.start('test')], text[match.end('test'):]
    # The two differing original instructions load and add the second count.
    prefix = (indent+'int ballotsCast = '+match['support']+';\n'
              +indent+'ballotsCast += '+match['against']+';\n')
    yield 'running-tally', before+prefix+match['test'].replace(match['sum'], 'ballotsCast')+after
    # Combining both checks changes the lifetime of the temporary boolean.
    condition = match['condition']+' || ('+match['expiry']+')'
    yield 'single-predicate', before+indent+'return '+condition+';'+after
