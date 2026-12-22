# NX Translate for contributors

## For Translation Authors — Submitting Releases & Updates

Every package keeps **full author attribution, release label, and a direct link to your original source** (GameBanana, MediaFire, Google Drive, Discord, etc.).

1. Check your current listing in **[KATALOG.md](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md)** (entries missing an exact game version are marked `⚠️ brak wersji`).
2. Open the **[Author Submission Form (Issues)](https://github.com/TieruYT/NXTranslate-feed/issues/new/choose)** and pick **Zgłoszenie / aktualizacja spolszczenia PL**.
3. Provide the game title, 16-char **`Title ID`**, verified **game version(s)**, **release version**, a link to the `romfs`-structured ZIP (`atmosphere/contents/<TitleID>/romfs/...`), and distribution consent.
4. Once reviewed, the feed maintainer signs a new `catalog-v5.nxt` and uploads the new index and the changed package to the `feed` release — players immediately see it under **`[ X ] Update all`** for compatible managed installations in NX Translate `0.18.0+`.

### Creator Tools (Switch Scanner + PC Studio)
- Hold **`R`** when launching the target game, open the list with **X** on the home screen, then press **`A`** (host `RomFS`) or **`X`** (existing SD mod) to scan candidate text/font archives. Export to SD (**`X`**) or send directly over LAN Wi-Fi (**`ZR`**) to **NX Translate Studio** (`desktop/studio.py`) using visual 6-digit pairing (`libsodium crypto_kx` + `SecretBox`).
- Studio supports offline editing (`MSBT`/`SARC`/`Yaz0`/`BEA`/`Zstd`, `NLOC`, `DAT`, `TXT`), JSON patch export, optional user-supplied OpenAI/Gemini API translation, and verified package preparation.

---

## For Feed Maintainers — Publishing to GitHub Releases

Keep your 32-byte Ed25519 private seed (`*.seed`) and source ZIPs strictly outside Git.

```powershell
# 1. Build and sign the static feed directory (catalog.nxt + <sha256>.nxt blobs)
python desktop/feed.py Katalog-PL.json .\feed private.seed

# 2. Incrementally upload only new/changed blobs and auto-update Release notes & KATALOG.md
python desktop/publish_gh.py .\feed TieruYT/NXTranslate-feed --tag feed --write-catalog-md ..\NXTranslate-feed\KATALOG.md
```

The official feed uses `catalog-v5.nxt` starting with 0.18.0. Keep `catalog-v4.nxt`, `catalog-v3.nxt`, `catalog-v2.nxt`, `catalog.nxt` and their packages available for older clients. LAN servers still use `catalog.nxt`.

---

## Build & Test

Requires **Python 3.13** (with Tk) and **Docker** (Linux containers).

```powershell
# Build Switch NRO (build/NXTranslate.nro)
docker run --rm -v "${PWD}:/src" -w /src devkitpro/devkita64 make -j2

# Run Python / Studio tests
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe -m unittest discover -s tests -v
.\.venv\Scripts\python.exe desktop/studio.py
```

Built with [libnx](https://github.com/switchbrew/libnx), [devkitPro](https://devkitpro.org/), FreeType, libjpeg-turbo, libcurl, mbedTLS, libsodium, PyNaCl, python-zstandard, and Tk. Independent project, unaffiliated with Nintendo.

The Mozilla CA bundle comes from [certifi](https://pypi.org/project/certifi/2026.11.20/). [CA bundle license](../assets/LICENSE-certifi).
