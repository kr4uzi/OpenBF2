import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import struct
import tarfile
from unittest.mock import patch

from recon.config import Config, ReconError
from recon.identify import ELFFile
from recon.packages import ar_members, download, read_lock, resolve, unpack_deb, Entry
from recon import toolchains
from recon.state import State
from support import RootCase, PACKAGE_ROOT


def archive(members):
    data = b'!<arch>\n'
    for name,blob in members:
        header = (name+'/').ljust(16)+'0'.ljust(12)+'0'.ljust(6)+'0'.ljust(6)+'100644'.ljust(8)+str(len(blob)).ljust(10)+'`\n'
        data += header.encode()+blob+(b'\n' if len(blob)%2 else b'')
    return data


def deb(files):
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode='w:gz') as tar:
        for name,content in files.items():
            info = tarfile.TarInfo(name)
            if isinstance(content, tuple):
                info.type = tarfile.SYMTYPE; info.linkname = content[0]
                tar.addfile(info)
            else:
                info.size = len(content); info.mode = 0o755
                tar.addfile(info, io.BytesIO(content))
    return archive([('debian-binary', b'2.0\n'), ('data.tar.gz', buf.getvalue())])


def object_elf(code=b'\x90\x11\x22\x33\x44\xc3', name='__cxa_throw', *, linked=False, reloc_type=1, relocation=True, bits=32):
    # Tiny i386 ET_REL/ET_EXEC, invented function and one relocation field.
    strings = b'\0'+name.encode()+b'\0'
    names = b'\0.shstrtab\0.text\0.strtab\0.symtab\0.rel.text\0.comment\0'
    base = 0x1000 if linked else 0
    sym = bytes(16)+struct.pack('<IIIBBH',1,base,len(code),0x12,0,2)
    rel = struct.pack('<II',base+1,(1<<8)|reloc_type) if relocation else b''
    blobs = [b'',names,code,strings,sym,rel,b'\0Fixture stamp\0']
    positions=[]; payload=b''
    for blob in blobs: positions.append(52+len(payload)); payload+=blob
    headers = bytes(40)
    for i,n in enumerate(['.shstrtab','.text','.strtab','.symtab','.rel.text','.comment'],1):
        headers+=struct.pack('<10I',names.index(n.encode()),{1:3,2:1,3:3,4:2,5:9,6:1}[i],6 if i==2 else 0,
                             base if i==2 else 0,positions[i],len(blobs[i]),3 if i==4 else 4 if i==5 else 0,
                             2 if i==5 else 1 if i==4 else 0,1,16 if i==4 else 8 if i==5 else 0)
    ident=b'\x7fELF'+bytes([1,1,1])+bytes(9)
    header=ident+struct.pack('<HHIIIIIHHHHHH',2 if linked else 1,3,1,0,0,52+len(payload),0,52,0,0,40,7,1)
    return header+payload+headers


