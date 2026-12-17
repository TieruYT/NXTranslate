# NX Translate 0.9.3 · test 32 paczek

**17 grudnia 2026 · 32/32 poprawnych instalacji i wycofań · 2 567 plików · 3 852 897 961 bajtów**

Dwukrotnie sprawdziliśmy instalator na symulowanej karcie SD w izolowanym kontenerze Linux. W obu przebiegach wyniki były identyczne. Dane dotyczą jednego przebiegu. Gry nie były uruchamiane. [Zgłoszenia z konsoli i wymagania autorów](../COMPATIBILITY.md)

## Co sprawdziliśmy

1. Porównaliśmy rozmiary i SHA-256 lokalnych plików z metadanymi [wydania feed](https://github.com/TieruYT/NXTranslate-feed/releases/tag/feed) na GitHubie. Zgadzały się wszystkie 32 pliki paczek i katalog. SHA-256 katalogu wynosi `a58d84985b3f8c971bfb54890205611fabea8a68cb17c49afec85dbbed54dde6`.
2. [Test C++](../tests/catalog_roundtrip.cpp) użył kodu instalatora aplikacji, serwera HTTP na 127.0.0.1 oraz kopii paczek zamontowanej tylko do odczytu. Zweryfikował podpis katalogu i sprawdził blokadę prób przy braku gry lub jej wersji.
3. Dla 21 paczek test podał pierwszą dokładną wersję z katalogu. Dla 11 pozostałych sprawdził, że instalacja automatyczna jest wyłączona, a następnie zasymulował zgodę na próbę z fikcyjną wersją `TEST`. Osobne [testy interfejsu](../tests/queue.cpp) sprawdziły potwierdzenie i anulowanie.
4. Dla każdej paczki klient pobrał dane, rozpakował je do Inbox, sprawdził sumy SHA-256, zainstalował tłumaczenie i zweryfikował aktywne pliki. Po dodaniu testowego `romfs_metadata.bin` cofnął instalację, ponownie sprawdził pliki i usunął kopię z Inbox. Katalogi testowe pozostały puste.

| Gra | Wersja w teście lub tryb | Pliki | MiB | Instalacja i cofnięcie |
|---|---|---:|---:|---|
| Animal Crossing: New Horizons | 3.0.3 | 23 | 7.7 | OK |
| Astral Chain | 1.0.1 | 12 | 168.1 | OK |
| Bluey's Quest for the Gold Pen | 1.0.2 | 2 | 66.9 | OK |
| Bye Sweet Carole | próba | 16 | 540.6 | OK |
| Cabernet | 1.1.26 | 6 | 233.6 | OK |
| Captain Toad: Treasure Tracker | 1.4.0 | 6 | 1.2 | OK |
| Chained Echoes | próba | 59 | 223.1 | OK |
| Dragon Quest XI S | próba | 1 | 51.2 | OK |
| Final Fantasy Resonance [PORT] | 1.0.1 | 3 | 70.6 | OK |
| Game Center CX Arino's Challenge 1+2 Replay | próba | 1644 | 915.1 | OK |
| Inscryption | 1.41.2 | 1 | 366.1 | OK |
| Luigi's Mansion 2 HD | 1.0.0 | 6 | 17.3 | OK |
| Luigi's Mansion 3 | 1.4.0 | 1 | 20.3 | OK |
| Mina the Hollower | 1.0.6 | 2 | 53.7 | OK |
| New Super Mario Bros. U Deluxe | 1.0.0 | 4 | 54.5 | OK |
| Octopath Traveler II | próba | 1 | 15.9 | OK |
| Paper Mario: The Thousand-Year Door | 1.0.1 | 96 | 8.7 | OK |
| Pikmin 3 Deluxe | próba | 4 | 8.0 | OK |
| Pikmin 4 | próba | 1 | 2.4 | OK |
| Princess Peach: Showtime! | próba | 1 | 12.6 | OK |
| Professor Layton and the New World of Steam | 1.0.0 | 3 | 468.3 | OK |
| Signalis | próba | 1 | 77.4 | OK |
| Super Mario 3D World + Bowser's Fury | 1.0.0 | 6 | 22.1 | OK |
| Super Mario Galaxy 2 | 1.3.1 | 240 | 48.1 | OK |
| Super Mario Odyssey | 1.4.1 | 9 | 2.8 | OK |
| Super Mario Party Jamboree | próba | 3 | 7.3 | OK |
| Super Mario RPG | 1.0.0 | 7 | 3.2 | OK |
| The Legend of Zelda: Breath of the Wild | 1.9.0 | 8 | 43.5 | OK |
| The Legend of Zelda: Echoes of Wisdom | 1.1.0 | 159 | 13.3 | OK |
| The Legend of Zelda: Link's Awakening | 1.0.1 | 25 | 6.4 | OK |
| The Legend of Zelda: Skyward Sword HD | 1.0.1 | 36 | 97.4 | OK |
| Trails in the Sky 1st Chapter | próba | 181 | 47.0 | OK |

## Powtórzenie testu

Na Linuksie przygotuj kopię tego samego wydania feed i zainstaluj kompilator C++20 oraz biblioteki programistyczne libsodium i libcurl. W pierwszym terminalu uruchom w katalogu paczek `python3 -m http.server 8112 --bind 127.0.0.1`. W drugim uruchom poniższe polecenia z katalogu repozytorium.

```sh
set -e
tmp=$(mktemp -d)
g++ -std=c++20 -O2 -Wall -Wextra -Werror -I source tests/catalog_roundtrip.cpp -lsodium -lcurl -o "$tmp/test"
cp assets/official.txt "$tmp/online.txt"
cd "$tmp"
./test http://127.0.0.1:8112 32
```

**English** · All 32 packages passed two simulated installation and rollback runs. The client used local copies matching GitHub release digests. The 21 regular and 11 trial installs covered 2,567 files per run. This checks file integrity and installer behavior only. No games were launched during this test.
