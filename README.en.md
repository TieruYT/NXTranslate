# NX Translate

🇵🇱 [Polski (domyślny)](./README.md) · 🇬🇧 **English**

![NX Translate 0.9.1 on Nintendo Switch. The library shows game covers and Polish translation details for Luigi’s Mansion 2 HD.](./docs/images/nx-translate-switch.jpg)

**NX Translate** is a homebrew installer/manager for modded Nintendo Switch consoles (Atmosphère) paired with **NX Translate Studio** on Windows. It lets players download, install, update, and safely roll back game translations directly on the Switch over Wi-Fi — without a PC, DBI, or manual folder copying — while giving translators tools to scan game archives, transfer text files over Wi-Fi, edit strings, and publish updates.

- 📦 **Download for Switch:** [NXTranslate-0.12.0.nro](https://github.com/TieruYT/NXTranslate/releases/download/v0.12.0/NXTranslate-0.12.0.nro)
- 📚 **Signed Translation Catalog (Feed):** [TieruYT/NXTranslate-feed](https://github.com/TieruYT/NXTranslate-feed) · [Published Games by Author](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md)
- 📝 **Submit a New Translation or Update (Authors):** [GitHub Issues Form](https://github.com/TieruYT/NXTranslate-feed/issues/new/choose)

---

## What’s new in 0.12.0

**14 more experimental offline profiles** based on [masagrator’s FLiNSGM](https://github.com/masagrator/FLiNSGM), covering 15 title IDs. Hold **R** while starting the target game. Open NX Translate and select its cover. Press **A** twice to confirm, then launch the game normally in English. Undo from the same cover before updating a game. PC tests used synthetic files and a simulated SD card. In-game verification is pending. [Titles, formats and limits (Polish)](docs/FLiNSGM.md).

## What’s new in 0.11.0

**Legacy of Kain: Soul Reaver 1&2 Remastered** is game 44. Polish translation by [Nosgothica](https://github.com/Grupa-Polonizacyjna-Nosgothica/sr-remaster-pl) ([support the team](https://ko-fi.com/veritaware)), Switch port by **Tieru**. Set both the console and subtitles to **English**. The target version is unknown, so select the cover and read the warning before pressing **A → X** for a single trial.

**Experimental offline settings** for Castle of No Escape 2 and the European FIA European Truck Racing Championship follow [masagrator’s notes](https://github.com/masagrator/FLiNSGM). Hold **R** while launching the target game, open NX Translate, select its cover, confirm with **A**, then launch normally. Use the same cover to undo. Tested on synthetic configurations only. Unrecognized layouts and existing mods block installation.

## What’s new in 0.10.0

**8 more games with [Polish IPS patches by masagrator](https://github.com/masagrator/PLSwitchPatches)**. Select a cover → **A → Enable Polish**. The first download needs Wi-Fi. Undo and re-enable work offline. Bulk installs exclude IPS. [Supported versions, limitations and review of 60 FLiNSGM entries (Polish)](docs/FLiNSGM.md).

## What’s new in 0.9.9

**Super Mario Bros. Wonder 1.2.1** now displays its title correctly in the library. NX Translate reads compressed game names and validates the text before displaying it. We verified the fix on a Switch.

[Local installation and rollback (Polish guide)](SPECIAL-PL.md) supports Zelda ToTK 1.4.3, Fire Emblem Three Houses 1.2.0 and Unicorn Overlord 1.05. These three packages are distributed separately.

## Super Mario Bros. Wonder

**Super Mario Bros. Wonder** can use its built-in Polish text. Both IPS32 patches by [masagrator on Graj Po Polsku](https://grajpopolsku.pl/forum/viewtopic.php?t=4656#p46660) are bundled for offline use.

Close the game. Select Wonder in the library, press **A**, then confirm with **A** or cancel with **B**. Game 1.1.0 uses patch 1.1.0. Games 1.2.0 and 1.2.1 use patch 1.2.0. Other versions are blocked. Restart the game. To undo, close the game and use **A** on the same cover, then confirm. Undo the previous patch first if prompted after an update.

NX Translate moves its own folder between `atmosphere/exefs_patches/NXTranslate-WonderPL` and `switch/NXTranslate/ips/Wonder-<patch version>`. Manual installs remain read-only. Changes to the managed folder block rollback. IPS patches are excluded from batch installation.

## Pokémon

- **Pokémon Legends: Arceus** (game 1.1.1, a7), **Scarlet and Violet** (game 4.0.0, standard a0) are available over Wi-Fi. [Credits and sources](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md).
- [PC tool for FireRed and LeafGreen](docs/pokemon-delta.md) applies XDelta patches to your own game files.

- The [44-game catalog](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md) includes **Pokémon Sword and Shield** (game 1.3.2, translation b2) and **Let’s Go, Pikachu! and Eevee!** (game 1.0.2, translation c05). All four translations are test releases.
- Press **R** to refresh. **Manual install** means the translation files match the catalog. NX Translate leaves them in place.

## Official Polish releases

- **[Polish language listings](OFFICIAL-PL.md)** now cover 376 game IDs. The database lists 341 with built-in Polish, 17 with a language pack and 18 that need confirmation on Switch 1.
- Press **Y** to filter the library. NX Translate checks for local language pack data in internal storage or on the SD card. Official listings stay out of the fan translation queue.

## Installation and compatibility

- **Single-game trials** now include 12 packages with an unknown target version. Close the game, select its cover, press **A** and read the warning. **X** accepts one trial and **B** cancels. The game may crash. To undo, select its cover and press **X → ZR → A**.
- **[Compatibility notes](COMPATIBILITY.md)** show author guidance and player reports for specific builds. Batch installation still requires an exact match.
- The **[0.9.6 installer test](docs/test-0.9.6.md)** covered all 41 packages and 8,065 files on a simulated SD card.
- The 50,000 path limit applies to scanning game files only. You can install directly from the cover grid.

## Library

The home screen shows your library as a cover grid, with available translations and updates first. Games without a catalog entry have gray covers. A version mismatch keeps the color artwork and shows a warning.

- **Y** toggles the catalog filter. **ZL / ZR** change pages.
- **A** checks the live catalog and opens confirmation for eligible games, shows a warning for eligible trials, or opens game details. **X** opens the list and tools. **B** returns from the list to the grid.
- A signed catalog snapshot is bundled for offline startup. **R** refreshes it and saves a verified copy on SD.

- Press **R** to check for app updates over Wi-Fi. **A** accepts a signed update and **B** defers it. The previous NRO is backed up alongside the running file. Reopen the app after updating.
- **R → Y** opens the cover grid. Move with the D-pad, page with **L / R**, toggle the full catalog with **Y**, select with **X**, and review with **A** before confirming. Covers come from console metadata, with optional local JPEGs or title initials as a fallback.
- **Manual install** means all PL files match the signed catalog by SHA-256. These installations stay read-only.

From 0.9.0–0.11.0, press **R**, accept with **A** and reopen the app in hbmenu. From 0.8.3 or earlier, copy the new NRO manually. [Update and recovery guide in Polish](UPDATE-PL.md).

## Features in release 0.12.0

- **Online Dashboard (`R`):** scans your installed library (`Title ID` + exact display version) against the signed catalog and displays ready translations, installed NX mods, available updates, occupied mod folders, version mismatches, and free SD card space.
- **Install All (`A`) & Update All (`X`):** batch downloads over HTTPS with live progress, speed, ETA, and automatic resume (`HTTP Range`).
- **Translation Manager (`R → ZR`):** view all NX-managed translations and `Inbox` packages — roll back to `Inbox`, reinstall offline, or delete verified `Inbox` copies to free SD space.
- **Offline SD Batch Install (`X → ZL`):** install previously prepared packages from `switch/NXTranslate/inbox/` without Wi-Fi.
- **Safety & Mod Protection:**
  - `catalog-v4.nxt` is verified using an **Ed25519** digital signature.
  - Every single file is verified with **SHA-256** before activation.
  - Existing mods in `atmosphere/contents/<TitleID>/` are **never overwritten** (completely empty placeholder folders are safely recognized as available).
  - Rollbacks and atomic updates automatically clean up Atmosphère's `romfs_metadata.bin` cache and restore the previous version if anything fails.
  - Only safe data files inside `romfs/` are installed (no executable `exefs` payloads).

---

## Quick Start on Nintendo Switch (Players)

### 1. Single-file setup

1. Download [NXTranslate-0.12.0.nro](https://github.com/TieruYT/NXTranslate/releases/download/v0.12.0/NXTranslate-0.12.0.nro).
2. Copy the file to `sdmc:/switch/`. The app creates its working directory under `switch/NXTranslate/` when you first use the online catalog.

**R** uses the feed address, Ed25519 public key and HTTPS trust store embedded in the NRO. The dashboard shows **GitHub / NRO** after loading the catalog. Existing `online.txt` and `cacert.pem` files can stay on the card. To use a custom server, hold **B** and press **R** to read the configuration from SD.

### 2. Installing & Updating Translations
1. Connect your Switch to Wi-Fi and make sure target games are **closed**.
2. Launch **any game while holding `R`** (Title Override for full RAM) and open **NX Translate** in hbmenu.
3. Press **`R`** in the library to fetch the signed catalog and open the **Dashboard**.
4. Choose an action:
   - **`A` (`Install all`)** — lists exact-version matches (toggle individual titles with **`X`**), then press **`A`** to download, verify SHA-256, and install.
   - **`X` (`Update all`)** — atomically updates previously installed NX Translate mods when newer releases appear.
   - **`Y` (`Browse catalog`)** — inspect your matching games; press **`Y`** again to toggle the full catalog.
   - **`ZR` (`Manage translations`)** — move active mods back to `Inbox` (`A`), reinstall from `Inbox` (`A`), or delete an `Inbox` copy (`X`).
5. Exit with **`+`**, set console language as required by the mod (usually **English UK / US** for Nintendo titles), and launch the game normally without `R`.

### List and tools controls after pressing X on the home screen

| Button | Action |
| :--- | :--- |
| **`R`** | Open **Online Dashboard & Catalog (Wi-Fi)** |
| **`ZL`** | **Install all from SD** (offline `inbox/` queue) |
| **`ZR`** | Install or roll back a single selected game |
| **`−`** | Export library snapshot (`switch/NXTranslate/reports/library-*.txt`) for Studio |
| **`Y`** | Refresh library |
| **`L`** | Switch UI language (**Polski / English**) |
| **`A`** / **`X`** | *(Creators)* Scan host game `RomFS` (`A`) or existing SD mod (`X`) |
| **`+`** | Exit to hbmenu |

---

## For Translation Authors — Submitting Releases & Updates

Every package keeps **full author attribution, release label, and a direct link to your original source** (GameBanana, MediaFire, Google Drive, Discord, etc.).

1. Check your current listing in **[KATALOG.md](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md)** (entries missing an exact game version are marked `⚠️ brak wersji`).
2. Open the **[Author Submission Form (Issues)](https://github.com/TieruYT/NXTranslate-feed/issues/new/choose)** and pick **Zgłoszenie / aktualizacja spolszczenia PL**.
3. Provide the game title, 16-char **`Title ID`**, verified **game version(s)**, **release version**, a link to the `romfs`-structured ZIP (`atmosphere/contents/<TitleID>/romfs/...`), and distribution consent.
4. Once reviewed, the feed maintainer signs a new `catalog-v4.nxt` and uploads the new index and the changed package to the `feed` release — players immediately see it under **`[ X ] Update all`** for compatible managed installations in NX Translate `0.11.0+`.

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

The official feed uses `catalog-v4.nxt` starting with 0.11.0. Keep `catalog-v3.nxt`, `catalog-v2.nxt`, `catalog.nxt` and their packages available for older clients. LAN servers still use `catalog.nxt`.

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

The Mozilla CA bundle comes from [certifi](https://pypi.org/project/certifi/2026.11.20/). [CA bundle license](assets/LICENSE-certifi).

---

## License and contributions

The source is available under the [NX Translate Community License 1.0](LICENSE). You can use official releases for free for your own use and share download links.

Want to help? Fork the repository, test your change and [submit a pull request](CONTRIBUTING.md). You retain your rights to your work and allow TieruYT to adapt and publish it within the official project.

You may not claim credit for someone else's work. Separate distribution of source code or builds, even for free or under another name, requires written permission from the relevant rights holders, subject to the exceptions in section 4. Third-party translations and libraries have separate terms.

---

## Acknowledgements and Polish translation sources

Thank you to the translators, editors and testers from [Bazarowe Spolszczenia](https://bazarowespolszczenia.pl/) and [their Discord community](https://discord.com/invite/MtkRVHJ6g3) for creating, testing and sharing Polish translations. See the [translation catalog](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md) for individual project credits.
