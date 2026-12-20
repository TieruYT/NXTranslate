# Need for Speed: Most Wanted (2005) — `nfsmw-nx` (PL offline)

Port **nfsmw-nx** (statyczna rekompilacja wersji Xbox 360) zawiera w plikach gry (`NFS/ZZDATA4.BIN`) pełne, oficjalne tłumaczenie EA: `LANGUAGES\POLISH.BIN` (`4520 / 4520` etykiet z polskimi znakami).

## Dlaczego sama podmiana `ZDIR.BIN` nie wystarcza?

W `NFS/ZZDATA0.BIN` znajduje się preładowane do RAM archiwum `GLOBAL\GLOBALMEMORYFILE.BIN` (`6 292 096` B), którego wpis `[5]` (`hash = 0x27771a63`) zawiera drugą, identyczną kopię `LANGUAGES\ENGLISH.BIN`. Gra wczytuje angielski tekst prosto z pamięci i nie odwołuje się do `ZDIR.BIN`.

## Jak włączyć w NX Translate

1. Skopiuj port `nfsmw-nx` na kartę SD do `sdmc:/switch/nfsmw-nx/`.
2. Uruchom **NX Translate**.
3. Wejdź do **R → ZL** (*Wszystkie gry / porty*).
4. Wybierz **Need for Speed: Most Wanted (2005)** (`NFSMW-NX`) — możesz użyć filtru **Y → Porty *-nx**.
5. Naciśnij **A → A**, aby włączyć język polski.

## Co zmienia program

- Tworzy kopie zapasowe `.bak` (`ZDIR.BIN.bak`, `nfsmw.toml.bak`).
- W `game_root/NFS/ZDIR.BIN` przekierowuje wpis `LANGUAGES\ENGLISH.BIN` (`0x27771a63`) na `LANGUAGES\POLISH.BIN` (`0xad0b67e8`).
- Zapisuje luźny plik nadpisujący `game_root/Global/GlobalMemoryFile.bin` ze zmienionym **1 bajtem** (`0x27771a63 → 0x27771a64` we wpisie `[5]`), dzięki czemu gra omija angielską kopię w RAM i wczytuje `POLISH.BIN` z `ZZDATA4.BIN`. Oryginalny `ZZDATA0.BIN` pozostaje nietknięty.
- Dopisuje `user_language = 11` (`XC_LANGUAGE_POLISH`) w `nfsmw.toml`.

## Cofanie i uwagi

- Ponowne naciśnięcie **A → A** na pozycji `NFSMW-NX` przywraca oryginalne pliki `.bak` i usuwa wygenerowany `Global/GlobalMemoryFile.bin`.
- Przerywniki filmowe (`game_root/Movies/*_english_ntsc.wmv`) pozostają po angielsku; menu, kariera, HUD i teksty pościgów są po polsku.
- Przetestowano na fizycznej konsoli Nintendo Switch z portem `nfsmw-nx`.
