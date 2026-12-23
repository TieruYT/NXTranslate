# NX Translate 0.9.4 na Switchu

## Pierwsze uruchomienie

Na konsoli z 0.8.3 skopiuj nowy plik NRO do `sdmc:/switch/`. Najwygodniej nadać mu stałą nazwę `NXTranslate.nro`. Aplikacja przy aktualizacji zachowuje nazwę uruchomionego pliku. Starszy plik 0.8.3 może zostać obok na czas testów. W hbmenu wybieraj po numerze wersji. Jeśli masz już 0.9.0–0.9.3, uruchom ją, naciśnij R i potwierdź pobranie przyciskiem A. Po aktualizacji 0.9.4 może nadal mieć nazwę pliku z 0.9.0.

## Kontrola języka na konsoli

Otwórz bibliotekę i naciśnij **Y**. Przy grze z oficjalnym PL sprawdź ustawienia języka w grze. Jeśli widzisz **PL do sprawdzenia**, dane o wydaniu wymagają potwierdzenia na Switchu 1. Przy Diablo III status wykrycia DLC zależy od tego, czy właściwy pakiet znajduje się w pamięci wewnętrznej lub na karcie SD. Status dotyczy obecności danych, a nie aktualnego języka. [Opis oznaczeń](OFFICIAL-PL.md)

## Próba dla innej lub nieustalonej wersji docelowej

1. Zamknij grę. Otwórz hbmenu przez inną grę z przytrzymanym **R**. W NX Translate wybierz okładkę ze statusem **Inna wersja** lub **Nieznana wersja** i naciśnij **A**. Do instalacji nie jest potrzebny skan RomFS.
2. Po pobraniu podpisanego katalogu sprawdź wersję gry i [wskazówki dotyczące paczki](COMPATIBILITY.md). Gra może się zamknąć lub wyświetlać błędne teksty. **B** anuluje. **X** potwierdza jedną próbę. Instalacja zbiorcza nadal pomija niezgodne wersje.
3. Po instalacji wyjdź przyciskiem **+**. Uruchom grę normalnie z językiem wymaganym przez autora. Zmiana dotyczy wyłącznie nakładki na SD.
4. Aby cofnąć, zamknij grę i otwórz NX Translate przez inną grę. Na okładce właściwego tytułu naciśnij **X**, następnie **ZR** i potwierdź **A**. Paczka trafi do Inbox. Aby ponowić próbę z Inbox bez pobierania, naciśnij **X → ZR** na okładce i potwierdź przez **X**. Przez panel **R → ZR** możesz też wybrać paczkę z Inbox i nacisnąć **A**, a potem **X** na ekranie próby.

Próba wymaga zainstalowanej gry z odczytaną wersją, pojedynczej paczki PL i wolnego folderu moda. Brak wersji docelowej w katalogu jest dozwolony. Pobieranie przez Wi-Fi wymaga podpisanego katalogu i wolnego miejsca w Inbox dla tej gry. Pliki z lokalnego Inbox instaluj tylko z zaufanego źródła. W obu trybach aplikacja sprawdza sumy SHA-256 i chroni istniejące mody. Każda próba wymaga osobnego potwierdzenia.

## Okładki na starcie

Pierwsze uruchomienie korzysta z podpisanej kopii katalogu w NRO. Po **R** program zapisuje zmieniony oficjalny katalog w `switch/NXTranslate/official-catalog.nxt`. W razie uszkodzenia wraca do wbudowanej kopii. Serwer użytkownika nie zastępuje oficjalnego katalogu.

**Y** ukrywa lub pokazuje gry bez wpisu (szare okładki). **ZL / ZR** zmieniają strony. **A** dla gier gotowych do instalacji lub aktualizacji pobiera aktualny katalog i pokazuje potwierdzenie jednej gry. **X** otwiera listę z narzędziami, w tym instalacją z SD pod **ZL**. **B** wraca do okładek.

W bibliotece naciśnij **R**. Aplikacja sprawdzi dostępność nowszej wersji przez Wi-Fi, a następnie pobierze katalog spolszczeń. Samo otwarcie programu działa offline. Tryb własnego katalogu **B + R** pomija sprawdzanie aktualizacji programu.

Jeśli jest nowsza wersja, **A** rozpoczyna pobieranie, a **B** odkłada aktualizację. Podczas pobierania możesz anulować przyciskiem **B**. Podczas podmiany nie wyłączaj konsoli i nie wyjmuj karty. Po powodzeniu wróć do hbmenu i uruchom aplikację ponownie.

Jeśli wydanie na GitHubie nie zawiera podpisanego opisu, pojawi się informacja o braku danych o aktualizacji. Katalog działa niezależnie.

## Katalog z okładkami

