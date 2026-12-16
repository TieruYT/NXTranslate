"""Exercise the actual LAN server and C++ client on loopback with a temporary SD."""
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import zipfile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"desktop"))
import lan_server


def demo(root):
    import catalog
    import feed
    from nacl.signing import SigningKey
    packages=root/"Paczki"
    packages.mkdir()
    rows=[]
    for i in range(3):
        tid=f"01000000000{i+1}0000"
        path=root/"example.zip"
        with zipfile.ZipFile(path,"w") as archive:
            archive.writestr(f"atmosphere/contents/{tid}/romfs/text/en.txt",b"x"*1000000)
            archive.writestr(f"atmosphere/contents/{tid}/romfs/font.bin",b"data")
        sha=hashlib.sha256(path.read_bytes()).hexdigest()
        path.rename(packages/f"{tid}-{sha[:16]}.zip")
        rows.append(catalog.Listing(f"Example {i}","pl","Test",f"https://example.org/{i}",tid,
                                    ("1.0",) if i!=1 else (),"demo",sha256=sha))
    return feed.publish(rows,root,root/"feed",bytes(SigningKey.generate()))


with tempfile.TemporaryDirectory() as work:
    root=Path(work)
    if len(sys.argv)>2:
        public=Path(sys.argv[2]).read_text("ascii").splitlines()[1]
        directory=Path(sys.argv[3])
    else:
        public=demo(root)
        directory=root/"feed"
    token="a"*48
    with lan_server.create_server("127.0.0.1",directory,token,port=0) as server:
        home=root/"sd/switch/NXTranslate"
        home.mkdir(parents=True)
        address=f"http://127.0.0.1:{server.server_port}/{token}"
        (home/"online.txt").write_text(f"{address}\n{public}\n","ascii")
        worker=threading.Thread(target=server.serve_forever,daemon=True)
        worker.start()
        try:
            subprocess.run([sys.argv[1],str(root/"sd")],check=True)
        finally:
            server.shutdown()
            worker.join()
