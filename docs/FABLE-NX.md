# Fable: The Lost Chapters — `fable-nx` (PL przez Wi-Fi)

Port **fable-nx** (statyczna rekompilacja wersji Xbox 2005) obsługuje polskie pliki tekstowe (`text.biz`) i czcionki (`fonts.biz`) przekonwertowane z polskiej wersji PC (*Fable: Zapomniane Opowieści*).

## Autorzy tłumaczenia
- Oficjalne tłumaczenie PC PL: **Microsoft Corporation / Lionhead Studios**
- Paczka społecznościowa PC PL: **Kuziem** ([poradnik Steam](https://steamcommunity.com/sharedfiles/filedetails/?id=2069452491))
- Port `.big → .biz` na Switcha i testy: **Tieru**

## Jak włączyć w NX Translate
1. Skopiuj port `fable-nx` na kartę SD do `sdmc:/switch/fable/`.
2. Uruchom **NX Translate** → **R** (Panel Wi-Fi) → **Wszystkie obsługiwane gry** → filtr **Porty \*-nx** (przycisk **Y**).
3. Wybierz **Fable: The Lost Chapters** (`FABLE-NX`) i naciśnij **A → A**.
4. Program pobierze paczkę `fable-nx-pl-v1.nxt` (`2,0 MiB`), zweryfikuje sumy SHA-256, utworzy kopie zapasowe `.bak`, wgra `text.biz` i `fonts.biz` do `sdmc:/switch/fable/game/Data/lang/English/` oraz ustawi `language = "english"` w `fable-settings.toml`.
5. Cofnięcie (offline): **A → A** na pozycji `FABLE-NX` przywraca oryginalne pliki z kopii `.bak`.

## Weryfikacja na sprzęcie
- Przetestowano na fizycznej konsoli Nintendo Switch z portem `fable-nx`:
  - ekran tytułowy (`Wciśnij START`, `Fable: Zapomniane Opowieści`),
  - klawiatura profilu (`Nazwa profilu`, `Do tyłu`),
  - ekran ładowania (`Śnieżnej Iglicy`, pełne polskie znaki),
  - napisy w przerywniku początkowym (`Głęboko w lesie Albionu leżało małe miasteczko Dębowa Dolina...`).
- `dialogue.biz` jest identyczny bajt w bajt z wersją PC PL i nie wymaga zmian.
