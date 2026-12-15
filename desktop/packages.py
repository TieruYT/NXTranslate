"""Prepare one new Atmosphere RomFS tree from a local ZIP. Never merge."""
from dataclasses import dataclass
import hashlib
import os
from pathlib import Path
import re
import stat
import tempfile
import zipfile

from formats import check

LIMIT = 512 * 1024 * 1024
ASSETS = {".msbt", ".msbp", ".sarc", ".szs", ".bea", ".dict", ".data", ".dat", ".bin",
          ".txt", ".json", ".csv", ".xml", ".locres", ".po", ".mo", ".srt", ".vtt",
          ".pack", ".zs", ".zstd", ".otf", ".ttf", ".bffnt", ".bfnt", ".bfres", ".bntx",
          ".arc", ".pak", ".bundle", ".bytes", ".assets", ".resource", ".ress", ".tsv"}


@dataclass(frozen=True)
class Package:
    title: str
    paths: tuple
    size: int
    ignored: int
    sha256: str


def inspect(stream, archive):
    entries = archive.infolist()
    check(len(entries) <= 12000)
    seen, titles, files = set(), set(), []
    ignored = total = 0
    for entry in entries:
        name = entry.orig_filename
        parts = name.removesuffix("/").split("/")
        check(len(name) <= 650 and len(parts) <= 36)
        for part in parts:
            check(part and not part.startswith(".") and part[-1] not in " ."
                  and not re.search(r'[\x00-\x1f<>:"\\|?*]',part)
                  and not re.fullmatch(r"(?i)(con|prn|aux|nul|com\d|lpt\d)(\..*)?",part)
                  and not getattr(os.path,"isreserved",lambda _: False)(part))
        mode = stat.S_IFMT(entry.external_attr >> 16)
        check(mode in (0,stat.S_IFREG,stat.S_IFDIR) and not entry.flag_bits & 1)
        if entry.is_dir():
            continue
        check(mode != stat.S_IFDIR)
        if parts[0].lower()=="switch":
            parts = parts[1:]
        if not parts or parts[0].lower()!="atmosphere":
            ignored += 1
            continue
        check(len(parts)>=5 and parts[1].lower()=="contents" and
              re.fullmatch("0100[0-9A-Fa-f]{9}000",parts[2]) and int(parts[2],16)>=0x0100000000010000,
              "Nieobsługiwany katalog Atmosphère / Unsupported Atmosphère tree")
        titles.add(parts[2].upper())
        check(len(titles)==1, "Wiele gier w ZIP / Multiple title IDs")
        if parts[3].lower()=="manual_html":
            ignored += 1
            continue
        check(parts[3].lower()=="romfs" and Path(parts[-1]).suffix.lower() in ASSETS,
              "Nieobsługiwany plik / Unsupported file • "+name)
        relative = "/".join(parts[4:])
        check(relative.casefold() not in seen and entry.file_size <= 128*1024*1024)
        seen.add(relative.casefold())
        total += entry.file_size
        check(total<=LIMIT and len(files)<4096)
        files.append((name,relative,entry.file_size))
    check(files and total, "Brak plików Atmosphère/romfs / No Atmosphère RomFS assets")
    stream.seek(0)
    return Package(titles.pop(),tuple(files),total,ignored,hashlib.file_digest(stream,"sha256").hexdigest())


def preview(path):
    with open(path,"rb") as stream:
        check(os.fstat(stream.fileno()).st_size <= LIMIT)
        with zipfile.ZipFile(stream) as archive:
            return inspect(stream,archive)


def prepare(path, root, expected):
    root = Path(root).resolve(strict=True)
    with open(path,"rb") as stream, zipfile.ZipFile(stream) as archive:
        check(os.fstat(stream.fileno()).st_size <= LIMIT and inspect(stream,archive)==expected,
              "ZIP uległ zmianie / ZIP changed")
        parent = root
        for leaf in ("atmosphere","contents"):
            parent /= leaf
            check(not parent.is_symlink() and not getattr(parent,"is_junction",lambda: False)())
            parent.mkdir(exist_ok=True)
        dest = parent/expected.title
        check(not any(p.name.casefold()==expected.title.lower() for p in parent.iterdir()),
              "Folder gry już istnieje. Zapis zatrzymany. / Existing game folder. Stopped.")
        with tempfile.TemporaryDirectory(dir=parent,prefix="nxt-") as temp:
            tree = Path(temp)/expected.title
            for name,relative,size in expected.paths:
                out = tree/"romfs"/relative
                out.parent.mkdir(parents=True,exist_ok=True)
                with archive.open(name) as src, out.open("xb") as dst:
                    while chunk := src.read(65536):
                        check(dst.tell()+len(chunk)<=size)
                        dst.write(chunk)
                    check(dst.tell()==size)
            check(not os.path.lexists(dest))
            tree.rename(dest)
        return dest
