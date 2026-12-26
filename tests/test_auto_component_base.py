"""Linked single-inheritance evidence and a narrowly scoped shared header proposal."""
from hashlib import sha256
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from match.elf import Symbol
from recon import auto_component_base as base, auto_headers


def program(parent=80, root=96):
    data = bytearray(512)
    symbols = []

    def add(name, offset, raw):
        data[offset:offset+len(raw)] = raw
        symbols.append(Symbol(name, offset, len(raw), 2, 1, 1, 2, len(symbols)+1))

    add('_ZTVN10__cxxabiv117__class_type_infoE', 16, bytes(16))
    add('_ZTVN10__cxxabiv120__si_class_type_infoE', 32, bytes(16))
    for i, name in enumerate(base._TYPES):
        value = 128+80*i
        add('_ZTS'+name[4:], value, name[4:].encode()+b'\0')
        words = [(40, value, parent), (40, value, root), (24, value)][i]
        add(name, 64+16*i, struct.pack('<%dI' % len(words), *words))
    return SimpleNamespace(kind=2, symtab=symbols, sections=[None, 'data'],
                           section=lambda i: SimpleNamespace(address=0, flags=2, kind=1),
                           bytes=lambda sec, offset, size: data[offset:offset+size])


class ComponentBase(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.image = Path(tmp.name)/'original'
        self.image.write_bytes(b'original')
        self.config = SimpleNamespace(original=lambda p: self.image)
        self.header = b'#include "../../Core/IBase.h"\nclass IObjectTemplateComponent   : public IBase {};\n'
        self.inputs = {base.HEADER: self.header, base._PARENT: b'class IPersistant : public IBase {};\n',
                       base._ROOT: b'class IBase {};\n'}
        self.enterContext(patch.object(base, '_DEPENDENCIES', {k: sha256(v).hexdigest()
                                                               for k, v in self.inputs.items() if k != base.HEADER}))
        self.enterContext(patch.object(base, '_COMPONENT', sha256(self.header).hexdigest()))
        self.enterContext(patch.object(base.auto_serialization, 'PROGRAM_SHA', sha256(b'original').hexdigest()))
        self.enterContext(patch.object(base, 'ELF', return_value=program()))
        self.addCleanup(base._verified.cache_clear)

    def test_requires_two_consecutive_public_single_bases(self):
        self.assertTrue(base._chain(program()))
        self.assertFalse(base._chain(program(parent=96)))
        self.assertFalse(base._chain(program(root=64)))
        ambiguous = program()
        ambiguous.symtab.append(ambiguous.symtab[-1])
        with self.assertRaises(ValueError):
            base._chain(ambiguous)

    def trial(self, live, dedicated=True, files=None):
        queue = (files or self.inputs).copy()
        overlay = auto_headers.propose(live, queue, queue, dedicated=dedicated)
        base.reconcile(self.config, queue, live, overlay, dedicated=dedicated)
        return queue, overlay

    def test_only_stage_header_and_reuse_after_success(self):
        files, overlay = self.trial(self.inputs)
        self.assertEqual(self.inputs[base.HEADER], self.header)
        self.assertEqual(overlay['changes'], {base.HEADER: files[base.HEADER]})
        self.assertIn(b'IObjectTemplateComponent : public IPersistant', files[base.HEADER])
        self.assertIn(b'#include "../../Core/IPersistant.h"', files[base.HEADER])
        self.assertEqual(set(overlay['reused']), {base._ROOT, base._PARENT})
        upgraded, second = self.trial(files)
        self.assertEqual(upgraded, files)
        self.assertEqual(second, dict(changes={}, conflicts={}, reused=sorted(files)))

    def test_stale_or_unrelated_sources_and_changed_image_never_trigger_edits(self):
        self.assertFalse(self.trial(self.inputs, dedicated=False)[1]['changes'])
        changed = dict(self.inputs)
        changed[base.HEADER] += b'class Unrelated {};\n'
        self.assertIn(base.HEADER, self.trial(changed)[1]['conflicts'])
        self.assertIn(base.HEADER, self.trial(self.inputs, files=changed)[1]['conflicts'])
        self.assertFalse(self.trial(self.inputs, files={base.HEADER: self.header})[1]['changes'])
        self.assertTrue(self.trial(self.inputs)[1]['changes'])
        self.image.write_bytes(b'different')
        self.assertFalse(self.trial(self.inputs)[1]['changes'])
