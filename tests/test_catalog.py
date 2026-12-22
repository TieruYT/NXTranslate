from dataclasses import replace
from pathlib import Path
import hashlib
import io
import json
import re
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

from nacl.signing import SigningKey
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"desktop"))
import catalog
import packages
import publish_gh


class TestCatalog(unittest.TestCase):
    def setUp(self):
        self.row=next(e for e in catalog.read_local() if e.game=="Super Mario Odyssey")
        self.tmp=tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name)

    def test_pokemon_fonts(self):
        path = self.root / "pk.zip"
        for tid, name, valid in [
            ("010003F003A34000", "FOT-RodinNTLGPro-DB.BFOTF", True),
            ("0100187003A36000", "font_data.prmb", False),
            ("01008DB008C2C000", "font_data.prmb", True),
            ("0100ABF008968000", "or_font.BFOTF", True),
            ("01008DB008C2C000", "arbitrary.prmb", False),
            (self.row.title_id, "or_font.BFOTF", False),
        ]:
            with zipfile.ZipFile(path, "w") as archive:
                archive.writestr(f"atmosphere/contents/{tid}/romfs/bin/font/{name}", b"font")
            if valid:
                self.assertEqual(packages.preview(path).title, tid)
            else:
                with self.assertRaises(ValueError):
                    packages.preview(path)

    def test_github_index(self):
        repo = "TieruYT/NXTranslate-feed"
        # The app and the publisher must agree, or players never see an update.
        header = Path(__file__).resolve().parents[1] / "source/download.hpp"
        used = re.findall(r'"(catalog-v\d+\.nxt)"', header.read_text(encoding="utf-8"))
        self.assertEqual([publish_gh.index_name(repo, "feed")], used)
        self.assertEqual(publish_gh.index_name(repo, "preview"), "catalog.nxt")
        self.assertEqual(publish_gh.index_name("example/feed", "feed"), "catalog.nxt")
        with self.assertRaises(SystemExit):
            publish_gh.publish(self.root, repo, "feed", prune=True, dry_run=True)

    def test_official_upload_preserves_legacy_index(self):
        blob = "a"*64 + ".nxt"
        (self.root / blob).write_bytes(b"data")
        original = self.root / "catalog.nxt"
        original.write_bytes(b"signed")
        entries = [dict(blob=blob, game="Game", author="Tester", bytes=4)]
        sent = []

        def capture(repo, tag, path, label):
            sent.append((path.name, path.read_bytes()))

        with (patch.object(publish_gh, "parse_catalog", return_value=entries),
              patch.object(publish_gh, "render_notes", return_value="notes"),
              patch.object(publish_gh, "existing_assets", return_value={"catalog.nxt": 6}),
              patch.object(publish_gh, "upload_one", side_effect=capture),
              patch.object(publish_gh, "gh"), patch("builtins.print")):
            publish_gh.publish(self.root, "TieruYT/NXTranslate-feed", "feed")
        self.assertEqual(sent, [(blob, b"data"), ("catalog-v5.nxt", b"signed")])
        self.assertEqual(original.read_bytes(), b"signed")

    def test_scoped_game_assets(self):
        for tid, rel in [("0100217023F6C000", "game.win"),
                         ("0100217023F6C000", "translations.ini"),
                         ("01007960049A0000", "data005.cpk"),
                         ("010076F0049A2000", "mess/us/test.mes"),
                         ("010076F0049A2000", "id/jp/test.idd"),
                         ("010038B015560000", "resources/release/master/nxd/a.nxd"),
                         ("010038B015560000", "resources/release/master/nxd/text/a.pzd")]:
            for game, path in [(tid, rel), (self.row.title_id, rel), (tid, "extra/" + rel)]:
                archive = self.root / "test.zip"
                with zipfile.ZipFile(archive, "w") as out:
                    out.writestr(f"atmosphere/contents/{game}/romfs/{path}", b"test")
                if game == tid and path == rel:
                    self.assertEqual(packages.preview(archive).title, tid)
                else:
                    with self.assertRaises(ValueError):
                        packages.preview(archive)

    def test_links(self):
        starter=catalog.read_local()
        self.assertEqual(len(starter),29)
        self.assertFalse(any(e.download for e in starter))
        self.assertEqual(len({e.source for e in starter}),29)
        self.assertEqual(self.row.author,"pogo_pierrot")

    def test_reviewed_romfs_wrapper(self):
        path=self.root/"mod.zip"
        def write(names):
            with zipfile.ZipFile(path,"w") as archive:
                for name in names:
                    archive.writestr(name,b"example")
            return replace(self.row,release="test",sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        trio=["Translation/romfs/Data/game."+ext for ext in ["pak","ucas","utoc"]]
        row=write(trio)
        with self.assertRaises(ValueError):
            packages.preview(path)
        doc=json.dumps({"format":"nxt-catalog-1","entries":[vars(row)]}).encode()
        row=catalog.parse(doc)[0]
        pack=packages.preview(path,row)
        output=packages.prepare(path,self.root,pack,inbox=True,row=row)
        self.assertEqual(len(list((output/"romfs/Data").iterdir())),3)
        for names in (trio[:2],trio+["other/romfs/b.txt"],trio+["Translation/exefs/main"],
                      ["0100D2F00D5C0000/romfs/Data/asset.bin"]):
            changed=write(names)
            with self.assertRaises(ValueError):
                packages.preview(path,row)
            with self.assertRaises(ValueError):
                packages.preview(path,changed)
        row=write(["emulator/romfs/ignored.bin","atmosphere/contents/"+self.row.title_id+"/romfs/one.bundle"])
        self.assertEqual(packages.preview(path,row),packages.preview(path))

    def test_mapping(self):
        path=self.root/"library.txt"
        path.write_text("NXT-LIBRARY-1\n"+self.row.title_id+"\t1.4.1\t0\n",encoding="utf-8")
        lib=catalog.library(path)
        self.assertEqual(self.row.state(lib),"match")
        self.assertEqual(self.row.state({}),"missing")
        self.assertEqual(self.row.state(None),"unknown")
        lib[self.row.title_id]=("1.3.0",False)
        self.assertEqual(self.row.state(lib),"mismatch")
        lib[self.row.title_id]=("1.4.1",True)
        self.assertEqual(self.row.state(lib),"mod")
        path.write_text("NXT-LIBRARY-1\nXX\t\t1\n",encoding="utf-8")
        with self.assertRaises(ValueError):
            catalog.library(path)

    def test_signed_download(self):
        stream=io.BytesIO()
        with zipfile.ZipFile(stream,"w") as archive:
            archive.writestr(f"atmosphere/contents/{self.row.title_id}/romfs/Message/file.txt",b"sample")
        body=stream.getvalue()
        row=replace(self.row,game="Test",author="Test",source="https://example.org/",
                    release="1",permission="test only",download="https://example.org/1.zip",
                    sha256=hashlib.sha256(body).hexdigest())
        key=SigningKey.generate()
        url="https://example.org/catalog.json"
        address=url+"#"+bytes(key.verify_key).hex()
        doc=json.dumps({"format":"nxt-catalog-1","entries":[vars(row)]}).encode()
        files={url:doc,url+".sig":key.sign(doc).signature,row.download:body}
        def fetch(uri,limit,write,progress=None):
            data=files[uri]
            write(data)
            return hashlib.sha256(data).hexdigest()
        with patch("catalog.receive",side_effect=fetch):
            self.assertEqual(catalog.online(address),[row])
            path=self.root/"checked.zip"
            pack=catalog.download(row,path)
            dest=packages.prepare(path,self.root,pack)
            self.assertEqual((dest/"romfs/Message/file.txt").read_bytes(),b"sample")
            with self.assertRaises(ValueError):
                replace(row,title_id="010048701995E000").verify(pack)
            files[url]+=b" "
            with self.assertRaises(ValueError):
                catalog.online(address)
            files[row.download]+=b"!"
            with self.assertRaises(ValueError):
                catalog.download(row,self.root/"changed.zip")
        for field in ("permission","versions","title_id","sha256","release"):
            item=vars(row).copy()
            del item[field]
            with self.assertRaises(ValueError):
                catalog.parse(json.dumps({"format":"nxt-catalog-1","entries":[item]}).encode())

    def test_addresses(self):
        for url in ("file:///x","https://user@example.com","https://127.0.0.1/local",
                    "https://my.local/x","http://example.org/x","https://example.org\\@test.net/"):
            with self.assertRaises(ValueError):
                catalog.https(url)
        with patch("socket.getaddrinfo",return_value=[(0,0,0,"",("192.168.1.4",443))]):
            with self.assertRaises(ValueError):
                catalog.public_host("https://example.org/")

    def test_network_limits(self):
        class Response(io.BytesIO):
            status=200
            headers={}
        with patch("catalog.public_host"),patch("catalog.urllib.request.build_opener") as build:
            for body,headers in [(b"1234",{}),(b"1",{"Content-Length":"2"}),(b"",{})]:
                resp=Response(body)
                resp.headers=headers
                build.return_value.open.return_value=resp
                with self.assertRaises(ValueError):
                    catalog.receive("https://example.org/file",3,lambda data:None)
