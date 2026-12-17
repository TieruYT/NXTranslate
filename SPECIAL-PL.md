# NX Translate 0.9.8 • Paczki lokalne

| Gra | Wersja gry | Autor i wydanie | Pliki |
| --- | --- | --- | --- |
| The Legend of Zelda – Tears of the Kingdom | 1.4.3 | pogo 3.2 | ZeldaPL i loader ExeFS |
| Fire Emblem – Three Houses | 1.2.0 | Niux 0.89 | RomFS i IPS |
| Unicorn Overlord | 1.05 | pogo 1.0.0 | RomFS i IPS |

## Test na Switchu

1. Zamknij grę. Skopiuj sam plik `NXTranslate-0.9.8.nro` do folderu `switch` na karcie. Uruchom aplikację przez hbmenu, najlepiej z innej gry.
2. Sprawdź okładkę. **Wgrano ręcznie** oznacza, że pliki odpowiadają znanej paczce. NX pozostawia je na miejscu. Przy **Sprawdź pliki SD** przerwij test i zachowaj istniejące pliki. **Inna wersja gry** blokuje instalację.
3. Tylko przy **Wymaga paczki SD** zamknij aplikację i wypakuj ZIP dla tej gry na komputerze. Skopiuj jego folder `switch/NXTranslate/special/<Title ID>` w to samo miejsce na SD. Zachowaj strukturę i pliki nx-owner.txt. Nie zastępuj już istniejących folderów paczek.
4. Uruchom NX Translate. Poczekaj na sprawdzenie SHA-256. Przy **Gotowe na SD** naciśnij A na okładce. Najpierw przetestuj B, następnie wejdź ponownie i potwierdź A. Instaluj wyłącznie z zaufanego źródła. Gra będzie uruchamiała dodatkowy kod lub zmieniony kod.
5. Przy **Wgrano z SD (NX)** wyjdź z programu i sprawdź grę. Aby cofnąć, zamknij grę, wróć do jej okładki i potwierdź A. Paczka pozostaje na SD. Ponowne włączenie działa offline.
6. Przy **Dokończ cofanie** użyj A przed kolejnym uruchomieniem gry. Przy konflikcie nie usuwaj ręcznie danych bez kopii zapasowej.

Każda z trzech paczek wymaga osobnego potwierdzenia. Wi-Fi i „Spolszcz wszystkie” ich nie obsługują. Pliki ZIP zawierają tylko dane do przygotowania instalacji. Samo ich skopiowanie nie aktywuje moda.

## Przygotowanie z oryginalnego ZIP

Python 3.11 lub nowszy. Uruchom `python desktop/special.py NA-SD "oryginalna-paczka.zip"`. Narzędzie przyjmuje wyłącznie trzy znane sumy SHA-256 i odmawia zastąpienia istniejącej paczki. Test `tests/special.cpp` przyjmuje jako argument ścieżkę do folderu `NA-SD/switch/NXTranslate/special` z trzema paczkami i pracuje na kopiach tymczasowych w Linuksie.
