"""Strict readers for the observed LE message archives. No filesystem extraction."""
from dataclasses import dataclass
import re
import struct
import zstandard as zstd

LIMIT = 32 * 1024 * 1024


def check(ok, message="Invalid or unsupported archive"):
    if not ok:
        raise ValueError(message)


def u(b, pos, size=4):
    check(0 <= pos <= len(b)-size)
    return int.from_bytes(b[pos:pos+size], "little")


def part(b, start, count):
    check(0 <= start <= start+count <= len(b))
    return b[start:start+count]


def yaz0(data):
    check(data[:4] == b"Yaz0" and len(data) >= 16)
    length = int.from_bytes(data[4:8], "big")
    check(0 < length <= LIMIT)
    result = bytearray()
    p = 16
    while len(result) < length:
        mask = data[p]
        p += 1
        for bit in range(7, -1, -1):
            if mask & (1 << bit):
                result.append(data[p])
                p += 1
            else:
                x, y = data[p:p+2]
                p += 2
                distance = ((x & 15) << 8) + y + 1
                check(distance <= len(result))
                count = (x >> 4) + 2
                if count == 2:
                    count = data[p] + 18
                    p += 1
                for _ in range(count):
                    result.append(result[-distance])
            if len(result) >= length:
                break
    check(len(result) == length)
    return bytes(result)


def literals(data, header):
    return b"Yaz0" + len(data).to_bytes(4, "big") + header[8:16] + b"".join(
        b"\xff" + data[i:i+8] for i in range(0, len(data), 8))


def sarc(data):
    check(data[:8] == b"SARC\x14\x00\xff\xfe" and u(data, 8) == len(data))
    check(data[20:24] == b"SFAT")
    base, total = u(data, 12), u(data, 26, 2)
    names = 32 + total*16
    check(data[names:names+4] == b"SFNT" and names+8 <= base <= len(data))
    last = base
    for p in range(32, names, 16):
        ref = u(data, p+4)
        check(ref >> 24 == 1, "Anonymous SARC file")
        name = names + 8 + 4*(ref & 0xffffff)
        end = data.index(b"\0", name, base)
        start, stop = base + u(data, p+8), base + u(data, p+12)
        check(last <= start <= stop <= len(data), "Unsorted SARC")
        last = stop
        yield data[name:end].decode(), data[start:stop], p


def bea(data):
    check(data[:4] == b"SCNE" and data[12:14] == b"\xff\xfe")
    check(0 < u(data, 28) < len(data))
    total, table = u(data, 32), u(data, 48, 8)
    check(0 < total < 4096)
    remaining = LIMIT
    for i in range(total):
        p = u(data, table+8*i, 8)
        check(data[p:p+4] == b"ASST" and u(data, p+4) == 72)
        location = u(data, p+64, 8)
        name = part(data, location+2, u(data, location, 2)).decode()
        if not name.lower().endswith(".msbt"):
            continue
        chunk = part(data, u(data, p+56, 8), u(data, p+20))
        size = u(data, p+24)
        check(0 < size <= remaining and zstd.frame_content_size(chunk) in (-1, size))
        remaining -= size
        raw = zstd.ZstdDecompressor(max_window_size=32768).decompress(chunk, max_output_size=size)
        check(len(raw) == size)
        yield name, raw, p


def sections(data):
    check(data[:10] == b"MsgStdBn\xff\xfe" and data[12] == 1, "Expected LE UTF-16 MSBT")
    check(u(data, 18) == len(data), "MSBT size mismatch")
    p = 32
    for _ in range(u(data, 14, 2)):
        size = u(data, p+4)
        end = p+16+size
        yield data[p:p+4], p, part(data, p+16, size)
        p = (end+15) & ~15
    check(p == len(data))


def strings(body):
    n = u(body, 0)
    check(n < 100000 and 4+4*n <= len(body))
    offsets = [u(body, 4+i*4) for i in range(n)] + [len(body)]
    check(offsets[0] == 4+4*n and offsets == sorted(offsets), "Unexpected TXT2 offsets")
    return [body[x:y] for x, y in zip(offsets, offsets[1:])]


