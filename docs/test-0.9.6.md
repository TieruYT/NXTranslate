# NX Translate 0.9.6 · test katalogu z 17 grudnia 2026

**41 z 41 paczek** przeszło pełny cykl instalacji. Test obejmował 8065 plików o łącznym rozmiarze 4 614 673 236 bajtów. Wykorzystano paczki z katalogu i symulowaną kartę SD w kontenerze Linux. Nie uruchamiano gier.

[Test integracyjny](../tests/catalog_roundtrip.cpp) pobrał podpisany indeks i paczki z serwera lokalnego. Sprawdził wersję, weryfikację plików, instalację z Inbox, cofnięcie po utworzeniu pliku pamięci podręcznej Atmosphère i usunięcie z Inbox. Dla 29 gier użyliśmy pierwszej wersji z katalogu. Dla 12 gier bez potwierdzonej wersji użyliśmy fikcyjnego numeru TEST i sprawdziliśmy, czy automatyczna instalacja jest zablokowana.

## Nowe spolszczenia Pokémon

| Gra | Wersja gry | Wydanie | Pliki |
| --- | --- | --- | ---: |
| Legends: Arceus | 1.1.1 | a7 | 292 |
| Scarlet | 4.0.0 | a0 | 980 |
| Violet | 4.0.0 | a0 | 980 |

Scarlet i Violet mają identyczne dane tłumaczenia i oddzielne manifesty dla odpowiednich identyfikatorów gier. Do testu użyto standardowej wersji tłumaczenia.

## Powtórzenie testu

W pustym katalogu roboczym umieść kopię [official.txt](../assets/official.txt) pod nazwą `online.txt`. W osobnym folderze serwera udostępnij 41 plików paczek i kopię [podpisanego indeksu](../assets/catalog.snapshot) jako `catalog.nxt`. Nazwa `catalog-v3.nxt` dotyczy oficjalnego wydania GitHub. Serwer lokalny nadal używa `catalog.nxt`.

```sh
# REPO wskazuje katalog źródeł, serwer lokalny działa na porcie 8112.
g++ -std=c++20 -Wall -Wextra -Werror -I "$REPO/source" "$REPO/tests/catalog_roundtrip.cpp" -lcurl -lsodium -o test
./test http://127.0.0.1:8112 41
```

SHA-256 indeksu z testu wynosi `f55d8d3aaaa0770dece8da5b99a3662bd6f0e9a5edd9eb596107242a5f7ab6ae`.
