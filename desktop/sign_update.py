"""Sign the executable update descriptor locally. Never upload the seed."""
import argparse
import hashlib
from pathlib import Path
import re
from struct import unpack_from

from nacl.signing import SigningKey


def sign(nro: Path, seed: Path) -> bytes:
    header = (Path(__file__).resolve().parents[1] / "source/update.hpp").read_text("utf8")
    version = re.search(r'Current\[\]="([0-9.]+)"', header)[1]
    public = re.search(r'PublicKey\[\]="([a-f0-9]{64})"', header)[1]
    if nro.name != f"NXTranslate-{version}.nro" or not 0x4000 <= nro.stat().st_size <= 32*1024**2:
        raise ValueError("Check file name, version and size")
    data = nro.read_bytes()
    base, = unpack_from("<I", data, 24)
    if data[16:20] != b"NRO0" or data[base:base+4] != b"ASET":
        raise ValueError("Not a Switch NRO with assets")
    nacp, length = unpack_from("<QQ", data, base+24)
    meta = data[base+nacp:base+nacp+length]
    if len(meta) != length or length < 0x3070 or not meta.startswith(b"NX Translate\0") or \
            meta[0x3060:0x3070].split(b"\0")[0] != version.encode():
        raise ValueError("Unexpected NACP title or version")
    key = SigningKey(seed.read_bytes())
    if bytes(key.verify_key).hex() != public:
        raise ValueError("Incorrect application signing key")
    digest = hashlib.sha256(data).hexdigest()
    message = f"NXTRANSLATE-NRO-1\n{version}\n{len(data)}\n{digest}\n".encode("ascii")
    signed = bytes(key.sign(message))
    key.verify_key.verify(signed)
    return signed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("nro", type=Path)
    parser.add_argument("seed", type=Path)
    args = parser.parse_args()
    output = args.nro.with_name("NXTranslate.update")
    descriptor = sign(args.nro, args.seed)
    output.write_bytes(descriptor)
    print("Signed", output, len(descriptor), "bytes")
