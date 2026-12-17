# NX Translate na Switchu • Studio 0.5.3 na PC

[Wersja 0.9.1 — aktualizacje, okładki i rozpoznawanie spolszczeń](UPDATE-PL.md)

## Rozwój projektu

Możesz utworzyć fork na GitHubie, testować własne zmiany i przesłać je do projektu przez pull request. Zanim zgłosisz poprawkę, przeczytaj [licencję](LICENSE) i [zasady współpracy](CONTRIBUTING.md). Osobne wydawanie kopii programu podlega ograniczeniom z punktu 4 licencji. Paczki tłumaczeń i zgody autorów przechowujemy poza repozytorium kodu.

## Pobieranie na konsoli w 0.9.1

Skopiuj tylko `NXTranslate-0.9.1.nro` do folderu `switch/`. Uruchom aplikację w hbmenu. W bibliotece naciśnij **R**, aby pobrać podpisany katalog z GitHuba. Na ekranie **GitHub / NRO** wybierz **A** do instalacji, **X** do aktualizacji, **Y** do przeglądania lub **ZR** do zarządzania paczkami. [Opcjonalna konfiguracja własnego serwera](ONLINE-PL.md).

## Instalacja zbiorcza z SD od 0.6.0

Skopiuj przez DBI wybrane foldery ID z manifestami do `switch/NXTranslate/inbox/`. Zachowaj jeden wariant dla gry i nie scalaj folderów. Zamknij gry. Na ekranie okładek naciśnij **X**, a następnie **ZL**. Zaznaczone są polskie paczki ze zgodną, podaną wprost wersją zainstalowanej gry i wolnym folderem w `atmosphere/contents`. Lista pokazuje przyczyny pominięcia pozostałych paczek dla gier z biblioteki.

Strzałki przesuwają wybór, **X** zmienia zaznaczenie, **A** zaczyna instalację, **B** przerywa. Weryfikacja SHA-256 poprzedza przeniesienie każdego kompletnego folderu. Po anulowaniu wcześniejsze instalacje pozostają aktywne. **ZR** w bibliotece otwiera instalację lub cofnięcie pojedynczej paczki. Po cofnięciu paczka wraca do Inbox.

## Paczki lokalne w 0.5.3

Obok pliku EXE umieść katalog `Paczki`. Nazwa pliku ma postać `<ID gry>-<16 pierwszych znaków SHA-256>.zip`. Używaj wielkich liter w ID i małych liter w skrócie. W Studio wybierz **Katalog → Paczki na dysku → Przygotuj z dysku**. Program sprawdza pełną sumę i ID. Przy przepakowaniu ZIP-a zaktualizuj sumę w prywatnym katalogu. Zachowaj oryginał razem z instrukcją i informacją o autorach.

Pliki PKZ, Unity3D i kontener `romfs/init.patch` dla Luigi’s Mansion 3 wymagają aplikacji 0.5.3 na konsoli. Przed instalacją wczytaj świeży raport biblioteki i potwierdź wersję gry z opisem autora. Sprawdzenie struktury na PC nie potwierdza działania w grze.

## Katalog tłumaczeń

[Instrukcja Studio 0.5.2 i hostingu](STUDIO-PL.md) opisuje filtry, ostrzeżenia i przygotowanie publikacji. Poniższe liczby dotyczą podstawowej listy w kodzie źródłowym. Prywatne kompilacje mogą zawierać rozszerzony katalog.

