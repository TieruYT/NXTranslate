import io
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"desktop"))
import formats as f
import project
import providers


def sample():
    text = "Hello {guest}".encode("utf-16le")+b"\0\0"
    txt = struct.pack("<II", 1, 8)+text
    buf = bytearray(b"MsgStdBn\xff\xfe\0\0\1\3\1\0"+bytes(16)+
                    b"TXT2"+struct.pack("<I", len(txt))+bytes(8)+txt)
    buf.extend(b"\xab"*(-len(buf) % 16))
    struct.pack_into("<I", buf, 18, len(buf))
    blob = bytearray(128)
    struct.pack_into("<4sHHIII", blob, 0, b"SARC", 20, 0xfeff, 128+len(buf), 128, 256)
    struct.pack_into("<4sHHIIIII", blob, 20, b"SFAT", 12, 1, 101, 42, 0x01000000, 0, len(buf))
    struct.pack_into("<4sHH", blob, 48, b"SFNT", 8, 0)
    blob[56:65] = b"demo.msbt"
    return f.literals(bytes(blob+buf), bytes(16))


class TestStudio(unittest.TestCase):
    def test_roundtrip(self):
        blob = sample()
        self.assertEqual(f.rewrite_szs(blob, {}), blob)
        new = f.rewrite_szs(blob, {"demo.msbt#0": "Żółć {guest}"})
        name, raw, _ = next(f.sarc(f.yaz0(new)))
        self.assertEqual(next(f.entries(name, raw)).text, "Żółć {guest}")

    def test_control(self):
        raw = b"\x0e\0\1\0\2\0\2\0abX\0\x0f\0\1\0\2\0\0\0"
        self.assertEqual(f.decode(raw)[0], "[[0]]X[[1]]")
        self.assertEqual(f.encode(raw, "[[0]]X[[1]]"), raw)
        for value in ("X", "[[1]]X[[0]]", "[[0]]\0[[1]]", "[[0]]X[[1]]%d"):
            with self.assertRaises(ValueError):
                f.encode(raw, value)

    def test_invalid_yaz0(self):
        with self.assertRaises(ValueError):
            f.yaz0(b"Yaz0"+b"\xff"*12)
        with self.assertRaises(ValueError):
            f.yaz0(b"Yaz0"+(3).to_bytes(4,"big")+bytes(12))

    def test_project(self):
        with tempfile.TemporaryDirectory() as tmp:
            d = Path(tmp)
            file = d/"romfs"/next(iter(project.PROFILES))
            file.parent.mkdir(parents=True)
            file.write_bytes(sample())
            p = project.Project(d)
            key = next(iter(p.rows))
            p.update({key:"Hej {guest}"})
            path = d/"edits.json"
            p.save(path)
            self.assertNotIn("Hello", path.read_text())
            q = project.Project(d)
            q.load(path)
            self.assertEqual(q.changes, p.changes)
            q.build(d/"new.zip")
            with self.assertRaises(FileExistsError):
                q.build(d/"new.zip")
            built = project.Project(d/"new.zip")
            self.assertEqual(built.rows[key].text, "Hej {guest}")
            with self.assertRaises(ValueError):
                built.load(path)
            with self.assertRaises(ValueError):
                q.update({key: "Broken"})
            self.assertEqual(q.changes, p.changes)

    def test_bea_read(self):
        raw = next(f.sarc(f.yaz0(sample())))[1]
        chunk = f.zstd.ZstdCompressor().compress(raw)
        b = bytearray(192)
        b[:4] = b"SCNE"
        b[12:14] = b"\xff\xfe"
        struct.pack_into("<II", b, 28, 192, 1)
        struct.pack_into("<Q", b, 48, 88)
        struct.pack_into("<Q", b, 88, 96)
        struct.pack_into("<4sI", b, 96, b"ASST", 72)
        struct.pack_into("<II", b, 116, len(chunk),len(raw))
        struct.pack_into("<QQH9s", b, 152, 192, 168, 9, b"demo.msbt")
        self.assertEqual(next(f.bea(bytes(b)+chunk))[:2], ("demo.msbt",raw))

    @patch("providers.urllib.request.build_opener")
    def test_ai(self, opener):
        rows = [f.Entry("a", "", "World", b""), f.Entry("b", "", "Hello", b"")]
        for provider in ("Gemini","OpenAI"):
            for id2 in (0, 1):
                raw = json.dumps({"rows":[{"id":1,"text":"Cześć"},{"id":id2,"text":"Świat"}]})
                response = ({"status":"completed","output":[{"content":[{"type":"output_text","text":raw}]}]}
                            if provider == "OpenAI" else
                            {"candidates":[{"finishReason":"STOP","content":{"parts":[{"text":raw}]}}]})
                opener.return_value.open.return_value = io.BytesIO(json.dumps(response).encode())
                args = provider, "demo", "test-token", "Polski", rows
                if id2:
                    with self.assertRaises(ValueError):
                        providers.translate(*args)
                else:
                    self.assertEqual(providers.translate(*args), ["Świat","Cześć"])
                request = opener.return_value.open.call_args.args[0]
                self.assertNotIn(b"test-token", request.data)


if __name__ == "__main__":
    unittest.main()
