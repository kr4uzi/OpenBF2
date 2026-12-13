from hashlib import sha256
import unittest
from unittest.mock import patch

from recon import stream_interfaces as interfaces


def header(*classes):
    return ''.join('class '+name+' {\npublic:\n    virtual int keep() = 0;\n\n'
                   'protected:\n    // protected destructor\n    ~'+name+'() {}\n};\n'
                   for name in classes)


class StreamInterfaces(unittest.TestCase):
    def setUp(self):
        self.defaults = [
            ('bool getAllowDynamicLights() const', 'true'),
            ('bool getAllowDynamicSun() const', 'true'),
            ('float getInsideDamageFrequency() const', '0.0f'),
            ('float getInsideDamageThreshold() const', '0.0f'),
            ('bool allowCameraModeCycle()', 'true'),
            ('bool isOverheadCamera() const', 'false'),
        ]
        declarations = ''.join('    virtual '+s+';\n' for s, _ in self.defaults)
        self.sources = {
            'Core/IBase.h': '// virtual order and nonvirtual destructor.\n'+header('IBase'),
            'IO/Stream/IStream.h': header('IStream', 'INonlinearStream'),
            'IO/Stream/MemStream.h': header('IAsyncResult', 'IAsyncStream', 'IMemMapStream', 'IMemStream')
                                     +'class MemStream { public: virtual ~MemStream(); };\n',
            'Game/Objects/ICameraObject.h': header('ICameraObject').replace('public:\n', 'public:\n'+declarations),
        }
        self.assertEqual(tuple(self.sources), interfaces.HEADERS)
        self.pins = {k: sha256(v.encode()).hexdigest() for k, v in self.sources.items()}
        self.enterContext(patch.object(interfaces, 'PINS', self.pins))
        self.sources['other.h'] = header('Other')

    def test_only_empty_interface_destructors_and_camera_defaults(self):
        saved = self.sources.copy()
        result = interfaces.candidate(self.sources)
        self.assertEqual(self.sources, saved)
        self.assertEqual(result['other.h'], saved['other.h'])
        for path in interfaces.HEADERS:
            self.assertNotIn('protected:', result[path])
            self.assertNotIn('destructor', result[path])
            self.assertNotIn('~I', result[path])
            self.assertEqual(result[path].count('keep()'), saved[path].count('keep()'))
        self.assertIn('virtual ~MemStream();', result[interfaces.MEMORY])
        bodies = ''.join('    virtual '+s+' { return '+v+'; }\n' for s, v in self.defaults)
        self.assertIn(bodies, result[interfaces.CAMERA])
        with self.assertRaisesRegex(ValueError, 'changed'):
            interfaces.candidate(result)

    def test_missing_or_changed_headers(self):
        for path in interfaces.HEADERS:
            changed = self.sources.copy()
            changed[path] += '\n'
            with self.subTest(path=path), self.assertRaisesRegex(ValueError, 'changed'):
                interfaces.candidate(changed)
            del changed[path]
            with self.subTest(missing=path), self.assertRaisesRegex(ValueError, 'changed'):
                interfaces.candidate(changed)

    def test_malformed_new_pins_fail_closed(self):
        camera = interfaces.CAMERA
        for text in (self.sources[camera].replace('~ICameraObject', 'virtual ~ICameraObject'),
                     self.sources[camera].replace('allowCameraModeCycle();', 'allowCameraModeCycle() = 0;'),
                     self.sources[camera]+'allowCameraModeCycle();'):
            self.pins[camera] = sha256(text.encode()).hexdigest()
            with self.assertRaisesRegex(ValueError, 'unexpected'):
                interfaces.candidate({**self.sources, camera: text})
