import sys
import struct
from pathlib import Path
import tempfile
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"desktop"))
import bridge
import readers
import project


class TestExtra(unittest.TestCase):
    def test_nloc(self):
        blob = bytes(512)+struct.pack("<4sIIIIII", b"NLOC", 2, 0, 1, 0, 42, 0)
        blob += "Cześć {0}\0".encode("utf-32le")
        with tempfile.TemporaryDirectory() as tmp:
            file = Path(tmp)/"romfs/art/fe/ukenglish.data"
            file.parent.mkdir(parents=True)
            file.write_bytes(blob)
            p = project.Project(tmp)
            self.assertEqual(p.counts, {"EU": 1})
            key = next(iter(p.rows))
            self.assertEqual(p.rows[key].text, "Cześć {0}")
            self.assertRaises(ValueError,p.update,{key:"Hi"})
            p.update({key:"Hi {0}"})
            self.assertEqual(len(p.changes),1)

    def test_dat(self):
        seed=0x7C89
        raw=bytearray()
        for v in [65,16,2,258,0,66,0]:
            raw.extend(struct.pack("<H",v^seed))
            seed=((seed<<3)|(seed>>13)) & 65535
        n=len(raw)+12
        data=struct.pack("<HHIIIIIHH",1,1,n,0,16,n,12,7,0)+raw
        self.assertEqual(next(readers.pokemon(data)).text,"A[[0]]B")

    def test_txt(self):
        lines=list(readers.soul("key=Żółć\r\nTekst".encode()))
        self.assertEqual(lines[0].label,"key")
        self.assertEqual(lines[0].text,"Żółć")
        self.assertEqual(lines[1].text,"Tekst")

    def test_bridge_paths(self):
        root=Path.cwd()
        for name in ("romfs/../evil.txt","romfs/C:/evil.txt","romfs/test.exe","exefs/main",
                     "romfs/bad\\name.dat","romfs/COM1.txt","romfs/.cfg.txt","../romfs/file.txt"):
            self.assertRaises(ValueError,bridge.safe_path,root,name)
        self.assertEqual(bridge.safe_path(root,"ZeldaPL/Mals/t.sarc.zs"),root/"ZeldaPL/Mals/t.sarc.zs")
