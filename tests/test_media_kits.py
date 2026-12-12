"""Synthetic media and mocked containers; no compiler media or network is needed."""
import contextlib
import gzip
import hashlib
import io
import json
import lzma
import os
from pathlib import Path
import shutil
import stat
import struct
import subprocess
import tarfile
import tomllib
import unittest
from unittest.mock import patch

from recon import kits, media, kitproof, toolchains as tc
from recon.__main__ import main
from recon.lifetime import CommandInterrupted
from recon.state import Holder
from recon.util import digest
from recon.config import Config, ReconError
from recon.packages import ar_members, read_lock, unpack_deb
from support import RootCase, PACKAGE_ROOT, make_pe
import test_toolchains
from test_toolchains import archive, deb


def xz_deb(files):
    parts = list(ar_members(deb(files)))
    payload = gzip.decompress(parts[1][1])
    return archive([parts[0], ('control.tar.xz', lzma.compress(bytes(1024))), ('data.tar.xz', lzma.compress(payload))])


def coff(tool=95, build=3077, *, long_name=False, aux=0):
    name = struct.pack('<II', 0, 4) if long_name else b'@comp.id'
    symbols = struct.pack('<8sIhHBB', name, (tool << 16) | build, -1, 0, 3, aux)
    strings = b'@comp.id\0' if long_name else b''
    return struct.pack('<HHIIIHH', 0x14c, 0, 0, 20, 1, 0, 0)+symbols+struct.pack('<I', len(strings)+4)+strings


def original():
    data = bytearray(make_pe())
    key = 0x12345678
    struct.pack_into('<II', data, 0xa8, ((90 << 16) | 3077) ^ key, 1 ^ key)
    data[0xb0:0xb4] = b'Rich'
    struct.pack_into('<I', data, 0xb4, key)
    return bytes(data)


def linked_image():
    from test_coff_owned import executable
    data = bytearray(executable(b'A'*256))
    # Put the debug directory and CodeView record in the file-backed section.
    struct.pack_into('<II', data, 0x118+96+6*8, 0x1000, 28)
    record = b'RSDS'+bytes(20)+b'Z:\\work\\link-check.pdb\0'
    struct.pack_into('<IIHHIIII', data, 0x400, 0, 0, 0, 0, 2, len(record), 0x1040, 0x440)
    data[0x440:0x440+len(record)] = record
    return bytes(data)


def builtin_image():
    data = bytearray(range(128))
    data[:2] = b'MZ'
    struct.pack_into('<I', data, 60, 96)
    return bytes(data)


def pdb_image(guid=bytes(16), age=0):
    # Header, free-page map, directory block map, directory, information stream.
    data = bytearray(5*512)
    data[:32] = kitproof.PDB_SIGNATURE
    struct.pack_into('<6I', data, 32, 512, 1, 5, 16, 0, 2)
    struct.pack_into('<I', data, 2*512, 3)
    struct.pack_into('<4I', data, 3*512, 2, 0, 28, 4)
    struct.pack_into('<III16s', data, 4*512, 20000404, 123, age, guid)
    return bytes(data)


class ListingPathsTests(unittest.TestCase):
    member = 'Program Files/Microsoft Visual Studio .NET 2003/Vc7/bin/cl.exe'

    def listing(self, fields=''):
        return (f'Path = {self.member}\nFolder = -\nSize = 86016\n'
                'Packed Size = 86016\nModified = 2003-03-19 03:37:19\n'
                'Mode = \nSymbolic Link = \n'+fields+'\n')

    def test_empty_link_fields_are_regular_members(self):
        for fields in ('', 'Hard Link = \n', 'Symbolic Link =   \nHard Link = \t \n'):
            with self.subTest(fields=fields):
                self.assertEqual(media.listing_paths('7z', self.listing(fields)), [self.member])

    def test_nonempty_link_fields_name_the_member(self):
        for field in ('Symbolic Link = target', 'Hard Link = x', 'Mode = lrwxrwxrwx'):
            with self.subTest(field=field):
                with self.assertRaises(ReconError) as error:
                    media.listing_paths('7z', self.listing(field+'\n'))
                self.assertIn('archive links refused', str(error.exception))
                self.assertIn(self.member, str(error.exception))

    def test_member_blocks_keep_paths_and_fields_separate(self):
        listing = self.listing('Comment = Path = ignored\n')+'Path = second\nMode = -rw-r--r--\n\n'
        self.assertEqual(media.listing_paths('7z', listing), [self.member, 'second'])
        with self.assertRaisesRegex(ReconError, 'archive links refused: second$'):
            media.listing_paths('7z', self.listing()+'Path = second\nHard Link = x\n\n')


