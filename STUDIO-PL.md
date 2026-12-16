# NX Translate Studio 0.5.2 • katalog i hosting

## Dla gracza

1. Rozpakuj archiwum i uruchom NXTranslateStudio-0.5.2.exe. To prywatna, niepodpisana kompilacja Windows x64. Wybierz **Katalog**. Wersja 0.5.1 na konsoli pozostaje zgodna.
2. Opcjonalnie na Switchu w bibliotece naciśnij **−**. Z DBI skopiuj najnowszy plik `switch/NXTranslate/reports/library-*.txt` na PC. W Studio wybierz **Wczytaj bibliotekę Switcha**. Użyj filtra **Moje gry** lub **Moje bez moda**. Lista odzwierciedla stan z chwili eksportu i pomija gry bez ustalonego ID.
3. **Otwórz źródło** prowadzi do strony lub folderu autora. **Discord** otwiera przekazany wątek, o ile masz dostęp do serwera. **Bazarowe** pokazuje wcześniejsze źródło, jeśli jest dostępne. Osobny przycisk wskazuje wybrane dodatkowe wydanie. Linki pochodzą z przekazanych materiałów i mogą ulec zmianie.
4. Najpierw sprawdź wersję gry i uwagi przy wpisie. Wybierz paczkę Switch / Atmosphère. Użyj **Wybierz ZIP z dysku → Inbox**. Jeżeli nie ma ID gry, najpierw potwierdź wydanie u autora. Przy grze wymagającej ręcznej instalacji postępuj według aktualnej instrukcji portu.
5. Przygotowany katalog ID przenieś przez DBI do `SD Card/switch/NXTranslate/inbox/`. Nie scalaj go z istniejącym folderem. Zamknij grę, uruchom NX Translate przez inną grę z R, zaznacz właściwą pozycję i naciśnij **ZR**. **A** weryfikuje pliki i zatwierdza, **B** anuluje. Po instalacji tę samą kombinację można wykorzystać do wycofania niezmienionej paczki.

Wariant z katalogiem Discord zawiera wyłącznie opisy, odnośniki, ostrzeżenia i znane sumy kontrolne. **Pobierz i przygotuj** włącza się dla pozycji z bezpośrednim adresem do ZIP-a i kompletnymi metadanymi. Same linki do folderów nie spełniają tego warunku. Oznaczenie zgodności wersji dotyczy opisu w katalogu. Nie gwarantuje działania gry. Wybranie ZIP-a z okna głównego pomija dane i ograniczenia wpisu w katalogu.

## Dla opiekuna

**Na czas testów** zachowaj bieżące strony dystrybucji. Autor aktualizuje paczkę we własnym folderze. Po każdej zmianie sprawdź ponownie ID, wersję gry, strukturę ZIP-a, sumę i treść instrukcji. Nie zakładaj, że wszystkie archiwa z tego samego folderu dotyczą Switcha. Jeśli SHA-256 się różni, przygotuj nowy wpis wydania po weryfikacji. Nie usuwaj istniejącej sumy tylko po to, aby ominąć błąd.

**Do automatycznego pobierania** proponuję Cloudflare R2 Standard. Osobno trzymaj zgłoszenia i wydania dla graczy. W prywatnym zasobniku zgłoszeń każdy autor dostaje czasowy adres do jednego nowego pliku. Wydawca sprawdza pobraną kopię i dopiero potem zatwierdza ją do dystrybucji. Adres można wykorzystać więcej niż raz do upływu terminu. Szczegóły opisuje [dokumentacja podpisanych adresów R2](https://developers.cloudflare.com/r2/api/s3/presigned-urls/).

Zasobnik wydań pozostaw prywatny do decyzji o uruchomieniu usługi. Przy publikacji przypisz mu własną domenę HTTPS, np. `mods.example.org`. Wbudowany klient katalogu online wymaga odczytu bez logowania. Nie używaj adresu r2.dev jako stałego hostingu produkcyjnego. Zobacz [publiczne zasobniki i własne domeny](https://developers.cloudflare.com/r2/buckets/public-buckets/).

Cloudflare podaje dla Standard bezpłatny limit 10 GB-miesięcy, 1 mln operacji klasy A i 10 mln klasy B na miesiąc oraz brak opłat za transfer wychodzący. Przy 44 paczkach po 100 MB jedna wersja zajęłaby około 4,4 GB. Przy średniej 250 MB byłoby to 11 GB. To scenariusze przykładowe. Do limitów wlicz także poprzednie wersje i zgłoszenia. Sprawdź [bieżący cennik R2](https://developers.cloudflare.com/r2/pricing/) przed uruchomieniem usługi.

## Przygotowanie publikacji offline

Pracuj z katalogu źródłowego projektu, z Pythonem 3.13 i zależnościami z requirements.txt. Pliki oraz klucz trzymaj poza repozytorium. Katalog roboczy nie jest gotowy do publikacji, dopóki nie zweryfikujesz oznaczeń autorów, dostępności źródeł i zakresu zgód. Nie publikuj bez przeglądu prywatnych linków Discord ani linków MEGA z kluczami.

Wpis dla przygotowywanego ZIP-a musi mieć unikalną sumę SHA-256, ID, obsługiwane wersje gry i opis wydania. Narzędzie odrzuci przypadki oznaczone jako ręczne. Wydawca odpowiada za sprawdzenie uprawnień i całej zawartości archiwum, także plików pomijanych przez instalator. W Studio 0.5.3 obowiązują limity 1 GiB na ZIP i na sumę danych RomFS, 512 MiB na pojedynczy plik i 4096 plików. Większym paczkom pozostaw odnośnik.

Przykładowe polecenia wymagają zastąpienia adresu, ścieżek i opisu zgody. Użyj już posiadanego klucza wydawcy. Jeśli go nie masz, utwórz go jednorazowo poleceniem keygen z KATALOG-PL.md.

```powershell
python desktop/publisher.py stage D:\NX\catalog.json D:\NX\gra.zip D:\NX\wydanie-01 --host https://mods.example.org --permission "Publiczny opis uzgodnionego zakresu udostępniania"
python desktop/publisher.py sign "$HOME\nxt-private.seed" D:\NX\wydanie-01\catalog.json
```

Polecenie stage sprawdza pojedynczą paczkę i tworzy nowy folder z katalogiem oraz oryginalnym ZIP-em w `mods/<język>/<ID>/<SHA-256>/mod.zip`. Nie zmienia katalogu wejściowego. Dla kolejnego tytułu użyj wygenerowanego katalogu jako wejścia oraz nowego folderu wyjściowego. Zachowaj wszystkie wcześniejsze drzewa mods. Po przejrzeniu ostatniego katalogu podpisz go. Na serwer przenosi się najpierw zatwierdzone ZIP-y, a następnie końcowe pliki catalog.json i catalog.json.sig. Zachowaj prywatny klucz tylko u wydawcy.

Studio używa adresu w postaci `https://mods.example.org/catalog.json#KLUCZ_PUBLICZNY`. Klucz publiczny przekaż osobno zaufanym kanałem. Lokalny JSON wczytywany przez **Otwórz JSON** nie jest weryfikowany podpisem. Szczegóły mają format opcjonalnej mapy `details` według adresu źródła. Studio 0.5.1 wczytuje pola podstawowe, ale nie rozumie dodatkowych ostrzeżeń i blokad.