def labels(body):
    names = {}
    groups = u(body, 0)
    check(groups <= 65536)
    for i in range(groups):
        count, p = struct.unpack_from("<II", body, 4+8*i)
        for _ in range(count):
            n = body[p]
            names[u(body, p+1+n)] = body[p+1:p+1+n].decode()
            p += 5+n
    return names


def decode(raw):
    check(raw.endswith(b"\0\0"))
    i, start = 0, 0
    controls, pieces = [], []
    while i < len(raw)-2:
        c = u(raw, i, 2)
        if c < 32 or 0xe000 <= c <= 0xf8ff:
            length = 8+u(raw, i+6, 2) if c == 14 else 6 if c == 15 else 2
            pieces.append(raw[start:i].decode("utf-16le"))
            pieces.append(f"[[{len(controls)}]]")
            controls.append(part(raw, i, length))
            i += length
            start = i
        else:
            i += 2
    check(i == len(raw)-2)
    pieces.append(raw[start:i].decode("utf-16le"))
    return "".join(pieces), controls


TOKEN = re.compile(r"\[\[\d+\]\]|%(?:\d+\$)?[sdfiu]|\{[^{}\n]*\}|</?[\w=:# .-]+>")


def encode(original, target):
    text, controls = decode(original)
    check(isinstance(target, str) and len(target) <= 32768 and target.strip(), "Invalid translation")
    check(TOKEN.findall(text) == TOKEN.findall(target), "Modified control codes")
    check(not re.search(r"[\x00-\x1f\ue000-\uf8ff]", target), "Unexpected raw control")
    pieces = re.split(r"(\[\[\d+\]\])", target)
    result = b"".join(controls[int(x[2:-2])] if i % 2 else x.encode("utf-16le")
                      for i, x in enumerate(pieces)) + b"\0\0"
    check(decode(result) == (target, controls))
    return result


@dataclass
class Entry:
    key: str
    label: str
    text: str
    raw: bytes


def entries(name, data):
    chunks = {tag: body for tag, _, body in sections(data)}
    table = labels(chunks[b"LBL1"]) if b"LBL1" in chunks else {}
    for i, raw in enumerate(strings(chunks[b"TXT2"])):
        yield Entry(f"{name}#{i}", table.get(i, ""), decode(raw)[0], raw)


def rewrite_msbt(name, data, changes):
    result = bytearray(data[:32])
    for tag, pos, body in sections(data):
        if tag != b"TXT2":
            result.extend(data[pos:(pos+16+len(body)+15) & ~15])
            continue
        rows = strings(body)
        payload = bytearray(4+4*len(rows))
        struct.pack_into("<I", payload, 0, len(rows))
        for i, row in enumerate(rows):
            key = f"{name}#{i}"
            struct.pack_into("<I", payload, 4+4*i, len(payload))
            payload.extend(encode(row, changes[key]) if key in changes else row)
        result.extend(tag+struct.pack("<I", len(payload))+data[pos+8:pos+16]+payload)
        result.extend(b"\xab" * (-len(result) % 16))
    struct.pack_into("<I", result, 18, len(result))
    return bytes(result)


def rewrite_szs(blob, changes):
    if not changes:
        return blob
    data = yaz0(blob)
    base = u(data, 12)
    out = bytearray(data[:base])
    expected = {}
    for name, raw, pos in sarc(data):
        check(name.endswith(".msbt") and u(data, pos+8) % 128 == 0)
        expected.update({e.key: changes.get(e.key, e.text) for e in entries(name, raw)})
        new = rewrite_msbt(name, raw, changes)
        out.extend(bytes(-(len(out)-base) % 128))
        start = len(out) - base
        struct.pack_into("<II", out, pos+8, start, start+len(new))
        out.extend(new)
    check(changes.keys() <= expected.keys())
    struct.pack_into("<I", out, 8, len(out))
    result = literals(bytes(out), blob)
    verified = {e.key: e.text for name, raw, _ in sarc(yaz0(result)) for e in entries(name, raw)}
    check(verified == expected, "SZS verification failed")
    return result
