"""Freeze a supplementary comparison of three tied discovery settings."""
from hashlib import sha256
import json
import subprocess

import prepare_dice as dice
from recon.util import digest, dumps


game = dice.game
BASE = 'cache/calibration-inputs/dice-controls'
OUTPUT = 'cache/dice-controls.json'
SETTINGS = (1, 10, 11)
SOURCE_DIGEST = 'c26d1e1f9f46dce63db0c26ad01b48fe84ab6bfbaa3cfb2960206c2c5c5923df'
MANIFEST_SHA256 = 'cf659cfcc5d4dd9b380dc1bc683762a1f9f5dbf5154a0ce8ced982790606a46c'
HEADERS = (
    'Core/ConsoleObject.h', 'Core/ConsoleObjects.h', 'Core/Debug.h', 'Core/Hash.h',
    'Core/IBase.h', 'Core/StringUtil.h', 'Game/DemoRecorder/DemoConfig.h',
    'IO/File/FileManager.h', 'IO/File/IFileSystem.h', 'IO/Stream/IStream.h',
)

# Bounded file ownership. Keep one complete constructor and destructor per
# class where available. Exclude anonymous helpers and the three methods
# whose const qualification differs between ConsoleObjects and the program.
UNITS = {
    '33:1120': ('Game/DemoRecorder/DemoConfig.cpp', [
        (18872, 'constructor', 'DemoConfig complete constructor C1 initializes strings and render options'),
        (39647, 'destructor', 'DemoConfig complete destructor D1 tears down three strings'),
        (22493, 'call', 'DemoConfig::sanityCheck checks input files for the selected mode'),
        (24531, 'float', 'DemoConfig::getFOV converts degrees and scales by inverse aspect'),
        (57423, 'float', 'DemoConfig::getAspect divides render height by width'),
        (46330, 'call', 'DemoConfig::fail builds a diagnostic and returns false'),
        (23804, 'call', 'DemoConfig stream output prints the configuration fields'),
        (49925, 'loop', 'DemoConfig stream input scans tokens and dispatches by field name'),
        (47610, 'call', 'loadDemoConfig normalizes a path, opens the file and extracts fields'),
    ]),
    '33:3867': ('Core/ConsoleObjects.cpp', [
        (53872, 'constructor', 'ConsoleObjects complete constructor C1 initializes registry containers'),
        (35300, 'container', 'ConsoleObjects::registerConsoleObjects inserts into a multimap and list'),
        (18438, 'loop', 'ConsoleObjects::unregisterConsoleObjects scans the list and erases bindings'),
        (23514, 'accessor', 'ConsoleObjects::getConsoleObjects returns the registration list'),
        (18130, 'container', 'ConsoleObjects::registerTypeConversion inserts a unique hash entry'),
    ]),
}


def prepare():
    raw, pins = {}, {}
    for name in [*HEADERS, *(name for name, _ in UNITS.values())]:
        blob = game.reference.REVISION+':'+game.reference.PREFIX+name
        data = subprocess.check_output(['git', 'cat-file', 'blob', blob], cwd=game.ROOT)
        pins[name] = sha256(data).hexdigest()
        raw[name] = data.decode('utf-8')
    if digest(pins) != SOURCE_DIGEST:
        raise ValueError('control reference inputs changed')

    # The executable owns the console registry. Keep its static definitions
    # when selecting the dedicated platform branches in game.adapt.
    console = 'Core/ConsoleObjects.cpp'
    raw[console] = raw[console].replace('#if !defined(BF2_IMAGE_AIDLL)', '#if DEDICATED')
    # The reference port's modern STL size assertions use C++11. Retain
    # the complete FileManager declaration and the external pointer. This
    # comparison makes no assertion about the port's FileManager layout.
    manager = 'IO/File/FileManager.h'
    text = raw[manager]
    raw[manager] = text[:text.index('// Layout check for this toolchain')] + text[text.index('extern FileManager*'):]
    return {name: game.adapt(raw, name) for name in raw}


def main():
    doc = json.loads((game.ROOT/'targets/bf2-linux-ia32/pilot.json').read_bytes())['profile']
    choices = list(dice.choices())
    doc.update(options=['-fno-pic'], macros=['DEDICATED=1'], includes=[BASE],
               axes={'settings': [choices[i-1] for i in SETTINGS]})
    for name, text in sorted(prepare().items()):
        data = text.encode()
        path = BASE+'/'+name
        game.publish(path, data)
        doc['pins'][path] = sha256(data).hexdigest()
    for unit, (name, probes) in UNITS.items():
        doc['units'][unit] = BASE+'/'+name
        for index, kind, observation in probes:
            doc['probes'].append(dict(unit=unit, symbol='33:'+str(index), kind=kind,
                                      evidence=observation+' in '+name+' from '+game.reference.REVISION))
    data = dumps(doc).encode()
    if sha256(data).hexdigest() != MANIFEST_SHA256:
        raise ValueError('control declaration changed')
    game.publish(OUTPUT, data)
    print(OUTPUT, len(doc['probes']), 'probes in', len(UNITS), 'units', MANIFEST_SHA256)


if __name__ == '__main__':
    main()
