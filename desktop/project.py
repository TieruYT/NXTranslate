"""A project is bound to the exact input archives, including their language slot."""
from pathlib import Path
import hashlib
import json
import zipfile
import formats as fmt
import readers

ODYSSEY = "0100000000010000"
JAMBOREE = "0100965017338000"
GAMES = {ODYSSEY: "Super Mario Odyssey", JAMBOREE: "Super Mario Party Jamboree"}
GAMES.update(readers.EXTRA)
PROFILES = {}
for slot in ("EU", "US"):
    for kind in ("Layout", "Stage", "System"):
        PROFILES[f"LocalizedData/{slot}en/MessageData/{kind}Message.szs"] = ODYSSEY, slot
    PROFILES[f"Archive/message~en{slot}.nx.bea"] = JAMBOREE, slot


def sources(path):
    if path.is_dir():
        for rel, (game, _) in PROFILES.items():
            for parent in (path, path/"romfs", path/game/"romfs",
                           path/"atmosphere"/"contents"/game/"romfs"):
                file = parent/rel
                if file.is_file():
                    fmt.check(file.stat().st_size <= fmt.LIMIT)
                    yield rel, file.read_bytes()
                    break
    elif path.suffix.lower() == ".zip":
        with zipfile.ZipFile(path) as archive:
            for info in archive.infolist():
                key = info.filename.replace("\\", "/").removeprefix("switch/")
                if not key.startswith("atmosphere/contents/") or "/romfs/" not in key:
                    continue
                prefix, rel = key.split("/romfs/", 1)
                if rel in PROFILES and prefix == "atmosphere/contents/"+PROFILES[rel][0]:
                    fmt.check(info.file_size <= fmt.LIMIT)
                    yield rel, archive.read(info)
    else:
        for rel in PROFILES:
            if path.as_posix().endswith("/"+rel):
                fmt.check(path.stat().st_size <= fmt.LIMIT)
                yield rel, path.read_bytes()


class Project:
    def __init__(self, path):
        self.blobs, self.rows, self.changes = {}, {}, {}
        self.game = None
        self.counts, self.slots = {}, {}
        self.skipped = 0
        if Path(path).is_dir():
            total = 0
            for game, slot, parent, source, reader in readers.extra_files(Path(path)):
                fmt.check(source.resolve().is_relative_to(Path(path).resolve()))
                rel = source.relative_to(parent).as_posix()
                total += source.stat().st_size
                fmt.check(total <= 128*1024*1024 and source.stat().st_size <= fmt.LIMIT)
                blob = source.read_bytes()
                try:
                    parsed = list(reader(blob))
                except (ValueError, IndexError, KeyError, fmt.struct.error):
                    self.skipped += 1
                    continue
                if not parsed:
                    self.skipped += 1
                    continue
                self.blobs[rel] = blob
                self.game = game
                self.slots[rel] = slot
                for row in parsed:
                    key = (rel, row.key)
                    fmt.check(len(self.rows)<200000 and key not in self.rows)
                    if not row.label:
                        row.label = source.stem+" #"+row.key
                    self.rows[key] = row
                    self.counts[slot] = self.counts.get(slot, 0)+1
        for rel, blob in sources(Path(path)):
            game, slot = PROFILES[rel]
            self.slots[rel] = slot
            fmt.check(self.game in (None, game) and rel not in self.blobs, "Mixed / duplicate archives")
            self.game = game
            self.blobs[rel] = blob
            content = fmt.bea(blob) if game == JAMBOREE else fmt.sarc(fmt.yaz0(blob))
            for name, raw, _ in content:
                for row in fmt.entries(name, raw):
                    key = (rel, row.key)
                    fmt.check(key not in self.rows and len(self.rows) < 100000)
                    self.rows[key] = row
                    self.counts[slot] = self.counts.get(slot, 0)+1
        if not self.rows and self.skipped and readers.SPORTS in str(path).upper():
            raise ValueError("Sports • Nie rozpoznano tabel MSBT. W wynikach skanu wybierz Y i sprawdź raport. / No readable MSBT. Use Y on the scan results screen.")
        fmt.check(self.rows, "No supported message files / Brak obsługiwanych archiwów")
        self.hashes = {k: hashlib.sha256(v).hexdigest() for k, v in self.blobs.items()}

    def update(self, items):
        pending = self.changes.copy()
        for key, text in items.items():
            row = self.rows[key]
            if text == row.text:
                pending.pop(key, None)
            else:
                if row.raw:
                    fmt.encode(row.raw, text)
                else:
                    fmt.check(isinstance(text,str) and text.strip() and len(text)<=32768 and
                              not readers.UNSAFE.search(text) and fmt.TOKEN.findall(row.text)==fmt.TOKEN.findall(text),
                              "Invalid text or tokens / Sprawdź tekst i znaczniki")
                pending[key] = text
        self.changes = pending

    def save(self, path):
        doc = {"format": "nxt-1", "game": self.game, "sha256": self.hashes,
               "edits": [[*k, v] for k, v in self.changes.items()]}
        Path(path).write_text(json.dumps(doc, ensure_ascii=False, indent=2), encoding="utf-8")

    def load(self, path):
        doc = json.loads(Path(path).read_text(encoding="utf-8-sig"))
        fmt.check(doc["format"] == "nxt-1" and doc["game"] == self.game and
                  doc["sha256"] == self.hashes, "Different source files / Inne pliki źródłowe")
        edits = {(a, b): c for a, b, c in doc["edits"]}
        fmt.check(len(edits) == len(doc["edits"]))
        self.update(edits)

    def build(self, path):
        fmt.check(self.game == ODYSSEY and self.changes, "Odyssey only / Brak zmian")
        out = {}
        for rel, blob in self.blobs.items():
            edits = {k: v for (archive, k), v in self.changes.items() if archive == rel}
            if edits:
                out[f"atmosphere/contents/{self.game}/romfs/{rel}"] = fmt.rewrite_szs(blob, edits)
        with zipfile.ZipFile(path, "x", zipfile.ZIP_DEFLATED) as z:
            for name, data in out.items():
                z.writestr(name, data)
