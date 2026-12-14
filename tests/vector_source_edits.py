"""Test the ia32 Vec3 type identity while retaining existing source spellings."""


def apply(sources):
    name = 'Math/Vec3.h'
    text = sources[name]
    begin = 'namespace Math {\n\nstruct Vec3\n'
    end = '    int makeOrthonormalBasis(Vec3& forward, Vec3& up);\n};'
    alias = 'typedef Math::Vec3 Vec3;'
    if any(text.count(token) != 1 for token in (begin, end, alias)):
        raise ValueError('unexpected Vec3 declaration')
    # The linked parameter types and the three member definitions all name
    # dice::hfe::Vec3. A typedef in the other direction changes the ABI.
    text = text.replace(begin, 'struct Vec3\n')
    text = text.replace(end, end+'\n\nnamespace Math {\nusing ::dice::hfe::Vec3;')
    sources[name] = text.replace(alias+'\n', '')

    name = 'Sound/ISoundNode.h'
    text = sources[name]
    forward = 'namespace Math { struct Vec3; }'
    if text.count(forward) != 1 or text.count('Math::Vec3') != 1:
        raise ValueError('unexpected sound vector declaration')
    sources[name] = text.replace(forward, 'struct Vec3;').replace('Math::Vec3', 'Vec3')
