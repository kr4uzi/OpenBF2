"""Synthetic compiler outputs for disjoint discovery and holdout studies."""
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

from match import ELF
from match_fixtures import Writer, u32
from recon import build, calibration
from recon.config import Config
from recon.util import file_hash
from support import RootCase


KINDS = ('accessor', 'call', 'constructor', 'destructor', 'float', 'loop')
SIZE = 24


def unit_text(unit, count, *, linked):
    """Every synthetic call targets the local function at offset zero."""
    text = bytearray()
    for index in range(count):
        start = len(text)
        if KINDS[index % len(KINDS)] == 'call':
            text.extend(b'\xe8'+u32(-start-5 if linked else -4))
        text.extend(b'\xb8'+u32(unit*100+index))
        text.extend(b'\x90'*(start+SIZE-1-len(text))+b'\xc3')
    return bytes(text)


class DiceCase(RootCase):
    def setUp(self):
        super().setUp()
        self.configure('[originals]\nia32="."\n[programs.test]\nroot="ia32"\nfile="linked"')
        self.config = Config(self.root)
        self.kit = 'gcc336-i386'
        self.driver = self.root/'cache/toolchains'/self.kit/'rootfs/usr/bin/g++-3.3'
        self.driver.parent.mkdir(parents=True)
        self.driver.write_bytes(b'invented driver')
        kit = self.root/'toolchains'/self.kit
        kit.mkdir(parents=True)
        (kit/'lock').write_text('fixture lock')
        (kit/'expect.toml').write_text('compiler="g++-3.3"\nlanguage="c++"\n'
                                       'compiler_version="fixture v1"\ncomment="fixture"')
        self.program = self.root/'linked'
        self.objects, self.o3, self.compiles = {}, {}, []
        self.make_images()
        self.identity = dict(kit=self.kit, image='fixture', rootfs='fixture')
        self.enterContext(patch.object(calibration.toolchains, 'run',
                                       return_value=SimpleNamespace(returncode=0, stdout='fixture v1\n')))
        self.enterContext(patch.object(build, 'kit_identity', return_value=self.identity))
        self.enterContext(patch.object(build, 'compile_step', side_effect=self.compile_step))

    def make_images(self):
        counts = (18, 18, 18, 6, 6)
        program = Writer(2)
        address = 0x1000
        linked = b''.join(unit_text(i, n, linked=True) for i, n in enumerate(counts))
        text = program.section('.text', linked, address=address, flags=6)
        program.section('.comment', b'fixture\0', flags=0)
        groups = []
        for i, count in enumerate(counts):
            name = f'unit{i}.cpp'
            (self.root/name).write_text('// synthetic input '+name+'\n')
            owner = program.symbol(name, kind=4, section=0xfff1, binding=0)
            obj = Writer(1)
            data = unit_text(i, count, linked=False)
            section = obj.section('.text', data, flags=6)
            obj.section('.comment', b'fixture\0', flags=0)
            obj.symbol(name, kind=4, section=0xfff1, binding=0)
            probes, relocations = [], []
            for j in range(count):
                kind = KINDS[j % len(KINDS)]
                symbol = f'unit{i}_{kind}_{j}'
                key = program.symbol(symbol, address, SIZE, section=text, binding=0)
                local = obj.symbol(symbol, j*SIZE, SIZE, section=section, binding=0)
                if j == 0:
                    callee = local
                if kind == 'call':
                    relocations.append((j*SIZE+1, callee, 2))
                probes.append((key, kind, symbol))
                address += SIZE
            obj.relocation(section, relocations)
            self.objects[name] = obj.build()
            # A single changed immediate per unit distinguishes the second setting.
            obj.sections[section]['data'] = data[:1]+bytes([data[1] ^ 1])+data[2:]
            self.o3[name] = obj.build()
            groups.append((owner, name, probes))
        self.program.write_bytes(program.build())
        table = ELF.read(self.program).symtab[0].table

        def manifest(units, axes):
            doc = dict(version=1, program='test', program_sha256=file_hash(self.program), kit=self.kit,
                       language='c++', macros=[], includes=[], options=['-fno-pic'], axes=axes,
                       units={}, pins={}, probes=[])
            for owner, name, probes in units:
                unit = f'{table}:{owner}'
                doc['units'][unit] = name
                doc['pins'][name] = file_hash(self.root/name)
                for index, kind, symbol in probes:
                    doc['probes'].append(dict(unit=unit, symbol=f'{table}:{index}', kind=kind,
                                              evidence='synthetic '+symbol))
            return doc

        self.discovery = manifest(groups[:3], {'tuning': [['-O2'], ['-O3']]})
        self.holdout = manifest(groups[3:], {})
        self.anchors = [self.discovery['probes'][i]['symbol']
                        for i in (0, 1, 2, 3, 18, 19, 22, 23, 36, 39, 40, 41)]

    def compile_step(self, config, kit, command, work):
        self.assertEqual(kit, self.kit)
        self.assertEqual(command[0], 'g++-3.3')
        source = command[-3]
        (work/'unit.d').write_text('unit.o: '+source+'\n')
        if '-c' in command:
            self.compiles.append(tuple(command))
            objects = self.o3 if '-O3' in command else self.objects
            (work/'unit.o').write_bytes(objects[Path(source).name])
        return SimpleNamespace(returncode=0, stdout='')
