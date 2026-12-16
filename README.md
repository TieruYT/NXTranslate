# NX Translate

**Private development** · [License](LICENSE) · [Contributing](CONTRIBUTING.md)

Invited contributors work on branches in this repository. Private local clones are permitted for development under the license. Forks, mirrors and independent redistribution require separate permission. Keep translation packages and private signing material outside Git.

**Switch 0.7.0 alpha · Studio 0.5.3** · Polish and English · [Instrukcja po polsku](START-PL.md)

NX Translate is a Switch homebrew library and a Windows editor for game messages. The console exports a small set of archives to the SD card. Studio reads the export or an existing Atmosphère translation ZIP. Manual editing works offline. Optional translation requests go directly from the desktop to Gemini or OpenAI.

### Signed Switch catalog in 0.7.0

Press **R** in the library. **Y** switches between local titles and all catalog entries. Review selections with **X**, confirm with **A**. Downloads are resumable. Each verified title passes through Inbox before activation. Configure a trusted feed on SD as described in [the Polish guide](ONLINE-PL.md). A manual Windows LAN server and a static feed builder are included. No translations, server secrets or private seeds are part of the repository.

### Batch installation from SD since 0.6.0

Press **ZL** in the library to review Polish Inbox entries with exact version matches. Use **X** to toggle, **A** to confirm, **B** to stop. Each title is verified and installed independently. **ZR** still manages one title and can undo a completed installation.

### Offline packages in 0.5.3

Keep the private catalog and translation files outside Git. Studio looks for `Paczki/<TITLE_ID>-<first 16 lowercase SHA-256 digits>.zip` beside its executable. Use **Catalog → Offline packages → Prepare offline**. The filename only identifies a candidate. Studio verifies the entire SHA-256 and title ID before preparation. Repackaged ZIPs require matching catalog entries. Manual entries stay disabled.

ZIPs may be up to 1 GiB with at most 4096 RomFS files, 512 MiB per file and 1 GiB total. The console and Studio now accept PKZ and Unity3D assets, and the exact RomFS path `init.patch` for Luigi’s Mansion 3 only. Console testing is still required.

### Catalog since Studio 0.5.2

The optional top-level `details` map is keyed by the exact source URL. Entries can show a thread, a second credit and reference, an alternative edition, a compatibility note, blocked game versions and a manual-install flag. Older clients ignore this additional information. Keep restricted community catalogs outside Git. To make a private build, use your reviewed catalog.json in place of desktop/catalog.json in the PyInstaller data argument. Alternatively load it at runtime via **Catalog → Open JSON**.

The offline publisher can stage a reviewed hash-pinned ZIP and prepare the catalog for signing. See [Studio and hosting](STUDIO-PL.md).

### ZIP import since 0.5.1

A local catalog can pin an original ZIP to a title ID with a release label and SHA-256, while leaving the download URL empty. Choose **Catalog → Open JSON → Choose local ZIP**. Only this verified mapping or a matching download entry enables import of a single `<mod name>/romfs/` wrapper without an ID. Studio prefers an explicit console layout. Unreal .ucas and .utoc files require matching .pak, .ucas and .utoc siblings and Switch 0.5.1.