class MediaKitTests(RootCase):
    def create(self):
        self.calls = []
        self.version_bad = None
        self.probe_bad = None
        self.probe_build_bad = None
        self.extraction_bad = None
        self.probe_link = False
        self.probe_exit = None
        self.version_exit = None
        self.version_streams = {}
        self.engine_kwargs = []
        self.kit_sources = {}
        self.canonical_members = {}
        self.config = Config(self.root)
        self.config.data['container']['engine'] = 'podman'
        self.config.data['programs'] = {}
        self.config.data['originals'] = {'fixtures': '.'}
        self.config.data['media'] = {}
        for name in ('unpack-tools', 'msvc1310'):
            source = self.root/'toolchains'/name
            source.mkdir(parents=True)
            for filename in ('expect.toml',):
                shutil.copyfile(PACKAGE_ROOT/'toolchains'/name/filename, source/filename)
            # Keep declarations, using a small synthetic package closure.
            real = read_lock(PACKAGE_ROOT/'toolchains'/name/'lock')
            if name == 'msvc1310':
                retained = {'busybox-static', 'libz-mingw-w64', 'wine', 'dxsdk'}
                text = (source/'expect.toml').read_text()
                for entry in real:
                    if entry.package not in retained:
                        text = text.replace('[kit.entries."'+entry.package+'"]\nkind = "package"\n\n', '')
                (source/'expect.toml').write_text(text)
                real = [e for e in real if e.package in retained]
            lines = []
            for entry in real:
                content = xz_deb({'usr/bin/busybox': b'shell'}) if entry.package == 'busybox-static' else xz_deb({'usr/i686-w64-mingw32/lib/zlib1.dll': builtin_image()}) if entry.package == 'libz-mingw-w64' else b'download-'+entry.package.encode() if entry.package == 'dxsdk' else xz_deb({})
                sha = hashlib.sha256(content).hexdigest()
                downloads = self.root/'cache/downloads'; downloads.mkdir(parents=True, exist_ok=True)
                (downloads/(sha+'.deb')).write_bytes(content)
                lines.append(f'{sha} {len(content)} https://example.invalid/{entry.package} {entry.package} 1 - -\n')
            (source/'lock').write_text(''.join(lines))
        source = self.root/'toolchains/msvc1310'
        description = source/'expect.toml'
        identity, setup = description.read_text().split('[kit]', 1)
        description.write_text(''.join(line for line in identity.splitlines(keepends=True)
                                       if not line.startswith(('pieces =', 'library =', 'entry =', 'import_libraries =')))+'[kit]'+setup)
        self.kit = kits.load(source, read_lock(source/'lock'))
        for name in ('disc1', 'disc2', 'installer', 'dxsdk', 'dxsdk-outer'):
            path = self.root/'fixtures'/name; path.mkdir(parents=True)
            self.kit_sources[name] = path
        for index, spec in enumerate(self.kit['select']):
            member = spec.get('path', spec.get('prefix', '')+f'file{index}.h')
            self.canonical_members[member.casefold()] = member
            path = self.kit_sources[spec['source']]/member
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(('file '+str(index)).encode())
        sys = self.kit_sources['disc1']/'Program Files/Microsoft Visual Studio .NET 2003/Vc7/include/sys/types.h'
        sys.parent.mkdir(); sys.write_bytes(b'sys header')
        (self.kit_sources['disc1']/'vs_setup.msi').write_bytes(b'msi')
        (self.kit_sources['dxsdk-outer']/'dxsdk.exe').write_bytes(b'dx archive')
        for name in ('disc1', 'disc2'):
            self.config.data['media']['vs2003_'+name] = str(self.kit_sources[name])
        for name in ('bf2-client','bf2-w32ded'):
            (self.root/name).write_bytes(original())
            self.config.data['programs'][name] = {'root': 'fixtures', 'file': name}
        self.expected = tomllib.loads((source/'expect.toml').read_text())
        # Some hosts merge Include/include directories. Retain the archive's
        # member spellings in this fixture while using real files for no-follow I/O.
        actual_inventory = media.inventory
        def inventory(path):
            return [self.canonical_members.get(p.casefold(), p) for p in actual_inventory(path)]
        inventory_patch = patch('recon.media.inventory', side_effect=inventory)
        inventory_patch.start(); self.addCleanup(inventory_patch.stop)
        self.engine_patch = patch('recon.toolchains.engine', side_effect=self.engine)
        self.engine_patch.start(); self.addCleanup(self.engine_patch.stop)
        tc.setup(self.config, 'unpack-tools')
        return self.config

    def engine(self, config, args, **kwargs):
        self.calls.append(args)
        self.engine_kwargs.append(kwargs)
        code = 0
        output = ''
        error = ''
        if args[0] == 'exec':
            start = next(a for a in reversed(self.calls[:-1]) if a[0] == 'run' and '-d' in a)
            work = Path(next(a.removesuffix(':/work:rw') for a in start if a.endswith(':/work:rw')))
            command = args[4:]
        elif args[0] == 'run' and '-d' in args:
            return subprocess.CompletedProcess(args, 0, b'container', b'')
        if args[0] in ('run', 'exec'):
            if args[0] == 'run':
                work = Path(next(a.removesuffix(':/work:rw') for a in args if a.endswith(':/work:rw')))
            if args[0] == 'run':
                command = args[args.index('--workdir')+3:]
            if command[0] in ('7z', 'msiextract') and '--mount' in args:
                mount = args[args.index('--mount')+1]
                source = Path(mount.split('src=',1)[1].split(',dst=',1)[0])
                input_path = source/command[-1].removeprefix('/source/') if source.is_dir() else source
                if command[0] == 'msiextract':
                    tree = self.kit_sources['installer']
                elif input_path.name == 'dxsdk.exe':
                    tree = self.kit_sources['dxsdk']
                elif input_path.name.startswith('disc'):
                    tree = self.kit_sources[input_path.stem]
                else:
                    tree = self.kit_sources['dxsdk-outer']
                files = media.inventory(tree)
                if command[1] in ('l', '-l'):
                    if self.extraction_bad in ('..', 'backslash', 'absolute', 'nul', 'duplicate', 'listed-link'):
                        bad = {'..': '../escape', 'backslash': 'bad\\name', 'absolute': '/escape', 'nul': 'a\0b', 'duplicate': files[0], 'listed-link': 'alias'}[self.extraction_bad]
                        files.append(bad)
                    output = ('\n\n' if command[0] == '7z' else '\n').join(
                        ('Path = '+s+'\nMode = \nSymbolic Link = ' if command[0] == '7z' else s) for s in files)
                    if self.extraction_bad == 'listed-link':
                        output += '\nSymbolic Link = /etc/passwd'
                else:
                    destination = work
                    shutil.copytree(tree, destination, dirs_exist_ok=True)
                    if self.extraction_bad == 'sibling':
                        (work/'outside').write_bytes(b'outside')
                    elif self.extraction_bad == 'sibling-link':
                        (work/'outside').symlink_to('/outside')
                    elif self.extraction_bad == 'link':
                        (destination/'alias').symlink_to('/outside')
                    elif self.extraction_bad == 'fifo':
                        os.mkfifo(destination/'fifo')
                    elif self.extraction_bad == 'unlisted':
                        (destination/'extra').write_bytes(b'unlisted')
            elif command in self.kit['runner']['prepare'] or command == self.kit['runner']['shutdown']:
                pass
            elif command[0] == 'wine':
                version = next((s for s in self.expected['version'] if s['command'] == command), None)
                if version:
                    output = ('changed' if self.version_bad == version['name'] else version['expected'])+'\r\nextra\n'
                    if version['name'] in ('ml.exe', 'cl.exe'):
                        error, output = output, 'usage: ML [ options ] filelist [ /link linkoptions]\n'
                    output, error = self.version_streams.get(version['name'], (output, error))
                    code = version['exits'][0] if self.version_exit is None else self.version_exit
                elif command == self.expected['link_check']['compile']:
                    (work/'link-check.obj').write_bytes(coff())
                    (work/'link-compile.pdb').write_bytes(pdb_image(guid=b'C'*16))
                elif command == self.expected['link_check']['link']:
                    (work/'link-check.exe').write_bytes(linked_image())
                    (work/'link-check.pdb').write_bytes(pdb_image())
                else:
                    filename = command[-1]
                    language, tool = ('asm',15) if filename.endswith('.asm') else ('c++',96) if filename.endswith('.cpp') else ('c',95)
                    objectname = next(s[3:] for s in command if s.startswith('/Fo'))
                    if self.probe_link:
                        (work/objectname).symlink_to(self.root/'bf2-client')
                    else:
                        (work/objectname).write_bytes(coff(tool+1 if self.probe_bad == language else tool, 3078 if self.probe_build_bad == language else 3077))
                    if self.probe_exit == language:
                        code = 2
            else:
                versions = tomllib.loads((self.root/'toolchains/unpack-tools/expect.toml').read_text())['version']
                spec = next(s for s in versions if s['command'] == command)
                code = 0 if self.version_exit is None else self.version_exit
                output = ('changed' if self.version_bad == spec['name'] else spec['expected'])+'\n'
                if spec.get('first_nonempty'):
                    output = '\n\n'+output.rstrip()+' : fixture\r\n'
        if kwargs.get('stderr') == subprocess.STDOUT:
            output, error = output+error, None
        return subprocess.CompletedProcess(args, code, output, error)

    def resolve_build(self):
        tc.setup(self.config, 'msvc1310', resolve_pending=True)
        tc.setup(self.config, 'msvc1310')

    def test_each_helper_has_private_output_and_readonly_input(self):
        self.create()
        for disc in ('disc1', 'disc2'):
            image = self.root/(disc+'.iso'); image.write_bytes(b'image')
            self.config.data['media']['vs2003_'+disc] = str(image)
        actual = self.engine
        seen = []
        attempts = []
        def reader(config, args, **kwargs):
            if args[0] == 'run':
                work = Path(next(a[:-len(':/work:rw')] for a in args if a.endswith(':/work:rw')))
                self.assertFalse(list(work.iterdir()))
                self.assertNotIn(work, seen)
                self.assertFalse(any('/checkout:' in a for a in args))
                mounts = [args[i+1] for i, a in enumerate(args) if a == '--mount']
                self.assertEqual(len(mounts), 1)
                self.assertTrue(mounts[0].endswith(',readonly'))
                # Execute attempted edits/deletes through a mount-aware reader.
                # Read-only input paths and invisible earlier output both refuse.
                def attempt(action, target):
                    visible = [(work, True)]
                    for mount in mounts:
                        host = Path(mount.split('src=',1)[1].split(',dst=',1)[0])
                        visible.append((host, not mount.endswith(',readonly')))
                    writable = any(allowed and (target == host or host in target.parents)
                                   for host, allowed in visible)
                    if not writable:
                        raise PermissionError('reader cannot write earlier source')
                    if action == 'edit': target.write_bytes(b'changed')
                    else: target.unlink()
                for earlier in seen:
                    for member in media.inventory(earlier):
                        for action in ('edit', 'delete'):
                            with self.assertRaises(PermissionError):
                                attempt(action, earlier/member)
                            attempts.append(action)
                seen.append(work)
            return actual(config, args, **kwargs)
        with patch('recon.toolchains.engine', side_effect=reader):
            tc.setup(self.config,'msvc1310',resolve_pending=True)
        self.assertIn('edit', attempts); self.assertIn('delete', attempts)

    def test_listed_selected_member_must_be_extracted(self):
        self.create()
        actual = self.engine
        def reader(config, args, **kwargs):
            result = actual(config, args, **kwargs)
            if args[0] == 'run' and 'msiextract' in args and '-C' in args:
                work = Path(next(a.removesuffix(':/work:rw') for a in args if a.endswith(':/work:rw')))
                member = media.inventory(work)[0]
                (work/member).unlink()
                self.missing_member = member
            return result
        with patch('recon.toolchains.engine', side_effect=reader), self.assertRaisesRegex(ReconError, 'listed selected member missing') as error:
            tc.setup(self.config, 'msvc1310', resolve_pending=True)
        self.assertIn(self.missing_member, str(error.exception))

    def test_resolve_requires_each_selection_to_match(self):
        self.create()
        for path in self.kit_sources['dxsdk'].rglob('*'):
            if path.is_file(): path.unlink()
        (self.kit_sources['dxsdk']/'unselected').write_bytes(b'x')
        with self.assertRaisesRegex(ReconError, 'selection matched no files'):
            tc.setup(self.config, 'msvc1310', resolve_pending=True)

    def test_version_cr_in_declared_and_merged_streams(self):
        self.create(); self.resolve_build()
        for spec in self.expected['version']:
            banner = spec['expected']
            middle = len(banner)//2
            value = banner[:middle]+'\r'+banner[middle:]+'\r\n'
            self.version_streams[spec['name']] = ('', value) if spec.get('stream') == 'stderr' else (value, '')
        tc.prove(self.config, 'msvc1310')
        self.assertIn('Identity: PASS', (self.root/'toolchains/msvc1310/proof.md').read_text())
        self.assertTrue(all(not k.get('text') for k in self.engine_kwargs if k.get('stdout') == subprocess.PIPE))

    def test_xz_package_and_same_confinement(self):
        unpack_deb(xz_deb({'usr/a':b'fixture'}),self.root/'root')
        self.assertEqual((self.root/'root/usr/a').read_bytes(),b'fixture')
        for name in ('../escape','a\\b','/absolute'):
            with self.subTest(name=name), self.assertRaises(ReconError):
                unpack_deb(xz_deb({name:b'bad'}),self.root/'root')
        bad=xz_deb({'usr/link':('../../escape',)})
        with self.assertRaises(ReconError):
            unpack_deb(bad,self.root/'root')
        parts=list(ar_members(xz_deb({})))
        with self.assertRaisesRegex(ReconError,'one data'):
            unpack_deb(archive(parts+[('data.tar.gz',gzip.compress(bytes(1024)))]),self.root/'root')

    def test_declared_links_only_fill_missing_and_validate_complete_walk(self):
        root=self.root/'root';root.mkdir();(root/'usr/bin').mkdir(parents=True)
        (root/'usr/bin/provided').write_bytes(b'provided')
        kits.add_links(root, {'bin':'usr/bin','usr/bin/sh':'busybox','bin/provided':'wrong'})
        self.assertEqual((root/'bin').readlink(),Path('usr/bin'))
        self.assertEqual((root/'usr/bin/sh').readlink(),Path('busybox'))
        self.assertEqual((root/'usr/bin/provided').read_bytes(),b'provided')
        for links in ({'bad':'../../escape'}, {'cycle':'cycle'}, {'a':'b','b':'a'}, {'usr/bin/over':'/../../escape'}):
            with self.subTest(links=links), self.assertRaises(ReconError):
                kits.add_links(root,links)
            for name in links:
                (root/name).unlink(missing_ok=True)

    def test_tool_image_identity_and_not_applicable(self):
        c=self.create()
        self.assertEqual(tc.prove(c,'unpack-tools'),0)
        report=(self.root/'toolchains/unpack-tools/proof.md').read_text()
        self.assertIn('Every lock entry verified (24 downloads).',report)
        self.assertNotIn('media',report.lower())
        for spec in tomllib.loads((self.root/'toolchains/unpack-tools/expect.toml').read_text())['version']:
            actual = spec['expected']+(' : fixture' if spec.get('first_nonempty') else '')
            self.assertIn(f'- {spec["name"]}: PASS; observed `{actual}`, expected `{spec["expected"]}`.', report)
        self.assertIn('NOT APPLICABLE (tool image)',report)
        self.assertNotIn('compiler-owned code PASS',report)
        self.version_exit=1
        self.assertEqual(tc.prove(c,'unpack-tools'),1)
        self.version_exit=0
        for name in ('7z','msiextract','cabextract'):
            self.version_bad=name
            self.assertEqual(tc.prove(c,'unpack-tools'),1)
            self.assertIn('Identity: FAIL',(self.root/'toolchains/unpack-tools/proof.md').read_text())

    def test_real_descriptions_and_facts_prefixes(self):
        c=self.create()
        selected=media.select(self.kit,self.kit_sources)
        self.assertEqual(len(selected),15)
        self.assertIn('include/sys/types.h',selected)
        self.assertTrue(any(':' in row[3] and '|' in row[3] for row in selected.values()))
        helper=read_lock(PACKAGE_ROOT/'toolchains/unpack-tools/lock')
        msvc=read_lock(PACKAGE_ROOT/'toolchains/msvc1310/lock')
        self.assertTrue(any(e.package == 'busybox-static' for e in msvc))
        self.assertEqual(len(helper),24)

    def test_kinds_validation_and_input_binding(self):
        c=self.create();source=self.root/'toolchains/msvc1310'
        good=(source/'expect.toml').read_text()
        for text in (good.replace('kind = "archive"','kind = "unknown"'),
                     good.replace('source = "usr/i686-w64-mingw32/lib/zlib1.dll"','source = "../escape"'),
                     good.replace('kind = "wine-builtin"','kind = "unknown"'),good.replace('[kit.entries."wine"]','[kit.entries.other]')):
            (source/'expect.toml').write_text(text)
            with self.assertRaises(ReconError):
                kits.load(source,read_lock(source/'lock'))
        (source/'expect.toml').write_text(good)
        self.resolve_build()
        tag=tc.image_tag(c,'msvc1310')
        marker=json.loads((self.root/'cache/toolchains/msvc1310/built.json').read_text())
        self.assertEqual(set(marker['inputs']),{'lock','expect.toml','media.lock'})
        for name in ('lock','expect.toml','media.lock'):
            path=source/name;before=path.read_bytes();path.write_bytes(before+b'\n')
            self.assertNotEqual(tc.image_tag(c,'msvc1310'),tag)
            with self.assertRaisesRegex(ReconError,'changed'):
                tc.check_install(c,'msvc1310')
            path.write_bytes(before)

    def test_resolve_writes_sorted_lock_without_compiler_build(self):
        c=self.create()
        with self.assertRaisesRegex(ReconError,'media.lock missing'):
            tc.setup(c,'msvc1310')
        self.assertEqual(sum(a[0]=='build' for a in self.calls),1)
        with contextlib.redirect_stdout(io.StringIO()) as out:
            tc.setup(c,'msvc1310',resolve_pending=True)
        self.assertIn('review and commit',out.getvalue())
        path=self.root/'toolchains/msvc1310/media.lock'
        data=path.read_bytes()
        self.assertEqual(len(media.read_lock(path)),15)
        self.assertEqual(sum(a[0]=='build' for a in self.calls),1)
        self.assertFalse((self.root/'cache/toolchains/msvc1310/built.json').exists())
        tc.setup(c,'msvc1310',resolve_pending=True)
        self.assertEqual(path.read_bytes(),data)
        self.assertFalse(list((self.root/'cache/work').glob('extract-*')))

    def test_build_contents_modes_and_offline_helper_arguments(self):
        c=self.create();self.resolve_build()
        root=self.root/'cache/toolchains/msvc1310/rootfs'
        self.assertEqual((root/'usr/bin/wine').readlink(),Path('wine-stable'))
        self.assertEqual((root/'usr/lib/i386-linux-gnu/wine/i386-windows/zlib1.dll').stat().st_size,128)
        self.assertEqual(stat.S_IMODE((root/'tmp').stat().st_mode),0o1777)
        self.assertEqual((root/'bin').readlink(),Path('usr/bin'))
        self.assertFalse((root/'dxsdk').exists())
        for path in (root/'opt/msvc1310').rglob('*'):
            if path.is_file():
                self.assertEqual(stat.S_IMODE(path.stat().st_mode),0o644)
        for args in self.calls:
            if args[0]=='run':
                self.assertIn('--network=none',args);self.assertIn('--pull=never',args)
                self.assertIn('--read-only',args)
                self.assertIn('readonly',args[args.index('--mount')+1])
                self.assertIn('--name',args);self.assertIn('--userns=keep-id',args)
        builds=[a for a in self.calls if a[0]=='build']
        self.assertEqual(len(builds),2)
        for args in builds:
            self.assertIn('--network=none',args);self.assertIn('--platform=linux/386',args)
        before=len(builds);tc.setup(c,'msvc1310')
        self.assertEqual(sum(a[0]=='build' for a in self.calls),before)
        tmp=root/'tmp';old=tc.root_hash(root);tmp.chmod(0o777)
        self.assertNotEqual(tc.root_hash(root),old)

    def test_selection_merges_prefixes_and_rejects_duplicates_and_case(self):
        self.create()
        selected=media.select(self.kit,self.kit_sources)
        self.assertEqual(sum(d.startswith('psdk/include/') for d in selected),2)
        first=self.kit['select'][0]
        for change in ('duplicate','case','file-parent'):
            kit=dict(self.kit,select=list(self.kit['select']))
            if change=='duplicate':
                kit['select'].append(first)
            else:
                member=next(iter(media.inventory(self.kit_sources[first['source']])))
                dest=next(iter(selected))
                kit['select'].append({'source':first['source'],'path':member,'destination':dest.upper() if change=='case' else dest+'/child'})
            with self.subTest(change=change),self.assertRaisesRegex(ReconError,'destination'):
                media.select(kit,self.kit_sources)

    def test_verify_missing_extra_different_before_build_and_truncated_listing(self):
        self.create();self.resolve_build()
        source=self.kit_sources['disc1']/'Program Files/Microsoft Visual Studio .NET 2003/Vc7/include'
        target=source/'sys/types.h';old=target.read_bytes()
        builds=sum(a[0]=='build' for a in self.calls)
        for label in ('missing','different','extra'):
            if label=='missing':target.unlink()
            elif label=='different':target.write_bytes(b'changed')
            else:(source/'extra.h').write_bytes(b'extra')
            with self.subTest(label=label),self.assertRaisesRegex(ReconError,label+': .*'):
                tc.setup(self.config,'msvc1310')
            target.write_bytes(old);(source/'extra.h').unlink(missing_ok=True)
        self.assertEqual(sum(a[0]=='build' for a in self.calls),builds)
        locked=media.read_lock(self.root/'toolchains/msvc1310/media.lock')
        many={f'extra/{i:02}':('a'*64,'0','disc1','x',f'extra/{i:02}') for i in range(25)}
        with self.assertRaisesRegex(ReconError,'40 paths; first 20') as error:
            media.compare(locked,many)
        self.assertEqual(len(str(error.exception).splitlines()),21)

    def test_hostile_helper_output_and_cleanup(self):
        self.create()
        for bad in ('..','backslash','absolute','nul','duplicate','listed-link','link','fifo','unlisted','sibling','sibling-link'):
            self.extraction_bad=bad
            with self.subTest(bad=bad),self.assertRaises(ReconError):
                tc.setup(self.config,'msvc1310',resolve_pending=True)
            self.assertFalse(list((self.root/'cache/work').glob('extract-*')))
        self.assertFalse((self.root/'toolchains/msvc1310/media.lock').exists())
        self.assertTrue(any(a[0]=='rm' for a in self.calls))
        with self.assertRaises(ReconError):
            media.listing_paths('7z','Path = folder/../escape')
        with self.assertRaises(ReconError):
            media.listing_paths('msiextract','x\\y')

    def test_images_use_helper_and_media_folders_are_not_required(self):
        self.create()
        for disc in ('disc1','disc2'):
            image=self.root/(disc+'.iso');image.write_bytes(b'image')
            self.config.data['media']['vs2003_'+disc]=str(image)
        self.resolve_build()
        self.assertTrue(any('/source/disc1.iso' in a for args in self.calls for a in args))
        self.assertTrue(any('/source/disc2.iso' in a for args in self.calls for a in args))
        self.assertEqual(len(media.read_lock(self.root/'toolchains/msvc1310/media.lock')),15)

    def test_helper_required_media_config_and_cycles(self):
        self.create()
        marker=self.root/'cache/toolchains/unpack-tools/built.json'
        old=marker.read_bytes();marker.unlink()
        with self.assertRaisesRegex(ReconError,'setup'):
            tc.setup(self.config,'msvc1310',resolve_pending=True)
        marker.write_bytes(old)
        self.config.data['media']['vs2003_disc1']=''
        with self.assertRaisesRegex(ReconError,'media.vs2003_disc1'):
            tc.setup(self.config,'msvc1310',resolve_pending=True)
        cycle={'sources':{'a':{'source':'b'},'b':{'source':'a'}}}
        with self.assertRaisesRegex(ReconError,'cyclic'):
            media.extract_sources(self.config,cycle,{},self.root)

    def test_identity_complete_and_pending_report_exit(self):
        self.create();self.resolve_build()
        with contextlib.redirect_stdout(io.StringIO()) as out:
            status=tc.prove(self.config,'msvc1310')
        self.assertEqual(status,1)
        self.assertEqual(out.getvalue().splitlines()[-1],'msvc1310: identity PASS; compiler-owned code pending; link check PASS')
        report=(self.root/'toolchains/msvc1310/proof.md').read_text()
        self.assertIn('Identity: PASS',report);self.assertIn('Compiler-owned code: PENDING',report)
        self.assertIn('4 downloads',report);self.assertIn('15 files',report)
        self.assertIn('Link check: PASS',report)
        self.assertIn('ml.exe (stderr): PASS',report)
        for label in ('cl.exe','ml.exe','lib.exe','link.exe','c @comp.id','c++ @comp.id','asm @comp.id','bf2-client build-tool records','bf2-w32ded build-tool records'):
            if label.endswith('.exe'):
                spec = next(s for s in self.expected['version'] if s['name'] == label)
                label += ' ('+spec['stream']+')'
            self.assertIn(label+': PASS',report)
        self.assertNotIn('Compiler-owned code: PASS',report)
        self.assertTrue(any(k.get('stderr') == subprocess.STDOUT and k.get('stdout') == subprocess.PIPE for k in self.engine_kwargs))
        self.version_exit = 2
        self.assertEqual(tc.prove(self.config,'msvc1310'),1)
        self.assertIn('Identity: FAIL',(self.root/'toolchains/msvc1310/proof.md').read_text())
        self.assertFalse(list((self.root/'cache/work').glob('proof-*')))

    def test_identity_each_banner_and_object_id_failure(self):
        self.create();self.resolve_build()
        for name in ('cl.exe','ml.exe','lib.exe','link.exe'):
            self.version_bad=name
            with self.subTest(name=name):
                self.assertEqual(tc.prove(self.config,'msvc1310'),1)
                report=(self.root/'toolchains/msvc1310/proof.md').read_text()
                label = name+' ('+next(s['stream'] for s in self.expected['version'] if s['name'] == name)+')'
                self.assertIn(label+': FAIL',report);self.assertIn('Identity: FAIL',report)
        self.version_bad=None
        for name in ('c','c++','asm'):
            self.probe_bad=name
            with self.subTest(name=name):
                self.assertEqual(tc.prove(self.config,'msvc1310'),1)
                self.assertIn(name+' @comp.id: FAIL',(self.root/'toolchains/msvc1310/proof.md').read_text())
        self.probe_bad=None
        for language in ('c','c++','asm'):
            self.probe_build_bad=language
            self.assertEqual(tc.prove(self.config,'msvc1310'),1)
            self.assertIn(language+' @comp.id: FAIL',(self.root/'toolchains/msvc1310/proof.md').read_text())
        self.probe_build_bad=None
        for language in ('c','c++','asm'):
            self.probe_exit=language
            self.assertEqual(tc.prove(self.config,'msvc1310'),1)
            self.assertIn(language+' @comp.id: FAIL',(self.root/'toolchains/msvc1310/proof.md').read_text())
        self.probe_exit=None;self.probe_link=True
        self.assertEqual(tc.prove(self.config,'msvc1310'),1)
        self.assertIn('regular file',(self.root/'toolchains/msvc1310/proof.md').read_text())

    def test_declared_version_stream_ignores_the_other_stream(self):
        self.create()
        source = self.root/'toolchains/msvc1310/expect.toml'
        original_text = source.read_text()
        banner = next(s['expected'] for s in self.expected['version'] if s['name'] == 'lib.exe')+'\r\n'
        for stream in ('stdout', 'stderr'):
            source.write_text(original_text.replace('name = "lib.exe"\nstream = "stdout"', f'name = "lib.exe"\nstream = "{stream}"'))
            self.resolve_build()
            for correct in (True, False):
                selected, other = (banner, 'wrong\n') if correct else ('wrong\n', banner)
                self.version_streams['lib.exe'] = (selected, other) if stream == 'stdout' else (other, selected)
                with self.subTest(stream=stream, correct=correct):
                    self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)
                    report = (source.parent/'proof.md').read_text()
                    self.assertIn(f'lib.exe ({stream}): '+('PASS' if correct else 'FAIL'), report)
                    self.assertIn('Identity: '+('PASS' if correct else 'FAIL'), report)
            self.assertTrue(any(k.get('stdout') == subprocess.PIPE and k.get('stderr') == subprocess.PIPE and not k.get('text') for k in self.engine_kwargs))

    def test_undeclared_version_stream_keeps_merged_output(self):
        self.create()
        self.assertEqual({s['name']: s.get('stream') for s in self.expected['version']},
                         {'cl.exe': 'stderr', 'ml.exe': 'stderr', 'lib.exe': 'stdout', 'link.exe': 'stdout'})
        source = self.root/'toolchains/msvc1310/expect.toml'
        text = source.read_text()
        text = text.replace('stream = "stderr"\n', '').replace('stream = "stdout"\n', '')
        source.write_text(text)
        for spec in self.expected['version']:
            spec.pop('stream', None)
            if 'stream' not in spec:
                self.version_streams[spec['name']] = ('', spec['expected']+'\r\n')
        self.resolve_build()
        self.assertEqual(tc.prove(self.config, 'msvc1310'), 1)
        report = (self.root/'toolchains/msvc1310/proof.md').read_text()
        self.assertIn('Identity: PASS', report)
        for spec in self.expected['version']:
            if 'stream' not in spec:
                self.assertIn(f'- {spec["name"]}: PASS; observed `{spec["expected"]}`, expected `{spec["expected"]}`.', report)

    def test_unknown_version_stream_is_an_owned_configuration_error(self):
        self.create()
        source = self.root/'toolchains/unpack-tools/expect.toml'
        original_text = source.read_text()
        for value in ('"combined"', '17', '["stderr"]'):
            source.write_text(original_text.replace('name = "msiextract"', f'name = "msiextract"\nstream = {value}'))
            with self.subTest(value=value), contextlib.redirect_stderr(io.StringIO()) as error:
                self.assertEqual(main(['--root', str(self.root), 'toolchain', 'prove', 'unpack-tools']), 2)
                self.assertIn('recon: proof: msiextract: stream must be stdout or stderr', error.getvalue())
                self.assertNotIn('Traceback', error.getvalue())

    def test_original_record_each_tool_and_each_original_failure(self):
        self.create();self.resolve_build()
        for program in ('bf2-client','bf2-w32ded'):
            path=self.root/program
            for index in range(4):
                data=bytearray(original())
                # Each Rich ident starts at 0x90; change just its build.
                ident,=struct.unpack_from('<I',data,0x90+index*8)
                struct.pack_into('<I',data,0x90+index*8,ident^1)
                path.write_bytes(data)
                with self.subTest(program=program,index=index):
                    self.assertEqual(tc.prove(self.config,'msvc1310'),1)
                    self.assertIn(program+' build-tool records: FAIL',(self.root/'toolchains/msvc1310/proof.md').read_text())
                path.write_bytes(original())

    def test_download_and_media_identity_checks_reject_tampering(self):
        self.create();self.resolve_build()
        for entry in read_lock(self.root/'toolchains/msvc1310/lock'):
            path=self.root/'cache/downloads'/(entry.sha256+'.deb');old=path.read_bytes();path.write_bytes(old+b'changed')
            with self.subTest(entry=entry.package),self.assertRaisesRegex(ReconError,'checksum/size'):
                tc.prove(self.config,'msvc1310')
            path.write_bytes(old)
        root=self.root/'cache/toolchains/msvc1310/rootfs'
        first=next((root/'opt/msvc1310').rglob('*.h'));first.write_bytes(b'changed')
        # Even a self-consistent tree hash cannot excuse disagreement with media.lock.
        marker=self.root/'cache/toolchains/msvc1310/built.json'
        record=json.loads(marker.read_text());record['rootfs']=tc.root_hash(root);marker.write_text(json.dumps(record))
        with self.assertRaisesRegex(ReconError,'different'):
            tc.prove(self.config,'msvc1310')

    def test_coff_bounds_unique_absolute_and_long_names(self):
        for tool in (95,96,15):
            for long_name in (False,True):
                self.assertEqual(kitproof.comp_id(coff(tool,long_name=long_name)),(tool,3077))
        for data in (b'',coff()[:-1],coff(aux=1),coff().replace(b'@comp.id',b'otherone')):
            with self.assertRaises(ReconError):
                kitproof.comp_id(data)
        data=bytearray(coff());struct.pack_into('<h',data,32,1)
        with self.assertRaisesRegex(ReconError,'absolute'):
            kitproof.comp_id(data)
        data=bytearray(coff(long_name=True));struct.pack_into('<I',data,24,100)
        with self.assertRaisesRegex(ReconError,'symbol name'):
            kitproof.comp_id(data)

    def test_media_lock_malformed_and_regular_reads(self):
        path=self.root/'media.lock'
        for data in ('bad\n','g'*64+'\t1\tdisc1\tx\tx\n','a'*64+'\t1\tdisc1\t../escape\tx\n',
                     'a'*64+'\t1\tdisc1\tx\tx\n'+'a'*64+'\t1\tdisc1\tx\tx\n'):
            path.write_text(data)
            with self.assertRaises(ReconError):
                media.read_lock(path)
        (self.root/'file').write_bytes(b'plain')
        (self.root/'alias').symlink_to('file')
        os.mkfifo(self.root/'fifo')
        (self.root/'dir').symlink_to('.')
        for name in ('alias','fifo','dir/file','../file','bad\\name'):
            with self.subTest(name=name),self.assertRaises(ReconError):
                with media.open_regular(self.root,name) as stream:
                    stream.read()

    def test_cli_pending_status_and_missing_original_error(self):
        self.create();self.resolve_build()
        with patch('recon.__main__.Config',return_value=self.config), contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(main(['toolchain','prove','msvc1310']),1)
        self.assertEqual(out.getvalue().splitlines()[-1],'msvc1310: identity PASS; compiler-owned code pending; link check PASS')
        path=self.root/'toolchains/msvc1310/expect.toml'
        expected=path.read_text()
        # A malformed original must fail before stale setup metadata obscures it.
        path.write_text(expected.replace('name = "bf2-client"','name = 1'))
        with patch('recon.__main__.Config',return_value=self.config), contextlib.redirect_stderr(io.StringIO()) as error:
            self.assertEqual(main(['toolchain','prove','msvc1310']),2)
        self.assertIn('proof: original',error.getvalue());self.assertNotIn('Traceback',error.getvalue())

    def test_missing_entire_selection_lists_locked_paths(self):
        self.create();self.resolve_build()
        spec=self.kit['select'][0]
        shutil.rmtree(self.kit_sources[spec['source']]/spec['prefix'])
        with self.assertRaisesRegex(ReconError,'missing: bin/file0.h'):
            tc.setup(self.config,'msvc1310')

    def test_kit_directory_modes_repeat_under_another_umask(self):
        self.create();self.resolve_build()
        root=self.root/'cache/toolchains/msvc1310/rootfs'
        first=tc.root_hash(root)
        previous=os.umask(0o077)
        try:
            with patch('recon.toolchains.image_exists',return_value=False):
                # Rebuild through the same selection while retaining the helper image check.
                with patch('recon.media.extract_sources',return_value=self.kit_sources):
                    tc.setup(self.config,'msvc1310')
            self.assertEqual(tc.root_hash(root),first)
            self.assertEqual(os.umask(0o077),0o077)
        finally:
            os.umask(previous)

    def test_extract_interrupt_cleans_container_folder_and_dead_owner_resources(self):
        self.create()
        actual=self.engine
        def interrupt(config,args,**kwargs):
            if args[0]=='run':
                raise CommandInterrupted()
            return actual(config,args,**kwargs)
        with patch('recon.toolchains.engine',side_effect=interrupt):
            with self.assertRaises(CommandInterrupted):
                tc.setup(self.config,'msvc1310',resolve_pending=True)
        self.assertFalse(list((self.root/'cache/work').glob('extract-*')))
        self.assertTrue(any(a[0]=='rm' for a in self.calls))
        owner=Holder(self.root)
        try:
            parent=self.root/'cache/work'
            live=parent/('extract-'+digest(owner.id)+'-live')
            dead=parent/('extract-'+'0'*64+'-dead')
            foreign=parent/'extract-foreign'
            for path in (live,dead,foreign):path.mkdir()
            tc.cleanup(self.config)
            self.assertTrue(live.exists());self.assertTrue(foreign.exists());self.assertFalse(dead.exists())
        finally:
            owner.close()

    def test_extract_cleanup_notes_preserve_outcome(self):
        self.create()
        actual=tc.tempfile.TemporaryDirectory.cleanup
        def denied(temporary):
            actual(temporary)
            if Path(temporary.name).name.startswith('extract-'):
                raise OSError('extract cleanup failed')
        with patch.object(tc.tempfile.TemporaryDirectory,'cleanup',denied), contextlib.redirect_stderr(io.StringIO()) as notes:
            tc.setup(self.config,'msvc1310',resolve_pending=True)
        self.assertIn('extract cleanup failed',notes.getvalue())
        self.extraction_bad='link'
        with patch.object(tc.tempfile.TemporaryDirectory,'cleanup',denied), contextlib.redirect_stderr(io.StringIO()) as notes:
            with self.assertRaisesRegex(ReconError,'regular files'):
                tc.setup(self.config,'msvc1310',resolve_pending=True)
        self.assertIn('extract cleanup failed',notes.getvalue())

    def test_coff_duplicate_and_missing_or_zero_count_rich_record(self):
        two=coff()[:38]+coff()[20:]
        data=bytearray(two);struct.pack_into('<I',data,12,2)
        with self.assertRaisesRegex(ReconError,'one @comp.id'):
            kitproof.comp_id(data)
        self.create();self.resolve_build()
        for index in range(4):
            data=bytearray(original())
            struct.pack_into('<I',data,0x94+index*8,0x12345678)  # zero object count
            (self.root/'bf2-client').write_bytes(data)
            self.assertEqual(tc.prove(self.config,'msvc1310'),1)
            self.assertIn('bf2-client build-tool records: FAIL',(self.root/'toolchains/msvc1310/proof.md').read_text())


