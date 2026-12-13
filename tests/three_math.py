"""Body trials for the by-value matrix product in the ordered source snapshot."""
from hashlib import sha256
import re


SOURCE = '475aa71ef419a684da6d72a0ecba8d8292121f12520664faccc02db2df77a845'


def variants(text):
    """Keep the original operands, flat representation and by-value interface."""
    if sha256(text.encode()).hexdigest() != SOURCE:
        raise ValueError('expected the pinned ordered Mat3 source')
    start = text.index('{', text.index('Mat3::operator*')) + 1
    end = text.index('\n}', start)
    products = re.findall(r'^    result\.m\[(\d)\] = ([^;]+);$', text[start:end], re.M)
    if [i for i, _ in products] != list('012345678'):
        raise ValueError('unexpected matrix product assignments')

    # The linked implementation computes three groups of three floats before
    # copying any of them into the destination. Preserve each dot product.
    rows = []
    for row in range(3):
        data = ',\n        '.join(expr for _, expr in products[3*row:3*row+3])
        rows.append(f'    const float row{row}[3] = {{\n        {data}\n    }};')
    prefix = text[:start]+'\n'+'\n'.join(rows)+'\n'
    suffix = '\n    return result;'+text[end:]
    copy = '\n'.join(f'        result.m[{3*i} + column] = row{i}[column];' for i in range(3))
    loop = ('    Mat3 result;\n    for (int column = 0; column < 3; ++column)\n    {\n'
            +copy+'\n    }')
    yield 'row-copy', prefix+loop+suffix

    # Test three-component construction followed by full-row copies. The
    # original x87 sequence multiplies the middle term before the first.
    value = """
    struct Row
    {
        float x, y, z;
        Row(float a, float b, float c) : x(a), y(b), z(c) {}
        void copyTo(float* dst) const
        {
            dst[0] = x;
            dst[1] = y;
            dst[2] = z;
        }
    };
"""
    for row in range(3):
        dots = []
        for _, expr in products[3*row:3*row+3]:
            first, middle, last = expr.split(' + ')
            dots.append(f'{middle} + {first} + {last}')
        value += f'    const Row row{row}(\n        '+',\n        '.join(dots)+');\n'
    value += '    Mat3 result = {};\n'
    value += '\n'.join(f'    row{i}.copyTo(&result.m[{3*i}]);' for i in range(3))
    yield 'row-values', text[:start]+value+suffix
