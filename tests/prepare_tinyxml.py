"""Freeze separate, unverified TinyXML API hypotheses from pinned Git objects."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
REVISION = 'f8cd6928e0ed9e77a1f2d35a3419aa59f9d4b582'
BASE = 'targets/bf2-linux-ia32/tinyxml.json'
BASE_SHA256 = '2148f6eab08651602a9416386fe7425c2ee26692749bda007a4b6ac5a2f0befc'
PATCH = 'targets/bf2-linux-ia32/tinyxml-api.patch'
PATCH_SHA256 = '672dc58ba21d161c84410ee2878503b0d26c7191f411d6103db04462b328ed92'
EDITED = {
    'tinystr.h': '246b59817577b5de45ff8d0ca1f54f21f8171c1f33033cb13880c2454c3dadb0',
    'tinystr.cpp': '14c660ebd4886a69443b45fe4374fdf68a8aadcbfae6bb4f3997ce57b7e8c2b1',
    'tinyxml.h': '0ce6ae755d304c3d703c4b5c0ab767db7c29e5523996a084e03fffad88803bf3',
    'tinyxml.cpp': '351bd5b5ee44d37b446fbfdeb592a705f6ea2f861dfa99c39d03a2f6a7a3d57a',
}
IMPLICIT_PATCH = 'targets/bf2-linux-ia32/tinyxml-implicit.patch'
IMPLICIT_SHA256 = 'ddee5e7d046ada723109639d657ab49174531734afffea2ffe8434fba5c8834d'
IMPLICIT_EDITS = {
    'tinystr.h': '44b2f91dd963e8924666f8cc475abc6f35a051d0f48f52da7cc32984396e9ab5',
    'tinystr.cpp': '9e67169173af5ce55f4e26e1b506c06fa971801c546a4a5c3a1bc30ece21c6c9',
}


def checked(data, expected, name):
    if sha256(data).hexdigest() != expected:
        raise ValueError('TinyXML digest mismatch for '+name)
    return data


def local(relative):
    path = ROOT/relative
    if not path.is_relative_to(ROOT) or path.resolve() != path or path.is_symlink():
        raise ValueError('linked path '+str(relative))
    return path


def publish(relative, data):
    path = local(relative)
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists():
        if path.read_bytes() != data:
            raise ValueError('different local file '+str(relative))
    else:
        with path.open('xb') as out:
            out.write(data)


def prepare(implicit=False):
    doc = json.loads(checked(local(BASE).read_bytes(), BASE_SHA256, BASE))
    pins = {Path(name).name: pin for name, pin in doc['pins'].items()}
    label = 'implicit' if implicit else 'api'
    dest = Path('cache/calibration-inputs/TinyXML-'+label)
    output = Path('cache/tinyxml-'+label+'.json')
    layers = [(PATCH, PATCH_SHA256, EDITED)]
    if implicit:
        layers.append((IMPLICIT_PATCH, IMPLICIT_SHA256, IMPLICIT_EDITS))
    with tempfile.TemporaryDirectory() as tmp:
        for name, pin in pins.items():
            blob = REVISION+':Code/BF2/External/TinyXML/'+name
            data = subprocess.check_output(['git', 'cat-file', 'blob', blob], cwd=ROOT)
            Path(tmp, name).write_bytes(checked(data, pin, blob))
        for path, expected, edits in layers:
            # The diffs omit trailing whitespace on removed lines.
            # Verify every file byte-for-byte after each patch.
            patch = checked(local(path).read_bytes(), expected, path)
            subprocess.run(['patch', '-s', '-l', '-f', '-F0', '-p1'], cwd=tmp, input=patch, check=True)
            pins.update(edits)
            files = {name: checked(Path(tmp, name).read_bytes(), pin, name) for name, pin in pins.items()}
    for name, data in files.items():
        publish(dest/name, data)
    doc['pins'] = {(dest/name).as_posix(): pin for name, pin in pins.items()}
    doc['pins'].update({path: pin for path, pin, _ in layers})
    doc['units'] = {unit: (dest/Path(path).name).as_posix() for unit, path in doc['units'].items()}
    doc['axes'] = {'options': [['-O2'], ['-O2', '-march=i686']]}
    doc['library'].update(
        version='2.3.4 reference with an inferred API patch',
        patches=[path for path, _, _ in layers],
        assumptions='Signed append length and mutable node pointers inferred from linked names, '
                    'assertion text and call targets. Assignment line numbers refer to the unedited '
                    'reference. Assertion paths and lines differ. Assertions enabled, TIXML_USE_STL '
                    'undefined, default RTTI and exception settings. Ownership remains incomplete.')
    if implicit:
        doc['library']['version'] += ' and implicit string conversion'
        doc['library']['assumptions'] += (
            ' Calls in 33:26543 and 33:52383 suggest implicit conversion of const char* to '
            'TiXmlString before equality comparison. The linked image lacks the const char* overload.')
    publish(output, (json.dumps(doc, indent=2, sort_keys=True)+'\n').encode())
    return output


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--implicit', action='store_true', help='also test implicit string conversion')
    result = prepare(parser.parse_args().implicit)
    print(result, sha256(local(result).read_bytes()).hexdigest())