class MediaRuleTests(RootCase):
    def test_folder_listing_members_are_not_required_as_files(self):
        listing = 'Path = inc\nFolder = +\n\nPath = inc/x.h\nFolder = -\n'
        self.assertEqual(media.listing_paths('7z',listing),['inc','inc/x.h'])
        self.assertEqual(media.listing_paths('7z',listing,files_only=True),['inc/x.h'])

    def test_listing_path_field_once_per_block(self):
        with self.assertRaisesRegex(ReconError, 'one Path'):
            media.listing_paths('7z', 'Path = a\nPath = b\n')

    def test_all_controls_refused_in_listing_lock_and_selection(self):
        controls = [chr(n) for n in range(32)]+[chr(n) for n in range(127,160)]+['\u2028','\u2029']
        lock = self.root/'media.lock'
        source = self.root/'kit'; source.mkdir()
        good = (PACKAGE_ROOT/'toolchains/msvc1310/expect.toml').read_text()
        entries = read_lock(PACKAGE_ROOT/'toolchains/msvc1310/lock')
        for c in controls:
            member = 'a'+c+'b'
            with self.subTest(code=ord(c)):
                for reader, listing in [('7z','Path = '+member), ('msiextract',member)]:
                    if c != '\n' or reader != 'msiextract':
                        with self.assertRaises(ReconError): media.listing_paths(reader,listing)
                with self.assertRaises(ReconError): kits.relative(member)
                for m,d in [(member,'dest'),('member',member)]:
                    lock.write_bytes(('a'*64+'\t1\tdisc\t'+m+'\t'+d+'\n').encode())
                    with self.assertRaises(ReconError): media.read_lock(lock)
                import json
                for key in ('prefix','destination','path'):
                    text = good.replace('prefix = "Include/"', 'path = '+json.dumps(member)) if key == 'path' else good.replace(
                        'prefix = "Include/"' if key == 'prefix' else 'destination = "dxsdk/include/"', key+' = '+json.dumps(member+'/'))
                    (source/'expect.toml').write_text(text)
                    with self.assertRaises(ReconError): kits.load(source,entries)

    def test_extracted_member_with_line_feed_is_refused(self):
        (self.root/'a\nb').write_bytes(b'unsafe member')
        with self.assertRaisesRegex(ReconError,'unsafe relative path'):
            media.inventory(self.root)

    def test_parent_folder_case_refused_in_selection_and_lock(self):
        source = self.root/'source'; source.mkdir()
        (source/'one').write_bytes(b'a'); (source/'two').write_bytes(b'b')
        kit = {'select':[{'source':'disc','path':'one','destination':'inc/GL/gl.h'},
                         {'source':'disc','path':'two','destination':'inc/gl/glu.h'}]}
        with self.assertRaisesRegex(ReconError, 'inc/GL, inc/gl'):
            media.select(kit, {'disc':source})
        lock = self.root/'media.lock'
        for destinations in [('inc/GL/gl.h','inc/gl/glu.h'),('inc/A','inc/a')]:
            lock.write_text(''.join('a'*64+'\t1\tdisc\tx\t'+d+'\n' for d in destinations))
            with self.assertRaisesRegex(ReconError, 'case-colliding'): media.read_lock(lock)

    def test_copy_rechecks_both_size_and_hash(self):
        source = self.root/'source'; source.mkdir(); (source/'x').write_bytes(b'abc')
        kit = {'install':'opt/kit','select':[{'source':'disc','path':'x','destination':'x'}]}
        selected = media.select(kit, {'disc':source})
        actual = shutil.copyfileobj
        for content in (b'xyz',b'longer'):
            def changed(stream, output):
                actual(stream, output); output.seek(0); output.write(content)
            hash_check = patch('recon.util.file_hash',return_value=selected['x'][0]) if content == b'longer' else contextlib.nullcontext()
            with patch('shutil.copyfileobj', changed), hash_check, self.assertRaisesRegex(ReconError, 'selected file changed'):
                media.install(self.root/content.decode(), kit, {'disc':source}, selected)

    def test_prefix_and_destination_slashes_required(self):
        source = self.root/'kit'; source.mkdir()
        good = (PACKAGE_ROOT/'toolchains/msvc1310/expect.toml').read_text()
        entries = read_lock(PACKAGE_ROOT/'toolchains/msvc1310/lock')
        for old,new in [('prefix = "Include/"','prefix = "Include"'),
                        ('destination = "dxsdk/include/"','destination = "dxsdk/include"')]:
            (source/'expect.toml').write_text(good.replace(old,new))
            with self.assertRaisesRegex(ReconError, 'must end in /'): kits.load(source,entries)

    def test_version_and_probe_keys(self):
        version = {'name':'cc','command':['cc'],'expected':'cc','exits':[0]}
        for key,value in [('exits',[]),('exits',[True]),('exits','0'),('exits',[0.0]),
                          ('prefix',1),('first_nonempty','yes'),('typo',True)]:
            with self.subTest(key=key,value=value), self.assertRaisesRegex(ReconError, 'proof:'):
                kitproof.validate({'version':[dict(version, **{key:value})]}, True)
        with self.assertRaisesRegex(ReconError,'requires exits'):
            kitproof.validate({'version':[{k:v for k,v in version.items() if k != 'exits'}]},True)
        for tools in (True,False):
            with self.assertRaisesRegex(ReconError,'probe: unknown keys: typo'):
                kitproof.validate({'version':[version], 'probe':[{'typo':True}]},tools)


