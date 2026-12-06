# SPDX-License-Identifier: GPL-2.0-or-later
"""Offline release packager. Uses only Python's standard library.
LHA uses the classic uncompressed -lh0- format (level 0) for Amiga readers.
"""
from pathlib import Path
import hashlib
import io
import struct
import zipfile
import shutil

ROOT = Path(__file__).resolve().parent
OUT = ROOT / 'Output'
DIST = ROOT / 'Dist'
NAMES = ('xinput.class', 'XInputControl')
STAMP = (2026, 12, 6, 0, 0, 0)


def crc16(data):
    crc = 0
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ (0xa001 if crc & 1 else 0)
    return crc


def make_lha(entries):
    result = bytearray()
    dosdate = ((2026 - 1980) << 25) | (12 << 21) | (6 << 16)
    for name, data in entries.items():
        n = name.encode('ascii')
        # Header size excludes its size and checksum bytes.
        body = b'-lh0-' + struct.pack('<III', len(data), len(data), dosdate)
        body += bytes((0x20, 0, len(n))) + n + struct.pack('<H', crc16(data))
        if len(body) > 255:
            raise ValueError('LHA filename too long')
        result += bytes((len(body), sum(body) & 255)) + body + data
    return bytes(result) + b'\0'


def make_zip(entries):
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, 'w', compression=zipfile.ZIP_DEFLATED) as z:
        for name, data in entries.items():
            info = zipfile.ZipInfo(name, STAMP)
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data)
    return buf.getvalue()


def main():
    binaries = {}
    for name in NAMES:
        data = (OUT / name).read_bytes()
        if data[:4] != b'\0\0\x03\xf3' or (b'$VER: ' + name.encode() + b' 1.0 (06.12.2026)') not in data or b'RC1' in data:
            raise SystemExit('Wrong build: ' + name)
        binaries[name] = data
    expected = ''.join(hashlib.sha256(data).hexdigest() + '  ' + name + '\n' for name, data in binaries.items())
    if (OUT / 'SHA256SUMS.txt').read_text(encoding='ascii') != expected:
        raise SystemExit('SHA256 mismatch: run build_all.sh again')
    files = ['README.md', 'LICENSE', 'LICENSE-MIT', 'CREDITS.md', 'CHANGELOG.md', 'RELEASE.md', 'XInputClassic.readme', 'build_all.py', 'build_all.sh', 'package_release.py', '.gitignore']
    sources = {name: (ROOT / name).read_bytes() for name in files}
    for folder in ('source', 'docs', 'tests'):
        for p in sorted((ROOT / folder).rglob('*')):
            if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc':
                sources[p.relative_to(ROOT).as_posix()] = p.read_bytes()
    entries = dict(binaries)
    for name in ('README.md', 'LICENSE', 'LICENSE-MIT', 'CREDITS.md', 'CHANGELOG.md', 'XInputClassic.readme'):
        entries[name] = sources[name]
    entries['SHA256SUMS.txt'] = expected.encode('ascii')
    entries['Source.zip'] = make_zip(sources)
    DIST.mkdir(exist_ok=True)
    (DIST / 'XInputClassic-1.0.zip').write_bytes(make_zip(entries))
    (DIST / 'XInputClassic.lha').write_bytes(make_lha(entries))
    shutil.copyfile(ROOT / 'XInputClassic.readme', DIST / 'XInputClassic.readme')
    for p in sorted(DIST.iterdir()):
        if p.is_file():
            print(p.name, p.stat().st_size, hashlib.sha256(p.read_bytes()).hexdigest())


if __name__ == '__main__':
    main()
