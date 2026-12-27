import json
from pathlib import Path
import unittest
from recon.config import Config, ReconError
from recon.identify import identify, identify_program
from support import RootCase, make_elf, make_pe, PACKAGE_ROOT


class ConfigTests(RootCase):
    def test_bulk_publication_bounds_and_destination(self):
        run = Config(self.root).data['run']
        self.assertIs(run['bulk_publish'], False)
        self.assertEqual((run['bulk_publish_min_exact'], run['bulk_publish_hours'],
                          run['bulk_publish_max_loss']), (500, 12, 0))
        local = self.root/'recon.local.toml'
        local.write_text('[run]\nbulk_publish=true\n')
        with self.assertRaisesRegex(ReconError, 'run.bulk_publish: configure publication'):
            Config(self.root)
        table = '[publication]\nremote="origin"\nbranch="matching"\n[run]\n'
        local.write_text(table+'bulk_publish=true\nbulk_publish_min_exact=1\n'
                         'bulk_publish_hours=0.5\nbulk_publish_max_loss=10\n')
        run = Config(self.root).data['run']
        self.assertIs(run['bulk_publish'], True)
        self.assertEqual((run['bulk_publish_min_exact'], run['bulk_publish_hours'],
                          run['bulk_publish_max_loss']), (1, 0.5, 10))
        for key, values in [('bulk_publish', ['1', '"true"']),
                            ('bulk_publish_min_exact', ['0', '-1', 'true', '1.5']),
                            ('bulk_publish_hours', ['0', '-1', 'true', 'inf', 'nan', '"12"']),
                            ('bulk_publish_max_loss', ['-1', 'true', '1.5'])]:
            for value in values:
                with self.subTest(key=key, value=value), self.assertRaisesRegex(ReconError, 'run.'+key):
                    local.write_text(table+key+'='+value)
                    Config(self.root)

    def test_publication_requires_local_opt_in(self):
        self.assertNotIn('publication', Config(self.root).data)
        local = self.root/'recon.local.toml'
        local.write_text('[publication]\nremote="origin"\nbranch="matching"\n')
        self.assertEqual(Config(self.root).data['publication'], dict(remote='origin', branch='matching'))
        local.write_text('[publication]\nremote="mirror_2"\nbranch="dev-1/reconstruction/v1.2"\n')
        self.assertEqual(Config(self.root).data['publication']['branch'], 'dev-1/reconstruction/v1.2')
        for table in ('[publication]', '[publication]\nremote="other"\nbranch="main"'):
            self.configure(table)
            with self.assertRaisesRegex(ReconError, 'publication: set only in recon.local.toml'):
                Config(self.root)

    def test_publication_requires_both_names_and_no_other_options(self):
        for body in ('publication=true', '[publication]', '[publication]\nremote="origin"',
                     '[publication]\nbranch="matching"',
                     '[publication]\nremote="origin"\nbranch="matching"\nforce=true'):
            (self.root/'recon.local.toml').write_text(body)
            with self.subTest(body=body), self.assertRaisesRegex(ReconError, 'publication'):
                Config(self.root)

    def test_publication_rejects_paths_options_and_refspecs(self):
        invalid = (True, 1, [], '', ' ', 'x y', 'nonasciié', 'HEAD', '--all', '.hidden',
                   'x..y', 'x.', 'x.lock', 'x.LOCK', 'x\\y', '+branch', 'x:y', 'x@{1}', 'x*', 'x\n')
        for key, extra in [('remote', ('owner/repo', '/tmp/example', 'https://example.invalid')),
                           ('branch', ('/x', 'x/', 'x//y', 'x/../y', 'x/.y', 'x/-y', 'x.lock/y', 'refs/heads/x'))]:
            for bad in invalid + extra:
                target = dict(remote='origin', branch='matching')
                target[key] = bad
                body = '[publication]\n' + ''.join(f'{k}={json.dumps(v)}\n' for k, v in target.items())
                (self.root/'recon.local.toml').write_text(body)
                with self.subTest(key=key, bad=bad), self.assertRaisesRegex(ReconError, 'publication.'+key):
                    Config(self.root)

    def test_overlay_and_paths(self):
        (self.root/'recon.local.toml').write_text('[run]\nworkers=7\n[originals]\nfixture="inputs"\n[programs.fixture]\nroot="fixture"\nfile="input"\n')
        (self.root/'inputs').mkdir();(self.root/'inputs/input').write_bytes(make_elf())
        config=Config(self.root)
        self.assertEqual(config.data['run']['workers'],7)
        self.assertEqual(config.data['run']['lease_seconds'],1)
        self.assertEqual(config.original('fixture'),self.root/'inputs/input')
        self.assertEqual(json.loads(self.cli('config',check=True).stdout),config.data)

    def test_validation(self):
        for body,key in [('[run]\nworkers="4"','run.workers'),('[run]\nworkers=true','run.workers'),
                         ('[run]\nparallel_jobs=13','run.parallel_jobs'),('[run]\nparallel_jobs=0','run.parallel_jobs'),
                         ('[run]\njobs_per_pass=25','run.jobs_per_pass'),('[run]\njobs_per_pass=0','run.jobs_per_pass'),
                         ('[run]\nnear_match_attempts=9','run.near_match_attempts'),
                         ('[run]\nbulk_floor_percent=101','run.bulk_floor_percent'),('[run]\nbulk_floor_percent=1.5','run.bulk_floor_percent'),
                         ('[run]\nbulk_least_value=-1','run.bulk_least_value'),('[run]\nbulk_least_value="1"','run.bulk_least_value'),
                         ('[run]\nbulk_explore_percent=101','run.bulk_explore_percent'),
                         ('[run]\nbulk_explore_percent=1.5','run.bulk_explore_percent'),
                         ('[run]\nworkers_first=1','run.workers_first'),
                         ('[run]\nclass_jobs=1','run.class_jobs'),('[run]\nclass_budget=-1','run.class_budget'),
                         ('[run]\nrandom_seed=true','run.random_seed'),('[run]\nrandom_seed=-1','run.random_seed'),
                         ('[run]\nrandom_seed=9223372036854775808','run.random_seed'),
                         ('[run]\ncompile_workers=true','run.compile_workers'),('[run]\ncompile_workers=5','run.compile_workers'),
                         ('[run]\ngates="bad"','run.gates'),('[run]\nlease_seconds=0','run.lease_seconds'),
                         ('[reference]\ncommit=3','reference.commit'),('[originals]\nfoo=2','originals.foo'),
                         ('[programs.x]\nroot="a"\nfile=4','programs.x.file'),
                         ('[testing]\nfailures="bad"','testing.failures'),
                         ('[testing]\nsleep=nan','testing.sleep'),
                         ('[extra]\ndate=2026-01-01','extra.date')]:
            with self.subTest(key=key):
                (self.root/'recon.local.toml').write_text(body)
                with self.assertRaisesRegex(ReconError,key):Config(self.root)
        # The floor of the bulk stage is no longer used, but a local file which still sets it stays valid.
        (self.root/'recon.local.toml').write_text('[run]\nbulk_floor_percent=40')
        self.assertEqual(Config(self.root).data['run']['bulk_floor_percent'],40)
        (self.root/'recon.local.toml').write_text('run=4')
        with self.assertRaisesRegex(ReconError,'run'):Config(self.root)

    def test_missing_inputs(self):
        with self.assertRaisesRegex(ReconError,'unknown program'):Config(self.root).original('absent')
        (self.root/'recon.toml').unlink()
        self.assertIn('recon.toml',self.cli('config').stderr)