class PackageTests(RootCase):
    def test_deb_files_links_and_script_free(self):
        data=deb({'usr/lib/test.o':b'object','usr/lib/alias.o':('/usr/lib/test.o',),'bin/busybox':b'shell'})
        root=self.root/'rootfs'; unpack_deb(data,root)
        self.assertEqual((root/'usr/lib/test.o').read_bytes(),b'object')
        self.assertEqual(os.readlink(root/'usr/lib/alias.o'),'/usr/lib/test.o')
        self.assertEqual((root/'bin/busybox').stat().st_mode & 0o777,0o755)
        with self.assertRaisesRegex(ReconError,'unsafe'):
            unpack_deb(deb({'../escape':b'x'}),root)
        with self.assertRaisesRegex(ReconError,'unsafe'):
            unpack_deb(deb({'usr/link':('../../../escape',)}),root)
        with self.assertRaisesRegex(ReconError,'truncated'):
            list(ar_members(data[:-20]))

    def test_download_cache_and_refuse_corruption(self):
        blob=b'package'; sha=hashlib.sha256(blob).hexdigest()
        entry=Entry(sha,str(len(blob)),'https://example.invalid/p.deb','fixture','1','hardy','main')
        with patch('recon.packages.retrieve',return_value=blob) as fetch:
            path=download(entry,self.root/'cache/downloads')
            self.assertEqual(download(entry,path.parent),path)
            self.assertEqual(fetch.call_count,1)
            path.write_bytes(b'bad')
            with self.assertRaisesRegex(ReconError,'mismatch'):download(entry,path.parent)
            self.assertEqual(fetch.call_count,1)

    def test_resolve_exact_suite_version_and_complete_lock(self):
        path=self.root/'lock'; path.write_text('TODO-sha256 - TODO-url fixture 1:2 hardy universe\n')
        with self.assertRaisesRegex(ReconError,'TODO'):read_lock(path)
        sha='a'*64
        data=f'Package: fixture\nVersion: 1:2\nArchitecture: i386\nSHA256: {sha}\nSize: 12\nFilename: pool/universe/f/fixture/p.deb\n\nPackage: fixture\nVersion: 1:3\nArchitecture: i386\n'.encode()+b'\nPackage: other\nMaintainer: Jos\xe9\n'
        with patch('recon.packages.retrieve',return_value=gzip.compress(data)) as fetch:
            resolve(path)
            self.assertEqual(fetch.call_args.args[0], 'https://old-releases.ubuntu.com/ubuntu/dists/hardy/universe/binary-i386/Packages.gz')
        entry=read_lock(path)[0]; self.assertEqual(entry.version,'1:2'); self.assertEqual(entry.sha256,sha)
        with patch('recon.packages.retrieve') as fetch:
            resolve(path); fetch.assert_not_called()

    def test_supplied_locks_pin_versions_and_libc(self):
        for name in ('gcc336-i386','gcc424-i386'):
            entries=read_lock(PACKAGE_ROOT/'toolchains'/name/'lock',pending=True)
            libc={e.package:e for e in entries if e.package in ('libc6','libc6-dev')}
            self.assertEqual(libc['libc6-dev'].sha256,'0fd438ae8d1a2ba27890818ddb1024b6076db91290a2bbc05c8e67e100f640da')
            self.assertEqual({e.version for e in libc.values()},{'2.7-10ubuntu4'})
            self.assertNotIn('1:3.3.6-15ubuntu6',{e.version for e in entries})


class CodeProofTests(RootCase):
    def test_init_piece_is_a_bounded_linker_fragment(self):
        data = object_elf(name='_init').replace(b'.text', b'.init')
        piece = ELFFile(data).functions()[0]
        original = ELFFile(object_elf(b'\x90\xaa\xbb\xcc\xdd\xc3\x90\x90', name='_init',
                                     linked=True, relocation=False)).functions()[0]
        self.assertTrue(piece['fragment'])
        self.assertTrue(toolchains.masked_equal(piece, original))
        ordinary = ELFFile(object_elf(name='_init')).functions()[0]
        self.assertFalse(toolchains.masked_equal(ordinary, original))

    def test_masked_relocations_and_real_difference(self):
        left=ELFFile(object_elf()).functions()[0]
        right=ELFFile(object_elf(b'\x90\xaa\xbb\xcc\xdd\xc3',linked=True,relocation=False)).functions()[0]
        self.assertTrue(toolchains.masked_equal(left,right))
        right['code']=b'\x91'+right['code'][1:]
        self.assertFalse(toolchains.masked_equal(left,right))
        unknown=ELFFile(object_elf(reloc_type=255)).functions()[0]
        self.assertFalse(toolchains.masked_equal(unknown,left))
        self.assertEqual(left['masks'],{1,2,3,4})
        self.assertFalse(toolchains.masked_equal(dict(left,code=b'',masks=set()), dict(right,code=b'',masks=set())))

    def test_archive_and_named_counts(self):
        path=self.root/'lib.a';path.write_bytes(archive([('one.o',object_elf()),('two.o',object_elf(name='absent'))]))
        values=toolchains.piece_functions(path)
        original=ELFFile(object_elf(linked=True)).functions()[0]
        r=toolchains.compare_piece(values,{'__cxa_throw':[original]})
        self.assertEqual(r['found'],['__cxa_throw']);self.assertEqual(r['equal'],['__cxa_throw'])
        self.assertEqual(r['absent'],['absent'])
        r=toolchains.compare_piece(values,{'__cxa_throw':[dict(original,code=b'changed')]})
        self.assertEqual(r['different'],['__cxa_throw'])
        self.assertEqual(toolchains.compare_piece(values,{'__cxa_throw':[original,original]})['ambiguous'],['__cxa_throw'])


