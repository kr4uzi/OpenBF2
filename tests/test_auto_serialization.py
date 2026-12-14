"""Isolated proposal checks. Only a real compilation and comparison can award credit."""
from copy import deepcopy
from dataclasses import replace
from hashlib import sha256
from unittest import TestCase
from unittest.mock import patch

from recon import auto_completion, auto_headers, auto_serialization as serial
from recon.config import ReconError


HELPER = """namespace {
void oldHelper()
{
    old();
}
}"""
DEBUG = '#include "../Core/Debug.h"'
BITSTREAM = '#include "../IO/BitStream.h"'


class Serialization(TestCase):
    def candidate(self, path, *, reverse=False):
        pair = serial.PAIRS[path]
        rows, marked = [], []
        for (index, size), method in zip((pair.reader, pair.writer), ('read', 'write')):
            rows.append(dict(check='functions', name=method, state='different',
                             function=dict(original=dict(index=index, table=33), original_size=size)))
            marked.append(f'void {method}()\n/* recon:slot_33_{index} */ '
                          f'{{ {method}Old(); }} /* end:slot_33_{index} */')
        key = sha256((HELPER+'{ writeOld(); }{ readOld(); }').encode()).hexdigest()
        self.enterContext(patch.dict(serial.PAIRS, {path: replace(pair, inputs=key)}))
        report = dict(unit=dict(table=33, index=pair.owner, name=path.split('/')[-1]),
                      program_sha256=auto_completion._GAME, checks=rows)
        if reverse:
            marked.reverse()
        includes = [x.replace('../', '../../') for x in (DEBUG, BITSTREAM)] if path == serial.CLIENT else [DEBUG, BITSTREAM]
        return '\n'.join([*includes, HELPER, 'int untouched;', *marked]), report

    def test_client_reader_and_writer_share_field_order_and_stream_status(self):
        path = serial.CLIENT
        text, report = self.candidate(path)
        body = serial.repair(path, text, report)
        self.assertIn('m_netBuffer.resize(198, 0)', body)
        self.assertIn('m_shouldUpdateNetBuffer = false;', body)
        self.assertEqual(body.count('BF_ASSERT(bs.getErrorStatus() == io::BSNoError)'), 2)
        self.assertNotIn('oldHelper', body)
        self.assertNotIn('shorter(', body)
        for name, cap in [('m_playerName', 64), ('m_clanTag', 32), ('m_gameSpyAuthString', 92)]:
            self.assertIn(f'bs.readString({name})', body)
            self.assertIn(f'bs.writeString(std::string({name}, 0, {cap}))', body)
        self.assertIn('m_playerNameHash = bs.readUnsigned(32)', body)
        self.assertIn('bs.writeUnsigned(m_playerNameHash, 32)', body)
        self.assertIn('bs.readSigned(m_profileId)', body)
        self.assertIn('bs.writeSigned(m_profileId)', body)
        for part in body.split('void write()'):
            fields = ['m_playerName', 'm_playerNameHash', 'm_profileId', 'm_clanTag',
                      'm_gameSpyAuthString', 'm_usesVoip']
            positions = [part.index(f) for f in fields]
            self.assertEqual(positions, sorted(positions))
        self.assertIsNone(serial.repair(path, text.replace('../../', '../'), report))

    def test_paired_map_order_and_single_combined_proposal(self):
        path = serial.MAP
        text, report = self.candidate(path, reverse=True)
        report['checks'].extend(dict(check=k, name=n, state='missing') for k, n in
                                [('bss', '_ZSt8__ioinit'), ('startup', auto_completion._INITIALIZER)])
        files = {path: text.encode()}
        before = deepcopy((files, report))
        trials = list(auto_completion.proposals(path, files, report))
        self.assertEqual((files, report), before)
        self.assertEqual([t['kind'] for t in trials], ['combined', 'startup', 'serialization'])
        body = trials[0]['changes'][path].decode()
        self.assertIn('#include <iostream>', body)
        self.assertIn('int untouched;', body)
        self.assertNotIn('oldHelper', body)
        self.assertEqual(body.count('/* recon:'), 2)
        self.assertEqual(body.count('/* end:'), 2)
        self.assertEqual(body.count('BF_ASSERT(bs.getErrorStatus() == io::BSNoError)'), 2)
        for name, cap in [('m_gameMode', 32), ('m_levelPath', 256), ('m_mapName', 64)]:
            self.assertIn(f'bs.readString({name})', body)
            self.assertIn(f'bs.writeString(std::string({name}, 0, {cap}))', body)
        self.assertIn('bs.readSigned(m_maxNumberOfPlayers)', body)
        self.assertIn('bs.writeBool(m_commanderEnabled)', body)
        self.assertIn('m_netBuffer.resize(369, 0)', body)
        self.assertIsNone(serial.repair(path, body, report))

    def test_demo_handles_existing_inline_proposal_and_distinct_lengths(self):
        path = serial.DEMO
        text, report = self.candidate(path)
        body = serial.repair(path, text.replace('void oldHelper', 'inline void oldHelper'), report)
        self.assertEqual(body.count('char buffer[257]'), 1)
        self.assertEqual(body.count('std::memset(buffer, 0, sizeof(buffer))'), 2)
        self.assertIn('m_netBuffer.resize(367, 0)', body)
        self.assertEqual(body.count('BF_ASSERT('), 4)
        for field, length in [('m_url', 'urlLen'), ('m_mapName', 'mapNameLen')]:
            self.assertIn(f'BF_ASSERT({length} < 256)', body)
            self.assertIn(f'{length} = shorter({field}.size(), 256)', body)
            self.assertIn(f'bs.writeUnsigned({field}[i], 8)', body)
            self.assertIn(f'{field} = buffer;', body)
        self.assertNotIn('readString', body)
        self.assertLess(body.index('m_url = buffer'), body.index('m_mapName = buffer'))

    def test_source_and_both_differences_must_be_identified(self):
        path = serial.MAP
        text, report = self.candidate(path)
        for changed in (text.replace('readOld', 'changed'), text.replace('writeOld', 'changed'),
                        text.replace('oldHelper', 'changed'), text.replace(DEBUG, ''), text+HELPER,
                        text.replace('end:slot', 'bad:slot'), text+text):
            self.assertIsNone(serial.repair(path, changed, report))
        for key, value in [('table', 5), ('index', 91), ('name', 'Other.cpp')]:
            other = dict(report, unit=report['unit'] | {key: value})
            self.assertIsNone(serial.repair(path, text, other))
        self.assertIsNone(serial.repair(path, text, dict(report, program_sha256='other')))
        for check in (0, 1):
            for state in ('exact', 'unverified', 'missing'):
                changed = deepcopy(report)
                changed['checks'][check]['state'] = state
                self.assertIsNone(serial.repair(path, text, changed))
            changed = deepcopy(report)
            changed['checks'][check]['function']['original_size'] += 1
            self.assertIsNone(serial.repair(path, text, changed))
        for rows in (report['checks'][:1], report['checks']*2):
            self.assertIsNone(serial.repair(path, text, dict(report, checks=rows)))

    def test_checked_closure_and_shared_header_reuse(self):
        stream = (b'unsigned char* m_buffer; // queue annotation\nunsigned int m_bitPos;\n'
                  b'public:\n    unsigned int getBitPosition() const;')
        live = {serial.DEBUG: b'release'}
        self.enterContext(patch.object(serial, '_STREAM_SHA', sha256(stream).hexdigest()))
        self.enterContext(patch.object(serial, '_DEBUG_SHA', sha256(live[serial.DEBUG]).hexdigest()))
        for path in (serial.MAP, serial.DEMO, serial.CLIENT):
            header = path[:-4]+'.h'
            queue = {path: BITSTREAM.encode(), header: b'class Owner {};', serial.STREAM: stream,
                     serial.STRINGS: b'class StringUtil {};', 'src/Math/Quat.h': b'',
                     'src/Math/Vec3.h': b'', 'src/Platform/X87Compat.h': b''}
            if path == serial.CLIENT:
                del queue[serial.STRINGS]
                queue[path] = BITSTREAM.replace('../', '../../').encode()
            before = queue.copy()
            files, reused = serial.inputs(path, queue, live)
            self.assertEqual(queue, before)
            self.assertEqual(reused, {serial.DEBUG})
            wanted = {path, header, serial.STREAM}
            includes = DEBUG+'\n'+BITSTREAM
            if path == serial.CLIENT:
                includes = includes.replace('../', '../../')
            else:
                wanted.add(serial.STRINGS)
            self.assertEqual(set(files), wanted)
            self.assertEqual(files[path], includes.encode())
            self.assertIn(b'unsigned char* m_buffer;', files[serial.STREAM])
            self.assertNotIn(b'queue annotation', files[serial.STREAM])
            self.assertIn(b'writeUnsigned(-static_cast<unsigned int>(value), 31)', files[serial.STREAM])
            proposal = auto_headers.propose(live, files, files.keys()-{path})
            self.assertEqual(proposal['conflicts'], {})
            if path == serial.DEMO:
                self.assertEqual(set(proposal['reused']), {serial.STREAM, serial.STRINGS})
            if path == serial.CLIENT:
                self.assertEqual(proposal['reused'], [serial.STREAM])
            live.update(proposal['changes'])
            for edit in ({'unexpected': b''}, {serial.STREAM: b'changed'}, {path: b'no include'}):
                with self.assertRaises(ReconError):
                    serial.inputs(path, queue | edit, live)
            with self.assertRaises(ReconError):
                serial.inputs(path, queue, {serial.DEBUG: b'changed'})
        self.assertEqual(serial.inputs('src/Other.cpp', queue, {}), (queue, set()))

    def test_other_stream_consumer_reuses_only_the_checked_subset(self):
        path, header = 'src/Game/Other.cpp', 'src/Game/Other.h'
        stream = b'unsigned char* m_buffer;\nunsigned int getBitPosition() const;'
        queue = {path: BITSTREAM.encode(), header: b'class Other {};', serial.STREAM: stream,
                 'src/Math/Quat.h': b'', 'src/Math/Vec3.h': b'', 'src/Platform/X87Compat.h': b''}
        self.enterContext(patch.object(serial, '_STREAM_SHA', sha256(stream).hexdigest()))
        live = {serial.STREAM: serial._stream_header(stream)}
        files, added = serial.inputs(path, queue, live)
        self.assertEqual(files, {path: queue[path], header: queue[header], **live})
        self.assertEqual(added, set())
        overlay = auto_headers.propose(live, files, files.keys()-{path})
        self.assertEqual(overlay['reused'], [serial.STREAM])
        self.assertEqual(overlay['conflicts'], {})
        for source, existing in [(queue, {}), (queue, {serial.STREAM: b'changed'}),
                                 (queue | {serial.STREAM: b'changed'}, live),
                                 (queue | {'extra.h': b'unchanged'}, live)]:
            self.assertEqual(serial.inputs(path, source, existing), (source, set()))
