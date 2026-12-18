"""Receive a single candidate set from a user-paired LAN console."""
import hashlib
import hmac
import ipaddress
import re
import socket
from pathlib import Path
import tempfile
from nacl.secret import SecretBox
from nacl.bindings import crypto_kx_client_session_keys, crypto_kx_keypair


def check(ok):
    if not ok:
        raise ValueError("Invalid transfer / Nieprawidłowy transfer")


def exact(conn, n):
    result = bytearray()
    while len(result) < n:
        chunk = conn.recv(min(n-len(result), 65536))
        if not chunk:
            raise ConnectionError("Transfer interrupted / Przerwano transfer")
        result.extend(chunk)
    return bytes(result)


def safe_path(root, name):
    parts = name.split("/")
    check(len(parts) > 1 and parts[0] in ("romfs", "ZeldaPL") and len(name) < 680)
    for p in parts:
        check(p and not p.startswith(".") and p[-1] not in " ." and
              not re.search(r'[\x00-\x1f<>:"\\|?*]', p) and
              not re.fullmatch(r"(?i)(con|prn|aux|nul|com\d|lpt\d)(\..*)?", p))
    allowed = (".msbt",".locres",".loc8",".loc",".po",".mo",".translation",".srt",".vtt",".sarc.zs",".data",
               ".dict",".szs",".bea",".dat",".txt",".json",".csv",".tsv",".xml",".yaml",
               ".yml",".ini",".toml",".bin",".arc",".sarc",".pak",".bundle",".bytes",".pack",".zs",".zstd")
    check(name.lower().endswith(allowed))
    path = root.joinpath(*parts)
    check(path.resolve().is_relative_to(root.resolve()))
    return path


def read_stream(conn, parent, code=None, show=None):
    version = exact(conn, 4)
    if version == b"NXT2" and code:
        prefix = exact(conn, 16)
        key = hashlib.sha256(code.encode("ascii")).digest()
        conn.sendall(hmac.digest(key, version+prefix, "sha256"))
    elif version == b"NXT3" and not code and show is not None:
        commitment = exact(conn, 32)
        public, secret = crypto_kx_keypair()
        conn.sendall(public)
        reveal = exact(conn, 48)
        check(hmac.compare_digest(hashlib.sha256(reveal).digest(), commitment))
        key, tx = crypto_kx_client_session_keys(public, secret, reveal[:32])
        prefix = reveal[32:]
        digits = int.from_bytes(hmac.digest(tx, reveal, "sha256")[:4], "big") % 1000000
        conn.sendall(hmac.digest(tx, version+commitment, "sha256"))
        show(f"{digits:06d}")
        conn.settimeout(68)
    else:
        raise ValueError("Check Switch version and pairing mode / Sprawdź wersję na konsoli i tryb parowania")
    box = SecretBox(key)

    def message(i):
        size = int.from_bytes(exact(conn, 4), "big")
        check(17 <= size <= 16*1024*1024+720)
        nonce = prefix+i.to_bytes(8, "little")
        return box.decrypt(exact(conn, size), nonce).split(b"\0", 1)

    title, empty = message(0)
    conn.settimeout(12)
    if show:
        show(None)
    check(not empty and re.fullmatch(rb"[0-9A-F]{16}", title))
    total = 0
    with tempfile.TemporaryDirectory(dir=parent, prefix=".nxt-") as tmp:
        folder = Path(tmp)/title.decode()
        for i in range(1, 4098):
            raw, content = message(i)
            if raw == b"END" and not content:
                check(i > 1)
                dest = Path(parent)/folder.name
                if dest.exists():
                    dest = dest.with_name(dest.name+"-"+Path(tmp).name[5:])
                check(not dest.exists())
                folder.rename(dest)
                return dest
            total += len(content)
            check(i <= 4096 and 0 < len(content) <= 16*1024*1024 and total <= 128*1024*1024)
            path = safe_path(folder, raw.decode("utf-8"))
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as file:
                file.write(content)
    raise ValueError("Transfer limit")


def receive(address, code, parent, show=None):
    ip = ipaddress.IPv4Address(address.strip())
    if not any(ip in ipaddress.ip_network(net) for net in ("192.168.0.0/16","10.0.0.0/8","172.16.0.0/12")):
        raise ValueError("Private IPv4 only / Wymagany prywatny adres IPv4")
    code = "".join(code.upper().split()) if code else None
    if code and not re.fullmatch(r"[A-F0-9]{24}", code):
        raise ValueError("24 characters / Kod ma 24 znaki")
    with socket.create_connection((str(ip), 46202), timeout=12) as conn:
        return read_stream(conn, parent, code, show)
