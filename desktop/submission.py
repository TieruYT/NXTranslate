"""Author handoff. Original ZIP stays byte-identical. No implicit network access."""
from dataclasses import asdict,replace
import hashlib
import http.client
import json
from pathlib import Path
import re
import shutil
import tempfile
from urllib.parse import urlsplit, parse_qs
import zipfile

import catalog
from formats import check
import packages


def metadata(pack,game,author,source,versions,release,language,permission):
    fields=[game,author,source,versions,release,language,permission]
    check(all(catalog.valid_text(v) for v in fields),
          "Uzupełnij pola (do 160 znaków) / Complete each field (max 160 characters)")
    catalog.https(source)
    check("x-amz-" not in source.lower() and "signature=" not in source.lower(),
          "Podaj publiczne źródło / Enter the public source page")
    check(re.fullmatch(r"[a-z]{2,3}(-[A-Za-z0-9]{2,8})*",language),"PL → pl, EN → en")
    versions=tuple(v.strip() for v in versions.split(","))
    check(all(re.fullmatch(r"[0-9][a-zA-Z0-9.+_-]{0,31}",v) for v in versions),
          "Wersje gry bez v, np. 1.0.0, 1.1.0 / Exact versions without v")
    return catalog.Entry(game,language,author,source,pack.title,versions,release,"",pack.sha256,permission)


def write(path,original,pack,row):
    path=Path(path)
    row.verify(pack)
    check(row.sha256==pack.sha256 and not row.download)
    check(not path.exists(),"Wybierz nową nazwę / Choose a new filename")
    with tempfile.TemporaryDirectory(dir=path.parent) as temp:
        dest=Path(temp)/"submission.zip"
        raw=json.dumps(asdict(row),indent=2,ensure_ascii=False).encode("utf-8")
        with zipfile.ZipFile(dest,"x",compression=zipfile.ZIP_STORED) as out:
            out.writestr("metadata.json",raw)
            with open(original,"rb") as src,out.open("mod.zip","w") as dst:
                h=hashlib.sha256()
                while block:=src.read(262144):
                    h.update(block)
                    dst.write(block)
                    check(src.tell()<=packages.LIMIT)
                check(h.hexdigest()==row.sha256,"ZIP zmienił się / ZIP changed")
        check(not path.exists())
        dest.rename(path)
    return path


def review(path,folder):
    """Extract the two fixed members into a new private work directory."""
    check(Path(path).stat().st_size<=packages.LIMIT+1024*1024)
    with zipfile.ZipFile(path) as z:
        check(sorted(z.namelist())==["metadata.json","mod.zip"])
        check(z.getinfo("metadata.json").file_size<16384 and z.getinfo("mod.zip").file_size<=packages.LIMIT)
        data=json.loads(z.read("metadata.json").decode("utf-8"))
        check(isinstance(data,dict) and isinstance(data.get("versions"),list))
        dest=Path(folder)/"mod.zip"
        with z.open("mod.zip") as src,dest.open("xb") as dst:
            shutil.copyfileobj(src,dst,262144)
        pack=packages.preview(dest)
        row=metadata(pack,data["game"],data["author"],data["source"],", ".join(data["versions"]),
                     data["release"],data["language"],data["permission"])
        check(data==json.loads(json.dumps(asdict(row))),"Niespójne dane / Metadata mismatch")
        packages.validate_payload(dest,pack)
        return dest,pack,row


def approved_entry(row,url):
    check(not urlsplit(url).query and not urlsplit(url).fragment,"Use a permanent URL")
    entry=replace(row,download=url)
    doc=json.dumps({"format":"nxt-catalog-1","entries":[asdict(entry)]},ensure_ascii=False,indent=2)
    catalog.parse(doc.encode())
    return doc


def destination(url):
    error="Wymagany podpisany adres PUT do R2 / Signed R2 PUT URL required"
    host=catalog.https(url)
    parts=urlsplit(url)
    fields=parse_qs(parts.query)
    check(re.fullmatch(r"[0-9a-f]{32}(\.(eu|fedramp))?\.r2\.cloudflarestorage\.com",host)
          and not parts.fragment and parts.path.endswith(".zip") and len(parts.path.split("/"))>=3
          and fields.get("X-Amz-Algorithm")==["AWS4-HMAC-SHA256"]
          and all(fields.get(k) for k in ("X-Amz-Signature","X-Amz-Credential","X-Amz-Expires")),error)
    return host+parts.path


def upload(path,url,digest):
    """Single presigned PUT. Never return credentials, query strings or response bodies."""
    destination(url)
    parts=urlsplit(url)
    conn=http.client.HTTPSConnection(parts.hostname,timeout=60)
    try:
        with open(path,"rb") as src:
            check(hashlib.file_digest(src,"sha256").hexdigest()==digest)
            src.seek(0)
            conn.request("PUT",parts.path+"?"+parts.query,body=src,headers={
                "Content-Type":"application/zip","Content-Length":str(Path(path).stat().st_size)})
            check(conn.getresponse().status in (200,201,204))
    except Exception:
        raise ValueError("Błąd wysyłki. Sprawdź adres i termin ważności. / Upload failed. Check URL and expiry.") from None
    finally:
        conn.close()
