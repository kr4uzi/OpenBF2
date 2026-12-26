from pathlib import Path
import os
import struct
import subprocess
import sys
import tempfile
import time
import unittest

from recon import programs

# Asked before any test replaces subprocess, so that no replacement answers for the rest of the run.
programs.path('git')
programs.path('objdump')

PACKAGE_ROOT = Path(__file__).resolve().parents[1]


def git(root, *args):
    return subprocess.check_output([programs.path('git'), '-C', str(root), '-c', 'user.name=Fixture', '-c',
                                    'user.email=fixture@example.invalid', *args], stderr=subprocess.STDOUT).decode().strip()


class RootCase(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name).resolve()
        git(self.root, 'init', '-q')
        (self.root / '.gitignore').write_text('state/\ncache/\nref/\nexecutions.jsonl\n')
        (self.root / 'seed').write_text('seed\n')
        git(self.root, 'add', '.')
        git(self.root, 'commit', '-qm', 'fixture')
        self.commit = git(self.root, 'rev-parse', 'HEAD')
        self.configure()

    def configure(self, extra='', gates='continue', workers=2, sleep=0, jobs=3, failures=0, gate=False, attempts=3):
        (self.root / 'recon.toml').write_text(f'''[reference]
commit = "{self.commit}"
path = "ref"
[run]
gates = "{gates}"
workers = {workers}
lease_seconds = 1
max_attempts = {attempts}
[testing]
executor = "fake"
enabled = true
jobs = {jobs}
sleep = {sleep}
failures = {failures}
gate = {str(gate).lower()}
{extra}
''')

    def cli(self, *args, check=False):
        env = dict(os.environ, PYTHONPATH=str(PACKAGE_ROOT))
        result = subprocess.run([sys.executable, '-m', 'recon', '--root', str(self.root), *args],
                                capture_output=True, text=True, env=env, timeout=30)
        if check:
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result

    def start(self):
        env = dict(os.environ, PYTHONPATH=str(PACKAGE_ROOT))
        proc = subprocess.Popen([sys.executable, '-m', 'recon', '--root', str(self.root), 'run', '--test-mode'],
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, env=env)
        def cleanup():
            if proc.poll() is None:
                proc.kill()
            proc.communicate(timeout=10)
        self.addCleanup(cleanup)
        return proc

    def executions(self):
        path = self.root / 'executions.jsonl'
        return path.read_text().splitlines() if path.exists() else []

    def wait_executions(self, count):
        deadline = time.monotonic() + 10
        while len(self.executions()) < count:
            if time.monotonic() > deadline:
                self.fail('executor did not start')
            time.sleep(.02)


def make_elf(bits=32, endian='<'):
    # All fixture strings, code and symbol records are invented here.
    ident = b'\x7fELF' + bytes([1 if bits == 32 else 2, 1 if endian == '<' else 2, 1]) + bytes(9)
    pack = lambda fmt, *v: struct.pack(endian + fmt, *v)
    names = b'\0.shstrtab\0.comment\0.strtab\0.symtab\0.dynstr\0.dynamic\0.text\0'
    strings = b'\0unit.cpp\0first\0global\0weak\0unit.c\0second\0'
    comments = b'\0Compiler A\0Compiler A\0Compiler B\0'
    dynstr = b'\0libfixture.so\0'
    symfmt = 'IIIBBH' if bits == 32 else 'IBBHQQ'
    def sym(name, val, length, info, section):
        n = strings.index(name.encode() + b'\0') if name else 0
        return pack(symfmt, n, val, length, info, 0, section) if bits == 32 else pack(symfmt, n, info, 0, section, val, length)
    symbols = b''.join([sym('',0,0,0,0), sym('unit.cpp',0,0,4,0xfff1), sym('first',0x1000,4,2,7),
                        sym('unit.c',0,0,4,0xfff1), sym('second',0x1004,3,2,7),
                        sym('global',0x1007,2,0x12,7), sym('weak',0x1009,1,0x22,7)])
    blobs = [b'',names,comments,strings,symbols,dynstr,pack('II' if bits == 32 else 'QQ',1,1) + bytes(8 if bits==32 else 16),bytes(10)]
    offset = 64
    positions = []
    payload = bytearray()
    for blob in blobs:
        positions.append(offset)
        payload.extend(blob)
        offset += len(blob)
    shoff = offset
    shfmt = 'IIIIIIIIII' if bits == 32 else 'IIQQQQIIQQ'
    sections = [bytes(struct.calcsize(endian + shfmt))]
    for i, name in enumerate(['.shstrtab','.comment','.strtab','.symtab','.dynstr','.dynamic','.text'],1):
        typ = {1:3,2:1,3:3,4:2,5:3,6:6,7:1}[i]
        link = {4:3,6:5}.get(i,0)
        entsize = struct.calcsize(endian+symfmt) if i==4 else ((8 if bits==32 else 16) if i==6 else 0)
        sections.append(pack(shfmt,names.index(name.encode()),typ,6 if i==7 else 0,0x1000 if i==7 else 0,
                             positions[i],len(blobs[i]),link,5 if i==4 else 0,1,entsize))
    hdrfmt = 'HHIIIIIHHHHHH' if bits==32 else 'HHIQQQIHHHHHH'
    header = ident + pack(hdrfmt,3 if bits==64 else 2,3 if bits==32 else 62,1,0,0,shoff,0,
                         52 if bits==32 else 64,0,0,struct.calcsize(endian+shfmt),8,1)
    return header.ljust(64,b'\0') + payload + b''.join(sections)


def make_pe(bits=32):
    data = bytearray(0x800)
    data[:2] = b'MZ'
    struct.pack_into('<I',data,0x3c,0x100)
    key = 0x12345678
    rich = [0x536e6144,0,0,0,(0x60<<16)|3077,7,(0x5f<<16)|3077,2,(0x0f<<16)|3077,1]
    for i,v in enumerate(rich):
        struct.pack_into('<I',data,0x80+4*i,v^key)
    data[0xa8:0xac]=b'Rich';struct.pack_into('<I',data,0xac,key)
    data[0x100:0x104]=b'PE\0\0'
    optional_size = 224 if bits==32 else 240
    struct.pack_into('<HHIIIHH',data,0x104,0x14c if bits==32 else 0x8664,1,1234567,0,0,optional_size,2)
    opt=0x118
    struct.pack_into('<HBB',data,opt,0x10b if bits==32 else 0x20b,7,10)
    struct.pack_into('<I',data,opt+60,0x400)
    struct.pack_into('<I',data,opt+(92 if bits==32 else 108),16)
    struct.pack_into('<II',data,opt+(96 if bits==32 else 112)+8,0x1000,40)
    struct.pack_into('<8sIIIIIIHHI',data,opt+optional_size,b'.rdata\0\0',0x400,0x1000,0x400,0x400,0,0,0,0,0x40000040)
    struct.pack_into('<IIIII',data,0x400,1,0,0,0x1040,1)
    data[0x440:0x44c]=b'FIXTURE.dll\0'
    data[0x470:0x47a]=b'.?AVThing\0'
    return bytes(data)
