"""Prepare only the three reviewed ZIPs. Output is a new, private SD staging folder."""
import argparse
import hashlib
from pathlib import Path
import tempfile
import zipfile

# Archive digest, Title ID, author, tested target, translation release.
SOURCES = {
    "d6e46b09a244c2ba22e3c7287a948ca20003b44c1c7f88e09394f64c2ef22f5e":
        ("0100F2C0115B6000", "pogo", "1.4.3", "3.2"),
    "4d46f895e115981ba693fb177bbe640e67a55840f456593db4fcd992ea74ecc5":
        ("010055D009F78000", "Niux", "1.2.0", "0.89"),
    "30e9f0cae5484db0e26e6aced6dd9b3e957b2596c2c7af262b8aee97406aaeb2":
        ("010069401ADB8000", "pogo", "1.05", "1.0.0"),
}


def prepare(archive, output):
    with archive.open("rb") as stream:
        fingerprint = hashlib.file_digest(stream, "sha256").hexdigest()
        if fingerprint not in SOURCES:
            raise ValueError(f"Unrecognized ZIP or wrong version: {archive.name}")
        title, author, version, release = SOURCES[fingerprint]
        base = output / "switch" / "NXTranslate" / "special"
        base.mkdir(parents=True, exist_ok=True)
        target = base / title
        if target.exists():
            raise FileExistsError(target)
        stream.seek(0)
        with tempfile.TemporaryDirectory(dir=base) as tmp, zipfile.ZipFile(stream) as z:
            folder = Path(tmp) / title
            groups = {"data": [], "ips": []}
            for item in z.infolist():
                if item.is_dir():
                    continue
                path = item.filename
                prefix = "atmosphere/contents/" + title + "/"
                if path.startswith(prefix):
                    group, rel = "data", path[len(prefix):]
                elif path.startswith("atmosphere/exefs_patches/") and path.endswith(".ips"):
                    group, rel = "ips", path.split("/")[-1]
                else:
                    raise ValueError(path)
                if any(part in ("", ".", "..") or "\\" in part or ":" in part for part in rel.split("/")):
                    raise ValueError(path)
                dst = folder / group / rel
                dst.parent.mkdir(parents=True, exist_ok=True)
                digest = hashlib.sha256()
                with z.open(item) as src, dst.open("xb") as out:
                    while block := src.read(262144):
                        digest.update(block)
                        out.write(block)
                groups[group].append((rel, digest.hexdigest(), item.file_size))
            for group, files in groups.items():
                if not files:
                    continue
                raw = "".join(f"{h}  {name}\n" for name, h, _ in sorted(files)).encode()
                pin = hashlib.sha256(raw).hexdigest()
                (folder / group / "nx-owner.txt").write_bytes((title + " " + pin + "\n").encode())
                print(title, author, version, release, group, len(files), sum(x[2] for x in files), pin,
                      files[0][0] if group == "ips" else "", flush=True)
            folder.rename(target)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("output", type=Path)
    cli.add_argument("archives", type=Path, nargs="+")
    args = cli.parse_args()
    for path in args.archives:
        prepare(path, args.output)
