"""Names which the compiler derives from the source file itself.

An anonymous namespace takes the name of the first global definition of its file. Without one it takes the
path given to the compiler and six characters. Those characters are a number which the compiler otherwise
draws at random, or the value of -frandom-seed. The original names state the path and the number.
"""
import re

from .config import ReconError


_DIGITS = 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'
_ANONYMOUS = re.compile(r'_GLOBAL__N_((?!_Z)[\w.$]*?\.(?:cpp|c))([a-zA-Z0-9]{5}[a-e])')


def value(seed):
    """The number which the compiler computes from the text of -frandom-seed."""
    number = 0
    for c in seed.encode('ascii'):
        number = (number << 4 & 0xffffffff | number >> 28) ^ c
    return number


def suffix(number):
    result = ''
    for _ in range(6):
        number, digit = divmod(number, 62)
        result += _DIGITS[digit]
    return result


def seed(name):
    """Letters and digits for -frandom-seed which give the six characters of an original name."""
    wanted = sum(_DIGITS.index(c)*62**n for n, c in enumerate(name))
    if len(name) != 6 or wanted >> 32:
        raise ReconError('bulk: impossible anonymous namespace name '+name)
    # Each character supplies the low half of its own digit and changes the next higher digit. The last
    # change returns to the lowest digit and must equal the first assumption. Neither assumption holds
    # for a few numbers. A ninth character in front changes their second digit, after which one does.
    for front in ('', '0'):
        number = wanted ^ ord(front) if front else wanted
        for start in (3, 6):
            text, carry = '', start
            for n in range(8):
                low = number >> 4*n & 15 ^ carry
                carry = 3 if low < 10 else 6
                text = chr(carry << 4 | low)+text
            if carry == start:
                return front+text
    raise ReconError('bulk: no seed for anonymous namespace name '+name)


def suffixes(image):
    """{path with every separator replaced: six characters} of the original source files."""
    result = {}
    for symbol in image.symtab:
        if match := _ANONYMOUS.search(symbol.name):
            result.setdefault(match[1], set()).add(match[2])
    return {path: names.pop() for path, names in result.items() if len(names) == 1}


def label(path):
    """The path of a source as the compiler writes it into a name."""
    return re.sub(r'[^\w.$]', '_', path)
