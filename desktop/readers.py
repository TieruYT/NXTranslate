"""Extra message readers. Their edits are portable JSON only."""
from pathlib import Path
import re
import struct
from formats import Entry, check, u
import formats as fmt

LUIGI = "010048701995E000"
PIKA = "010003F003A34000"
ARCEUS = "01001F5010DFA000"
KAIN = "010079901C898000"
SPORTS = "0100D2F00D5C0000"
EXTRA = {SPORTS: "Nintendo Switch Sports • test", LUIGI: "Luigi’s Mansion 2 HD", PIKA: "Pokémon Let’s Go, Pikachu!",
         ARCEUS: "Pokémon Legends Arceus", KAIN: "Legacy of Kain • Soul Reaver 1 & 2"}
FORMATS = {SPORTS:"MSBT", LUIGI:"NLOC", PIKA:"DAT", ARCEUS:"DAT", KAIN:"TXT"}
UNSAFE = re.compile(r"[\x00-\x1f\ue000-\uf8ff]")


def plain(key, label, value):
    tokens = iter(range(len(value)))
    text = UNSAFE.sub(lambda _: f"[[{next(tokens)}]]", value)
    return Entry(key, label, text, b"")


def nloc(data):
    check(data[512:516] == b"NLOC" and u(data,516)==2, "Unsupported NLOC")
    count = u(data,524)
    start = 532+8*count
    check(0 < count <= 100000 and start < len(data))
    table = data[start:start+(len(data)-start)//4*4].decode("utf-32le")
    for i in range(count):
        label, offset = struct.unpack_from("<II",data,532+8*i)
        check(offset < len(table) and (not offset or table[offset-1]=="\0"))
        end = table.index("\0",offset,min(offset+32768,len(table)))
        key = f"{label:08X}"
        yield plain(key, key, table[offset:end])


def pokemon(data):
    check(u(data,0,2)==1 and u(data,12)==16 and u(data,16)+16==len(data))
    for i in range(u(data,2,2)):
        offset, n, _ = struct.unpack_from("<IHH", data,20+8*i)
        check(0 < n <= 32768 and 16+offset+2*n <= len(data))
        seed = (0x7C89+0x2983*i)&65535
        chars = []
        for value in struct.unpack_from(f"<{n}H",data,16+offset):
            chars.append(value ^ seed)
            seed = ((seed<<3)|(seed>>13)) & 65535
        check(chars[-1]==0)
        j = tokens = 0
        text = []
        while j < len(chars)-1:
            value = chars[j]
            if value < 32 or 0xe000 <= value <= 0xf8ff:
                span = 2+chars[j+1] if value == 16 else 1
                check(j+span <= len(chars)-1)
                text.append(f"[[{tokens}]]")
                tokens += 1
                j += span
            else:
                text.append(chr(value))
                j += 1
        value = "".join(text).encode("utf-16le","surrogatepass").decode("utf-16le")
        yield Entry(str(i),"",value,b"")


def soul(data):
    for i,line in enumerate(data.decode("utf-8-sig").splitlines()):
        if line.strip():
            key, eq, text = line.partition("=")
            yield plain(str(i),key if eq else "",text if eq else line)


def sports_messages(blob):
    """Probe by magic. Only accept message tables our existing reader can verify."""
    if blob.startswith(b"Yaz0"):
        blob = fmt.yaz0(blob)
    elif blob.startswith(b"\x28\xb5\x2f\xfd"):
        try:
            check(fmt.zstd.frame_content_size(blob) <= fmt.LIMIT)
            blob = fmt.zstd.ZstdDecompressor(max_window_size=32768).decompress(
                blob, max_output_size=fmt.LIMIT, allow_extra_data=False)
        except fmt.zstd.ZstdError as error:
            raise ValueError("Zstandard") from error
    if blob.startswith(b"MsgStdBn"):
        yield from fmt.entries("MSBT",blob)
    else:
        for name, raw, _ in fmt.sarc(blob):
            if raw.startswith(b"MsgStdBn"):
                yield from fmt.entries(name,raw)


def extra_files(folder):
    title = folder.parent if folder.name.lower()=="romfs" else folder
    if title.name.upper()==SPORTS or title.name.upper().startswith(SPORTS+"-"):
        parent = title/"romfs" if (title/"romfs").is_dir() else folder
        for path in sorted(parent.rglob("*")):
            if not path.is_file() or path.suffix.lower() in (".json",".txt"):
                continue
            name = path.relative_to(parent).as_posix().lower()
            slot = "EU" if re.search("euen|en[_-]?(eu|gb)", name) else (
                "US" if re.search("usen|en[_-]?us", name) else "AUTO")
            yield SPORTS,slot,parent,path,sports_messages
        return
    for parent in (folder, folder/"romfs"):
        if (parent/"art/fe/english.data").is_file() or (parent/"art/fe/ukenglish.data").is_file():
            for name,slot in (("english","US"),("ukenglish","EU")):
                path = parent/f"art/fe/{name}.data"
                if path.is_file():
                    yield LUIGI,slot,parent,path,nloc
            return
        if (parent/"bin/message/English").is_dir():
            tid = next((game for game in (PIKA,ARCEUS) if folder.name.upper().startswith(game)),None)
            if not tid and folder.name=="romfs":
                tid = next((g for g in (PIKA,ARCEUS) if folder.parent.name.upper().startswith(g)),None)
            check(tid, "Open the Title ID folder / Otwórz folder z ID gry")
            for path in sorted((parent/"bin/message/English").rglob("*.dat")):
                yield tid,"EN",parent,path,pokemon
            return
        if any((parent/f"{num}/TEXT/EN").is_dir() for num in (1,2)):
            for num in (1,2):
                for path in sorted((parent/f"{num}/TEXT/EN").glob("*.TXT")):
                    yield KAIN,f"SR{num}",parent,path,soul
            return
