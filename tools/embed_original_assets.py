#!/usr/bin/env python3
"""Regenerate OriginalAssets.h from the supplied, hash-checked AV.DAT."""
from pathlib import Path
import hashlib
root=Path(__file__).resolve().parents[2]
data=(root/'original-binaries/AV.DAT').read_bytes()
expected='c1468971a22c0b5f1864ffff16fe72d6a5a03b48665df3205d6bee564ad390dd'
assert hashlib.sha256(data).hexdigest()==expected, 'Unexpected AV.DAT'
(root/'gav/OriginalAssets.h').write_text('// AV.DAT bytes; generated from the supplied original, SHA-256\n// '+expected+'\nstatic const unsigned char originalAssets[] = {\n'+''.join('  '+','.join(str(x) for x in data[i:i+24])+',\n' for i in range(0,len(data),24))+'};\n')
