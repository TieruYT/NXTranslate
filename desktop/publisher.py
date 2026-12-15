"""Offline catalog preparation. Never uploads anything."""
import argparse
import os
from pathlib import Path
import json
from nacl.signing import SigningKey
import catalog
import packages


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    tasks = parser.add_subparsers(dest="action",required=True)
    keygen = tasks.add_parser("keygen",help="Create a new private seed outside the repository")
    keygen.add_argument("seed",type=Path)
    inspect = tasks.add_parser("inspect",help="Inspect one or more local ZIPs")
    inspect.add_argument("zips",nargs="+",type=Path)
    sign = tasks.add_parser("sign",help="Validate catalog and sign its exact bytes")
    sign.add_argument("seed",type=Path)
    sign.add_argument("catalog",type=Path)
    args = parser.parse_args()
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
