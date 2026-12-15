from pathlib import Path
import tempfile
import unittest
import zipfile

from test_studio import sample, f, project
import packages
import bridge
import readers


class Pilot(unittest.TestCase):
    def test_sports(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)/readers.SPORTS
            folder = root/"romfs"/"Mals"
            folder.mkdir(parents=True)
            data = f.yaz0(sample())
            direct = next(f.sarc(data))[1]
            for name, blob in [
                    ("EUen.szs",sample()),("USen.sarc",data),("main.msbt",direct),
                    ("EUen.pack.zs",f.zstd.ZstdCompressor().compress(data)),("unknown.sarc",b"?")]:
                bridge.safe_path(root,"romfs/Mals/"+name).write_bytes(blob)
            p = project.Project(root)
            self.assertEqual(p.counts, {"EU":2,"US":1,"AUTO":1})
            self.assertEqual(p.skipped,1)
            key = next(iter(p.rows))
            p.update({key:"Cześć {guest}"})
            p.save(Path(tmp)/"test.json")
            q = project.Project(root/"romfs")
            q.load(Path(tmp)/"test.json")
            self.assertEqual(q.changes,p.changes)
            with self.assertRaises(ValueError):
                q.build(Path(tmp)/"mod.zip")

    def test_package(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"pack.zip"
            prefix = "switch/atmosphere/contents/"+readers.SPORTS+"/"
            with zipfile.ZipFile(path,"w") as archive:
                archive.writestr(prefix+"romfs/Message/Test.szs",sample())
                archive.writestr("emulator/romfs/other.bin",b"ignored")
                archive.writestr(prefix+"manual_html/test.html",b"ignored")
            info = packages.preview(path)
            self.assertEqual(info.ignored,2)
            result = packages.prepare(path,tmp,info)
            self.assertEqual([p.relative_to(result).as_posix() for p in result.rglob("*") if p.is_file()],
                             ["romfs/Message/Test.szs"])
            with self.assertRaises(ValueError):
                packages.prepare(path,tmp,info)
            with zipfile.ZipFile(path,"w") as archive:
                archive.writestr(prefix+"romfs/Message/Test.szs",b"changed")
            with self.assertRaises(ValueError):
                packages.prepare(path,result,info)
            self.assertFalse((result/"atmosphere").exists())
            self.assertEqual((result/"romfs/Message/Test.szs").read_bytes(),sample())

    def test_package_rejections(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"pack.zip"
            base = "atmosphere/contents/"+readers.SPORTS+"/"
            link = zipfile.ZipInfo(base+"romfs/link.txt")
            link.external_attr = 0o120777 << 16
            for bad in ["../escape.txt","/illegal",r"romfs\escape.txt","romfs/CON.txt","romfs/a:ads",
                        "exefs/main","romfs/virus.exe","romfs/FIlE.TXT","romfs/hello. /xx.bin",
                        "romfs/../../arbitrary.bin",link,"other_id","sys"]:
                with self.subTest(bad=bad),zipfile.ZipFile(path,"w") as z:
                    z.writestr(base+"romfs/file.txt",b"good")
                    if bad in ("other_id","sys"):
                        tid = project.ODYSSEY if bad=="other_id" else "0100000000000000"
                        z.writestr("atmosphere/contents/"+tid+"/romfs/file.txt",b"bad")
                    else:
                        z.writestr(base+bad if isinstance(bad,str) else bad,b"bad")
                if bad == r"romfs\escape.txt":
                    # Windows zipfile normalizes separators when writing test fixtures.
                    path.write_bytes(path.read_bytes().replace(b"romfs/escape.txt",br"romfs\escape.txt"))
                with self.assertRaises(ValueError,msg=str(bad)):
                    packages.preview(path)
