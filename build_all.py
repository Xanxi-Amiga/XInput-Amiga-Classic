# SPDX-License-Identifier: GPL-2.0-or-later
from pathlib import Path
import hashlib
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
CC = 'C:/amiga-gcc/bin/m68k-amigaos-gcc'
OUT = ROOT / 'Output'
if not any(Path(CC + ext).is_file() for ext in ('', '.exe')):
    sys.exit('Compiler not found: ' + CC)
OUT.mkdir(exist_ok=True)
common = ['-m68020', '-mcrt=nix20', '-O2', '-fomit-frame-pointer', '-fno-builtin', '-Wall', '-Wextra']
jobs = [
    ('xinput.class', ['-fno-toplevel-reorder', '-fno-tree-loop-distribute-patterns', '-nostartfiles', '-nostdlib', 'source/xinput.c', '-lgcc']),
    ('XInputControl', ['source/XInputControl.c']),
]
for name, _ in jobs:
    (OUT / name).unlink(missing_ok=True)
(OUT / 'SHA256SUMS.txt').unlink(missing_ok=True)
try:
    for name, args in jobs:
        cmd = [CC, *common, '-o', 'Output/' + name, *args]
        print(' '.join(cmd), flush=True)
        subprocess.run(cmd, cwd=ROOT, check=True)
        binary = (OUT / name).read_bytes()
        if binary[:4] != bytes.fromhex('000003f3') or (b'$VER: ' + name.encode() + b' 1.0 (06.12.2026)') not in binary or b'RC1' in binary:
            raise RuntimeError('Invalid Amiga HUNK or missing version string: ' + name)
    lines = []
    for name, _ in jobs:
        binary = (OUT / name).read_bytes()
        h = hashlib.sha256(binary).hexdigest()
        lines.append(f'{h}  {name}\n')
        print(f'{name}: {len(binary)} bytes  SHA256 {h}')
    (OUT / 'SHA256SUMS.txt').write_text(''.join(lines), encoding='ascii')
except (OSError, RuntimeError, subprocess.CalledProcessError) as exc:
    for name, _ in jobs:
        (OUT / name).unlink(missing_ok=True)
    sys.exit(f'Build failed: {exc}')
