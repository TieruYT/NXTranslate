"""Prepare one new Atmosphere RomFS tree from a local ZIP. Never merge."""
from dataclasses import dataclass
import hashlib
import os
from pathlib import Path
import re
import stat
import shutil
import tempfile
import zipfile

from formats import check

MAX_FILE = 512 * 1024 * 1024
LIMIT = 1024 * 1024 * 1024
UNPACKED = 1024 * 1024 * 1024
TID = r"0100[0-9A-Fa-f]{9}000"
ASSETS = {".msbt", ".msbp", ".sarc", ".szs", ".bea", ".dict", ".data", ".dat", ".bin",
          ".txt", ".json", ".csv", ".xml", ".locres", ".po", ".mo", ".srt", ".vtt",
          ".pack", ".zs", ".zstd", ".otf", ".ttf", ".bffnt", ".bfnt", ".bfres", ".bntx",
          ".arc", ".pak", ".ucas", ".utoc", ".bundle", ".bytes", ".assets", ".resource", ".ress", ".tsv",
          ".yc", ".zst", ".xtx", ".tbl", ".fnt", ".sblarc", ".sbfarc", ".srsizetable", ".brfnt",
          ".pkz", ".unity3d"}


@dataclass(frozen=True)
class Package:
    title: str
    paths: tuple
    size: int
    ignored: int
    sha256: str


def extra_romfs_asset(title, relative):
    # Called after normalization and path checks in inspect().
    ext = Path(relative).suffix.lower()
    if title == "010079901C898000":
        return relative in {
            "1/PIX/TBC_EN_HD.DDS",
            "1/PIX/VERSE_EN_HD.DDS",
            "1/TEX/FONT0.DDS",
            "1/TEX/FONT0_OG.DDS",
            "1/TEX/FONT1.DDS",
            "2/PIX/THEEND_EN_HD.DDS",
            "2/TEX/FONT0.DDS",
            "2/TEX/FONT0_OG.DDS",
        }
    if title == "0100217023F6C000":
        return relative in {"game.win", "translations.ini"}
    if title == "010038B015560000":
        root = "resources/release/master/nxd/"
        return ((ext == ".nxd" and relative.startswith(root)) or
                (ext == ".pzd" and relative.startswith(root + "text/")))
    if title == "010076F0049A2000":
        return ((ext == ".idd" and relative.startswith(("id/jp/", "id/us/"))) or
                (ext == ".mes" and relative.startswith(("mess/jp/", "mess/us/"))))
    return title == "01007960049A0000" and relative == "data005.cpk"


def pokemon_asset(title, relative):
    # Mirror installer::asset. Never allow these extensions globally.
    if title == "01001F5010DFA000" and relative in {
        "bin/archive/appli/battle_menu_eng.gfpak", "bin/archive/appli/resident_hud_arc01_eng.gfpak"}:
        return True
    if title in {"0100A3D008C5C000", "01008F6008C5E000"}:
        return relative in {"arc/data.trpfd", "appli/font/bin/FOT-RodinNTLGPro-B.bfotf",
                            "appli/font/bin/FOT-RodinNTLGPro-DB.bfotf", "appli/font/bin/FOT-UDKakugoC80Pro-B.bfotf",
                            "appli/font/bin/FOT-UDKakugoC80Pro-DB.bfotf"}
    galar = title in {"0100ABF008968000", "01008DB008C2C000"}
    if galar and relative in {"bin/font/font_data.prmb", "bin/font/or_font.BFOTF"}:
        return True
    return (galar or title in {"01001F5010DFA000", "010003F003A34000", "0100187003A36000"}) and relative in {
        "bin/font/FOT-RodinNTLGPro-DB.BFOTF", "bin/font/FOT-UDKakugoC80Pro-DB.BFOTF"}