Open **Catalog** for 29 source links from [Bazarowe Spolszczenia](https://bazarowespolszczenia.pl/). No translation ZIPs ship with the project. Press **−** in the Switch library to export the local ID, version and mod folder snapshot. Copy `switch/NXTranslate/reports/library-*.txt` to the PC and load it in the catalog. 15 entries include a title ID. Check it against the actual ZIP before publication. Version matches are exact and use the supplied metadata.

Studio can also read a trusted local catalog or fetch an Ed25519-signed catalog via HTTPS using an independently trusted publisher key. Online downloads require release metadata, a permission note and a SHA-256 digest. Verify all rights and package contents before distribution. The client cannot verify consent and does not prevent replay of a previously signed catalog. See [publisher instructions in Polish](KATALOG-PL.md). No public feed is configured.

### What works in this build

| Profile | Text path | Read and edit | Output |
| --- | --- | --- | --- |
| Nintendo Switch Sports, pilot targeting 1.5.0 | Probe for LE UTF-16 MSBT, named SARC, optional Yaz0 or Zstandard | Synthetic tests only | File inventory and JSON edits |
| Super Mario Odyssey, sample version 1.4.1 | Yaz0 → SARC → MSBT | EUen and USen | JSON edits and experimental local LayeredFS ZIP |
| Super Mario Party Jamboree, sample version 1.1.x | SCNE / BEA → Zstandard → MSBT | enEU and enUS | JSON edits only |
| Luigi’s Mansion 2 HD | NLOC v2 / UTF-32 | English and UK English | JSON edits only |
| Pokémon Let’s Go, Pikachu! and Pokémon Legends Arceus | English message DAT | EN | JSON edits only |
| Legacy of Kain Soul Reaver 1 & 2 Remastered | TXT | SR1, SR2 | JSON edits only |
| Zelda Tears of the Kingdom | ZeldaPL / Mals | Scan and copy only | SARC.ZS files |

Versions identify the reference packages. The console shows the display version reported by system metadata. The installer checks exact versions when the package declares them. The two MSBT profiles expect little-endian UTF-16 message tables. The language slot identifies a file path. A Polish mod can already occupy the English slot.

### First scan and local packages in 0.3.0

Launch Sports while holding R, open NX Translate and check **Host game / Yes**. Choose **A** for the game. **X** in the library is for existing SD mods. **Y** in results writes a metadata-only text report to `switch/NXTranslate/reports/` even with zero matches. For the editor, keep the exported title ID folder name. Slots are hints. Actual Sports archives and font coverage still need verification.

**ZIP to SD / DBI → Inbox** accepts a local mod ZIP or an author’s `*.submission.zip`. Prepare a fresh PC directory and copy the ID folder into `switch/NXTranslate/inbox/` via DBI, or choose the root of a mounted SD card. Close the target game. In the console library use **ZR** to preview, **A** to verify SHA-256 and move a single RomFS directory, or **B** to cancel. Use **ZR** again to return an unchanged install to Inbox. Never merge existing files. The direct Atmosphère option bypasses in-app rollback. Use trusted inputs only. A local manifest does not prove authorship.

**Catalog → For authors** saves the original ZIP and release metadata together. Reopen to edit or submit a new version. Optional R2 upload requires an explicit confirmation and a short-lived URL for a private staging object. The maintainer reviews submissions before signing the catalog. See [installation and author workflow](INSTALATOR-PL.md). No hosting is provisioned.

### Wi-Fi pairing

Use 0.5.0 on both devices for the expanded file types. Enter the Switch IP, choose a local destination, then compare the six digits on both screens. Only press **A** on the console if all digits match. Press **B** to cancel. No digits need to be typed. The confirmation expires after 60 seconds. Studio remembers the last successful IP and destination for this session. To connect to Switch builds 0.2.0–0.2.1, explicitly select legacy mode in Studio and enter the original 24 characters.

NXT3 uses ephemeral [libsodium crypto_kx](https://doc.libsodium.org/key_exchange) keys. The console commits to its public key and nonce prefix before receiving the desktop key. After reveal, the desktop verifies the commitment and sends a keyed proof. The two sides derive the number for visual comparison separately from the transfer key. Files are sent after console confirmation using SecretBox. This is a project-specific protocol without an independent security audit. Only use it on a trusted LAN.

### Switch 0.2.1 hotfix

The results page in 0.2.0 started a framebuffer without presenting it. The next redraw could abort with 2345-0021. A scoped frame now presents every screen. The scanner runs on a separate thread. The UI shows elapsed time, matches and current path. B requests cancellation between reads. After 15 seconds without progress, the same request is sent automatically. An active OS read still has to return before cleanup.

On Luigi's Mansion 2 HD, X checks six known mod paths, including two font files. Four message and dictionary files should match. Hold R and press X in the library to browse the full mod tree instead. The pairing protocol is compatible with 0.2.2.

### Console

1. Place `NXTranslate.nro` at `sdmc:/switch/NXTranslate/NXTranslate.nro`.
2. On a standard Atmosphère setup, hold **R** while launching the target game until hbmenu opens. Choose NX Translate. The host game sorts first.
3. Use the D-pad to browse system application records. **Y** refreshes, **L** switches language and **+** exits. Records can include archived titles. Missing metadata falls back to the program ID.
4. **X** scans the selected game's SD mod folders (romfs and ZeldaPL). **A** scans the current host RomFS. Press **ZL** in the results to toggle all files or candidates. Press **B** to return. Heuristics use names and extensions, so a match does not establish language. The scanner stops after 50,000 paths.
5. On the results screen **X** copies all matching files into a separate folder below `sdmc:/switch/NXTranslate/mods/` or `exports/`. Existing exports are preserved. Incomplete copies have the suffix .partial. A detected mod folder blocks host export to avoid mixing sources. Copy the exported ID folder to your PC via DBI. Keep its name.
6. Alternatively press **ZR** on the results screen and choose **Receive Wi-Fi** in Studio. Pick a destination folder and enter the console's private IPv4 address and compare the digits as described above. The receiver connects to TCP 46202. Use a trusted LAN. The console accepts a single same-subnet connection during a 120-second window. Keep the pairing display private. There is no remote write access to the console. Exports are limited to 4096 files, 16 MiB each and 128 MiB in total.

### Studio

Open the Title ID folder or, for Odyssey and Jamboree, an existing ZIP containing `[switch/]atmosphere/contents/<TitleID>/romfs/...`. Select **English** for the English UI. Filter by language slot or game number, search labels and strings, and click a row. Apply your edit before changing rows. Keep tokens such as `[[0]]` in order. Reset restores the source text. Save a JSON file before leaving the project.

**Save edits** records only changed entries, file identifiers and SHA-256 fingerprints of the input message archives. Recipients need the exact same input files. Loading merges changes, with incoming edits taking priority. Source files are never embedded in the JSON. Review publication rights first. A local Odyssey ZIP contains whole changed message archives and should stay private.

For AI, select 1–25 rows with Ctrl or Shift, choose a provider and target language, then enter a model ID supporting JSON Schema and your own API key. The selected source strings, labels and requested language are sent only after confirmation. A request can incur charges. The desktop holds keys in process memory until exit. Never distribute a key or paste it into issues. Review output for context, grammar, line lengths and glyph support. In this alpha, applied AI output replaces previous edits on selected rows.

### Build and test

Use Python 3.13 with Tk, and Docker with Linux containers. Run from the repository root in PowerShell.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe -m unittest discover -s tests -v
.\.venv\Scripts\python.exe desktop/studio.py
```

To build release binaries locally, close Studio and run the following.

```powershell
.\.venv\Scripts\python.exe -m pip install pyinstaller==6.22.3
.\.venv\Scripts\python.exe -m PyInstaller --onefile --hidden-import _cffi_backend --windowed --add-data "desktop/catalog.json:." --name NXTranslateStudio desktop/studio.py
docker run --rm -v "${PWD}:/src" -w /src devkitpro/devkita64@sha256:1fc388c3a0d34bd2045a6dadcb1020e069d5f876a187fd705de14b4440c00282 make -j2
```

Outputs are `dist/NXTranslateStudio.exe` and `build/NXTranslate.nro`. CI builds both and runs offline tests using synthetic archives and simulated API responses.

On Linux with g++, libsodium-dev and PyNaCl, run the native sender and receiver integration test with `g++ -std=c++20 -I source tests/transfer.cpp -lsodium -o /tmp/nxt-transfer && python3 tests/transfer.py /tmp/nxt-transfer`.

On Linux, run `python3 tests/frames.py` for the display regression. For scanner tests, use `g++ -std=c++20 -I source tests/scan.cpp -o /tmp/nxt-scan && /tmp/nxt-scan "$(mktemp -d)"`.

For installer tests, use `g++ -std=c++20 -I source tests/installer.cpp -lsodium -o /tmp/nxt-installer && python3 tests/inbox.py /tmp/nxt-installer` with the Python dependencies installed. Use disposable fixtures only.

### Limits and next tests

- The 0.5.0 installer still requires validation on physical Switch hardware.

- Version 0.2.1 successfully transferred the Luigi mod on a physical Switch. The new comparison flow in 0.2.2 still requires a hardware test. Check the host ID, icon, display version, archive count and EU/US counts on a clean source.
- Odyssey rebuilds use literal Yaz0 blocks. Files can be larger. An internal reopen checks every message. Runtime rendering, font support and loader compatibility remain unverified. Only changed message archives are generated. No fonts, textures, HTML manuals or automatic installation are included.
- BEA write support is pending validation of archive metadata. Wi-Fi is a manual one-way transfer. There is no full-game batch job or automatic MTP installation.
- Contributions should include a synthetic round-trip test. Keep game data, extracted strings, console secrets and keys out of Git. Review distribution rights and dependency notices before any public release.

Built with [libnx](https://github.com/switchbrew/libnx), [devkitPro](https://devkitpro.org/), FreeType, libjpeg-turbo, Tk, python-zstandard, libsodium and PyNaCl. See [OpenAI structured output](https://developers.openai.com/api/docs/guides/structured-outputs?api-mode=responses) and [Gemini API](https://ai.google.dev/api/generate-content). Independent project, unaffiliated with Nintendo.