1. W panelu online wybierz **Y**. Ponowne **Y** przełącza między własnymi grami a całym katalogiem. Przy braku dopasowań od razu widać pełny katalog.
2. Krzyżak wybiera kafelek, **L** i **R** przewijają strony po osiem gier. Panel z prawej pokazuje status, autorów, rozmiar i wersje.
3. **X** zmienia zaznaczenie zgodnych gier. **A** pokazuje listę do potwierdzenia. Jeżeli nic nie zaznaczono, na listę trafia tylko bieżąca zgodna gra. Kolejne **A** rozpoczyna instalację, **B** wraca bez instalowania.

Okładki pochodzą z metadanych konsoli. Gdy brakuje ikony, program szuka opcjonalnego pliku `sdmc:/switch/NXTranslate/covers/<TitleID>.jpg` o wymiarach 128×128, 256×256 lub 512×512 pikseli i rozmiarze do 512 KiB. W pozostałych przypadkach wyświetla inicjały tytułu.

## Wykrywanie spolszczeń

Po pobraniu podpisanego katalogu program sprawdza istniejące mody w `atmosphere/contents/<TitleID>/romfs/`. Porównuje ścieżki, rozmiary i SHA-256 wszystkich plików polskiej paczki. Dodatkowe pliki w folderze pozostają bez zmian. **B** przerywa rozpoznawanie, a kolejna wizyta w panelu online je ponawia. W przypadku dużych paczek skan może potrwać.

- **Wgrano ręcznie** oznacza, że na SD są wszystkie pliki aktualnej paczki PL. To potwierdza zawartość plików. Zgodność z wersją gry trzeba sprawdzić osobno. NX Translate nie przejmuje, nie aktualizuje ani nie usuwa cudzych instalacji.
- **Zajęty folder gry** może oznaczać inny mod, cheaty, inną edycję, zmienione pliki lub przerwany skan. Panel z prawej pokazuje, co leży w folderze, i osobno informuje o niezgodnej wersji gry. Sama aktualizacja lub ponowna instalacja gry nie zwalnia tego folderu. Naciśnij **A**, aby po potwierdzeniu przenieść cały folder do `switch/NXTranslate/stored/`. Program niczego z niego nie usuwa. Przywrócisz go po cofnięciu spolszczenia lub później przez **X → ZR** na okładce.
- **Zainstalowano (NX)** oznacza instalację zarządzaną przez NX Translate. Obsługuje ją menu **ZR**.

## Kopia zapasowa

Przy aktualizacji program zapisuje plik tymczasowy obok uruchomionego NRO, sprawdza sumę SHA-256, tytuł i wersję NACP. Zachowuje dotychczasowy plik z dopiskiem `.<poprzednia wersja>.bak`. Jeżeli drugi krok zmiany nazwy się nie powiedzie, próbuje od razu przywrócić kopię.

Po utracie zasilania pomiędzy zmianami nazw może być potrzebne ręczne odzyskanie. Jeżeli brakuje `NXTranslate.nro`, przywróć mu nazwę z pliku np. `NXTranslate.nro.0.9.0.bak`. Zachowaj istniejące kopie do chwili sprawdzenia działania. Od wersji 0.20.4 program sam usuwa plik `.partial` po przerwanym pobieraniu. W starszych wersjach usuń go ręcznie przed ponowną próbą.

## Publikacja aktualizacji przez opiekuna

1. Nadaj ten sam numer wydaniu w Makefile, interfejsie i stałej `Current` w `source/update.hpp`. Uruchom testy oraz `python tests/nro.py build/NXTranslate.nro`. Przetestuj NRO na konsoli.
2. Przygotuj zweryfikowany plik `NXTranslate-X.Y.Z.nro`. Uruchom lokalnie `python desktop/sign_update.py NXTranslate-X.Y.Z.nro <ścieżka-do-klucza-aplikacji>`. Skrypt używa PyNaCl, sprawdza metadane NRO i zgodność klucza publicznego. Tworzy obok plik `NXTranslate.update`.
3. W repozytorium `TieruYT/NXTranslate` przygotuj wydanie `vX.Y.Z` z oboma plikami. Ustaw jako najnowsze wydanie stabilne dopiero po wgraniu obydwu plików. Gracze ręcznie pobierają wyłącznie NRO.
4. Sprawdź anonimowe pobranie `releases/latest/download/NXTranslate.update` i `releases/download/vX.Y.Z/NXTranslate-X.Y.Z.nro`. Nie zmieniaj zawartości opublikowanego NRO pod tym samym numerem.

Klucz Ed25519 aplikacji jest niezależny od klucza katalogu tłumaczeń. Należy zachować bezpieczną kopię prywatnego klucza poza Git i poza wydaniami. Utrata klucza uniemożliwi podpisanie nowych wydań dla istniejących instalacji.

Opis aktualizacji składa się z 64 bajtów podpisu Ed25519 oraz podpisanej wiadomości ASCII. Kolejne wiersze zakończone LF zawierają `NXTRANSLATE-NRO-1`, numer wersji bez prefiksu v, liczbę bajtów i SHA-256 zapisane małymi literami. Aplikacja akceptuje tylko nowsze wersje, buduje adres pobrania ze stałej ścieżki projektu i nie pobiera kodu z serwera wskazanego przez katalog spolszczeń.
