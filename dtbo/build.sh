#!/bin/sh
# Build out/dtbo-minimal.img: a DTBO table whose entries match ginna but contain
# no fragments, so stock LK applies "nothing" to our mainline DTB.
set -e
cd "$(dirname "$0")/.."
mkdir -p out/dtbo
for s in dtbo/ginna-*.dts; do dtc -q -O dtb -b 0 -@ -o "out/dtbo/$(basename "$s" .dts).dtbo" "$s"; done
python3 -I - out/dtbo-minimal.img out/dtbo/ginna-*.dtbo <<'PY'
import struct, sys
out, ins = sys.argv[1], sys.argv[2:]
blobs = [open(f, 'rb').read() for f in ins]
hdr, esz = 32, 32
off = hdr + esz * len(blobs)
ents, data = b'', b''
for b in blobs:
    ents += struct.pack('>8I', len(b), off + len(data), 0, 0, 0, 0, 0, 0)
    data += b
img = struct.pack('>8I', 0xd7b7ab1e, off + len(data), hdr, esz, len(blobs), hdr, 2048, 0) + ents + data
open(out, 'wb').write(img)
print(out, len(img), 'bytes,', len(blobs), 'entries')
PY
