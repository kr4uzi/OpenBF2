"""Enroll one source body for a fully indexed Itanium destructor family."""
from hashlib import sha256
import re

from . import build


_PROTOTYPE = re.compile(r'((?:[A-Za-z_]\w*::)*([A-Za-z_]\w*))::~\2\(\)', re.ASCII)
_LEAVES = 'Game/Objects/TemplateLeaves.h'
_BUNDLE = 'Game/Objects/Game/DynamicBundle.cpp'
_PINS = {
    _BUNDLE: '913e5e8544665fba8910fee2e3c6a683de5265f4a5955d356536f511ca77867b',
    _BUNDLE[:-4]+'.h': 'ff00adbc8b72c267bf16ed8a3edf203994ad5bc7b3b392d7817853e0bfa31737',
    _LEAVES: '4c9fe030212dc9679c0a861417141ebc766917b4da4767cc5d25a3c964f56fb5',
}


def identify(image, key, population, selected):
    """Require independent address and signature attribution for all three strong entries."""
    if len(selected) != 3 or len(set(selected.values())) != 1:
        return
    prototype = next(iter(selected.values()))
    match = _PROTOTYPE.fullmatch(prototype)
    if not match or {s for s, i in population.items() if i['prototype'] == prototype} != selected.keys():
        return
    prefix = '_ZN'+''.join(str(len(part))+part for part in match[1].split('::'))
    names = {prefix+variant+'Ev': variant for variant in ('D0', 'D1', 'D2')}
    family, spans = {}, []
    for symbol in image.symtab:
        variant = names.get(symbol.name)
        if not variant:
            continue
        sid = build.record_key(symbol)
        item = population.get(sid)
        if (sid not in selected or variant in family or not item or item['unit'] != key
                or (symbol.kind, symbol.binding, symbol.visibility) != (2, 1, 0)
                or not symbol.section or not symbol.size
                or (symbol.value, symbol.size) != (item['address'], item['size'])):
            return
        family[variant] = sid
        spans.append((symbol.value, symbol.value+symbol.size))
    spans.sort()
    if len(family) == 3 and all(a[1] <= b[0] for a, b in zip(spans, spans[1:])):
        return family


def declarations(path, files, pinned):
    """Project just the referenced leaf and its direct base from the aggregate header."""
    if (path != _BUNDLE or _LEAVES in pinned or
            any(sha256(files.get(p, b'')).hexdigest() != pin for p, pin in _PINS.items())):
        return {}
    # Expand the four declarations of BF2_TEMPLATE_LEAF for this one type.
    # Preserve the other overrides and data member in their original order.
    return {_LEAVES: b'''#ifndef GAME_OBJECTS_TEMPLATELEAVES_H
#define GAME_OBJECTS_TEMPLATELEAVES_H

#include "Base/BundleTemplate.h"

namespace dice {
namespace hfe {
namespace world {

class DynamicBundleTemplate : public BundleTemplate
{
public:
    DynamicBundleTemplate();
    virtual unsigned int getClassID() const;
    virtual ~DynamicBundleTemplate();
    virtual void* queryImplementation(unsigned int classId);
    virtual IObject* createObject() const;
    virtual void templateInitialize();
    virtual bool makeScript(io::IStream*);

    float respawnDelay;
};

}
}
}

#endif
'''}