class IdentifyTests(RootCase):
    def test_elf32_64_and_big_endian(self):
        for bits,endian in [(32,'<'),(64,'<'),(32,'>'),(64,'>')]:
            with self.subTest(bits=bits,endian=endian):
                path=self.root/'fixture';path.write_bytes(make_elf(bits,endian))
                r=identify(path,True)
                self.assertEqual(r['bits'],bits)
                self.assertEqual(r['comments'],{'Compiler A':2,'Compiler B':1})
                self.assertEqual(r['file_records_by_extension'],{'.c':1,'.cpp':1})
                self.assertEqual(r['function_symbols'],{'local':2,'global':1,'weak':1})
                self.assertEqual(r['code_bytes'],10)
                self.assertEqual(r['unique_code_bytes'],10)
                self.assertEqual(r['needed_libraries'],['libfixture.so'])
                self.assertEqual(r['position_independent'],bits==64)
                u=r['unit_evidence'];self.assertFalse(u['reliable_compiler_assignment'])
                self.assertEqual([f['file'] for f in u['file_order']],['unit.cpp','unit.c'])
                self.assertEqual(u['file_order'][1]['local_functions'][0]['address'],0x1004)

    def test_pe32_and_pe64(self):
        for bits in (32,64):
            path=self.root/'fixture';path.write_bytes(make_pe(bits));r=identify(path)
            self.assertEqual(r['bits'],bits)
            self.assertEqual(r['linker_version'],'7.10')
            self.assertEqual(r['timestamp'],1234567)
            self.assertEqual(r['imported_dlls'],['FIXTURE.dll'])
            self.assertTrue(r['cpp_type_names_present'])
            self.assertEqual({v['tool_id']:v['count'] for v in r['rich']},{0x60:7,0x5f:2,0x0f:1})

    def test_program_output_deterministic(self):
        path=self.root/'original';path.write_bytes(make_elf())
        (self.root/'recon.local.toml').write_text('[originals]\nf="."\n[programs.fixture]\nroot="f"\nfile="original"\n')
        r=self.cli('identify','--program','fixture','--json',check=True)
        output=self.root/'targets/fixture/identify.json'
        first=output.read_bytes()
        self.assertEqual(json.loads(first),json.loads(r.stdout))
        self.cli('identify','--program','fixture','--json',check=True)
        self.assertEqual(first,output.read_bytes())
        path.write_bytes(make_elf()+b'changed')
        self.assertNotEqual(identify_program(Config(self.root),'fixture')['sha256'],json.loads(first)['sha256'])

    def test_invalid_and_truncated(self):
        path=self.root/'fixture'
        for blob in [b'garbage',b'\x7fELF',b'MZ',make_elf()[:40],make_pe()[:300],make_elf()[:-10]]:
            path.write_bytes(blob)
            with self.subTest(size=len(blob)):
                with self.assertRaises(ReconError):identify(path)


