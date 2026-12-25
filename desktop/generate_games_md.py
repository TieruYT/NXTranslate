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
    "0100416004C00000": ("DOOM (2017)", "1.4, 1.4.1", "@masagrator / FLiNSGM", "Wbudowany IPS offline • napisy + dubbing PL • przetestowano na Switchu"),
    "010044500C182000": ("Sid Meier's Civilization VI", "1.2.2, 1.2.19", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "0100D0E00E51E000": ("Hotline Miami Collection", "1.0.3, 2.0.3", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline (2 pliki)"),
    "0100549008C9C000": ("Mages of Mystralia", "1.0.1", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "0100818008004000": ("Serial Cleaner", "1.0.1", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "0100BB000A3AA000": ("Sniper Elite V2 Remastered", "1.0.5", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "010090400D366000": ("Torchlight II", "1.0.3", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "01009040091E0000": ("Wolfenstein II: The New Colossus", "1.2", "@masagrator / PLSwitchPatches", "Wbudowany IPS offline"),
    "01000EC013EB0000": ("Autonauts", "1.0.2", "@masagrator", "Wbudowany IPS offline"),
    "01007900080B6000": ("Bomber Crew", "1.2.0", "@masagrator", "Wbudowany IPS offline"),
    "01004AB00A260000": ("Dark Souls: Remastered", "1.0.3", "@masagrator", "Wbudowany IPS offline"),
    "0100B1A00D8CE000": ("DOOM Eternal", "1.15", "@masagrator", "Wbudowany IPS offline"),
    "010038900DFE0000": ("What Remains of Edith Finch", "1.0.0", "@masagrator", "Wbudowany IPS offline"),
    "010072E01CE0E000": ("F1 Manager 2024", "1.11", "@masagrator", "Wbudowany IPS offline"),
    "010022700E7D6000": ("FAR: Lone Sails", "1.3", "@masagrator", "Wbudowany IPS offline"),
    "0100EB600E914000": ("Farming Simulator 20", "1.1.12.0", "@masagrator", "Wbudowany IPS offline"),
    "0100434003C58000": ("Firefighters: The Simulation", "1.1.1", "@masagrator", "Wbudowany IPS offline"),
    "010032600C8CE000": ("Goat Simulator", "1.0.3", "@masagrator", "Wbudowany IPS offline"),
    "010031D013A4E000": ("Happy Game", "1.0.1", "@masagrator", "Wbudowany IPS offline"),
    "0100A0300D1A0000": ("HELLMUT: The Badass from Hell", "1.0.2", "@masagrator", "Wbudowany IPS offline"),
    "0100ED90143F8000": ("Harmony's Odyssey", "1.0.2", "@masagrator", "Wbudowany IPS offline"),
    "010022A016250000": ("Hokko Life", "1.0.5", "@masagrator", "Wbudowany IPS offline"),
    "010040900F032000": ("Horse Farm", "1.0.1", "@masagrator", "Wbudowany IPS offline"),
    "01000CA004DCA000": ("Human Fall Flat", "1.5.7", "@masagrator", "Wbudowany IPS offline"),
    "01009C8009026000": ("LIMBO", "1.0.0", "@masagrator", "Wbudowany IPS offline"),
    "0100BF5006A7C000": ("Layers of Fear: Legacy", "1.0.0", "@masagrator", "Wbudowany IPS offline"),
    "0100ED9018B9E000": ("My Fantastic Ranch", "1.0.0", "@masagrator", "Wbudowany IPS offline"),
    "010029B0118E8000": ("Need for Speed Hot Pursuit Remastered", "1.0.3", "@masagrator", "Wbudowany IPS offline • przetestowano na Switchu"),
    "0100D210177C6000": ("Oddworld: Soulstorm", "1.1.3", "@masagrator", "Wbudowany IPS offline"),
    "0100E5900F49A000": ("Othercide", "1.3.0.5", "@masagrator", "Wbudowany IPS offline"),
    "01008D4007A1E000": ("Outlast", "v65536", "@masagrator", "Wbudowany IPS offline"),
    "0100DE70085E8000": ("Outlast 2", "1.0.0", "@masagrator", "Wbudowany IPS offline"),
    "0100F28011892000": ("Overcooked! All You Can Eat", "1.0.11", "@masagrator", "Wbudowany IPS offline"),
    "010087701B092000": ("Persona 5 Tactica", "1.1.0", "@masagrator", "Wbudowany IPS offline"),
    "010002100CDCC000": ("Peaky Blinders: Mastermind", "1.0, 1.1", "@masagrator", "Wbudowany IPS offline"),
    "0100437004170000": ("Portal Knights", "1.7.2", "@masagrator", "Wbudowany IPS offline"),
    "01002EE00DC02000": ("Railway Empire", "1.14.2", "@masagrator", "Wbudowany IPS offline"),
    "0100B770159B8000": ("Sine", "1.0.1", "@masagrator", "Wbudowany IPS offline"),
    "010069C01AB82000": ("Shin Megami Tensei V: Vengeance", "1.0.3", "@masagrator", "Wbudowany IPS offline"),
    "010075A00BA14000": ("Sniper Elite 3", "1.0.1", "@masagrator", "Wbudowany IPS offline"),
    "01008D100D43E000": ("Saints Row IV", "1.8.0", "@masagrator", "Wbudowany IPS offline"),
    "0100EF200DA60000": ("The Survivalists", "1.0.7", "@masagrator", "Wbudowany IPS offline"),
    "0100605008268000": ("Titan Quest", "1.0.5.2", "@masagrator", "Wbudowany IPS offline"),
    "010015F005C8E000": ("Tricky Towers", "1.0.2", "@masagrator", "Wbudowany IPS offline"),
    "010095F010568000": ("The Wanderer: Frankenstein's Creature", "1.1.1", "@masagrator", "Wbudowany IPS offline"),
    "010099700B01A000": ("Valiant Hearts: The Great War", "1.0.0", "@masagrator", "Wbudowany IPS offline"),
    "01009AD00BFD0000": ("When Ski Lifts Go Wrong", "1.1", "@masagrator", "Wbudowany IPS offline"),
    "01001AE005166000": ("Worms W.M.D", "1.1.3", "@masagrator", "Wbudowany IPS offline"),
    "0100DF100B97C000": ("X-Morph: Defense", "1.0.1", "@masagrator", "Wbudowany IPS offline"),
    "0100C7300EEE4000": ("Zombie Army Trilogy", "1.0.2", "@masagrator", "Wbudowany IPS offline"),
}

SPECIAL_NAMES = {
    ("0100DE600BEEE000", "1.6.1"): ("Saints Row: The Third – The Full Package", "@masagrator", "IPS + config.ini (ES) • Wi-Fi 1-klik"),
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
    ("0100E65002BB8000", "1.6.15.13"): ("Stardew Valley", "DNKSH Team / MartinJHN", "RomFS (.xnb, pt-BR) • Wi-Fi 1-klik • przetestowano na Switchu"),
    ("010007B010FCC000", "1.0.3"): ("Sniper Elite 4", "@masagrator", "RomFS + IPS • Wi-Fi 1-klik"),
    ("01007BB017812000", "1.0.3"): ("Portal", "@masagrator", "RomFS + ExeFS (PortalNXSideLoader) • Wi-Fi 1-klik"),
    ("0100ABD01785C000", "1.0.3"): ("Portal 2", "@masagrator", "RomFS + ExeFS (PortalNXSideLoader) • Wi-Fi 1-klik"),
    ("010060801843A000", "1.6.2.21856"): ("Rubber Bandits", "@masagrator", "ExeFS plugin (90DNS/Incognito) • Wi-Fi 1-klik"),
    ("0100854015868000", "1.0.4"): ("Star Wars: Knights of the Old Republic", "LEM • port: Tieru", "RomFS • Wi-Fi 1-klik • przetestowano na Switchu"),
    ("0100B2C016252000", "1.0.4"): ("Star Wars: Knights of the Old Republic II – The Sith Lords", "KotOR2.pl • port: Tieru", "RomFS • Wi-Fi 1-klik • przetestowano na Switchu"),
    ("0100D680194B2000", "1.1.0"): ("Pikmin 2", "SianokosyNadBugiem", "RomFS • Wi-Fi 1-klik"),
    ("0100DFC01D57A000", "1.0.2"): ("Worms Armageddon: Anniversary Edition", "TheMasterWojak • port: Tieru", "RomFS • Wi-Fi 1-klik"),
    ("0100207007EB2000", "1.2.1"): ("Smoke and Sacrifice", "@masagrator", "ExeFS plugin • Wi-Fi 1-klik"),
}

LOCAL_VERIFIED = [
    ("Rayman Legends: Definitive Edition", "01005FF002E2A000", "wszystkie z loc8", "Ubisoft (ukryty PL) • odblokowanie: Tieru", "UbiArt `.loc8` offline • uzupełnione brakujące teksty • przetestowano na Switchu"),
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

PORTS_VERIFIED = [
    ("Need for Speed: Most Wanted (2005)", "NFSMW-NX", "Xbox 360 / nfsmw-nx", "EA (ukryty PL) • odblokowanie: Tieru", "GlobalMemoryFile.bin (1 B) + ZDIR.BIN + nfsmw.toml • przetestowano na Switchu"),
]

def main():
    catalog = publish_gh.parse_catalog(ROOT / "assets" / "catalog.snapshot")
    catalog.sort(key=lambda e: e["game"].lower())
    total_unique = len({e["title_id"] for e in catalog} | set(IPS_NAMES) | {tid for tid, _ in SPECIAL_NAMES} | {r[1] for r in LOCAL_VERIFIED} | {r[1] for r in LOCAL_EXPERIMENTAL} | {r[1] for r in PORTS_VERIFIED})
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
        f"| **Porty statycznie rekompilowane (`*-nx`)** | {len(PORTS_VERIFIED)} | W aplikacji: **R → ZL → Filtr: Porty *-nx → A → A** |",
        "| **Baza oficjalnego PL na Switch 1** | 381 ID | Zobacz [OFFICIAL-PL.md](OFFICIAL-PL.md) |",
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
        "## 6. Porty statycznie rekompilowane (`*-nx`, offline)",
        "",
        "| Gra | Identyfikator | Wersja | Źródło | Metoda |",
        "|---|---|---|---|---|",
    ]
    for name, tid, ver, auth, note in PORTS_VERIFIED:
        lines.append(f"| **{name}** | `{tid}` | `{ver}` | {auth} | {note} |")

    lines += [
        "",
        "---",
        "Zobacz też: [Katalog na NXTranslate-feed](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md) · [Importer ZIP i źródła](https://github.com/TieruYT/NXTranslate-feed/blob/main/IMPORT.md) · [docs/FLiNSGM.md](docs/FLiNSGM.md) · [docs/IMPORT-IPS.md](docs/IMPORT-IPS.md) · [docs/NFSMW-NX.md](docs/NFSMW-NX.md)",
        "",
    ]
    out = ROOT / "GRY.md"
    out.write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {out} ({total_unique} unique games)")

if __name__ == "__main__":
    main()
