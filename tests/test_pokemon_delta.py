import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "desktop"))
import pokemon_delta as delta


class PokemonDelta(unittest.TestCase):
    def test_roundtrip(self):
        try:
            import pyxdelta
        except ImportError:
            self.skipTest("Optional pyxdelta dependency")
        with tempfile.TemporaryDirectory() as folder:
            a, b, d, z = (Path(folder) / f for f in ("a", "b", "d", "output.zip"))
            a.write_bytes(b"a" * delta.SIZE)
            b.write_bytes(b"b" * delta.SIZE)
            self.assertTrue(pyxdelta.run(str(a), str(b), str(d)))
            with self.assertRaises(ValueError):
                delta.build(a, d, z)
            key = hashlib.sha1(a.read_bytes(), usedforsecurity=False).hexdigest()
            for title, name, _ in delta.GAMES.copy().values():
                data = d.read_bytes()
                with patch.dict(delta.GAMES, {key: (title, name, hashlib.sha256(data).hexdigest())}):
                    d.write_bytes(data + b"x")
                    with self.assertRaises(ValueError):
                        delta.build(a, d, z)
                    d.write_bytes(data)
                    delta.build(a, d, z)
                    with self.assertRaises(FileExistsError):
                        delta.build(a, d, z)
                    with zipfile.ZipFile(z) as archive:
                        self.assertEqual(archive.read(f"atmosphere/contents/{title}/romfs/{name}"), b.read_bytes())
                    z.unlink()
