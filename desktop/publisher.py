"""Offline catalog preparation. Never uploads anything."""
import argparse
import os
import hashlib
import shutil
from dataclasses import replace
from pathlib import Path
import json
from nacl.signing import SigningKey
import catalog
import packages
import tempfile
import submission


def stage(source,archive,base,permission,destination):
    """Prepare a fresh hosting folder for one reviewed and hash-pinned release."""
    import urllib.parse
    from formats import check
    catalog.https(base)
    check(urllib.parse.urlsplit(base).path in ("","/") and "?" not in base and "#" not in base,
          "Expected https://your-download-host")
    check(catalog.valid_text(permission),"Public permission note required")
    check(not destination.exists(),"Choose a new directory")
    rows=catalog.read_local(source)
    with archive.open("rb") as stream:
        check(os.fstat(stream.fileno()).st_size<=packages.LIMIT)
        digest=hashlib.file_digest(stream,"sha256").hexdigest()
    matches=[i for i,row in enumerate(rows) if row.sha256==digest]
    check(len(matches)==1,"Exactly one matching SHA-256 entry required")
    index=matches[0]
    row=rows[index]
    check(row.versions and row.release and not row.download and catalog.can_prepare(row,None),
          "Check game versions, release and manual-install status")
    rel=f"mods/{row.language}/{row.title_id}/{digest}/mod.zip"
    rows[index]=replace(row,download=base.rstrip("/")+"/"+rel,permission=permission)
    doc=catalog.serialize(rows)
    with tempfile.TemporaryDirectory(dir=destination.parent) as tmp:
        tree=Path(tmp)/"stage"
        target=tree/rel
        target.parent.mkdir(parents=True)
        shutil.copyfile(archive,target)
        pack=packages.preview(target,row)
        row.verify(pack)
        packages.validate_payload(target,pack)
        (tree/"catalog.json").write_bytes(doc)
        check(not destination.exists())
        tree.rename(destination)
    return rows[index]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    tasks = parser.add_subparsers(dest="action",required=True)
    keygen = tasks.add_parser("keygen",help="Create a new private seed outside the repository")
    keygen.add_argument("seed",type=Path)
    inspect = tasks.add_parser("inspect",help="Inspect one or more local ZIPs")
    inspect.add_argument("zips",nargs="+",type=Path)
    review = tasks.add_parser("review",help="Verify one submission and unpack into a new private directory")
    review.add_argument("submission",type=Path)
    review.add_argument("destination",type=Path)
    review.add_argument("--url",help="Permanent HTTPS address of the reviewed mod ZIP")
    merge = tasks.add_parser("merge",help="Combine selected catalog entries without signing them")
    merge.add_argument("output",type=Path)
    merge.add_argument("inputs",nargs="+",type=Path)
    bundle=tasks.add_parser("stage",help="Prepare a local hosting folder from a reviewed catalog entry")
    bundle.add_argument("catalog",type=Path)
    bundle.add_argument("zip",type=Path)
    bundle.add_argument("destination",type=Path)
    bundle.add_argument("--host",required=True)
    bundle.add_argument("--permission",required=True,help="Public description of the redistribution permission")
    sign = tasks.add_parser("sign",help="Validate catalog and sign its exact bytes")
    sign.add_argument("seed",type=Path)
    sign.add_argument("catalog",type=Path)
    args = parser.parse_args()
    if args.action=="stage":
        row=stage(args.catalog,args.zip,args.host,args.permission,args.destination)
        print(row.title_id,row.sha256,"Local files only. Review catalog and sign before publishing.")
        return
    if args.action=="review":
        if args.destination.exists():
            parser.error("Choose a new directory")
        with tempfile.TemporaryDirectory(dir=args.destination.parent) as temp:
            tree=Path(temp)/"review"
            tree.mkdir()
            _,p,row=submission.review(args.submission,tree)
            if args.url:
                (tree/"entry.json").write_text(submission.approved_entry(row,args.url),encoding="utf-8")
            from dataclasses import asdict
            (tree/"metadata.json").write_text(json.dumps(asdict(row),indent=2,ensure_ascii=False),encoding="utf-8")
            tree.rename(args.destination)
            print(row.title_id,row.sha256,len(p.paths),"RomFS files,",p.ignored,"skipped")
        return
    if args.action=="merge":
        rows={}
        for path in args.inputs:
            for row in catalog.read_local(path):
                key=(row.title_id or row.source,row.language,row.author)
                if key in rows and rows[key].download:
                    parser.error("Conflicting direct downloads. Select one release per author and game.")
                rows[key]=row
        raw=catalog.serialize(rows.values())
        with args.output.open("xb") as file:
            file.write(raw)
        print(len(rows),"entries")
        return
    if args.action=="inspect":
        for path in args.zips:
            p=packages.preview(path)
            print(json.dumps(dict(file=path.name,title_id=p.title,sha256=p.sha256,
                                  romfs=len(p.paths),ignored=p.ignored)))
        return
    if args.action=="keygen":
        key=SigningKey.generate()
        if args.seed.resolve().is_relative_to(Path(__file__).resolve().parents[1]):
            parser.error("Choose a private location outside the project")
        with os.fdopen(os.open(args.seed,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600),"wb") as file:
            file.write(bytes(key))
    else:
        key=SigningKey(args.seed.read_bytes())
        raw=args.catalog.read_bytes()
        rows=catalog.parse(raw)
        print(f"{len(rows)} entries, {sum(bool(r.download) for r in rows)} downloads")
        dest=args.catalog.with_name(args.catalog.name+".sig")
        if dest.resolve()==args.seed.resolve():
            parser.error("Invalid signature path")
        with dest.open("xb") as file:
            file.write(key.sign(raw).signature)
    print("Public key",bytes(key.verify_key).hex())


if __name__=="__main__":
    main()
