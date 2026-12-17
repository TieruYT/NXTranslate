"""Check the exact contents of a built single-file distribution (offline)."""
import re
import ssl
import struct
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
assets = root / "assets"
expected = {"online.txt": "official.txt", "cacert.pem": "mozilla-ca.crt",
            "LICENSE-certifi": "LICENSE-certifi", "catalog.nxt": "catalog.snapshot"}


def embedded(nro):
    assert nro[16:20] == b"NRO0"
    start, = struct.unpack_from("<I", nro, 24)
    assert nro[start:start+4] == b"ASET"
    _, _, nacp, nacp_size, image, length = struct.unpack_from("<6Q", nro, start+8)
    assert nacp_size >= 0x3070 and image >= nacp+nacp_size
    version = nro[start+nacp+0x3060:start+nacp+0x3070].split(b"\0")[0].decode("ascii")
    makefile = (root/"Makefile").read_text(encoding="utf-8")
    assert version == re.search(r"^APP_VERSION := (\S+)", makefile, re.M)[1]
    update = (root/"source/update.hpp").read_text(encoding="utf-8")
    assert version == re.search(r'Current\[\]="([^"]+)"', update)[1]
    assert nro[start+nacp:start+nacp+13] == b"NX Translate\0"
    assert re.search(r'PublicKey\[\]="([a-f0-9]{64})"', update)
    rom = nro[start+image:start+image+length]
    assert len(rom) == length
    header, _, _, dirs, _, _, _, table, size, data = struct.unpack_from("<10Q", rom)
    assert header == 80 and table+size <= length
    child, current = struct.unpack_from("<II", rom, dirs+8)
    assert child == 0xffffffff
    result = {}
    while current != 0xffffffff:
        assert current+32 <= size
        pos = table+current
        parent, current, offset, count, _, n = struct.unpack_from("<IIQQII", rom, pos)
        assert not parent and 0 < n <= 80 and pos+32+n <= table+size
        name = rom[pos+32:pos+32+n].decode("ascii")
        assert name in expected and name not in result and data+offset+count <= length
        value = rom[data+offset:data+offset+count]
        assert value == (assets/expected[name]).read_bytes(), name
        result[name] = value
    assert result.keys() == expected.keys()
    url, key = result["online.txt"].decode("ascii").splitlines()
    assert url == "https://github.com/TieruYT/NXTranslate-feed/releases/download/feed"
    assert re.fullmatch("[a-f0-9]{64}", key)
    assert result["catalog.nxt"][64:].startswith(b"NXT-FEED-1\n")
    ca = result["cacert.pem"].decode("ascii")
    assert "PRIVATE KEY" not in ca
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
    context.load_verify_locations(cadata=ca)
    assert context.cert_store_stats()["x509_ca"] > 0
    print(version, "NRO assets OK:", len(result), "files,", ca.count("BEGIN CERTIFICATE"), "certificates")
    return result


if __name__ == "__main__":
    embedded(Path(sys.argv[1]).read_bytes())
