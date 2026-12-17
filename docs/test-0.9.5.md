# NX Translate 0.9.5 · test katalogu z 17 grudnia 2026

**38 z 38 paczek** przeszło pełny cykl instalacji. Test obejmował 5813 plików o łącznym rozmiarze 4 212 737 251 bajtów. Wykorzystano paczki z katalogu i symulowaną kartę SD w kontenerze Linux. Nie uruchamiano gier.

[Test integracyjny](../tests/catalog_roundtrip.cpp) pobrał podpisany indeks i paczki z serwera lokalnego. Sprawdził wersję, weryfikację plików, instalację z Inbox, cofnięcie po utworzeniu pliku pamięci podręcznej Atmosphère i usunięcie z Inbox. Dla 26 gier użyliśmy pierwszej wersji z katalogu. Dla 12 gier bez potwierdzonej wersji użyliśmy fikcyjnego numeru TEST i sprawdziliśmy, czy automatyczna instalacja jest zablokowana.

## Cztery spolszczenia Pokémon

| Gra | Wersja gry | Wydanie | Pliki |
| --- | --- | --- | ---: |
| Sword | 1.3.2 | b2 | 1137 |
| Shield | 1.3.2 | b2 | 1137 |
| Let’s Go, Pikachu! | 1.0.2 | c05 | 484 |
| Let’s Go, Eevee! | 1.0.2 | c05 | 484 |

W osobnym teście dla każdej paczki usunęliśmy z symulacji znacznik instalacji NX i dodaliśmy plik config.ini. Aplikacja rozpoznała ręcznie zainstalowane spolszczenie po sprawdzeniu plików. Po wyjęciu jednej czcionki przestała potwierdzać zgodność. Folder gry pozostał chroniony.

## Powtórzenie testu

W pustym katalogu roboczym umieść kopię [official.txt](../assets/official.txt) pod nazwą `online.txt`. W osobnym folderze serwera udostępnij 38 plików paczek i kopię [podpisanego indeksu](../assets/catalog.snapshot) jako `catalog.nxt`. Nazwa `catalog-v2.nxt` dotyczy oficjalnego wydania GitHub. Serwer lokalny nadal używa `catalog.nxt`.

```sh
# REPO wskazuje katalog źródeł, serwer lokalny działa na porcie 8112.
g++ -std=c++20 -Wall -Wextra -Werror -I "$REPO/source" "$REPO/tests/catalog_roundtrip.cpp" -lcurl -lsodium -o test
./test http://127.0.0.1:8112 38
```

SHA-256 indeksu z testu wynosi `9c98839631a660ea10eb8208ddbfa4448f071a070298212b324f78961c824dee`.
