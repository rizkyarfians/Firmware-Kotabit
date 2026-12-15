"""Bundle Blockly in the OTA image. No network dependency on the phone."""
from pathlib import Path
import gzip
import hashlib
import tarfile
import urllib.request

root = Path.cwd()
cache = root / ".pio" / "kotabit"
cache.mkdir(parents=True, exist_ok=True)
archive = cache / "blockly-12.3.1.tgz"
digest = "db4bc842dce079a52e2f9034299c984bf718d226b6f4c131a83e42916986da2e"
if not archive.exists():
    url = "https://registry.npmjs.org/blockly/-/" + archive.name
    with urllib.request.urlopen(url, timeout=90) as response:
        data = response.read()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError("Blockly archive checksum mismatch")
    archive.write_bytes(data)
if hashlib.sha256(archive.read_bytes()).hexdigest() != digest:
    raise ValueError("Remove invalid " + str(archive))

with tarfile.open(archive) as pack:
    lib = b"\n".join(pack.extractfile("package/" + f).read()
                     for f in ("blockly_compressed.js", "msg/id.js"))
assets = {"studio": (root / "web/index.html").read_bytes(), "blockly": lib,
          "licenseText": (root / "web/Blockly-LICENSE.txt").read_bytes()}
header = []
for name, source in assets.items():
    payload = gzip.compress(source, compresslevel=9, mtime=0)
    header.append("static const unsigned char %s[] PROGMEM = {" % name)
    for i in range(0, len(payload), 32):
        header.append(",".join(map(str, payload[i:i+32])) + ",")
    header.append("};")
out = cache / "Studio.h"
body = "\n".join(header) + "\n"
if not out.exists() or out.read_text() != body:
    out.write_text(body)
if "Import" in globals():
    Import("env")
    env.Append(CPPPATH=[str(cache)])
else:
    (cache / "blockly.js").write_bytes(lib)