class ProofRepairTests(RootCase):
    def test_gcc_identity_and_owned_report_lines_are_unchanged(self):
        c = test_toolchains.ToolchainTests.kit(self); tc.setup(c,'fixture')
        source = self.root/'toolchains/fixture'
        for name in ('gcc336-i386','gcc424-i386'):
            expected = tomllib.loads((PACKAGE_ROOT/'toolchains'/name/'expect.toml').read_text())
            self.assertEqual(expected['compiler_exits'],[0])
            self.assertEqual(expected['assembler_exits'],[0])
            (source/'expect.toml').write_text((PACKAGE_ROOT/'toolchains'/name/'expect.toml').read_text())
            def run(config, kit_name, command, **kwargs):
                output = expected['compiler_version'] if command == [expected['compiler'],'--version'] else expected['assembler_version']
                return subprocess.CompletedProcess(command,0,output+'\n','')
            with patch.object(tc,'run',side_effect=run), patch.object(tc,'read_work_file',return_value=b'object'), \
                 patch.object(tc,'elf',return_value={'comments':[expected['comment']]}), \
                 patch.object(tc,'compiler_owned',return_value=([],True)):
                self.assertEqual(tc.prove(c,'fixture'),0)
            report = (source/'proof.md').read_text()
            measured = (PACKAGE_ROOT/'toolchains'/name/'proof.md').read_text()
            for prefix in ('- compiler:','- assembler:','- .comment:','Compiler-owned code:'):
                want = next(line for line in measured.splitlines() if line.startswith(prefix))
                actual = next(line for line in report.splitlines() if line.startswith(prefix))
                self.assertEqual(actual,want)

    def test_original_tables_errors_are_owned(self):
        for original in (None,{},'x',[],['x'],[{}],[{'name':1}]):
            with self.subTest(original=original),self.assertRaisesRegex(ReconError,'original'):
                tc.owned_declaration({} if original is None else {'original':original})
        for original in (None,{},'x',[],['x'],[{}]):
            with self.subTest(original=original),self.assertRaisesRegex(ReconError,'original'):
                kitproof.validate({'version':[{'name':'cc','command':['cc'],'expected':'cc','exits':[0]}],
                                   'probe':[{'language':'c','command':['cc'],'tool_id':95,'build':3077}],
                                   'original':original},False)

    def test_all_claim_kinds_refuse_rootfs_alias_with_real_path(self):
        c=test_toolchains.ToolchainTests.kit(self);tc.setup(c,'fixture')
        root=self.root/'cache/toolchains/fixture/rootfs'
        (root/'usr/alias').symlink_to('lib')
        expect=self.root/'toolchains/fixture/expect.toml'
        base=expect.read_text()
        for key in ('pieces','optional','absent'):
            if key=='pieces':
                text=base.replace('"usr/lib/crt1.o",','"usr/alias/crt1.o",')
            elif key=='optional':
                text=base.replace('"usr/lib/crt1.o",','"usr/alias/crt1.o",')+'optional={"usr/alias/crt1.o"="Reason"}\n'
            else:
                text=base+'absent={"usr/alias/crt1.o"="Reason"}\n'
            expected=tomllib.loads(text)
            with self.subTest(key=key),self.assertRaisesRegex(ReconError,'real path usr/lib/crt1.o'):
                tc.compiler_owned(root,expected,c)
        (root/'usr/lib/same.o').symlink_to('crt1.o')
        with self.assertRaisesRegex(ReconError,'real path usr/lib/crt1.o'):
            tc.claim_path(root,'usr/lib/same.o')

    def test_merged_output_preserves_cr_until_identity_normalization(self):
        c=test_toolchains.ToolchainTests.kit(self)
        script=self.root/'fake-engine'
        script.write_text(script.read_text().replace(
            "    elif command==['exit-seven']:",
            "    elif command==['mixed-banner']:\n"
            "        sys.stdout.buffer.write(b'Fi\\rxt'); sys.stdout.buffer.flush()\n"
            "        sys.stderr.buffer.write(b'ure\\r\\n'); sys.stderr.buffer.flush()\n"
            "    elif command==['exit-seven']:"))
        for merged in (True, False):
            result=tc.run(c,'fixture',['mixed-banner'],capture=True,merged=merged)
            self.assertEqual(result.returncode,0)
            output = result.stdout if merged else result.stdout+result.stderr
            self.assertEqual(output,'Fi\rxture\r\n')

    def test_report_trivial_sentence_names_all_zero_remainder(self):
        c=test_toolchains.ToolchainTests.kit(self);tc.setup(c,'fixture');self.assertEqual(tc.prove(c,'fixture'),0)
        text=(self.root/'toolchains/fixture/proof.md').read_text()
        self.assertIn('a trailing all-zero remainder and bytes masked on either side are excluded',text)