def inspect(stream, archive, pin=None):
    # A wrapper such as Mod/romfs carries no title ID. Require an exact, reviewed ZIP.
    stream.seek(0)
    digest=hashlib.file_digest(stream,"sha256").hexdigest()
    bound=""
    if pin:
        bound,expected_hash=pin
        check(re.fullmatch(TID,bound) and digest==expected_hash,
              "Inny ZIP niż w katalogu / Archive differs from catalog")
    entries = archive.infolist()
    check(len(entries) <= 12000)
    # The explicit console tree always wins over a sibling emulator export.
    explicit=re.compile(r"(?i)^(?:(?:switch|wersja_konsola)/)?(?:atmosphere/|"+TID+r"/)")
    wrapper=bound and not any(explicit.match(e.orig_filename) for e in entries if not e.is_dir())
    seen, titles, files = set(), set(), []
    ignored = total = 0
    roots = set()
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
        # Select one console layout. Never merge alternate editions or emulator trees.
        if parts[0].lower() in ("switch","wersja_konsola"):
            parts = parts[1:]
        if parts and parts[0].lower()=="atmosphere":
            check(len(parts)>=5 and parts[1].lower()=="contents" and re.fullmatch(TID,parts[2]),
                  "Nieobsługiwany katalog Atmosphère / Unsupported Atmosphère tree")
            tid,section,tail = parts[2],parts[3].lower(),parts[4:]
        elif parts and re.fullmatch(TID,parts[0]):
            check(len(parts)>=3)
            tid=parts[0]
            idx=1 if parts[1].lower() in ("romfs","exefs","zeldapl","trailspl") else 2
            section,tail=parts[idx].lower(),parts[idx+1:]
        elif wrapper and len(parts)>=3 and parts[1].lower()=="romfs":
            tid,section,tail=bound,"romfs",parts[2:]
        elif wrapper and any(part.lower() in ("exefs","zeldapl","trailspl") for part in parts):
            raise ValueError("Tylko dane RomFS / Only RomFS data")
        else:
            ignored += 1
            continue
        check(int(tid,16)>=0x0100000000010000)
        titles.add(tid.upper())
        check(len(titles)==1, "Wiele gier w ZIP / Multiple title IDs")
        if section=="manual_html":
            ignored += 1
            continue
        # Luigi's Mansion 3 uses a data container at the RomFS root.
        lm3 = tid.upper()=="0100DCA0064A6000" and tail==["init.patch"]
        check(section=="romfs" and tail and (lm3 or pokemon_asset(tid.upper(), "/".join(tail))
              or extra_romfs_asset(tid.upper(), "/".join(tail)) or Path(tail[-1]).suffix.lower() in ASSETS),
              "Tylko dane RomFS / Only RomFS data • "+name)
        relative = "/".join(tail)
        roots.add(name[:-len(relative)].casefold())
        check(len(roots)==1,"Kilka wariantów RomFS / Multiple RomFS variants")
        check(relative.casefold() not in seen and entry.file_size <= MAX_FILE)
        seen.add(relative.casefold())
        total += entry.file_size
        check(total<=UNPACKED and len(files)<4096)
        files.append((name,relative,entry.file_size))
    check(files and total, "Brak plików Atmosphère/romfs / No Atmosphère RomFS assets")
    title=titles.pop()
    check(not bound or title==bound,"Title ID mismatch / Inna gra w ZIP")
    for rel in seen:
        if rel.endswith((".utoc",".ucas")):
            check(all(rel[:-5]+ext in seen for ext in (".ucas",".utoc",".pak")),
                  "Niepełny zestaw Unreal / Incomplete Unreal file set")
    return Package(title,tuple(files),total,ignored,digest)


def preview(path,row=None):
    with open(path,"rb") as stream:
        check(os.fstat(stream.fileno()).st_size <= LIMIT)
        with zipfile.ZipFile(stream) as archive:
            return inspect(stream,archive,(row.title_id,row.sha256) if row and row.sha256 else None)


def validate_payload(path,expected):
    """Check all selected data before an author submits the original ZIP."""
    with open(path,"rb") as stream, zipfile.ZipFile(stream) as archive:
        check(inspect(stream,archive,(expected.title,expected.sha256))==expected, "ZIP changed / ZIP uległ zmianie")
        for name,_,size in expected.paths:
            with archive.open(name) as src:
                n=0
                while chunk:=src.read(262144):
                    n+=len(chunk)
                check(n==size)
    return expected


def manifest(pack,row,records):
    if row:
        row.verify(pack)
    fields=[row.author if row else "-",row.release if row and row.release else "-",
            ",".join(row.versions) if row and row.versions else "-",
            row.language if row else "-",row.source if row else "-"]
    check(all(v.isprintable() and len(v.encode("utf-8"))<=2048 for v in fields))
    if row:
        check(all(re.fullmatch(r"[a-zA-Z0-9.+_-]{1,32}",v) and v!="-" for v in row.versions),
              "Wymagane dokładne wersje / Exact game versions required")
    header=["NXT-ROMFS-1",pack.title,*fields,pack.sha256,str(len(records)),str(pack.size)]
    return ("\n".join(header+records)+"\n").encode("utf-8")


def prepare(path, root, expected, *, inbox=False, row=None):
    root = Path(root).resolve(strict=True)
    if row:
        row.verify(expected)
    if inbox:
        check(all(len(rel.encode("utf-8"))<=620 and "\x7f" not in rel for _,rel,_ in expected.paths))
        # The console verifies at most 20,000 files and directories including nxt.txt.
        parents={p for _,rel,_ in expected.paths for p in Path(rel).parents}
        check(len(parents)+len(expected.paths)+1<=20000)
    check(shutil.disk_usage(root).free>=expected.size+4*1024*1024,
          "Za mało miejsca / Not enough free space")
    with open(path,"rb") as stream, zipfile.ZipFile(stream) as archive:
        check(os.fstat(stream.fileno()).st_size <= LIMIT and inspect(stream,archive,(expected.title,expected.sha256))==expected,
              "ZIP uległ zmianie / ZIP changed")
        parent = root
        for leaf in (("switch","NXTranslate","inbox") if inbox else ("atmosphere","contents")):
            parent /= leaf
            check(not parent.is_symlink() and not getattr(parent,"is_junction",lambda: False)())
            parent.mkdir(exist_ok=True)
        dest = parent/expected.title
        check(not any(p.name.casefold()==expected.title.lower() for p in parent.iterdir()),
              "Folder gry już istnieje. Zapis zatrzymany. / Existing game folder. Stopped.")
        with tempfile.TemporaryDirectory(dir=parent,prefix="nxt-") as temp:
            tree = Path(temp)/expected.title
            records=[]
            for name,relative,size in expected.paths:
                digest=hashlib.sha256()
                out = tree/"romfs"/relative
                out.parent.mkdir(parents=True,exist_ok=True)
                with archive.open(name) as src, out.open("xb") as dst:
                    while chunk := src.read(65536):
                        check(dst.tell()+len(chunk)<=size)
                        dst.write(chunk)
                        digest.update(chunk)
                    check(dst.tell()==size)
                if inbox:
                    records.append(f"{digest.hexdigest()}\t{size}\t{relative}")
            if inbox:
                (tree/"nxt.txt").write_bytes(manifest(expected,row,records))
            check(not os.path.lexists(dest))
            tree.rename(dest)
        return dest
