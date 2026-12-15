from pathlib import Path
import tempfile
import zipfile
import unittest
from unittest.mock import patch
import hashlib
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"desktop"))
import packages
import submission
import catalog

TID="0100D2F00D5C0000"


class Submission(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root=Path(tmp.name)
        self.path=self.root/"sample.zip"
        with zipfile.ZipFile(self.path,"w") as z:
            z.writestr(f"wersja_konsola/atmosphere/contents/{TID}/romfs/Menu/text.msbt",b"demo")
            z.writestr("wersja_emulator/mod/romfs/Menu/text.msbt",b"other")
        self.pack=packages.preview(self.path)
        self.row=submission.metadata(self.pack,"Demo","A & B","https://example.org/demo","1.0.0, 1.0.1","v5","pl","test only")

    def test_round_trip(self):
        out=submission.write(self.root/"release.zip",self.path,self.pack,self.row)
        folder=self.root/"review"
        folder.mkdir()
        dest,pack,row=submission.review(out,folder)
        self.assertEqual(self.row,row)
        self.assertEqual(dest.read_bytes(),self.path.read_bytes())
        self.assertEqual((pack.ignored,len(pack.paths)),(1,1))
        doc=submission.approved_entry(row,"https://example.org/demo-1.zip")
        direct=catalog.parse(doc.encode())[0]
        direct.verify(self.pack)
        result=packages.prepare(dest,self.root,pack,inbox=True,row=direct)
        self.assertTrue(result.samefile(self.root/"switch"/"NXTranslate"/"inbox"/TID))
        self.assertFalse((self.root/"atmosphere").exists())
        self.assertEqual((result/"romfs/Menu/text.msbt").read_bytes(),b"demo")
        self.assertIn(hashlib.sha256(b"demo").hexdigest(),(result/"nxt.txt").read_text())
        with self.assertRaises(ValueError):
            packages.prepare(dest,self.root,pack,inbox=True,row=row)
        with self.assertRaises(ValueError):
            submission.write(out,self.path,self.pack,row)

    def test_mixed_and_loader(self):
        for bad in [f"{TID}/second/romfs/new.dat",f"{TID}/exefs/subsdk9",f"atmosphere/contents/{TID}/TrailsPL/x.dat"]:
            with self.subTest(bad=bad):
                with zipfile.ZipFile(self.path,"w") as z:
                    z.writestr(f"{TID}/first/romfs/text.dat",b"demo")
                    z.writestr(bad,b"bad")
                with self.assertRaises(ValueError):
                    packages.preview(self.path)

    def test_tamper(self):
        with self.path.open("ab") as f:
            f.write(b"altered")
        with self.assertRaises(ValueError):
            submission.write(self.root/"test.zip",self.path,self.pack,self.row)
        self.assertFalse((self.root/"test.zip").exists())

    @patch("submission.http.client.HTTPSConnection")
    def test_upload(self,connection):
        url="https://"+"0"*32+".r2.cloudflarestorage.com/incoming/sample.zip?X-Amz-Algorithm=AWS4-HMAC-SHA256&X-Amz-Expires=600&X-Amz-Credential=test&X-Amz-Signature=secret"
        self.assertNotIn("secret",submission.destination(url))
        with self.assertRaises(ValueError):
            submission.destination(url.replace("r2.cloudflarestorage.com","example.org"))
        connection.return_value.getresponse.return_value.status=200
        submission.upload(self.path,url,self.pack.sha256)
        self.assertEqual(connection.return_value.request.call_args.args[0],"PUT")
        connection.return_value.getresponse.return_value.status=307
        with self.assertRaises(ValueError) as err:
            submission.upload(self.path,url,self.pack.sha256)
        self.assertNotIn("secret",str(err.exception))
