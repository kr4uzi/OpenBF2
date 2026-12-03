#!/usr/bin/env python3
"""[TEMP] [CHOSEN, not recovered] Preprocess only the replay production TUs.

Compare each production source under its seam target's compilation environment
and its engine/Memory environment. Namespace isolation in memory wrappers is
deliberately outside this production-source comparison.
The wrapper itself is not preprocessed: this cannot detect wrapper-dependent
__FILE__ strings (for example GameServer.cpp and UnixFileSystem.cpp diagnostics).
"""
import argparse
import difflib
import hashlib
import json
from pathlib import Path
import re
import shlex
import subprocess


def preprocess(entry, source):
    args = shlex.split(entry['command'])
    keep, index = [], 0
    while index < len(args):
        arg = args[index]
        if arg in ('-o', '-MF', '-MT', '-MQ'):
            index += 2
            continue
        if arg not in ('-c', '-MD', '-MMD', entry['file']):
            keep.append(arg)
        index += 1
    result = subprocess.run(keep + ['-E', '-P', str(source)], cwd=entry['directory'],
                            check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return result.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path)
    args = parser.parse_args()
    entries = json.loads((args.build / 'compile_commands.json').read_text())
    seams = [e for e in entries if re.search(r'bf2_retail_seam_\w+\.dir', e['command'])]
    if len(seams) != 28:
        raise ValueError(f'expected 24 engine + 4 Memory seams, found {len(seams)}')
    failed = 0
    for seam in seams:
        wrapper = Path(seam['file'])
        include = re.search(r'#include "(../../BF2/[^"\n]+\.cpp)"', wrapper.read_text())
        source = (wrapper.parent / include[1]).resolve()
        target = 'bf2_memory_internal' if wrapper.stem.startswith('memory_') else 'bf2_engine_objects'
        production = [e for e in entries if Path(e['file']) == source and target + '.dir/' in e['command']]
        if len(production) != 1:
            raise ValueError(f'{source}: expected one {target} compile command')
        actual, expected = preprocess(seam, source), preprocess(production[0], source)
        equal = actual == expected
        failed += not equal
        print(f'{wrapper.stem}: {"PASS" if equal else "FAIL"} {hashlib.sha256(actual).hexdigest()}', flush=True)
        if not equal:
            print(''.join(list(difflib.unified_diff(expected.decode().splitlines(True),
                                                   actual.decode().splitlines(True)))[:100]))
    return bool(failed)


if __name__ == '__main__':
    raise SystemExit(main())
