"""Prepare the reviewed local ZIP and 7z packages. Output is a new, private SD staging folder."""
import argparse
import hashlib
from pathlib import Path
import tempfile
import shutil
import subprocess
import os
from contextlib import contextmanager
import zipfile

# Archive digest, Title ID, author, tested target, translation release.
LA = "0100830004FB6000"
SR3 = "0100DE600BEEE000"
SOURCES = {
    "407b82dfbc7fe395d545ed5bd23756411255b8adf550d861c86d15328ff9f21a":
        (SR3, "MasaGratoR", "1.6.1", "PL"),
    "cdf371435c9cf6fe3c57329731cf566a12c7e9589482c1c7e6820efde03d6834":
        (LA, "MasaGratoR", "1.2", "PL"),
    "d6e46b09a244c2ba22e3c7287a948ca20003b44c1c7f88e09394f64c2ef22f5e":
        ("0100F2C0115B6000", "pogo", "1.4.3", "3.2"),
    "4d46f895e115981ba693fb177bbe640e67a55840f456593db4fcd992ea74ecc5":
        ("010055D009F78000", "Niux", "1.2.0", "0.89"),
    "30e9f0cae5484db0e26e6aced6dd9b3e957b2596c2c7af262b8aee97406aaeb2":
        ("010069401ADB8000", "pogo", "1.05", "1.0.0"),
}


@contextmanager
def entries(stream, title, tmp):
    if title != LA:
        with zipfile.ZipFile(stream) as z:
            yield ((i.filename, i.file_size, lambda i=i: z.open(i)) for i in z.infolist() if not i.is_dir())
        return
    # Extract only the expected files. Ignore the unrelated .vs project DB.
    exe = shutil.which("7zz") or shutil.which("7z")
    if not exe and os.name == "nt":
        exe = str(Path(os.environ["ProgramFiles"]) / "7-Zip" / "7z.exe")
    if not exe or not Path(exe).is_file():
        raise RuntimeError("Install 7-Zip (7z or 7zz) for L.A. Noire")
    names = [LA + "/config.ini", "exefs_patches/40F973CE3B5EC8D79551BFD61FDD4301.ips"]
    names.extend(LA + "/romfs/final/nx/" + f + ".nx" for f in
                 ("cases.big", "dlc.dlc10.big", "dlc.dlc8.big", "dlc.dlc9.big", "out.wad", "props.big"))
    source = Path(tmp) / "source"
    subprocess.run([exe, "x", "-y", "-o" + str(source), str(Path(stream.name).resolve()),
                    *(str(Path(name)) for name in names)], check=True, stdout=subprocess.DEVNULL)
    yield ((name, (source / name).stat().st_size, lambda name=name: (source / name).open("rb"))
           for name in names)


def prepare(archive, output):
    with archive.open("rb") as stream:
        fingerprint = hashlib.file_digest(stream, "sha256").hexdigest()
        if fingerprint not in SOURCES:
            raise ValueError(f"Unrecognized archive or wrong version: {archive.name}")
        title, author, version, release = SOURCES[fingerprint]
        base = output / "switch" / "NXTranslate" / "special"
        base.mkdir(parents=True, exist_ok=True)
        target = base / title
        if target.exists():
            raise FileExistsError(target)
        stream.seek(0)
        with tempfile.TemporaryDirectory(dir=base) as tmp, entries(stream, title, tmp) as files_in:
            folder = Path(tmp) / title
            groups = {"data": [], "ips": []}
            for path, size, opener in files_in:
                root = "" if title in (LA, SR3) else "atmosphere/"
                prefix = ("" if not root else "atmosphere/contents/") + title + "/"
                if path.startswith(prefix):
                    group, rel = "data", path[len(prefix):]
                elif path.startswith(root + "exefs_patches/") and path.endswith(".ips"):
                    group, rel = "ips", path.split("/")[-1]
                else:
                    raise ValueError(path)
                if any(part in ("", ".", "..") or "\\" in part or ":" in part for part in rel.split("/")):
                    raise ValueError(path)
                dst = folder / group / rel
                dst.parent.mkdir(parents=True, exist_ok=True)
                digest = hashlib.sha256()
                with opener() as src, dst.open("xb") as out:
                    while block := src.read(262144):
                        digest.update(block)
                        out.write(block)
                groups[group].append((rel, digest.hexdigest(), size))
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