1. Na PC otwórz **Katalog**. Wbudowana lista obejmuje 29 projektów z [Bazarowych Spolszczeń](https://bazarowespolszczenia.pl/). Wyszukaj grę lub autora i kliknij **Otwórz źródło**. Żaden ZIP z tłumaczeniem nie jest częścią aplikacji.
2. Opcjonalnie na Switchu w bibliotece 0.5.1 naciśnij **−**. Skopiuj najnowszy plik `switch/NXTranslate/reports/library-*.txt` przez DBI na PC i wybierz **Wczytaj bibliotekę Switcha**. Lista zostaje na PC. ID, wersje i stan modów pochodzą z chwili eksportu i mogą obejmować zarchiwizowane gry.
3. **Moje gry** pokazuje tylko dopasowania po ID. Na liście startowej 15 z 29 wpisów ma ID gry. Wersję podano dla [Odyssey 1.4.1](https://bazarowespolszczenia.pl/gra/super_mario_odyssey). Nieznaną zgodność sprawdź ręcznie u autora.
4. Dla gier z ID możesz wskazać pobrany ZIP. Przy braku ID użyj **ZIP na SD / DBI** w oknie głównym. Z katalogu nie uruchomisz instalacji, jeśli zaimportowana lista pokazuje istniejący mod, brak gry lub niezgodną wersję.
5. **Katalog online** przyjmuje adres z kluczem publicznym wydawcy. **Pobierz i przygotuj** działa przy wpisach z bezpośrednim adresem do ZIP-a. Studio sprawdza jego SHA-256 i ID przed zapisem. Wbudowana lista zawiera wyłącznie odnośniki. Szczegóły dla wydawcy znajdziesz w [KATALOG-PL.md](KATALOG-PL.md).

## Nintendo Switch Sports 1.5.0 • pierwszy test

1. Zamknij grę. Przytrzymaj R i uruchom **Nintendo Switch Sports** z HOME. Przytrzymaj R również przy wyborze profilu. W hbmenu otwórz NX Translate.
2. Przy Sports sprawdź **Gra startowa — Tak** i wersję v1.5.0. Jeśli widzisz **Nie**, uruchom hbmenu ponownie przez Sports. Samo zaznaczenie innej gry nie zmieni gry startowej.
3. Naciśnij **A**. W bibliotece X szuka istniejącego moda na SD. Przy pierwszym tłumaczeniu brak takiego katalogu jest normalny.
4. Na ekranie wyników naciśnij **Y**, również gdy liczba trafień wynosi zero. Raport TXT znajdziesz przez DBI w `1: SD Card/switch/NXTranslate/reports/`. Zawiera ID, wersję, źródło, liczniki, ścieżki i rozmiary bez treści zasobów. Możesz przekazać sam raport. W bibliotece Y odświeża listę gier.
5. Przy trafieniach możesz dodatkowo nacisnąć ZR i odebrać pliki w Studio albo X i skopiować eksport z `switch/NXTranslate/exports/` przez DBI na PC. Wybierz **Folder z DBI** i wskaż lokalny folder z ID gry. Zachowaj jego nazwę.
6. Studio testowo rozpoznaje MSBT w UTF-16 LE oraz w nazwanych archiwach SARC, także z jedną warstwą Yaz0 lub Zstandard bez słownika. EU i US to sugestie na podstawie ścieżek. AUTO wymaga sprawdzenia języka. Jeśli pliki się otworzą, spróbuj zmienić jeden wpis z menu i zapisz poprawki JSON. Format konkretnego wydania Sports, obsługa polskich znaków i budowanie moda wymagają prób na konsoli.

## Gotowa paczka z Discorda lub strony WWW

1. W Studio wybierz **ZIP na SD / DBI → Inbox**. Wskaż oryginalny ZIP RomFS lub zgłoszenie `*.submission.zip`. Przy braku danych o wersji zweryfikuj zgodność u autora.
2. Przy DBI wybierz na PC pusty folder, a potem skopiuj utworzony katalog ID do `1: SD Card/switch/NXTranslate/inbox/`. Nie scalaj folderów. Przy karcie z literą dysku wybierz od razu jej katalog główny.
3. Zamknij grę docelową. Otwórz hbmenu przez inną grę z R. W bibliotece NX Translate 0.5.1 wybierz grę z oznaczeniem INBOX. **ZR** otwiera podgląd, **A** sprawdza pliki i instaluje, **B** anuluje. Po instalacji **ZR** pozwala wycofać niezmienioną paczkę do Inbox.
4. Informacje dla autorów, ograniczenia i procedurę aktualizacji opisuje [instrukcja instalatora](INSTALATOR-PL.md).

## Skanowanie istniejących modów

Szybki skan Luigiego sprawdza sześć znanych ścieżek, w tym dwie czcionki. Żeby przejrzeć cały katalog moda, w bibliotece przytrzymaj R i naciśnij X. Ekran skanu pokazuje czas, liczbę ścieżek i trafień. Skan może skończyć się przed pierwszym odświeżeniem licznika. B zgłasza anulowanie. Po 15 sekundach bez postępu program sam prosi o anulowanie. Jeżeli system jest w trakcie odczytu, aplikacja czeka na jego zakończenie.

## Pierwszy test z istniejącym modem

1. Jeśli program jest już wgrany, zamknij MTP i DBI. Przy ręcznej instalacji umieść NXTranslate.nro w folderze /switch/NXTranslate/ na karcie SD.
2. Przytrzymaj R podczas uruchamiania gry z HOME, aż pojawi się Homebrew Menu. Otwórz NX Translate. Sprawdź numer 0.5.1 w nagłówku.
3. Na liście wybierz Luigi’s Mansion 2 HD. Naciśnij X, aby przeskanować nakładkę na SD. W typowej polskiej paczce powinny pojawić się cztery pliki. To pary english.data i english.dict oraz ukenglish.data i ukenglish.dict. Nie trzeba wyłączać moda.
4. Na ekranie wyników naciśnij X ponownie, żeby zapisać osobną kopię na SD, albo ZR, żeby przesłać wyniki przez sieć. Obie opcje obejmują wszystkie trafienia, niezależnie od zaznaczonego wiersza. ZL przełącza widok między kandydatami i wszystkimi plikami. B wraca, + zamyka program.

## Wariant USB przez DBI

Po eksporcie przez X wyjdź z aplikacji i ponownie uruchom DBI z MTP. W sekcji 1: SD Card otwórz switch/NXTranslate/mods i skopiuj katalog z ID gry na komputer. W Studio wybierz **Folder z DBI** i wskaż lokalną kopię katalogu z ID. Nie wybieraj katalogu nadrzędnego z wieloma grami.

Program zachowuje wcześniejsze eksporty. Jeśli folder o danej nazwie już istnieje, kolejna kopia dostanie dopisek. Katalog z końcówką .partial oznacza przerwaną operację. Nie używaj go jako źródła.

## Wariant Wi-Fi

1. Połącz PC i konsolę z tą samą zaufaną siecią lokalną. Na PC uruchom NXTranslateStudio-0.5.2.exe. To niepodpisana kompilacja Windows x64.
2. Na Switchu naciśnij ZR na ekranie wyników. Otwiera to możliwość jednorazowego odbioru na porcie TCP 46202. Na rozpoczęcie połączenia masz 120 sekund.
3. W Studio kliknij **Odbierz Wi-Fi**, wpisz adres IP z konsoli, wybierz folder na komputerze i kliknij **Połącz**. Studio pamięta ostatni użyty adres i folder po udanym odbiorze do zamknięcia programu.
4. Porównaj sześć cyfr na obu ekranach. Nie przepisuj ich. Jeśli są identyczne, w ciągu 60 sekund naciśnij **A** na Switchu. Jeśli się różnią lub nie widzisz kodu na PC, naciśnij **B**. Nie udostępniaj zdjęć z kodem.
5. Studio zapisze pliki w folderze z ID gry i spróbuje otworzyć je w edytorze. Gdy nie ma edytora, pliki pozostaną na PC.

Jeśli nadal masz na konsoli 0.2.0 lub 0.2.1, zaznacz w Studio opcję **Starszy Switch** i podaj dotychczasowe 24 znaki. Tryb z porównaniem sześciu cyfr wymaga co najmniej 0.2.2 na obu urządzeniach.

## Skanowanie gry

A w bibliotece skanuje RomFS gry, przez którą uruchomiono hbmenu. Zmiana zaznaczenia w bibliotece nie zmienia gry startowej. Lista może uwzględniać podmienione zasoby. Jeśli program widzi romfs lub ZeldaPL na SD, blokuje eksport z widoku gry. Wróć przez B i użyj X dla moda. Kopie z widoku gry trafiają do switch/NXTranslate/exports/.

Skaner rozpoznaje nazwy i rozszerzenia. Wynik może zawierać np. fonty lub angielskie pliki innego moda. Liczba trafień nie potwierdza języka. Skan kończy się po 50 000 ścieżek. Eksport ma limity 16 MiB na plik, 128 MiB łącznie i 4096 trafień. Przed przekazaniem danych innej osobie sprawdź ich zawartość i prawa do udostępnienia.

## Edycja

- Odyssey i Jamboree można wczytać także z oryginalnego ZIP-u spolszczenia. Pozostałe profile korzystają z lokalnych folderów. Dla gier Pokémon zachowaj nazwę katalogu z ID.
- Wybierz wariant EU, US, EN, SR1 lub SR2, wyszukaj tekst, popraw wiersz i kliknij **Zastosuj** przed zmianą zaznaczenia. Zachowaj wszystkie znaczniki, ich kolejność oraz zmienne.
- **Zapisz poprawki** tworzy plik JSON powiązany z sumami SHA-256 źródeł. Do wczytania potrzebne są te same pliki. EU i US to osobne wpisy.
- Opcjonalne AI wysyła po potwierdzeniu teksty źródłowe i etykiety maksymalnie 25 wybranych wpisów do Gemini albo OpenAI. Użyj własnego klucza i modelu z JSON Schema. Możliwe opłaty. Klucz zostaje w pamięci Studio do zamknięcia. Wybrany wynik zastępuje wcześniejszą poprawkę.
- Tylko Odyssey obsługuje eksperymentalną odbudowę ZIP z archiwami wiadomości. W ZIP-ie nie ma czcionek ani instrukcji HTML. Pozostałe obsługiwane formaty zapisują poprawki do JSON. Dla ZeldaPL dostępne są skanowanie i kopiowanie archiwów, bez odczytu dialogów.

## Diagnostyka

Przy błędzie podaj tytuł gry, numer wersji aplikacji, wciśnięty przycisk i dokładny komunikat. Nie przesyłaj kluczy, kodów sesji ani oryginalnych plików gry. Testy komputerowe nie zastępują próby skanowania i połączenia na fizycznej konsoli.
