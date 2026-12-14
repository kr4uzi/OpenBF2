"""Implicit interface destructors and in-class defaults for the isolated stream proposal."""
from hashlib import sha256
import re


BASE, STREAM, MEMORY, CAMERA = HEADERS = (
    'Core/IBase.h', 'IO/Stream/IStream.h', 'IO/Stream/MemStream.h', 'Game/Objects/ICameraObject.h')
PINS = {
    BASE: '81006185b52afe10e94d7165ef595a9be457a862cf8fa033e7ccba3188553f9e',
    STREAM: '924709955a7fd316b0fc63bfde6b5fbe35c458cf1132ac89ae514edd862f62c3',
    MEMORY: '3827707e86fc5da950c929d62742e2bb507a3b559a9b3ecf2c095014a7e79f4f',
    CAMERA: 'a7f3ddad10312b8dc3db138eaf31807dfe0ca54a9505f953555a7ad9c2ff2b92',
}
DESTRUCTORS = {
    BASE: ['IBase'],
    STREAM: ['IStream', 'INonlinearStream'],
    MEMORY: ['IAsyncResult', 'IAsyncStream', 'IMemMapStream', 'IMemStream'],
    CAMERA: ['ICameraObject'],
}
BLOCK = re.compile(r'\n\nprotected:\n(?:    //[^\n]*\n)*    ~(\w+)\(\) \{\}(?=\n\};)')
DEFAULTS = {
    'getAllowDynamicLights() const': 'true',
    'getAllowDynamicSun() const': 'true',
    'getInsideDamageFrequency() const': '0.0f',
    'getInsideDamageThreshold() const': '0.0f',
    'allowCameraModeCycle()': 'true',
    'isOverheadCamera() const': 'false',
}


def candidate(sources):
    """Keep the virtual order. Implicit destructors also change access to public."""
    result = sources.copy()
    for path in HEADERS:
        text = sources.get(path)
        if not isinstance(text, str) or sha256(text.encode()).hexdigest() != PINS[path]:
            raise ValueError('changed stream interface '+path)
        if BLOCK.findall(text) != DESTRUCTORS[path]:
            raise ValueError('unexpected interface destructors in '+path)
        result[path] = BLOCK.sub('', text)
    result[BASE] = result[BASE].replace('virtual order and nonvirtual destructor.', 'virtual order.')
    for signature, value in DEFAULTS.items():
        if result[CAMERA].count(signature+';') != 1:
            raise ValueError('unexpected camera default '+signature)
        result[CAMERA] = result[CAMERA].replace(signature+';', signature+' { return '+value+'; }')
    return result
