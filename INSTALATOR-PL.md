# Instalator NX Translate 0.5.1 • prywatna alfa

Studio na Windows przygotowuje paczkę. Switch sprawdza jej pliki i włącza lub wycofuje tłumaczenie. Katalog startowy ma 29 odnośników, w tym 15 wpisów z ID. Żadne spolszczenie nie wchodzi w skład programu. Ta wersja wymaga PC do pobrania i przygotowania ZIP-a.

## Import ZIP-a bez ID gry

Dla archiwum typu `Nazwa moda/romfs/` otwórz **Katalog → Otwórz JSON**, zaznacz właściwy wpis i wybierz **Wybierz ZIP z dysku**. Wymagany jest zaufany katalog z ID gry, wersją wydania i sumą SHA-256 archiwum. Zmiana ZIP-a wymaga ponownego sprawdzenia paczki i aktualizacji wpisu. W katalogu lokalnym można pominąć pole download. Wtedy gracz pobiera oryginał u autora. Dla plików .ucas i .utoc potrzebna jest też wersja 0.5.1 na konsoli. Studio wymaga kompletnej trójki plików z .pak o tej samej nazwie.

## Dla gracza

1. Zrób kopię swoich modów i zapisz poprzedni plik NRO na PC. Skopiuj z wydania `switch/NXTranslate/NXTranslate.nro` w to samo miejsce na SD. Zachowaj swoje raporty i eksporty.
2. W Studio wybierz **ZIP na SD / DBI** i wskaż zaufany ZIP lub plik z końcówką `.submission.zip`. W przypadku podpisanego katalogu skorzystaj z **Pobierz i przygotuj**. Sprawdź ID, wersję gry i opis autora. Zwykły ZIP otwarty bez katalogu nie zawiera potwierdzonych danych o zgodności.
3. Wybierz **Inbox** i pusty folder na PC. W DBI przez MTP skopiuj z niego cały podfolder `switch/NXTranslate/inbox/<ID>` do `1: SD Card/switch/NXTranslate/inbox/`. Utwórz folder inbox, jeśli go brakuje. W folderze ID muszą być obok siebie `nxt.txt` i `romfs`. Nie scalaj folderów ani nie nadpisuj plików. Alternatywnie wskaż w Studio główny katalog karty z literą dysku.
4. Zakończ transfer i zamknij grę docelową. Uruchom hbmenu przez inną grę z przytrzymanym **R**. W bibliotece NX Translate zaznacz tytuł z etykietą **INBOX** i naciśnij **ZR**. Na ekranie wyników skanowania ZR nadal służy do Wi-Fi.
5. Sprawdź podgląd. **B** anuluje. **A** rozpoczyna sprawdzanie plików i instalację. Po pozytywnej weryfikacji program przenosi cały katalog do `atmosphere/contents/<ID>`. Nie wyjmuj karty podczas pracy. Po komunikacie o sukcesie sprawdź oznaczenie **NX / MOD**, wyjdź przez **+** i otwórz grę.
6. Aby wycofać instalację, zamknij grę, wróć do biblioteki i użyj ponownie **ZR → A**. Paczka trafi z powrotem do Inbox. Aby zaktualizować tłumaczenie, przenieś wycofany folder ID z Inbox na PC, zachowaj kopię i przygotuj kolejne wydanie.

### Kiedy przerwać

- Zajęty katalog docelowy blokuje przeniesienie, nawet gdy zawiera tylko cheaty. Puste foldery i plik `romfs_metadata.bin` (pamięć podręczna Atmosphère) nie blokują. Cudzy mod możesz odłożyć w całości: **A** na okładce gry ze statusem **Zajęty folder gry**. Trafi do `switch/NXTranslate/stored/<ID>-<numer>`. Po cofnięciu spolszczenia program zapyta, czy go przywrócić. Zmiany w plikach, dodatkowe pliki i brakujące dane blokują wycofanie. W razie konfliktu zrób kopię na PC i sprawdź zawartość obu katalogów. Nie kasuj katalogu istniejącego moda.
- Jeśli autor podał wersje, konsola wymaga dokładnego dopasowania. Brak wersji w paczce powoduje ostrzeżenie. Suma SHA-256 pomaga wykryć uszkodzenia. Kto może zmienić lokalny manifest, może też podmienić sumy. Weryfikuj źródło.
- Obsługujemy jeden wariant RomFS dla jednej gry. Działają m.in. prefiksy `switch/` i `wersja_konsola/` przed `atmosphere/contents/` oraz układy `<ID>/romfs/` i `<ID>/<nazwa>/romfs/`. Studio pomija m.in. manual_html i warianty emulatora. Jeśli potrzebny jest loader, ExeFS, dodatkowy składnik albo ręczne scalenie, skorzystaj z instrukcji autora.
- Druga opcja **Atmosphère** przygotowuje folder bezpośrednio pod `atmosphere/contents/`. Ten tryb nie obsługuje wycofania w aplikacji. Studio nie widzi zawartości karty za pośrednictwem DBI podczas przygotowywania plików.

