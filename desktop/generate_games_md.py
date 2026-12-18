"""Generate GRY.md — a single unified index of all games supported by NX Translate."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "desktop"))
import publish_gh

IPS_NAMES = {
    "010015100B514000": ("Super Mario Bros. Wonder", "1.1.0, 1.2.0, 1.2.1", "@masagrator / Graj Po Polsku", "Wbudowany IPS offline"),
    "0100DBF01000A000": ("Burnout Paradise Remastered", "1.0.0", "@masagrator / FLiNSGM", "Wbudowany IPS offline • przetestowano na Switchu"),
    "0100416004C00000": ("DOOM (2017)", "1.4", "@masagrator / FLiNSGM", "Wbudowany IPS offline • napisy + dubbing PL • przetestowano na Switchu"),
    "010044500C182000": ("Sid Meier's Civilization VI", "1.2.2", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "010027400CDC6000": ("Divinity: Original Sin 2 – Definitive Edition", "1.0.5", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "0100D0E00E51E000": ("Hotline Miami Collection", "1.0.3", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline (2 pliki)"),
    "0100549008C9C000": ("Mages of Mystralia", "1.0.1", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "0100818008004000": ("Serial Cleaner", "1.0.1", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "0100BB000A3AA000": ("Sniper Elite V2 Remastered", "1.0.5", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "010090400D366000": ("Torchlight II", "1.0.3", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "01009040091E0000": ("Wolfenstein II: The New Colossus", "1.2", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
}

SPECIAL_NAMES = {
    ("0100DE600BEEE000", "1.6.1"): ("Saints Row: The Third – The Full Package", "@masagrator", "IPS + config.ini (ES)"),
    ("0100830004FB6000", "1.2"): ("L.A. Noire", "@masagrator / PC", "RomFS + IPS + config.ini (FR)"),
    ("0100F2C0115B6000", "1.4.3"): ("The Legend of Zelda: Tears of the Kingdom", "pogo", "ZeldaPL + ExeFS"),
    ("0100F2C0115B6000", "1.4.2"): ("The Legend of Zelda: Tears of the Kingdom", "pogo", "ZeldaPL + ExeFS"),
    ("010055D009F78000", "1.2.0"): ("Fire Emblem: Three Houses", "Niux", "RomFS + IPS"),
    ("010069401ADB8000", "1.05"): ("Unicorn Overlord", "pogo", "RomFS + IPS"),
    ("010006E0230AC000", "2.1.0"): ("Tales of Eternia Remastered", "talesofmaniac", "RomFS + NRO IPS"),
    ("01005E701D168000", "1.0.3"): ("Tales of Graces f Remastered", "talesofmaniac", "RomFS + NRO IPS"),
    ("01007A2027548000", "1.0.3"): ("Trails in the Sky 2nd Chapter", "pogo", "TrailsPL + ExeFS"),
    ("010067300059A000", "1.9.589692"): ("Mario + Rabbids Kingdom Battle", "pogo", "RomFS + DLC (2 ID)"),
    ("0100317013770000", "1.6.2225577"): ("Mario + Rabbids Sparks of Hope", "pogo", "RomFS + DLC (4 ID)"),
    ("010049900F546000", "1.1.1"): ("Super Mario 3D All-Stars", "Gracek", "RomFS (4 ID)"),
    ("0100AC20128AC000", "1.0.3"): ("Chrono Cross: The Radical Dreamers Edition", "talesofmaniac", "RomFS (3 ID) + 2 IPS"),
    ("0100E65002BB8000", "1.6.15.13"): ("Stardew Valley", "DNKSH Team / MartinJHN", "RomFS (.xnb, pt-BR) • przetestowano na Switchu"),
}

LOCAL_VERIFIED = [
    ("Rayman Legends: Definitive Edition", "01005FF002E2A000", "wszystkie z loc8", "Ubisoft (ukryty PL)", "UbiArt `.loc8` offline • przetestowano na Switchu (EN fallback)"),
    ("Overcooked! 2", "01006FD0080B2000", "1.0.19", "@masagrator / FLiNSGM", "Unity EN/PL offline • przetestowano na Switchu"),
    ("Mutant Year Zero: Road to Eden", "0100E6B00DEA4000", "4.0.23280", "@masagrator / FLiNSGM", "Unreal PAK offline • przetestowano na Switchu"),
]

LOCAL_EXPERIMENTAL = [
    ("American Fugitive", "010002B00C534000", "Unity"),
    ("Bad Dream: Coma", "01000CB00D094000", "GameMaker"),
    ("Boulder Dash 30th Anniversary (JP)", "010089D00E236000", "Unity"),
    ("Boulder Dash 30th Anniversary (EU/US)", "0100DB20107BE000", "Unity"),
    ("BRAWL", "0100A42004718000", "Unity"),
    ("Castle of No Escape 2", "0100F5500FA0E000", "INI offline"),
    ("City of Brass", "01009BC00B872000", "Unreal PAK"),
    ("Everspace – Stellar Edition", "0100DCF0093EC000", "Unreal PAK"),
    ("FIA European Truck Racing Championship", "01007510040E8000", "CFG offline"),
    ("Farm Together", "010086B00BB50000", "Unity"),
    ("For The King", "010069400B6BE000", "Unity IL2CPP"),
    ("Headsnatchers", "0100A8200C372000", "Unreal PAK"),
    ("Hellblade: Senua's Sacrifice", "010044500CF8E000", "Unreal PAK"),
    ("Little Nightmares Complete Edition", "01002FC00412C000", "Unreal PAK"),
    ("Mars or Die!", "010048200B606000", "Unreal PAK"),
    ("Minecraft Dungeons", "01006C100EC08000", "Unreal PAK"),
    ("Oddworld: New 'n' Tasty", "01005E700ABB8000", "Unity IL2CPP"),
]

def main():
    catalog = publish_gh.parse_catalog(ROOT / "assets" / "catalog.snapshot")
    catalog.sort(key=lambda e: e["game"].lower())
    total_unique = len({e["title_id"] for e in catalog} | set(IPS_NAMES) | {tid for tid, _ in SPECIAL_NAMES} | {r[1] for r in LOCAL_VERIFIED} | {r[1] for r in LOCAL_EXPERIMENTAL})
    lines = [
        "# Wszystkie obsługiwane gry w NX Translate",
        "",
        f"Jedna zbiorcza lista wszystkich **{total_unique} gier** obsługiwanych obecnie przez **NX Translate** (niezależnie od tego, czy są w katalogu Wi-Fi, wbudowane offline, czy jako lokalne paczki SD).",
        "",
        "| Tryb | Liczba | Jak włączyć |",
        "|---|---:|---|",
        f"| **Katalog Wi-Fi** | {len(catalog)} | W aplikacji: **R → Y → Y** (pobieranie bezpośrednio na Switchu) |",
        f"| **Wbudowane łatki IPS (offline)** | {len(IPS_NAMES)} | Wybierz okładkę gry → **A → A** (bez Wi-Fi) |",
        f"| **Lokalne paczki specjalne (`desktop/special.py`)** | {len(SPECIAL_NAMES)} wydań | Przygotuj oryginalny ZIP autora na PC → **A → A** na okładce |",
        f"| **Odblokowanie offline z plików gry (przetestowane)** | {len(LOCAL_VERIFIED)} | Uruchom tę grę z **R** → **NX Translate** → **A → A** |",
        f"| **Odblokowanie offline (eksperymentalne)** | {len(LOCAL_EXPERIMENTAL)} | Uruchom tę grę z **R** → **NX Translate** → **A → A** |",
        "| **Baza oficjalnego PL na Switch 1** | 376 ID | Zobacz [OFFICIAL-PL.md](OFFICIAL-PL.md) |",
        "",
        "> **Dodatkowo:** 20 eksperymentalnych profili Unity Probe i 36 profili importu własnych łatek `.ips` znajdziesz w [docs/IMPORT-IPS.md](docs/IMPORT-IPS.md).",
        "",
        "## 1. Katalog Wi-Fi (pobieranie bezpośrednio na Switchu)",
        "",
        "| Gra | Title ID | Autorzy | Wydanie | Wersja gry | Rozmiar |",
        "|---|---|---|---|---|---:|",
    ]
    for e in catalog:
        ver = f"`{e['versions']}`" if e["versions"] != "-" else "do sprawdzenia"
        auth = e["author"].replace("MasaGratoR", "@masagrator")
        lines.append(f"| **{e['game']}** | `{e['title_id']}` | {auth} | `{e['release']}` | {ver} | {e['bytes']/1048576:.1f} MiB |")

    lines += [
        "",
        "## 2. Wbudowane łatki IPS (100% offline, bez Wi-Fi)",
        "",
        "| Gra | Title ID | Wersja gry | Źródło | Status |",
        "|---|---|---|---|---|",
    ]
    for tid, (name, ver, auth, note) in sorted(IPS_NAMES.items(), key=lambda kv: kv[1][0].lower()):
        lines.append(f"| **{name}** | `{tid}` | `{ver}` | {auth} | {note} |")

    lines += [
        "",
        "## 3. Lokalne paczki specjalne (`desktop/special.py`)",
        "",
        "| Gra | Title ID | Wersja gry | Autorzy | Format / status |",
        "|---|---|---|---|---|",
    ]
    for (tid, ver), (name, auth, note) in sorted(SPECIAL_NAMES.items(), key=lambda kv: (kv[1][0].lower(), kv[0][1])):
        lines.append(f"| **{name}** | `{tid}` | `{ver}` | {auth} | {note} |")

    lines += [
        "",
        "## 4. Odblokowanie języka polskiego offline z plików gry (przetestowane na Switchu)",
        "",
        "| Gra | Title ID | Wersja gry | Źródło | Metoda |",
        "|---|---|---|---|---|",
    ]
    for name, tid, ver, auth, note in LOCAL_VERIFIED:
        lines.append(f"| **{name}** | `{tid}` | `{ver}` | {auth} | {note} |")

    lines += [
        "",
        "## 5. Odblokowanie offline (eksperymentalne — do testów na konsoli)",
        "",
        "| Gra | Title ID | Metoda |",
        "|---|---|---|",
    ]
    for name, tid, meth in LOCAL_EXPERIMENTAL:
        lines.append(f"| **{name}** | `{tid}` | {meth} |")

    lines += [
        "",
        "---",
        "Zobacz też: [Katalog na NXTranslate-feed](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md) · [Importer ZIP i źródła](https://github.com/TieruYT/NXTranslate-feed/blob/main/IMPORT.md) · [docs/FLiNSGM.md](docs/FLiNSGM.md) · [docs/IMPORT-IPS.md](docs/IMPORT-IPS.md)",
        "",
    ]
    out = ROOT / "GRY.md"
    out.write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {out} ({total_unique} unique games)")

if __name__ == "__main__":
    main()
