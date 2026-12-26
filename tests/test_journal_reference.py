import contextlib
import csv
import io
import json
from pathlib import Path
from recon.config import Config, ReconError
from recon import journal
from recon import programs
from recon.reference import setup, ensure_index, query
from recon.source import definitions, locate
from recon.state import State
from support import RootCase, git


class JournalTests(RootCase):
    def test_restore_only_owned_files(self):
        (self.root/'src').mkdir();(self.root/'src/a.cpp').write_text('original\n')
        git(self.root,'add','src');git(self.root,'commit','-qm','source')
        journal.begin(self.root,['src/a.cpp','src/new.cpp'])
        journal.write(self.root,'src/a.cpp',b'broken\n');journal.write(self.root,'src/new.cpp',b'new\n')
        git(self.root,'add','src')
        (self.root/'src/foreign.cpp').write_text('mine\n')
        r=self.cli('run','--test-mode')
        self.assertEqual(r.returncode,2)
        self.assertEqual((self.root/'src/a.cpp').read_text(),'original\n')
        self.assertFalse((self.root/'src/new.cpp').exists())
        self.assertEqual((self.root/'src/foreign.cpp').read_text(),'mine\n')
        self.assertIn('foreign.cpp',r.stderr)
        self.assertFalse((self.root/'state/journal.json').exists())

    def test_refuses_without_journal(self):
        (self.root/'targets').mkdir();(self.root/'targets/foreign').write_text('keep')
        r=self.cli('run','--test-mode')
        self.assertEqual(r.returncode,2)
        self.assertIn('targets/foreign',r.stderr)
        self.assertEqual((self.root/'targets/foreign').read_text(),'keep')
        with self.assertRaisesRegex(ReconError,'foreign'):journal.begin(self.root,['src/a'])

    def test_completed_commit_and_unsafe_journal(self):
        journal.begin(self.root,['src/new.cpp'])
        (self.root/'src').mkdir();(self.root/'src/new.cpp').write_text('committed')
        git(self.root,'add','src');git(self.root,'commit','-qm','integration')
        journal.committed(self.root)
        self.assertEqual(journal.recover(self.root),[])
        for name in ('../seed','seed','/tmp/seed'):
            with self.assertRaisesRegex(ReconError,'unsafe'):journal.begin(self.root,[name])
        (self.root/'state/journal.json').write_text('{bad')
        with self.assertRaisesRegex(ReconError,'journal'):journal.recover(self.root)

    def test_recover_deleted_tracked_file(self):
        (self.root/'third_party').mkdir();p=self.root/'third_party/a';p.write_text('original')
        git(self.root,'add','third_party');git(self.root,'commit','-qm','library')
        journal.begin(self.root,['third_party/a']);journal.write(self.root,'third_party/a',None)
        self.assertEqual(journal.recover(self.root),['third_party/a'])
        self.assertEqual(p.read_text(),'original')


