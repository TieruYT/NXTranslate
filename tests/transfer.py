"""Exercise actual native sender + scanner and Python receiver over a socket pair."""
from pathlib import Path
import tempfile
import sys
import subprocess
import socket

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"desktop"))
import bridge

with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    folder = root/"romfs/MessageData"
    folder.mkdir(parents=True)
    (folder/"a.szs").write_bytes(b"test"*90000)
    (folder/"b.szs").write_bytes(b"second")
    (folder/"skip.dds").write_bytes(b"image")
    for valid in (True,False):
        a,b = socket.socketpair()
        with a,b:
            p = subprocess.Popen([sys.argv[1],str(b.fileno()),work,"yes" if valid else "no"],
                                 pass_fds=[b.fileno()], stdout=subprocess.PIPE, text=True)
            b.close()
            try:
                compared = []
                def show(value):
                    if value:
                        assert len(value) == 6 and value.isdigit()
                        assert p.stdout.readline().strip() == value
                        compared.append(value)
                dest = bridge.read_stream(a, root, show=show)
                assert valid
                assert (dest/"romfs/MessageData/a.szs").read_bytes()==b"test"*90000
                assert (dest/"romfs/MessageData/b.szs").read_bytes()==b"second"
                assert not (dest/"romfs/MessageData/skip.dds").exists()
            except ConnectionError:
                assert not valid
            assert len(compared)==1
            assert p.wait(timeout=4)==(0 if valid else 1)
    print("C++ scanner and sender / Python receiver OK, six digits match and rejection stops transfer")
