"""Build a private Atmosphere ZIP from a local English Switch game file and Poketto patch."""
import argparse
import hashlib
from pathlib import Path
import tempfile
import zipfile

# English Switch ROM fingerprints from https://decryptu.github.io/pokeldn/frlg_rom_map.html
# Patch fingerprints identify only the reviewed 0.4 *switch.xdelta files.
GAMES = {
    "baa452d0b24629dd7782cfc07a8984085dde1311": (
        "0100554023408000", "FireRed_e.gba",
        "1a4ffd95d17444c75df1a4aad29c7d1d20311e9cce268091f22331b2b838c69e"),
    "62b9fc77549dbc67032eb6cbd0ea6ad3b825690f": (
        "010034D02340E000", "LeafGreen_e.gba",
        "325961036b64817b2bd1082fff6ca8f0162e263c98dc625871d3df4e830fdd0e"),
}
SIZE = 16 * 1024 * 1024


def build(game, patch, output):
    if game.stat().st_size != SIZE or not 0 < patch.stat().st_size <= 2 * 1024 * 1024:
        raise ValueError("Unexpected game or patch size")
    original, delta = game.read_bytes(), patch.read_bytes()
    info = GAMES.get(hashlib.sha1(original, usedforsecurity=False).hexdigest())
    if not info:
        raise ValueError("Expected an unmodified English Switch release")
    title, filename, digest = info
    if hashlib.sha256(delta).hexdigest() != digest:
        raise ValueError("Choose the matching 0.4 Switch patch from Poketto")
    if output.exists():
        raise FileExistsError(output)
    import pyxdelta
    with tempfile.TemporaryDirectory() as folder:
        src, diff, dst = (Path(folder) / name for name in ("source", "delta", "result"))
        src.write_bytes(original)
        diff.write_bytes(delta)
        if not pyxdelta.decode(str(src), str(diff), str(dst)) or dst.stat().st_size != SIZE:
            raise ValueError("XDelta verification failed")
        with zipfile.ZipFile(output, "x", zipfile.ZIP_DEFLATED) as archive:
            archive.write(dst, f"atmosphere/contents/{title}/romfs/{filename}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("game", type=Path)
    cli.add_argument("patch", type=Path)
    cli.add_argument("output", type=Path)
    args = cli.parse_args()
    try:
        build(args.game, args.patch, args.output)
    except (OSError, ValueError, ImportError) as error:
        cli.error(str(error))
    print("Private ZIP created. Contains game data. Do not redistribute.")