class ReferenceTests(RootCase):
    def test_setup_repeat_wrong_commit_and_update(self):
        self.cli('setup','--only','ref',check=True)
        self.cli('setup','--only','ref',check=True)
        first=git(self.root/'ref','rev-parse','HEAD')
        self.assertEqual(first,self.commit)
        r=__import__('subprocess').run([programs.path('git'),'-C',str(self.root/'ref'),'symbolic-ref','-q','HEAD'],capture_output=True)
        self.assertNotEqual(r.returncode,0)
        (self.root/'seed').write_text('second')
        git(self.root,'add','seed');git(self.root,'commit','-qm','second')
        second=git(self.root,'rev-parse','HEAD')
        self.commit=second;self.configure()
        r=self.cli('setup','--only','ref')
        self.assertEqual(r.returncode,2)
        self.assertIn(first,r.stderr);self.assertIn(second,r.stderr)
        self.cli('setup','--only','ref','--update',check=True)
        self.assertEqual(git(self.root/'ref','rev-parse','HEAD'),second)

    def make_reference(self):
        ref=self.root/'ref';ref.mkdir()
        folder=ref/'docs/tracks'
        for track in ('srv','client','rend'): (folder/track).mkdir(parents=True)
        (ref/'Code').mkdir()
        (ref/'Code/thing.cpp').write_text('namespace test {\nint Thing::value() const\n{\n return 7;\n}\n}\n')
        tables=[('srv/ledger.csv',['image','address','symbol','file'],[['bf2','0x10','test::Thing::value() const','Code/thing.cpp']]),
                ('client/bodies.csv',['image','address','symbol','file'],[['BF2.exe','0x20','missing','Code/thing.cpp']]),
                ('rend/attribution.csv',['address','class','confidence','our_definition','evidence'],
                 [['0x30','matched','high','Code/thing.cpp:2 test::Thing::value() const',json.dumps({'probable_file':'Code/thing.cpp'})]])]
        for name,header,rows in tables:
            with (folder/name).open('w',newline='') as stream:
                w=csv.writer(stream);w.writerow(header);w.writerows(rows)
        return ref

    def test_index_query_and_rebuild(self):
        self.make_reference();c=Config(self.root);s=State(self.root);self.addCleanup(s.close)
        ensure_index(c,s)
        self.assertEqual(s.db.execute('SELECT COUNT(*) FROM reference_entries').fetchone()[0],3)
        row=s.db.execute("SELECT * FROM reference_entries WHERE address='0x10'").fetchone()
        self.assertEqual((row['start'],row['end']),(2,5))
        out=io.StringIO()
        with contextlib.redirect_stdout(out):self.assertTrue(query(c,s,'0x10','bf2-linux-ia32'))
        self.assertTrue(out.getvalue().startswith('hint, unverified\n'))
        self.assertIn('return 7;',out.getvalue())
        out=io.StringIO()
        with contextlib.redirect_stdout(out):query(c,s,'missing')
        self.assertIn('definition not located',out.getvalue())
        old=s.db.execute("SELECT input_hash FROM stages WHERE name='reference'").fetchone()[0]
        (self.root/'ref/Code/thing.cpp').write_text('\nnamespace test {\nint Thing::value() const { return 8; }\n}\n')
        ensure_index(c,s)
        self.assertNotEqual(old,s.db.execute("SELECT input_hash FROM stages WHERE name='reference'").fetchone()[0])
        self.assertEqual(s.db.execute("SELECT start FROM reference_entries WHERE address='0x10'").fetchone()[0],3)

    def test_source_ambiguity_and_comments(self):
        text='// X::foo() { fake }\nnamespace n {\nint X::foo(int x) { return x; }\nint X::foo(float x) { return 0; }\n}\n'
        defs=definitions(text)
        self.assertEqual(locate(defs,'n::X::foo'),(None,None))
        self.assertEqual(locate(defs,'n::X::foo(int x)'),(3,3))
        self.assertEqual(locate(defs,'X::foo'),(None,None))

    def test_missing_and_escaping_tables(self):
        c=Config(self.root);s=State(self.root);self.addCleanup(s.close)
        with self.assertRaisesRegex(ReconError,'missing input'):ensure_index(c,s)
        self.make_reference()
        (self.root/'ref/docs/tracks/srv/ledger.csv').write_text('image,address,symbol,file\nbf2,0x10,X,../../outside\n')
        with self.assertRaisesRegex(ReconError,'escapes'):ensure_index(c,s)


class JournalPathTests(RootCase):
    def test_restore_names_containing_newlines_and_spaces(self):
        (self.root/'src').mkdir()
        path=self.root/'src/a space\nand newline.cpp'
        path.write_text('original')
        git(self.root,'add','src');git(self.root,'commit','-qm','unusual filename')
        journal.begin(self.root,[str(path.relative_to(self.root))])
        journal.write(self.root,str(path.relative_to(self.root)),b'broken')
        journal.recover(self.root)
        self.assertEqual(path.read_text(),'original')
