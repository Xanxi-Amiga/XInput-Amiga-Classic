# SPDX-License-Identifier: GPL-2.0-or-later
"""Optional offline verification against a locally installed historical SDK and binaries.
Usage: python tests/check_abi.py PATH_TO_PoseidonDeveloper PATH_TO_3_BINARIES
No source SDK or historical binary is distributed in this package.
"""
from pathlib import Path
import struct
import sys
sdk, bins = map(Path, sys.argv[1:])
fd = sdk / 'includes/fd/poseidon_lib.fd'
actual = {line.split('(')[0]: -30 - i*6 for i, line in enumerate(x for x in fd.read_text().splitlines() if x.startswith('psd'))}
expected = {'psdAllocVec':-30,'psdFreeVec':-36,'psdDelayMS':-66,'psdGetAttrsA':-132,'psdSetAttrsA':-138,'psdAllocPipe':-144,'psdFreePipe':-150,'psdPipeSetup':-156,'psdSendPipe':-168,'psdAbortPipe':-174,'psdWaitPipe':-180,'psdGetPipeActual':-186,'psdSpawnSubTask':-234,'psdFindEndpointA':-402,'psdCheckPipe':-426}
for name, offset in expected.items():
    assert actual[name] == offset, (name, actual[name], offset)
for name, count in [('poseidon.library',101),('hid.class',13),('rawwrap.class',13)]:
    d=(bins/name).read_bytes()
    u=lambda off:struct.unpack_from('>I',d,off)[0]
    assert u(0)==0x3f3 and u(4)==0
    base=20+4*u(8)+8
    r=d.index(b'\x4a\xfc',base)
    assert u(r+2)==r-base
    init=u(r+22)
    vec=u(base+init+4)
    actual_count=next(i for i in range(150) if u(base+vec+4*i)==0xffffffff)
    assert actual_count==count,(name,actual_count,count)
    print(name, actual_count, 'vectors')
print('15 public Poseidon offsets and 3 historical vector tables verified.')
