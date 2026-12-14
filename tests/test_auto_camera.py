"""Synthetic, offline checks for the isolated Camera.cpp repair."""
from hashlib import sha256
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from recon import auto_camera as camera
from recon.config import ReconError


PREFIX = '#include <cmath>\nvoid f() /* recon:a */ {} /* end:a */\n'
SETTER = 'void CameraTemplate::setHasTarget(bool value)\n/* recon:b */ { use(value); } /* end:b */\n'
VECTOR = """std::ostream& operator<<(std::ostream& out, const Vec3& v)
{
    out << v.x << '/' << v.y << '/' << v.z;
    return out;
}
"""
ARRAY = ', '.join(map(str, range(20)))
MEMBERS = ''.join('    , m_vec%d{1, 2, 3}\n' % i for i in range(6))
STREAM = ''.join('    out << m_insideStaticSun%d << std::endl;\n' % i for i in range(6))
TEMPLATE = ('CameraTemplate::CameraTemplate()\n    : id(0) // comment\n'+MEMBERS+
            '    , m_unresolved270{'+ARRAY+'}\n{\n}\n'
            'void unrelated() {}\n'
            'bool CameraTemplate::makeScript(io::IStream* stream)\n{\n'+STREAM+'    return true;\n}\n')


def digest(text):
    return sha256(text.encode()).hexdigest()


class CameraRepair(unittest.TestCase):
    def setUp(self):
        self.config = SimpleNamespace()
        self.data = {camera.TEMPLATE: TEMPLATE.encode(), camera.VECTOR: VECTOR.encode()}
        self.read = self.enterContext(patch.object(camera.type_inventory, 'headers',
                                                   return_value=(camera.REVISION, self.data)))
        self.enterContext(patch.multiple(camera, INPUT_SHA=digest(PREFIX+SETTER),
                                         PINS={k: sha256(v).hexdigest() for k, v in self.data.items()}))

    def test_insert_only_selected_definitions_and_keep_slots(self):
        members = MEMBERS.replace('{', '(').replace('}', ')')
        vectors = ''.join("    out << {0}.x << '/' << {0}.y << '/' << {0}.z << std::endl;\n".format(
                          'm_insideStaticSun'+str(i)) for i in range(6))
        expected = ('#include "../../../IO/Stream/IStream.h"\n#include <algorithm>\n#include <sstream>\n'+
                    PREFIX+'CameraTemplate::CameraTemplate()\n    : id(0)\n'+members+
                    '{\n    const float defaults[20] = {'+ARRAY+'};\n'
                    '    std::copy(defaults, defaults + 20, m_unresolved270);\n}\n\n'
                    'bool CameraTemplate::makeScript(io::IStream* stream)\n{\n'+vectors+
                    '    return true;\n}\n\n'+SETTER)
        with patch.object(camera, 'OUTPUT_SHA', digest(expected)):
            result = camera.candidate(self.config, PREFIX+SETTER)
        self.assertEqual(result, expected)
        self.read.assert_called_once_with(self.config, sources=tuple(camera.PINS))
        with self.assertRaisesRegex(ReconError, 'frozen'):
            camera.candidate(self.config, result)

    def test_source_revision_and_both_reference_blobs_are_required(self):
        with self.assertRaisesRegex(ReconError, 'frozen'):
            camera.candidate(self.config, PREFIX+SETTER.replace('end:b', 'end:x'))
        self.read.assert_not_called()
        for revision, data in (('0'*40, self.data), (camera.REVISION, {camera.VECTOR: VECTOR.encode()}),
                               (camera.REVISION, self.data | {camera.VECTOR: b'changed'})):
            with self.subTest(revision=revision, paths=list(data)):
                self.read.return_value = revision, data
                with self.assertRaisesRegex(ReconError, 'reference'):
                    camera.candidate(self.config, PREFIX+SETTER)

    def test_no_partial_or_unreviewed_output(self):
        with self.assertRaisesRegex(ReconError, 'transformation'):
            camera.candidate(self.config, PREFIX+SETTER)
        with self.assertRaisesRegex(ReconError, 'definition'):
            camera._constructor(TEMPLATE+TEMPLATE)
        with self.assertRaisesRegex(ReconError, 'defaults'):
            camera._constructor(TEMPLATE.replace(ARRAY, '1, 2'))
        with self.assertRaisesRegex(ReconError, 'format'):
            camera._script(TEMPLATE, VECTOR.replace('/', ','))
        with self.assertRaisesRegex(ReconError, 'vector output'):
            camera._script(TEMPLATE.replace(STREAM, ''), VECTOR)
