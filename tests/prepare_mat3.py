"""Check all declarations from one small reference header at fixed ia32 settings."""
from hashlib import sha256
import json
import subprocess

import prepare_game as game
from recon.comparison import style
from recon.util import dumps


PINS = {
    'Mat3.h': '06ffe204505e08e56b432ec3cdf56f116491510dfea0c9d90c11e9a80012bb8f',
    'Mat3.cpp': '81cfaca466e08b2f9228aca20cb61f3f30ee4d5aa41603d4988fd77462e04a81',
}
DEST = 'cache/calibration-inputs/mat3/'
METHODS = {18277: 'setInverse', 34328: 'mult', 14114: 'fullMult', 67821: 'rotMult', 25129: 'operator*'}


def reference(name):
    blob = game.reference.REVISION+':Code/BF2/Math/'+name
    data = subprocess.check_output(['git', 'cat-file', 'blob', blob], cwd=game.ROOT)
    if sha256(data).hexdigest() != PINS[name]:
        raise ValueError('unexpected reference '+name)
    return data.decode()


def product(destination, left, by_value):
    # Expand the three-term dot products in the dedicated write order.
    body = []
    for i in range(9):
        a, b = divmod(i, 3)
        row, col = (a, b) if by_value else (b, a)
        terms = [f'rhs.m[{3*k+col}] * {left}[{3*row+k}]' for k in range(3)]
        body.append(f'    {destination}[{3*row+col}] = ' + ' + '.join(terms) + ';')
    return '\n'.join(body)+'\n'


def prepare():
    # Only the assertion syntax changes in the header. No layout overrides.
    header = game.adapt({'Mat3.h': reference('Mat3.h')}, 'Mat3.h')
    style(header, header=True)
    cpp = reference('Mat3.cpp')
    source = (game.lines(cpp, (1, 2), (5, 23), (42, 45), (47, 54), (67, 74), (76, 82))
              + product('m', 'lhs.m', False)
              + game.lines(cpp, (96, 102), (111, 114), (116, 123))
              + product('result.m', 'm', True) + game.lines(cpp, (138, 142)))
    return {'Mat3.h': header, 'Mat3.cpp': source}


def main():
    doc = json.loads((game.ROOT/'targets/bf2-linux-ia32/pilot.json').read_bytes())['profile']
    doc.update(units={'33:3809': DEST+'Mat3.cpp'}, macros=['DEDICATED=1'], includes=[DEST.rstrip("/")],
               options=['-fno-pic', '-fno-omit-frame-pointer', '-fno-strict-aliasing',
                        '-march=i686', '-fno-exceptions', '-O2'])
    for name, text in prepare().items():
        data = text.encode()
        game.publish(DEST+name, data)
        doc['pins'][DEST+name] = sha256(data).hexdigest()
    for index, name in METHODS.items():
        doc['probes'].append(dict(unit='33:3809', symbol='33:'+str(index), kind='float',
                                  evidence='Mat3::'+name+' declaration at '+game.reference.REVISION))
    game.publish('cache/mat3.json', dumps(doc).encode())


if __name__ == '__main__':
    main()