@unittest.skipUnless((PACKAGE_ROOT/'recon.local.toml').is_file(),'originals: recon.local.toml absent')
class OriginalTests(unittest.TestCase):
    def test_original_metadata(self):
        c=Config(PACKAGE_ROOT)
        for name in ('bf2-linux-ia32','aidll-linux-ia32','bf2-client','bf2-w32ded'):
            with self.subTest(program=name):
                r=identify(c.original(name), name=='bf2-linux-ia32')
                if name=='bf2-linux-ia32':
                    self.assertEqual(r['file_records_by_extension'],{'.c':68,'.cpp':718})
                    self.assertEqual(sorted(r['comments'].values()),[6,63,720])
                    self.assertEqual(len(r['unit_evidence']['comment_order']),789)
                elif name=='aidll-linux-ia32':self.assertEqual(sorted(r['comments'].values()),[2,481])
                else:
                    records={(v['tool_id'],v['build']):v['count'] for v in r['rich']}
                    self.assertEqual(records[0x60,3077],896 if name=='bf2-client' else 615)
                    self.assertEqual(records[0x5f,3077],131 if name=='bf2-client' else 48)
                    self.assertEqual(records[0x0f,3077],11 if name=='bf2-client' else 10)
                    self.assertEqual(r['linker_version'],'7.10')
                    if name=='bf2-client':
                        self.assertEqual(records[0x60,4035],1)
                        self.assertEqual(records[0x5f,4035],3)


class SectionlessTests(RootCase):
    def test_dynamic_segment_libraries(self):
        import struct
        for bits in (32,64):
            pack=lambda fmt,*v:struct.pack('<'+fmt,*v)
            phsize=32 if bits==32 else 56
            header_size=52 if bits==32 else 64
            dynamic_offset=header_size+2*phsize
            dynsize=32 if bits==32 else 64
            stroff=dynamic_offset+dynsize
            strings=b'\0libsegment.so\0'
            total=stroff+len(strings)
            ident=b'\x7fELF'+bytes([1 if bits==32 else 2,1,1])+bytes(9)
            hdr=ident+pack('HHIIIIIHHHHHH' if bits==32 else 'HHIQQQIHHHHHH',
                           3,3 if bits==32 else 62,1,0,header_size,0,0,header_size,phsize,2,0,0,0)
            if bits==32:
                load=pack('IIIIIIII',1,0,0x1000,0,total,total,4,1)
                dyn=pack('IIIIIIII',2,dynamic_offset,0x1000+dynamic_offset,0,dynsize,dynsize,4,1)
            else:
                load=pack('IIQQQQQQ',1,4,0,0x1000,0,total,total,1)
                dyn=pack('IIQQQQQQ',2,4,dynamic_offset,0x1000+dynamic_offset,0,dynsize,dynsize,1)
            dfmt='II' if bits==32 else 'QQ'
            dynamic=b''.join(pack(dfmt,*v) for v in [(5,0x1000+stroff),(10,len(strings)),(1,1),(0,0)])
            path=self.root/'fixture';path.write_bytes(hdr+load+dyn+dynamic+strings)
            self.assertEqual(identify(path)['needed_libraries'],['libsegment.so'])
