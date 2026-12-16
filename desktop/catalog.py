"""Local and signed online catalogs. User library stays on this PC."""
from dataclasses import dataclass
import hashlib
import ipaddress
import json
from pathlib import Path
import re
import socket
import sys
import time
import urllib.parse
import urllib.request
from nacl.signing import VerifyKey
from nacl.exceptions import BadSignatureError

import packages
from formats import check

MAX_DOC = 2 * 1024 * 1024
TID = r"0100[0-9A-F]{9}000"
DIGEST = r"[0-9a-f]{64}"
DEFAULT = Path(__file__).with_name("catalog.json")


def https(url):
    check(isinstance(url,str) and 0<len(url)<=2048 and url.isascii() and
          not re.search(r'[\x00-\x20\x7f\\"]',url), "Invalid URL / Błędny adres")
    parts = urllib.parse.urlsplit(url)
    check(parts.scheme=="https" and parts.hostname and parts.netloc.lower()==parts.hostname
          and re.fullmatch(r"[a-z0-9.-]+\.[a-z]{2,63}",parts.hostname)
          and not parts.hostname.endswith((".localhost",".local",".internal")),
          "Public HTTPS URL required / Podaj publiczny adres HTTPS")
    return parts.hostname


def public_host(url):
    host = https(url)
    for addr in socket.getaddrinfo(host,443,type=socket.SOCK_STREAM):
        ip = ipaddress.ip_address(addr[4][0])
        check(ip.is_global and not ip.is_multicast, "Non-public address / Adres niepubliczny")
    return host


class Redirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        old, new = https(req.full_url), public_host(newurl)
        check(old==new or (old=="github.com" and new in
              ("release-assets.githubusercontent.com","objects.githubusercontent.com")),
              "Unexpected redirect / Nieoczekiwane przekierowanie")
        return super().redirect_request(req,fp,code,msg,headers,newurl)


def receive(url,limit,write,progress=None):
    public_host(url)
    start = time.monotonic()
    size = 0
    digest = hashlib.sha256()
    opener = urllib.request.build_opener(Redirect())
    with opener.open(url,timeout=20) as response:
        length = int(response.headers.get("Content-Length","0"))
        check(response.status==200 and 0<=length<=limit)
        while chunk := response.read(65536):
            size += len(chunk)
            check(size<=limit and time.monotonic()-start<600, "Download limit / Limit pobierania")
            digest.update(chunk)
            write(chunk)
            if progress:
                progress(size)
        check(size and length in (0,size), "Incomplete download / Niepełny plik")
    return digest.hexdigest()


@dataclass(frozen=True)
class Entry:
    game: str
    language: str
    author: str
    source: str
    title_id: str = ""
    versions: tuple = ()
    release: str = ""
    download: str = ""
    sha256: str = ""
    permission: str = ""

    def state(self,library):
        if not self.title_id or library is None:
            return "unknown"
        if self.title_id not in library:
            return "missing"
        version,mod = library[self.title_id]
        if mod:
            return "mod"
        if not self.versions or not version:
            return "unknown"
        return "match" if version in self.versions else "mismatch"

    def verify(self,pack):
        check(self.title_id and pack.title==self.title_id,"Title ID mismatch / Inna gra w ZIP")
        if self.sha256:
            check(pack.sha256==self.sha256,"SHA-256 mismatch / Inna suma SHA-256")


@dataclass(frozen=True)
class Listing(Entry):
    """Optional catalog information kept separate from author submissions."""
    note: str = ""
    thread: str = ""
    reference: str = ""
    credit: str = ""
    other: str = ""
    other_label: str = ""
    blocked: tuple = ()
    manual: bool = False

    def state(self,library):
        state=super().state(library)
        if library and self.title_id in library and library[self.title_id][0] in self.blocked:
            return "blocked"
        return state


def with_details(row,meta):
    keys=set(Listing.__annotations__)
    check(isinstance(meta,dict) and set(meta)<=keys and isinstance(meta.get("blocked",[]),list))
    fields={**meta,"blocked":tuple(meta.get("blocked",[]))}
    result=Listing(**vars(row),**fields)
    check(type(result.manual) is bool)
    for name in ("note","credit","other_label"):
        value=getattr(result,name)
        limit=380 if name=="note" else 100
        check(isinstance(value,str) and value==value.strip() and len(value)<=limit and
              (not value or value.isprintable()))
    for link in (result.reference,result.thread,result.other):
        if link!="":
            https(link)
    check(not result.thread or re.fullmatch(r"https://discord\.com/channels/[0-9]+/(?:[0-9]+/threads/)?[0-9]+",result.thread))
    check(bool(result.other)==bool(result.other_label))
    check(all(valid_text(v) and v not in result.versions for v in result.blocked))
    return result


