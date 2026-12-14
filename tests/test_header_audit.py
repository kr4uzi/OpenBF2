from hashlib import sha256
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import audit_headers as audit
import prepare_game as game
import prepare_mat3 as matrix


class HeaderAuditTests(unittest.TestCase):
    def test_dependency_cycles_and_changed_transitive_header(self):
        src = {'a.h': b'#include "sub/b.h"', 'sub/b.h': b'#include "../a.h"\n#include "c.h"',
               'sub/c.h': b'void f();'}
        used = {k: sha256(v).hexdigest() for k, v in src.items()}
        self.assertTrue(audit.quoted_closure('a.h', src, used))
        used['sub/c.h'] = 'edited'
        self.assertFalse(audit.quoted_closure('a.h', src, used))
        del used['sub/c.h']
        self.assertFalse(audit.quoted_closure('a.h', src, used))

    def test_attribution_requires_same_address_size_and_included_path(self):
        src = {'file.h': b'', 'sub/file.h': b''}
        ledger = [dict(file=audit.PREFIX+p, address='0x1000', size='7', status='done') for p in src]
        units = {'3:1': dict(used={'file.h': 'changed'}, checks=[
            dict(address=4096, size=6, symbol='3:3', state='exact'),
            dict(address=4096, size=7, symbol='3:4', state='different')])}
        a, b = list(audit.inventory(src, ledger, units))
        self.assertEqual(a['prior_address_checks'], '3:1/3:4=different')
        self.assertEqual(a['unchanged_in'], '')
        self.assertEqual(b['prior_done'], 1)
        self.assertEqual(b['prior_address_checks'], '')

    def test_conditional_copy_and_absent_definition(self):
        sym = dict(table=3, index=2, address=4096)
        report = dict(checks=[dict(name='a', check='headers', symbol=sym, state='missing')],
                      header_copies=[dict(check='headers', name='a', state='exact',
                                          function=dict(original=sym, state='exact'))])
        rows = list(audit.findings(report, {(3, 2)}, {(3, 2): 12}))
        self.assertEqual([x['state'] for x in rows], ['missing', 'conditional'])
        self.assertEqual(rows[0]['size'], 12)

    def test_cached_headers_are_never_overwritten(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(game, 'ROOT', Path(tmp).resolve()):
            game.publish('cache/h.h', b'first')
            game.publish('cache/h.h', b'first')
            with self.assertRaises(ValueError):
                game.publish('cache/h.h', b'second')
            (game.ROOT/'cache/link.h').symlink_to('h.h')
            for path in ('cache/link.h', '../header.h'):
                with self.assertRaises(ValueError):
                    game.publish(path, b'first')
            self.assertEqual((game.ROOT/'cache/h.h').read_bytes(), b'first')

    def test_portable_layout_constraint_and_write_order(self):
        code = game.adapt({'a.h': 'static_assert(sizeof(A) == 36, "size");'}, 'a.h')
        self.assertIn('[(sizeof(A) == 36) ? 1 : -1]', code)
        mutating = matrix.product('m', 'lhs.m', False).splitlines()
        returned = matrix.product('result.m', 'm', True).splitlines()
        self.assertEqual(len(mutating), 9)
        self.assertTrue(mutating[1].startswith('    m[3] = '))
        self.assertTrue(returned[1].startswith('    result.m[1] = '))
