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
    "9fe042dda242b60b25747ef0164358a52d02c45da868dc5bb77a10d425f2cab9":
        ("0100F2C0115B6000", "pogo", "1.4.2", "3.2"),
    "4d46f895e115981ba693fb177bbe640e67a55840f456593db4fcd992ea74ecc5":
        ("010055D009F78000", "Niux", "1.2.0", "0.89"),
    "30e9f0cae5484db0e26e6aced6dd9b3e957b2596c2c7af262b8aee97406aaeb2":
        ("010069401ADB8000", "pogo", "1.05", "1.0.0"),
    "1fd2d1e0d40b83b1fac4336c17bbd91a08eb5155cadd7f9e0bf6b7b70b5da2cf":
        ("010006E0230AC000", "talesofmaniac", "2.1.0", "v1.2"),
    "7d93b23e512a128a6ea39515a5827c0ec7835b4afb9ecc2d71cc65b24ecf876d":
        ("01005E701D168000", "talesofmaniac", "1.0.3", "v1.4"),
    "7811c66438b62c850655b278b3b9420084309e61e443101288d734e233deb565":
        ("01007A2027548000", "pogo", "1.0.3", "v5"),
    "37f6e2d24f1b4d545dd6cd89bc9f54f1a365f46fd50bb0cd483aac69addadd38":
        ("010067300059A000", "pogo", "1.9.589692", "2.1"),
    "bfcd67151e79bb713a428d47ecad21c3d03b548a0d7cdf50dff694e48b49c5eb":
        ("0100317013770000", "pogo", "1.6.2225577", "PL"),
    "d58ffddb69e34edfc74f2c676b2638d34eb0bf071d67d473158650bd0b84d524":
        ("010049900F546000", "Gracek", "1.1.1", "v1.1"),
    "026dac9188480f2612dca6f0ab7b57f654824c12bd93894f7d9d4bfc6e13897b":
        ("0100AC20128AC000", "talesofmaniac", "1.0.3", "v1.4"),
    "2d893e6ee0faf1f38ba63b7a3641cd689bbfc4c0f3b1e380406bbc56c0c004ff":
        ("0100E65002BB8000", "DNKSH Team / MartinJHN", "1.6.15.13", "2.2.9"),
    "1ce27088f2262dc7f13553bdb559f59a045a4bffc4f948067774c010b580e5b4":
        ("010007B010FCC000", "@masagrator", "1.0.3", "PL"),
    "e8b12a51d2784c4a19ae0214da1e79dd9d0071a9275a4ededd7c7088ad270e71":
        ("01007BB017812000", "@masagrator", "1.0.3", "PL"),
    "707f44b482b26149bf98114cfd7fda683d619913b622dbff6c417ca70a63b1cc":
        ("0100ABD01785C000", "@masagrator", "1.0.3", "PL"),
    "45cc0ddf5ea69746ae9fabba4f2418d74eb158b7840f2ae2e0e28d4a2ac2e71d":
        ("010060801843A000", "@masagrator", "1.6.2.21856", "PL"),
    "813bde4483c0c4f9b8c3e097cbb465eb388037e2f802611026190ca860af5f46":
        ("0100207007EB2000", "@masagrator", "1.2.1", "PL"),
}


@contextmanager
def entries(stream, title, tmp):
    if title != LA:
        with zipfile.ZipFile(stream) as z:
            yield ((i.filename.replace("\\", "/"), i.file_size, lambda i=i: z.open(i))
                   for i in z.infolist() if not i.is_dir())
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
            groups = {}
            owners = {}
            for path, size, opener in files_in:
                root = "" if title in (LA, SR3, "010007B010FCC000", "01007BB017812000", "0100ABD01785C000", "010060801843A000", "0100207007EB2000") else "atmosphere/"
                contents = root + "contents/" if root else ""
                if title == "0100E65002BB8000" and path.startswith("Spolszczenie Podmiana/Content/"):
                    group, rel = "data", "romfs/" + path[len("Spolszczenie Podmiana/"):]
                    owners[group] = title
                elif contents and path.startswith(contents):
                    parts = path.split("/", 3)
                    if len(parts) < 4:
                        raise ValueError(path)
                    tid = parts[2].upper()
                    group = "data" if tid == title else f"extra-{tid}"
                    rel = parts[3]
                    owners[group] = tid
                elif not contents and path.startswith(title + "/"):
                    group, rel = "data", path[len(title) + 1:]
                    owners[group] = title
                elif (path.startswith(root + "exefs_patches/") or path.startswith(root + "nro_patches/")) and path.endswith(".ips"):
                    group, rel = "ips", path.split("/")[-1]
                    owners[group] = title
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
                groups.setdefault(group, []).append((rel, digest.hexdigest(), size))
            for group, files in sorted(groups.items()):
                if not files:
                    continue
                raw = "".join(f"{h}  {name}\n" for name, h, _ in sorted(files)).encode()
                pin = hashlib.sha256(raw).hexdigest()
                (folder / group / "nx-owner.txt").write_bytes((owners[group] + " " + pin + "\n").encode())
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
