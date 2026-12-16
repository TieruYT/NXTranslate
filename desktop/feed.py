"""Build a signed Switch feed from an explicitly selected set of reviewed Studio ZIPs."""
import argparse
import hashlib
from pathlib import Path
import tempfile
from nacl.signing import SigningKey
from formats import check
import catalog
import packages

MAX_INDEX = 4 * 1024 * 1024


def publish(rows, archives, destination, seed):
    """Emit a static directory. The private key and original ZIPs stay outside it."""
    destination = Path(destination).resolve()
    check(not destination.exists(), "Use a fresh destination")
    key = SigningKey(seed)
    body = bytearray(b"NXT-FEED-1\n")
    seen = set()
    destination.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as tmp:
        stage = Path(tmp)/"feed"
        stage.mkdir()
        for row in rows:
            if getattr(row, "manual", False) or row.language != "pl":
                continue
            check(row.title_id not in seen and len(seen) < 512)
            seen.add(row.title_id)
            archive = catalog.offline_zip(row, archives)
            check(archive is not None, "Missing ZIP for "+row.game)
            pack = packages.preview(archive, row)
            with tempfile.TemporaryDirectory(dir=tmp) as work:
                inbox = packages.prepare(archive, work, pack, inbox=True, row=row)
                manifest = (inbox/"nxt.txt").read_bytes()
                check(len(manifest) <= 3*1024*1024)
                check(row.game.isprintable() and len(row.game.encode("utf-8"))<=640)
                body.extend(f"{pack.title} {len(manifest)} {row.game}\n".encode("utf-8"))
                body.extend(manifest)
                check(len(body) <= MAX_INDEX-64)
                name = hashlib.sha256(manifest).hexdigest()+".nxt"
                with (stage/name).open("xb") as out:
                    for _,rel,size in sorted(pack.paths, key=lambda x:x[1].encode("utf-8")):
                        remaining = size
                        with (inbox/"romfs"/rel).open("rb") as src:
                            while block := src.read(262144):
                                remaining -= len(block)
                                check(remaining >= 0)
                                out.write(block)
                        check(remaining == 0)
                    check(out.tell() == pack.size)
            print(row.title_id, row.game, pack.size, flush=True)
        check(seen)
        (stage/"catalog.nxt").write_bytes(bytes(key.sign(bytes(body))))
        stage.rename(destination)
    return bytes(key.verify_key).hex()


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("catalog",type=Path)
    cli.add_argument("destination",type=Path)
    cli.add_argument("private_seed",type=Path,help="Raw 32-byte Ed25519 seed, stored outside the feed")
    args = cli.parse_args()
    print(publish(catalog.read_local(args.catalog), args.catalog.parent, args.destination, args.private_seed.read_bytes()))
