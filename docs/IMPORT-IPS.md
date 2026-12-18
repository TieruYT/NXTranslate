# Profile lokalne i własne pliki IPS

Przegląd obejmuje 40 pozycji z [FLiNSGM](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a), które odwołują się do ExeFS i nie mają odpowiednika w [PLSwitchPatches](https://github.com/masagrator/PLSwitchPatches). Linki w tabeli prowadzą do opisów masagratora. Aplikacja nie zawiera gotowych łatek do tych 40 tytułów. Identyfikatory wydań porównano z [TitleDB PL](https://github.com/blawar/titledb/blob/master/PL.en.json).

## Wbudowane łatki IPS dla DOOM 1.4 i Burnout 1.0.0

Od wersji **0.15.0** zweryfikowane na fizycznym Switchu łatki IPS32 dla **DOOM (2017) 1.4** (`0100416004C00000`, polskie napisy i dubbing) oraz **Burnout Paradise Remastered 1.0.0** (`0100DBF01000A000`, polskie napisy i narrator) są wbudowane bezpośrednio w aplikację i działają **100% offline** bez pliku `ExeFS/main` i bez Wi-Fi. Wybierz okładkę gry w bibliotece i naciśnij **A → A**. Cofnięcie wykonasz tą samą kombinacją. W przypadku DOOM-a przy aktywnej blokadzie DNS (DNS-MITM / 90DNS) uruchom grę w trybie samolotowym, aby uniknąć zawieszenia na ekranie „Wczytywanie magazynu tytułu”.

Poniższy mechanizm analizy lokalnego pliku `main` oraz importu własnych łatek IPS pozostaje dostępny dla innych wersji gier.

Na systemie 20.0.0 lub nowszym aplikacja próbuje odczytać identyfikatory kompilacji z nagłówków NSO przez fsp-ldr. Dla obu gier dodatkowo analizuje lokalne segmenty w pamięci na podstawie opisów MasaGratoRa z tabeli. Do instalacji wymaga zgodności sum segmentów, jednego dopasowania oraz powtórnego odczytu Build ID i wyniku analizy. Nie zapisuje pliku wykonywalnego ani nie przesyła go do sieci. Własny IPS z folderu importu ma pierwszeństwo. Testy na PC obejmują syntetyczne układy danych. Dostęp do plików, dopasowanie i język gry wymagają testów sprzętowych.

Raport lokalny `sdmc:/switch/NXTranslate/reports/tests-*.txt` w formacie NX-TEST-2 obejmuje całą bibliotekę. Kolumny Method, BuildID, Analysis i Ready opisują metodę, identyfikator kompilacji, wynik analizy i możliwość podjęcia próby. Brak identyfikatora lub niejednoznaczny wynik blokuje tworzenie automatycznego IPS. Po zmianie wersji gry uruchom NX Translate ponownie.

## Zajęta usługa fsp-ldr

Od 0.14.1 przy braku odczytu systemowego można użyć lokalnego pliku `main` ze swojej wersji gry. Uruchom aplikację ponownie po umieszczeniu pliku na karcie. Ścieżki podano względem głównego katalogu SD.

| Gra | Plik | Oczekiwany początek Build ID |
|---|---|---|
| DOOM 1.4 | `switch/NXTranslate/exefs/0100416004C00000/1.4/main` | [2847991952B3D7AB](https://github.com/masagrator/FPSLocker-Warehouse/blob/v4/SaltySD/plugins/FPSLocker/patches/0100416004C00000/2847991952B3D7AB.yaml) |
| Burnout Paradise Remastered 1.0.0 | `switch/NXTranslate/exefs/0100DBF01000A000/1.0.0/main` | [74570FA2709ED714](https://www.cheatslips.com/game/burnouttm-paradise-remastered) |

Program czyta dane z karty. Sprawdza prefiks i ponawia analizę przed instalacją. Build ID w takim raporcie dotyczy dostarczonego pliku. Zgodność z kompilacją zainstalowaną na konsoli pozostaje do sprawdzenia. Używaj tylko własnych plików i nie wysyłaj ich do katalogu.

## Próby grupowe z katalogu Wi-Fi

W bibliotece wybierz R → Y, zaznacz paczki przyciskiem X, a potem naciśnij A. Zweryfikuj wszystkie strony różnic wersji i potwierdź przez X na końcu. B anuluje wybór przed pobieraniem. Po rozpoczęciu operacji B zatrzymuje dalsze instalacje. Już zainstalowane paczki można cofnąć osobno z okładki przez X → ZR → A. Tryb „Spolszcz wszystkie” nadal pomija niezgodne i nieznane wersje. Łatki IPS nie należą do kolejki RomFS.

## Próba lokalna bez pobierania

Uruchom konkretną grę z przytrzymanym **R**, wybierz NX Translate, zaznacz jej okładkę i potwierdź próbę przyciskiem **A**. Ustaw język angielski. Uruchom grę ponownie bez R. Na okładce możesz później cofnąć zmianę. Zrób to przed aktualizacją gry.

- **Oddworld: New 'n' Tasty** — eksperymentalna metoda na podstawie opisu masagratora. Program szuka pól English i Polish w jednej definicji Language w metadanych IL2CPP, a następnie zamienia ich odwołania w kopii. Obsługuje wybrane układy metadanych 24, 27 i 29. Autor opisu ostrzega o możliwych błędach polskich znaków.
- **Overcooked! 2 w wersji 1.0.19** — na fizycznym Switchu potwierdzono działanie gry po polsku po włączeniu lokalnego profilu w NX Translate 0.13.3. Test obejmował uruchomienie gry. Pozostałe wersje gry mają status eksperymentalny.
- **Test Unity** — w pozostałych 20 grach Unity z tabeli program szuka angielskiego i polskiego w rozpoznawanych tabelach językowych. Dostępność takich danych w poszczególnych grach wymaga sprawdzenia na konsoli. Próba wymaga uruchomienia wybranej gry z **R**.
- **Paczka lokalna** — Saints Row III wymaga IPS i konfiguracji języka. Zobacz poniżej.
- **Brak profilu** — Saints Row IV wymaga własnego IPS i konfiguracji. Sniper Elite 4 według autora wymaga dodatkowych zasobów PL.

## Paczki lokalne z konfiguracją i IPS

Użyj oryginalnego archiwum. Na komputerze uruchom `python desktop/special.py NA-SD "ścieżka-do-archiwum"`. Dla archiwum 7z potrzebny jest 7-Zip. Skopiuj przygotowany folder z identyfikatorem gry do `sdmc:/switch/NXTranslate/special/`. Nie nadpisuj istniejących plików. Zamknij grę, otwórz bibliotekę NX Translate i na okładce gry wybierz **A**. Potwierdź instalację. Ponowne użycie **A** pozwala cofnąć instalację wykonaną z aplikacji. Ręczne instalacje są chronione.

| Gra | Wersja | Archiwum i źródło |
|---|---|---|
| Saints Row: The Third – The Full Package • `0100DE600BEEE000` | 1.6.1 | `SaintsRow3PL-1.6.1.zip` • @masagrator ([FLiNSGM](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Saints%20Row%20The%20Third)) • IPS i profil ES |
| L.A. Noire • `0100830004FB6000` | 1.2 | `LANoirePL-1.2.7z` • [tłumaczenie PC](https://steamcommunity.com/sharedfiles/filedetails/?id=754200081) • [port i uzupełnienia MasaGratoRa](https://drive.google.com/file/d/1ePZFKDqJHDJR1ChPxqlhL3RmoSCVsHnU/view) • RomFS, IPS i profil FR |

Konfiguracja działa osobno dla gry. W L.A. Noire część menu pozostaje po angielsku, a pojedyncze zdania mogą pojawić się po francusku. Podczas zatwierdzania aplikacja weryfikuje około 1 GiB danych. Brak zgodności blokuje przeniesienie plików.

## Jak działa lokalny profil Unity

NX Translate odczytuje obiekty TextAsset z plików Unity w formatach 17–22. Sprawdza pliki `Data/resources.assets` i `Data/sharedassets0.assets` do 128 MiB każdy. Dla Overcooked! 2 pierwszeństwo ma plik `sharedassets0.assets`. Program tworzy nakładkę dla jednego pliku. Zmienia zawartość kolumn według ich nazw w tabelach TSV w UTF-8 lub UTF-16. Gdy brakuje polskiego tekstu w komórce TSV, pozostawia angielski. Obsługuje też wcześniejsze tabele Localization. Próba może zakończyć się bez instalacji lub pozostawić część tekstu po angielsku.

[Profile z własną metodą włączania PL](FLiNSGM.md) zachowują pierwszeństwo. Dodatkowe wyszukiwanie tabel obejmuje For The King, Farm Together, dwa wydania Boulder Dash, BRAWL, American Fugitive i Oddworld: New 'n' Tasty. Dla gier z gotowymi łatkami IPS nadal obowiązują zasady ich profilu.

Po błędzie sprawdź `sdmc:/switch/NXTranslate/reports/errors-*.txt`. Raport może zawierać identyfikatory gier, wersje, nazwy plików i szczegóły odczytu tabel. Aplikacja zapisuje raporty lokalnie. Jeśli zgłaszasz błąd, dołącz wpis dotyczący konkretnej próby.

## Import własnego IPS

Używaj wyłącznie łatki od zaufanego autora do konkretnej wersji gry. IPS zmienia kod wykonywany podczas uruchamiania gry. Nazwa pliku, poprawna struktura i suma kontrolna nie potwierdzają jego pochodzenia ani działania.

1. Zamknij grę. Sprawdź Title ID, wersję widoczną w NX Translate i Build ID gry. Jeśli nie możesz potwierdzić zgodności z dokumentacją autora łatki, pomiń instalację.
2. W katalogu `sdmc:/switch/NXTranslate/ips-import/<TitleID>/<wersja>/` umieść jeden plik `<BuildID>.ips`. Użyj dokładnej wersji z biblioteki i oryginalnej nazwy pliku. Nie zmieniaj nazwy w celu wymuszenia zgodności.
3. Uruchom aplikację. Na okładce wybierz **A**, porównaj nazwę, wersję i SHA-256 z danymi autora. **B** anuluje. **X** potwierdza instalację. Import ma pierwszeństwo przed próbą Unity. Aby wrócić do testu tabeli, cofnij IPS i przenieś własny plik poza folder importu.
4. Uruchom grę normalnie. **A → Cofnij IPS** przenosi kopię NX z `atmosphere/exefs_patches` do `switch/NXTranslate/ips`. Plik użytkownika pozostaje w miejscu importu. Cofnij łatkę przed aktualizacją gry.

Program sprawdza katalog, wersję w ścieżce, zmiany od czasu potwierdzenia, konflikty i wybrany podzbiór formatu IPS/IPS32. Nazwa wymaga 32, 40 lub 64 znaków szesnastkowych oraz rozszerzenia `.ips`. Obsługiwany jest jeden plik do 64 KiB, maksymalnie 256 uporządkowanych rekordów bez RLE. Jeśli udało się odczytać Build ID, aplikacja sprawdza zgodność z nazwą pliku. Autorstwo i zawartość własnej łatki sprawdź samodzielnie. Pliki użytkownika nie są wysyłane do sieci ani instalowane w trybie zbiorczym.

## Wynik przeglądu

Próby wykonano na PC na syntetycznych plikach. Kolumna IPS oznacza wyłącznie możliwość importu własnego pliku. W 21 przypadkach funkcje nakładają się. W grze McPixel 3 wcześniejszy wybór języka może pozostać w zapisie gry. Ethan Meteor Hunter może nie wyświetlać części znaków.

| Gra i opis źródłowy | Title ID | Próba lokalna | Import IPS |
|---|---|---|---|
| [A Boy and His Blob](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/A%20Boy%20and%20his%20Blob) | `01008AF0160C4000` | — | Tak |
| [Autonauts](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Autonauts) | `01000EC013EB0000` | Test Unity | Tak |
| [Bomber Crew](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Bomber%20Crew) | `01007900080B6000` | Test Unity | Tak |
| [Burnout™ Paradise Remastered](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Burnout%20Paradise%20Remastered) | `0100DBF01000A000` | Wbudowany IPS offline • 1.0.0 (przetestowano na Switchu) | Tak |
| [DARK SOULS™ Remastered](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Dark%20Souls%20Remastered) | `01004AB00A260000` | — | Tak |
| [DOOM](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/DOOM) | `0100416004C00000` | Wbudowany IPS offline • 1.4 (przetestowano na Switchu) | Tak |
| [DOOM® Eternal](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/DOOM%20Eternal) | `0100B1A00D8CE000` | — | Tak |
| [Ethan: Meteor Hunter](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Ethan%20Meteor%20Hunter) | `0100CDE00C87C000` | — | Tak |
| [FAR: Lone Sails](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/FAR%20Lone%20Sails) | `010022700E7D6000` | Test Unity | Tak |
| [Farming Simulator 20](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Farming%20Simulator%2020) | `0100EB600E914000` | — | Tak |
| [Firefighters – The Simulation](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Firefighters%20The%20Simulation) | `0100434003C58000` | Test Unity | Tak |
| [Fractured Minds](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Fractured%20Minds) | `01004200099F2000` | — | Tak |
| [Goat Simulator: The GOATY](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Goat%20Simulator) | `010032600C8CE000` | — | Tak |
| [Happy Game](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Happy%20Game) | `010031D013A4E000` | Test Unity | Tak |
| [Harmony's Odyssey](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Harmony%27s%20Odyssey) | `0100ED90143F8000` | Test Unity | Tak |
| [Hellmut: The Badass from Hell](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Hellmut%20The%20Badass%20From%20Hell) | `0100A0300D1A0000` | Test Unity | Tak |
| [Hokko Life](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Hokko%20Life) | `010022A016250000` | Test Unity | Tak |
| [Horse Farm](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Horse%20Farm) | `010040900F032000` | Test Unity | Tak |
| [Human: Fall Flat](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Human%20Fall%20Flat) | `01000CA004DCA000` | Test Unity | Tak |
| [Layers of Fear: Legacy](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Layers%20of%20Fear%20Legacy) | `0100BF5006A7C000` | Test Unity | Tak |
| [LIMBO](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/LIMBO) | `01009C8009026000` | — | Tak |
| [LOST ORBIT: Terminal Velocity](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Lost%20Orbit%20Terminal%20Velocity) | `010054600AC74000` | Test Unity | Tak |
| [McPixel 3](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/McPixel%203) | `01000EB0181B0000` | — | Tak |
| [My Fantastic Ranch](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/My%20Fantastical%20Ranch) | `0100ED9018B9E000` | Test Unity | Tak |
| [Oddworld: New 'n' Tasty](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Oddworld%20New%20%27n%27%20Tasty) | `01005E700ABB8000` | Metadane | — |
| [ODDWORLD: SOULSTORM](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Oddworld%20Soulstorm) | `0100D210177C6000` | Test Unity | Tak |
| [Othercide](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Othercide) | `0100E5900F49A000` | Test Unity | Tak |
| [Outlast: Bundle of Terror](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Outlast) | `01008D4007A1E000` | — | Tak |
| [Outlast 2](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Outlast%202) | `0100DE70085E8000` | — | Tak |
| [Overcooked! 2](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Overcooked%202) | `01006FD0080B2000` | Przetestowano na Switchu • 1.0.19 | Tak |
| [Overcooked! All You Can Eat](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Overcooked%21%20All%20You%20Can%20Eat) | `0100F28011892000` | Test Unity | Tak |
| [Peaky Blinders : Mastermind](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Peaky%20Blinders%20Mastermind) | `010002100CDCC000` | Test Unity | Tak |
| [Railway Empire - Nintendo Switch™ Edition](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Railway%20Empire) | `01002EE00DC02000` | — | Tak |
| [REPLICA](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Replica) | `0100EC3012AAC000` | Test Unity | Tak |
| [Saints Row IV®: Re-Elected™](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/SAINTS%20ROW%20IV) | `01008D100D43E000` | — | — |
| [SAINTS ROW®: THE THIRD™ - THE FULL PACKAGE](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Saints%20Row%20The%20Third) | `0100DE600BEEE000` | Paczka lokalna 1.6.1 | — |
| [Sniper Elite 4](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Sniper%20Elite%204) | `010007B010FCC000` | — | — |
| [The Survivalists](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/The%20Survivalists) | `0100EF200DA60000` | Test Unity | Tak |
| [The Wanderer: Frankenstein's Creature](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/The%20Wanderer%20Frankenstein%27s%20Creature) | `010095F010568000` | Test Unity | Tak |
| [Titan Quest](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Titan%20Quest) | `0100605008268000` | — | Tak |
