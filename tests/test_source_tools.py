# SPDX-License-Identifier: BSD-3-Clause
"""Synthetic host-side checks. No firmware, MAME build, GUI or guest execution."""
import hashlib
import io
from pathlib import Path
import struct
import tarfile
import tempfile
import unittest
from unittest.mock import patch

from tools import firmware
from tools.audit_public import audit
from tools.fetch_mame import extract


class MediaStaging(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.exe, self.disk = self.root / 'owned.exe', self.root / 'owned.hfe'
        # Artificial MZ-shaped test data, not copied from any operating system.
        data = bytearray(firmware.EXE_BYTES)
        data[:2] = b'MZ'
        for offset, value in [(8, 0xe0), (20, 0x215), (22, 0)]:
            struct.pack_into('<H', data, offset, value)
        self.exe.write_bytes(data)
        self.disk.write_bytes(b'HXCPICFE' + bytes(504))
        self.pin = patch.object(firmware, 'EXE_SHA256', hashlib.sha256(data).hexdigest())
        self.pin.start()
        self.addCleanup(self.pin.stop)

    def test_wrong_executable_is_rejected(self):
        self.exe.write_bytes(b'not an OS')
        with self.assertRaises(ValueError):
            firmware.validate(self.exe, self.disk)

    def test_disk_header_is_required(self):
        self.disk.write_bytes(b'wrong header' + bytes(512))
        with self.assertRaises(ValueError):
            firmware.validate(self.exe, self.disk)

    def test_original_is_unchanged_when_session_disk_is_written(self):
        expected = firmware.validate(self.exe, self.disk)
        before = self.disk.read_bytes()
        session = self.root / 'session'
        session.mkdir()
        copied_exe, copied_disk = firmware.stage(self.exe, self.disk, session, expected)
        self.assertEqual(copied_exe.read_bytes(), self.exe.read_bytes())
        copied_disk.write_bytes(b'guest write')
        self.assertEqual(self.disk.read_bytes(), before)

    def test_refuses_existing_session_media(self):
        expected = firmware.validate(self.exe, self.disk)
        session = self.root / 'session'
        session.mkdir()
        firmware.stage(self.exe, self.disk, session, expected)
        with self.assertRaises(FileExistsError):
            firmware.stage(self.exe, self.disk, session, expected)

    def test_changed_disk_is_detected_before_guest_execution(self):
        expected = firmware.validate(self.exe, self.disk)
        self.disk.write_bytes(b'HXCPICFE' + bytes(505))
        session = self.root / 'session'
        session.mkdir()
        with self.assertRaises(ValueError):
            firmware.stage(self.exe, self.disk, session, expected)


class SourceArchive(unittest.TestCase):
    def test_rejects_archive_traversal(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            archive = folder / 'test.tar.gz'
            with tarfile.open(archive, 'w:gz') as output:
                entry = tarfile.TarInfo('source/../../escape')
                entry.size = 1
                output.addfile(entry, io.BytesIO(b'x'))
            with self.assertRaises(ValueError):
                extract(archive, folder / 'out', 'source')
            self.assertFalse((folder / 'out').exists())

    def test_regular_source_and_internal_link(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            archive = folder / 'test.tar.gz'
            with tarfile.open(archive, 'w:gz') as output:
                entry = tarfile.TarInfo('source/file.txt')
                entry.size = 3
                output.addfile(entry, io.BytesIO(b'abc'))
                link = tarfile.TarInfo('source/link.txt')
                link.type = tarfile.SYMTYPE
                link.linkname = 'file.txt'
                output.addfile(link)
            extract(archive, folder / 'out', 'source')
            self.assertEqual((folder / 'out/source/link.txt').read_bytes(), b'abc')


class PublicAudit(unittest.TestCase):
    def test_unknown_file_is_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            (folder / 'PUBLIC_FILES.txt').write_text('PUBLIC_FILES.txt\nREADME.md\n')
            (folder / 'README.md').write_text('Clean source\n')
            self.assertEqual(audit(folder, strict=True), 2)
            (folder / 'unexpected.data').write_bytes(bytes(8))
            with self.assertRaises(ValueError):
                audit(folder, strict=True)

    def test_binary_cannot_be_whitelisted_as_documentation(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            (folder / 'PUBLIC_FILES.txt').write_text('PUBLIC_FILES.txt\nREADME.md\n')
            (folder / 'README.md').write_bytes(b'MZ' + bytes(12))
            with self.assertRaises(ValueError):
                audit(folder, strict=True)


if __name__ == '__main__':
    unittest.main()