class ToolchainTests(RootCase):
    def kit(self):
        source=self.root/'toolchains/fixture';source.mkdir(parents=True)
        code=b'\x90\x11\x22\x33\x44'+b'\x40'*16+b'\xc3'
        blob=object_elf(code);self.probe=self.root/'probe-fixture.o';self.probe.write_bytes(blob)
        package=deb({'usr/lib/crt1.o':blob,'usr/lib/gcc/fixture/libstdc++.a':archive([('runtime.o',blob)]),'bin/busybox':b'fixture'})
        sha=hashlib.sha256(package).hexdigest()
        downloads=self.root/'cache/downloads';downloads.mkdir(parents=True);(downloads/(sha+'.deb')).write_bytes(package)
        (source/'lock').write_text(f'{sha} {len(package)} https://example.invalid/fixture.deb fixture 1 hardy main\n')
        (source/'expect.toml').write_text('''compiler="fixture-cc"
language="c"
compiler_version="Fixture compiler"
comment="Fixture stamp"
assembler_version="Fixture assembler"
[[original]]
name="fixture"
pieces=["usr/lib/crt1.o", "usr/lib/gcc/fixture/libstdc++.a"]
''')
        (self.root/'original').write_bytes(object_elf(b'\x90\xaa\xbb\xcc\xdd'+b'\x40'*16+b'\xc3',linked=True,relocation=False))
        script=self.root/'fake-engine'
        script.write_text('#!'+__import__('sys').executable+'\n'+f'''
import json, pathlib, shutil, sys
root=pathlib.Path({str(self.root)!r})
args=sys.argv[1:]
with (root/'engine.calls').open('a') as stream: stream.write(json.dumps(args)+'\\n')
if args[:2]==['image','inspect']:
    raise SystemExit(0 if (root/'image').exists() else 1)
if args[0]=='build':
    (root/'image').write_text('built')
    raise SystemExit(0)
if args[0]=='ps':
    active=root/'fake-containers'
    if active.exists():
        for p in active.iterdir(): print(p.name)
    raise SystemExit(0)
if args[0]=='rm':
    (root/'fake-containers'/args[-1]).unlink(missing_ok=True)
    raise SystemExit(0)
if args[0]=='run':
    active=root/'fake-containers'; active.mkdir(exist_ok=True)
    name=args[args.index('--name')+1] if '--name' in args else 'unnamed-client'
    (active/name).write_text('running')
    if (root/'block-engine').exists():
        import time
        time.sleep(30)
    mount=next(a for a in args if a.endswith((':/work:rw',':/work')))
    work=pathlib.Path(mount.removesuffix(':/work:rw').removesuffix(':/work'))
    command=args[args.index('--workdir')+3:]
    if command==['fixture-cc','--version']: print('Fixture compiler')
    elif command==['as','--version']: print('Fixture assembler')
    elif command[:2]==['fixture-cc','-c']: shutil.copyfile(root/'probe-fixture.o',work/'probe.o')
    elif command==['exit-seven']: raise SystemExit(7)
    else: raise SystemExit(9)
''');script.chmod(0o755)
        (self.root/'recon.local.toml').write_text(f'[container]\nengine={json.dumps(str(script))}\n[originals]\nf="."\n[programs.fixture]\nroot="f"\nfile="original"\n')
        return Config(self.root)

    def calls(self):
        return [json.loads(line) for line in (self.root/'engine.calls').read_text().splitlines()]

    def test_setup_repeatable_and_state_disposable(self):
        c=self.kit()
        self.cli('setup','--only','toolchains','--name','fixture',check=True)
        self.assertEqual((c.root/'cache/toolchains/fixture/rootfs/bin/sh').readlink(),Path('busybox'))
        build=next(a for a in self.calls() if a[0]=='build')
        self.assertIn('--network=none',build);self.assertIn('--platform=linux/386',build)
        self.assertIn(toolchains.image_tag(c,'fixture'),build)
        self.cli('setup','--only','toolchains',check=True)
        self.assertEqual(sum(a[0]=='build' for a in self.calls()),1)
        state=State(self.root)
        self.assertEqual(state.status()['stages'][0]['state'],'done');state.close()
        for p in (self.root/'state').glob('recon.db*'):p.unlink()
        self.cli('setup','--only','toolchains',check=True)
        self.assertEqual(sum(a[0]=='build' for a in self.calls()),1)

    def test_run_mapping_arguments_and_status(self):
        c=self.kit()
        result=self.cli('toolchain','run','fixture','--','exit-seven')
        self.assertEqual(result.returncode,7,result.stdout+result.stderr)
        args=next(a for a in reversed(self.calls()) if a[0]=='run')
        self.assertIn('--network=none',args)
        self.assertEqual(args[args.index('--user')+1],f'{os.getuid()}:{os.getgid()}')
        self.assertIn(str(self.root)+':/checkout:ro',args)
        work=Path(next(a for a in args if a.endswith(':/work:rw')).removesuffix(':/work:rw'))
        self.assertTrue(work.is_relative_to(self.root/'cache/work'))
        self.assertFalse(work.exists())
        self.assertTrue(args[args.index('--name')+1].startswith(toolchains.container_prefix(c)))
        self.assertEqual(args[-1],'exit-seven')
        self.assertEqual(self.cli('toolchain', 'run', '--root', str(self.root), 'fixture', '--', 'exit-seven').returncode, 7)
        with patch('recon.toolchains.engine', return_value=__import__('subprocess').CompletedProcess([],0,'','')) as engine:
            c.data['container']['engine']='podman'
            toolchains.run(c,'fixture',['true'])
            self.assertIn('--userns=keep-id',next(a.args[1] for a in engine.call_args_list if a.args[1][0]=='run'))
            engine.reset_mock()
            c.data['container']['engine']='docker'
            toolchains.run(c,'fixture',['true'])
            self.assertNotIn('--userns=keep-id',next(a.args[1] for a in engine.call_args_list if a.args[1][0]=='run'))

    def test_proof_identity_code_static_linkage_and_failures(self):
        c=self.kit();toolchains.setup(c,'fixture')
        result=self.cli('toolchain','prove','fixture')
        self.assertEqual(result.returncode,0,result.stdout+result.stderr)
        proof=(self.root/'toolchains/fixture/proof.md').read_text()
        self.assertIn('Identity: PASS',proof);self.assertIn('Compiler-owned code: PASS',proof)
        self.assertIn('static runtime code present',proof);self.assertIn('| usr/lib/crt1.o | 1 | 1 | 0',proof)
        # A changed opcode must fail even if every identity check still passes.
        (self.root/'original').write_bytes(object_elf(b'\x91\xaa\xbb\xcc\xdd\xc3',linked=True,relocation=False))
        result=self.cli('toolchain','prove','fixture')
        self.assertEqual(result.returncode,1,result.stdout+result.stderr)
        self.assertIn('__cxa_throw',(self.root/'toolchains/fixture/proof.md').read_text())
        (self.root/'cache/toolchains/fixture/rootfs/usr/lib/crt1.o').write_bytes(b'bad')
        self.assertIn('rootfs or lock changed',self.cli('toolchain','prove','fixture').stderr)

    def test_todo_setup_refuses_before_engine(self):
        c=self.kit();path=self.root/'toolchains/fixture/lock'
        path.write_text('TODO-sha256 - TODO-url fixture 1 hardy main\n')
        result=self.cli('setup','--only','toolchains')
        self.assertEqual(result.returncode,2);self.assertIn('--resolve',result.stderr)
        self.assertFalse((self.root/'engine.calls').exists())
