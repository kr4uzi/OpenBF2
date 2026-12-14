"""Freeze one supplementary TinyXML comparison with the game candidate flags."""
from hashlib import sha256
import json
from pathlib import Path

import prepare_tinyxml as study


IMPLICIT_SHA256 = '40bb33834e211ed9ddd7b1b696d72a91535e809e000e3a11a826d4b8e679793b'
OUTPUT = Path('cache/tinyxml-game.json')


def prepare():
    source = study.prepare(implicit=True)
    doc = json.loads(study.checked(study.local(source).read_bytes(), IMPLICIT_SHA256, str(source)))
    doc.update(axes={}, macros=['DEDICATED=1'], options=[
        '-fno-pic', '-fno-omit-frame-pointer', '-fno-strict-aliasing',
        '-march=i686', '-fno-exceptions', '-O2'])
    library = doc['library']
    library['assumptions'] = library['assumptions'].replace(
        'default RTTI and exception settings',
        'default RTTI, exceptions disabled, DEDICATED=1') + (
        ' Single game candidate comparison on the same pinned sources and paths. '
        'No strict aliasing, i686, non-PIC, frame pointer retained, -O2 and default alignment. '
        'No game probes or independent proof of shared settings.')
    study.publish(OUTPUT, (json.dumps(doc, indent=2, sort_keys=True)+'\n').encode())
    return OUTPUT


if __name__ == '__main__':
    output = prepare()
    print(output, sha256(study.local(output).read_bytes()).hexdigest())
