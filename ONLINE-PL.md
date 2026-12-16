# Katalog na Switchu w wersji 0.8.3

Do zwykłej instalacji wystarczy plik NRO w folderze `switch/`. Samo **R** otwiera domyślny katalog z GitHuba. Adres, klucz publiczny i certyfikaty program odczytuje z własnego RomFS. Poniższe kroki dotyczą tylko opcjonalnego, własnego serwera.

## Własny serwer domowy

1. Na PC uruchom serwer z przygotowanego folderu. Pozostaw okno otwarte. Konsola i PC muszą się widzieć w sieci domowej. Serwer nasłuchuje na adresie podanym w `lan.txt`, na porcie TCP 46207.
2. Przez DBI skopiuj pliki `NXTranslate.nro` i `online.txt` do `switch/NXTranslate` na karcie SD. Zachowaj dotychczasowe paczki, raporty i eksporty. Jeśli zmieni się adres IP komputera, serwer pozwoli wybrać aktualny adres i przygotuje nowy `online.txt` do skopiowania.
3. Uruchom NX Translate w hbmenu. W bibliotece przytrzymaj **B** i naciśnij **R**. Po weryfikacji podpisu w nagłówku pojawi się **Własny serwer**. Naciśnij **Y**, aby przejrzeć listę.
4. Przejrzyj listę. **X** zmienia zaznaczenie, **A** zatwierdza całą kolejkę, **B** przerywa. Gra z inną lub nieznaną wersją, aktywnym modem, zajętym katalogiem albo paczką w Inbox zostanie pominięta. To samo dotyczy gier bez potwierdzenia instalacji przez NS. Zamknij gry przed instalacją.
5. Pliki częściowe trafiają do `switch/NXTranslate/downloads`. Ponowne wybranie paczki wznawia pobieranie z serwera obsługującego HTTP Range. Klient potrzebuje miejsca na gotowe dane i dodatkową kopię aktualnie pobieranej paczki. Błędne dane wykryte przez SHA-256 powodują odrzucenie pliku. Zatrzymanie po przygotowaniu paczki może pozostawić ją w Inbox. Użyj **ZL** do dokończenia instalacji.
6. Po każdej instalacji sprawdź grę. **ZR** pozwala przenieść tłumaczenie z powrotem do Inbox. Po anulowaniu program pozostawia poprzednie udane instalacje na karcie.
7. Zamknij serwer po testach. Domowy HTTP nie szyfruje transmisji. Używaj go wyłącznie w zaufanej sieci. Nie udostępniaj plików konfiguracji ani nie przekierowuj portu na internet.

## Przygotowanie nowego katalogu

Sprawdź każdą paczkę, dane autorów, zgodność i zakres zgody na dystrybucję. Kod wydawcy korzysta z osobnego katalogu Studio i pasujących ZIP-ów w folderze `Paczki`. Wybierz wyłącznie wpisy przeznaczone do konkretnego wydania. Pomija pozycje ręczne i inne języki niż PL. Paczki bez informacji o wersji są widoczne w katalogu i wykluczone z instalacji grupowej.

Użyj Pythona 3.13 z zależnościami projektu. Zachowaj plik z 32 losowymi bajtami klucza prywatnego Ed25519 poza serwerem i repozytorium. Chroń go również po publikacji.

```text
python desktop/feed.py katalog.json nowy_folder_feed prywatny.seed
```

Skrypt wypisze klucz publiczny w postaci szesnastkowej. Na serwer trafia wyłącznie wygenerowany folder zawierający podpisany `catalog.nxt` oraz pliki danych `<SHA-256 manifestu>.nxt`. Program pobiera dane według ścieżek z podpisanego manifestu uszeregowanych bajtowo według UTF-8. Nie uruchamia skryptów z paczek.

Plik `online.txt` ma dwie linie. Pierwsza zawiera adres bazowy bez końcowego ukośnika, druga zaufany klucz publiczny w postaci 64 małych znaków hex. Dla statycznego hostingu HTTPS dodaj zaufany zestaw certyfikatów CA w `switch/NXTranslate/cacert.pem`. Klient HTTPS dopuszcza do trzech przekierowań na adresy HTTPS. Weryfikacja podpisu nie chroni przed ponownym podaniem starszego, prawidłowo podpisanego katalogu. Publiczny hosting wymaga oddzielnej konfiguracji i testów.

W wariancie domowym umieść obok `desktop/lan_server.py` lub odpowiedniego EXE folder `feed` oraz `lan.txt`. Jego trzy kolejne linie zawierają prywatny IPv4 komputera, 48 losowych znaków hex uzyskanych z `secrets.token_hex(24)` oraz klucz publiczny. Bazowy adres w konfiguracji konsoli ma format `http://<IPv4>:46207/<token>`. Pliki z lokalną konfiguracją przechowuj poza Git.