## Dla autora

1. Otwórz **Katalog → Dla autorów → Wybierz ZIP moda**. Wybierz oryginalną paczkę. Studio odczyta ID i policzy pliki. Sprawdź też elementy pomijane przez instalator. Zgłoszenie zawiera cały oryginalny ZIP.
2. Wpisz tytuł, wszystkich autorów, publiczny link HTTPS do wydania, sprawdzone wersje gry bez litery v, wersję tłumaczenia, język (np. pl) i publiczny opis zakresu zgody. Zachowaj prywatną korespondencję poza zgłoszeniem.
3. **Zapisz zgłoszenie** tworzy nowy plik `*.submission.zip`. Zawiera `mod.zip` i `metadata.json`. Zachowaj go do późniejszej edycji. Możesz przekazać go opiekunowi katalogu bez serwera.
4. Przy aktualizacji użyj **Otwórz zgłoszenie**, wybierz poprawiony ZIP tej samej gry, zaktualizuj opis i wersję. Zapisz pod nową nazwą. Sam opis też można poprawić. Formularz nie zmienia wcześniej opublikowanych plików.
5. Opcjonalnie po zapisie kliknij **Wyślij do R2…**. Wklej prywatny adres PUT od opiekuna, sprawdź nazwę docelową i potwierdź. Po wysyłce zgłoszenie czeka na sprawdzenie. Nie jest widoczne w katalogu graczy.

## Dla opiekuna katalogu

Na etapie testów wystarczą pliki lokalne. Do zbierania wersji od wielu osób proponujemy prywatny zasobnik Cloudflare R2 i osobne miejsce na zatwierdzone wydania. Nie ma jeszcze skonfigurowanego serwera ani kont autorów.

**Opcjonalne zaproszenie R2.** W środowisku wydawcy zainstaluj boto3 i ustaw prywatnie zmienne środowiskowe `NXT_R2_ACCESS_KEY_ID` i `NXT_R2_SECRET_ACCESS_KEY` dla osobnych danych dostępu ograniczonych do zasobnika zgłoszeń. Nie zapisuj ich w repozytorium. Przykład użycia z katalogu źródłowego projektu podaje nazwę zastępczą i wymaga własnego identyfikatora konta.

```powershell
python desktop/r2_invite.py ID_KONTA prywatne-zgloszenia
```

Skrypt generuje lokalnie [podpisany adres PUT](https://developers.cloudflare.com/r2/api/s3/presigned-urls/) do nowego losowego obiektu na 15 minut. Przekaż go prywatnie tylko danemu autorowi. Adres można wykorzystać wielokrotnie do czasu wygaśnięcia. Nie umieszczaj go w katalogu, zrzutach ekranu ani logach. Pobierz zgłoszenie do osobnego folderu i sprawdź dokładnie tę kopię. Nie publikuj bezpośrednio z miejsca zapisu. [Przykłady boto3 dla R2](https://developers.cloudflare.com/r2/examples/aws/boto3/).

**Weryfikacja i przygotowanie wpisu.** Użyj Pythona 3.13 i zależności z requirements.txt. Zastąp ścieżki i URL rzeczywistymi. Polecenia działają lokalnie. Podanie docelowego URL tworzy dodatkowo entry.json. Pomiń parametr --url podczas samych testów.

```powershell
python desktop/publisher.py review "D:\Paczki\gra.submission.zip" "D:\Paczki\sprawdzone-1" --url "https://mods.example.org/pl/ID/1.0/mod.zip"
python desktop/publisher.py merge "D:\Paczki\catalog.json" desktop/catalog.json "D:\Paczki\sprawdzone-1\entry.json"
```

Przed publikacją potwierdź autorstwo, zakres zgody, wersje, całą zawartość ZIP-a i działanie na sprzęcie. Przejrzyj połączony katalog, zwłaszcza duplikaty i podpisy autorów. Do kolejnego wydania wybierz po jednym aktualnym wpisie dla każdej kombinacji gry, języka i autora. Przechowuj archiwalne wersje osobno. Na serwerze graczy umieszczaj wyłącznie zatwierdzony `mod.zip` pod nowym adresem dla każdej wersji. Podpisz katalog według [instrukcji wydawcy](KATALOG-PL.md). Gracze korzystają z odrębnego klucza publicznego. Dostęp do kodu projektu nie jest potrzebny do składania zgłoszeń.
