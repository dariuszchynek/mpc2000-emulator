# SPDX-License-Identifier: BSD-3-Clause
"""Validate user-supplied files and prepare a private disposable floppy copy."""
import hashlib
import json
from pathlib import Path
import shutil
import struct

EXE_BYTES = 196404
EXE_SHA256 = '7f9bd6ab314a8ebd9f20954b85583aac3a6a4697c2568d55642deffca4b49de5'


def sha256(path):
    digest = hashlib.sha256()
    with Path(path).open('rb') as incoming:
        for block in iter(lambda: incoming.read(1024 * 1024), b''):
            digest.update(block)
    return digest.hexdigest()


def validate(exe, disk):
    exe, disk = Path(exe), Path(disk)
    if exe.stat().st_size != EXE_BYTES or sha256(exe) != EXE_SHA256:
        raise ValueError('Expected the supported, unmodified MPC2000.EXE OS 1.72; see docs/FIRMWARE.md')
    data = exe.read_bytes()
    word = lambda offset: struct.unpack_from('<H', data, offset)[0]
    if data[:2] != b'MZ' or (word(8)*16, word(20), word(22)) != (0xe00, 0x215, 0):
        raise ValueError('Unexpected EXE entry contract')
    suffix = disk.suffix.lower()
    size = disk.stat().st_size
    with disk.open('rb') as incoming:
        header = incoming.read(16)
    if suffix == '.hfe':
        if not header.startswith(b'HXCPICFE') or not 512 <= size <= 32*1024*1024:
            raise ValueError('Expected an HFE v1 floppy image')
    elif suffix == '.img':
        if size != 1474560:
            raise ValueError('Raw IMG support currently expects a 1.44 MB floppy')
    else:
        raise ValueError('Choose a boot floppy in .hfe or .img format')
    return {'exe_sha256': EXE_SHA256, 'disk_sha256': sha256(disk), 'disk_bytes': size,
            'disk_extension': suffix, 'disk_contents_verified': False}


def stage(exe, disk, session, expected):
    media = Path(session) / 'media'
    media.mkdir(exist_ok=False)
    staged_exe, staged_disk = media / 'MPC2000.EXE', media / ('boot' + expected['disk_extension'])
    for source, target, digest in [(exe, staged_exe, expected['exe_sha256']), (disk, staged_disk, expected['disk_sha256'])]:
        with Path(source).open('rb') as incoming, target.open('xb') as outgoing:
            shutil.copyfileobj(incoming, outgoing)
        if sha256(target) != digest:
            raise ValueError('Input changed while copying; emulator was not launched')
        target.chmod(0o600)
    report = dict(expected, source_exe=str(Path(exe).resolve()), source_disk=str(Path(disk).resolve()),
                  state='staged', original_files_modified=False)
    (media / 'manifest.json').write_text(json.dumps(report, indent=2) + '\n')
    return staged_exe, staged_disk


def stage_dev(exe, disk, session):
    """DEV: copy a custom (non-stock) EXE and optional disk into the session, no identity checks.

    For running project proof-of-concept binaries on the dev-enabled build only
    (the driver honors MPC2000_DEV_EXE). Returns (staged_exe, staged_disk|None)."""
    media = Path(session) / 'media'
    media.mkdir(exist_ok=False)
    exe = Path(exe)
    staged_exe = media / 'CUSTOM.EXE'
    shutil.copyfile(exe, staged_exe)
    staged_exe.chmod(0o600)
    staged_disk = None
    if disk is not None:
        disk = Path(disk)
        staged_disk = media / ('boot' + (disk.suffix.lower() or '.img'))
        shutil.copyfile(disk, staged_disk)
        staged_disk.chmod(0o600)
    report = {'state': 'staged-dev', 'identity_validated': False,
              'source_exe': str(exe.resolve()),
              'source_disk': (str(Path(disk).resolve()) if disk is not None else None),
              'original_files_modified': False}
    (media / 'manifest.json').write_text(json.dumps(report, indent=2) + '\n')
    return staged_exe, staged_disk
