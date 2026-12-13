"""Test x87 operand and store order in the reference-returning Mat3 products."""
import re


def apply(sources):
    name = 'Math/Mat3.cpp'
    # Keep the original flat array. Reversing each multiplication changes
    # which source elements the compiler loads and which it multiplies from memory.
    text, count = re.subn(r'(rhs\.m\[\d\]) \* (lhs\.m\[\d\])', r'\2 * \1', sources[name])
    stores = 'm[2] = m[5] = 0.0f;\n    m[8]'
    if count != 47 or text.count(stores) != 1:
        raise ValueError('unexpected Mat3 product or affine stores')
    sources[name] = text.replace(stores, 'm[5] = m[2] = 0.0f;\n    m[8]')
