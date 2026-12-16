import hashlib
import json
from dataclasses import replace
from pathlib import Path
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"desktop"))
import catalog
import publisher
import packages


class Listings(unittest.TestCase):
    def setUp(self):
        temp=tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root=Path(temp.name)
        self.zip=self.root/"source.zip"
        with zipfile.ZipFile(self.zip,"w") as archive:
            archive.writestr("Example/romfs/language.txt",b"fixture")
        self.row=catalog.Listing("Demo","pl","A","https://example.org/demo",
                                 "0100D2F00D5C0000",("1.0.0",),"test","",
                                 hashlib.sha256(self.zip.read_bytes()).hexdigest(),
                                 note="Test",thread="https://discord.com/channels/1/2/threads/3",
                                 blocked=("1.0.1",))
        self.path=self.root/"input.json"
        self.path.write_bytes(catalog.serialize([self.row]))

    def test_roundtrip(self):
        row,=catalog.read_local(self.path)
        self.assertEqual(row,self.row)
        self.assertEqual(row.state({row.title_id:("1.0.1",False)}),"blocked")
        self.assertFalse(catalog.can_prepare(row,{row.title_id:("1.0.1",False)}))
        self.assertTrue(catalog.can_prepare(row,{row.title_id:("1.0.0",False)}))
        self.assertFalse(catalog.can_prepare(replace(row,manual=True),None))
        doc=json.loads(self.path.read_bytes())
        self.assertNotIn("note",doc["entries"][0])
        doc.pop("details")
        self.assertIsInstance(catalog.parse(json.dumps(doc).encode())[0],catalog.Entry)

    def test_offline(self):
        self.assertIsNone(catalog.offline_zip(self.row,self.root))
        folder=self.root/"Paczki"
        folder.mkdir()
        target=folder/f"{self.row.title_id}-{self.row.sha256[:16]}.zip"
        self.zip.rename(target)
        self.assertEqual(catalog.offline_zip(self.row,self.root),target)
        self.assertIsNone(catalog.offline_zip(replace(self.row,manual=True),self.root))
        self.assertIsNone(catalog.offline_zip(replace(self.row,sha256=""),self.root))
        packages.preview(target,self.row)
        with target.open("ab") as stream:
            stream.write(b"changed")
        with self.assertRaises(ValueError):
            packages.preview(target,self.row)

    def test_romfs_assets(self):
        game="0100DCA0064A6000"
        for title,name,allowed in [(game,"init.patch",True),(game,"data/init.patch",False),
                                   (game,"other.patch",False),(self.row.title_id,"init.patch",False),
                                   (self.row.title_id,"bundle.unity3d",True),(self.row.title_id,"en.pkz",True)]:
            with self.subTest(title=title,name=name):
                with zipfile.ZipFile(self.zip,"w") as archive:
                    archive.writestr(f"atmosphere/contents/{title}/romfs/{name}",b"data")
                if allowed:
                    self.assertEqual(packages.preview(self.zip).title,title)
                else:
                    with self.assertRaises(ValueError):
                        packages.preview(self.zip)

    def test_bad_details(self):
        for meta in ({"thread":"https://example.org/a"},{"manual":"false"},{"note":"bad\nline"},
                     {"blocked":["1.0.0"]},{"source":"https://example.org/x"},{"reference":"file:///x"}):
            doc=json.loads(self.path.read_bytes())
            doc["details"][self.row.source]=meta
            with self.assertRaises(ValueError):
                catalog.parse(json.dumps(doc).encode())

    def test_stage(self):
        dest=self.root/"release"
        def run():
            return publisher.stage(self.path,self.zip,"https://mods.example.org","Example only",dest)
        for invalid in [replace(self.row,manual=True),replace(self.row,versions=()),
                        replace(self.row,sha256="0"*64)]:
            self.path.write_bytes(catalog.serialize([invalid]))
            with self.assertRaises(ValueError):
                run()
            self.assertFalse(dest.exists())
        self.path.write_bytes(catalog.serialize([self.row]))
        result=run()
        self.assertEqual(catalog.read_local(dest/"catalog.json"),[result])
        self.assertEqual(self.row.thread,result.thread)
        self.assertEqual((dest/result.download.removeprefix("https://mods.example.org/")).read_bytes(),
                         self.zip.read_bytes())
        with self.assertRaises(ValueError):
            run()