def serialize(rows):
    # Older Studio clients ignore the optional details map.
    doc={"format":"nxt-catalog-1","entries":[]}
    details={}
    for row in rows:
        doc["entries"].append({k:getattr(row,k) for k in Entry.__annotations__})
        if isinstance(row,Listing):
            meta={k:getattr(row,k) for k in Listing.__annotations__ if getattr(row,k)}
            check(row.source not in details or details[row.source]==meta)
            details[row.source]=meta
    if details:
        doc["details"]=details
    raw=json.dumps(doc,ensure_ascii=False,indent=2).encode("utf-8")
    parse(raw)
    return raw


def can_prepare(row,library):
    return bool(row and row.title_id and not getattr(row,"manual",False)
                and row.state(library) in ("match","unknown"))


def offline_zip(row,root=None):
    """Look up a local candidate only. Always verify its full digest with preview()."""
    if not can_prepare(row,None) or not re.fullmatch(TID,row.title_id) or not re.fullmatch(DIGEST,row.sha256):
        return None
    if root is None:
        root=Path(sys.executable if getattr(sys,"frozen",False) else __file__).resolve().parent
    path=Path(root)/"Paczki"/f"{row.title_id}-{row.sha256[:16]}.zip"
    return path if path.is_file() else None


def valid_text(value):
    return isinstance(value,str) and 0<len(value)<=160 and value.isprintable() and value==value.strip()


def parse(raw):
    check(len(raw)<=MAX_DOC)
    doc = json.loads(raw.decode("utf-8-sig"))
    check(isinstance(doc,dict) and doc.get("format")=="nxt-catalog-1"
          and isinstance(doc.get("entries"),list) and len(doc["entries"])<=5000,
          "Unsupported catalog / Nieznany format katalogu")
    result = []
    details=doc.get("details",{})
    check(isinstance(details,dict))
    for item in doc["entries"]:
        check(isinstance(item,dict) and isinstance(item.get("versions",[]),list))
        row = Entry(**{**item,"versions":tuple(item.get("versions",[]))})
        check(all(valid_text(v) for v in (row.game,row.author,row.language,*row.versions)))
        check(re.fullmatch(r"[a-z]{2,3}(-[A-Za-z0-9]{2,8})*",row.language))
        https(row.source)
        check(row.title_id=="" or re.fullmatch(TID,row.title_id))
        check(row.release=="" or valid_text(row.release))
        if row.download:
            https(row.download)
            check(row.title_id and row.versions and row.release and re.fullmatch(DIGEST,row.sha256)
                  and valid_text(row.permission), "Incomplete download metadata / Brak danych wydania lub zgody")
        else:
            check(row.download=="" and row.permission=="")
            if row.sha256!="":
                check(row.title_id and row.release and re.fullmatch(DIGEST,row.sha256))
        result.append(with_details(row,details[row.source]) if row.source in details else row)
    check(set(details)<={row.source for row in result})
    return result


def read_local(path=DEFAULT):
    with open(path,"rb") as stream:
        return parse(stream.read(MAX_DOC+1))


def online(address):
    url,_,key = address.partition("#")
    check(re.fullmatch(DIGEST,key) and not urllib.parse.urlsplit(url).query,
          "Expected https://…/catalog.json#<Ed25519 public key>")
    raw,signature = bytearray(),bytearray()
    receive(url,MAX_DOC,raw.extend)
    receive(url+".sig",64,signature.extend)
    try:
        VerifyKey(bytes.fromhex(key)).verify(bytes(raw),bytes(signature))
    except (BadSignatureError,ValueError) as exc:
        raise ValueError("Invalid catalog signature / Błędny podpis katalogu") from exc
    return parse(raw)


def library(path):
    with open(path,"rb") as stream:
        raw = stream.read(MAX_DOC+1)
    check(len(raw)<=MAX_DOC)
    lines = raw.decode("utf-8-sig").splitlines()
    check(lines and lines[0]=="NXT-LIBRARY-1", "Use − on Switch / Naciśnij − w bibliotece na Switchu")
    result = {}
    for line in lines[1:]:
        tid,version,mod = line.split("\t")
        check(re.fullmatch(r"[A-F0-9]{16}",tid) and tid not in result and mod in ("0","1"))
        result[tid] = (version,mod=="1")
    return result


def download(row,path,progress=None):
    check(row.download and row.sha256 and not getattr(row,"manual",False))
    with path.open("xb") as stream:
        digest = receive(row.download,packages.LIMIT,stream.write,progress)
    check(digest==row.sha256, "SHA-256 mismatch / Inna suma SHA-256")
    pack = packages.preview(path,row)
    row.verify(pack)
    return pack
