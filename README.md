# NX Translate

🇵🇱 **Polski (domyślny)** · 🇬🇧 [English](./README.en.md)

![NX Translate 0.9.1 na Nintendo Switch. Biblioteka z okładkami gier i szczegółami spolszczenia Luigi’s Mansion 2 HD.](./docs/images/nx-translate-switch.jpg)

**NX Translate** to narzędzie dla zmodowanego Nintendo Switch (Atmosphère) oraz towarzyszący edytor **NX Translate Studio** na PC (Windows). Pozwala graczom pobierać, instalować, aktualizować i bezpiecznie cofać spolszczenia bezpośrednio z konsoli po Wi-Fi — bez ręcznego kopiowania folderów, DBI i komputera — a twórcom spolszczeń ułatwia skanowanie plików tekstowych gry, przesyłanie ich po Wi-Fi na PC oraz publikację aktualizacji.

- 📦 **Pobierz na Switcha:** [NXTranslate-0.12.0.nro](https://github.com/TieruYT/NXTranslate/releases/download/v0.12.0/NXTranslate-0.12.0.nro)
- 📚 **Katalog spolszczeń PL (Feed):** [TieruYT/NXTranslate-feed](https://github.com/TieruYT/NXTranslate-feed) · [Lista gier wg autorów](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md)
- 📝 **Zgłoś nowe spolszczenie lub aktualizację (dla autorów):** [Formularz GitHub Issues](https://github.com/TieruYT/NXTranslate-feed/issues/new/choose)

---

## Nowości w 0.12.0

**14 nowych eksperymentalnych profili offline** według [FLiNSGM masagratora](https://github.com/masagrator/FLiNSGM). Obejmują 15 identyfikatorów wydań, w tym dwie wersje Boulder Dash. Program korzysta z danych zainstalowanej gry. Katalog Wi-Fi nadal zawiera 44 paczki.

Przytrzymaj **R** przy uruchamianiu wybranej gry, otwórz NX Translate, zaznacz jej okładkę i naciśnij **A**. Potwierdź próbę przyciskiem **A**. Zamknij aplikację i uruchom grę normalnie z angielskim językiem. Zmianę cofniesz na tej samej okładce przez **A → Cofnij ustawienia**. Przed aktualizacją gry cofnij zmianę i przygotuj ją ponownie po aktualizacji.

**Testy na PC** objęły przykładowe pliki, instalację i cofanie na symulowanej karcie SD. Potrzebne są testy z rzeczywistymi plikami na Switchu. [Gry, obsługiwane formaty i ograniczenia](docs/FLiNSGM.md).

## Nowości w 0.11.0

**Legacy of Kain: Soul Reaver 1&2 Remastered** dołącza do katalogu jako 44. gra. Tłumaczenie PC przygotowała [Grupa Polonizacyjna Nosgothica](https://github.com/Grupa-Polonizacyjna-Nosgothica/sr-remaster-pl) ([wesprzyj autorów](https://ko-fi.com/veritaware)), a port na Switcha przygotował **Tieru**. Paczka zawiera licencję MIT, polskie menu, napisy, czcionki i grafiki. Dubbing pozostaje angielski.

Ustaw język konsoli i napisy w grze na **English**. W bibliotece wybierz okładkę i naciśnij **A → X** po przeczytaniu ostrzeżenia. Numer testowanej wersji gry jest nieznany, więc „Spolszcz wszystkie” pomija tę paczkę. Jeśli masz już ręczną instalację, aplikacja jej nie nadpisze. W zgłoszeniu błędu podaj numer wersji z menu HOME (przycisk **+**).

**Dwa eksperymentalne profile offline** dla Castle of No Escape 2 (`0100F5500FA0E000`) oraz europejskiego FIA European Truck Racing Championship (`01007510040E8000`) wykorzystują [opisy masagratora](https://github.com/masagrator/FLiNSGM). Uruchom daną grę z przytrzymanym **R**, otwórz NX Translate, wybierz jej okładkę i potwierdź przyciskiem **A**. Uruchom grę ponownie bez R. Aby cofnąć zmianę, wybierz **A → Cofnij ustawienia** na okładce.

Program tworzy lokalną kopię ustawień dla LayeredFS. Nieznany format lub zajęty folder blokują zapis. Profile sprawdzono na przykładowych konfiguracjach na PC. Potrzebne są testy rzeczywistych plików i polskich znaków na Switchu.

## Nowości w 0.10.0

**8 kolejnych gier z [łatkami IPS masagratora](https://github.com/masagrator/PLSwitchPatches)**. Wybierz okładkę → **A → Włącz polski**. Pierwsze pobranie wymaga Wi-Fi. Cofanie i ponowne włączenie działają offline. IPS pozostają poza akcją „Spolszcz wszystkie”. [Wersje gier, ograniczenia i przegląd 60 opisów FLiNSGM](docs/FLiNSGM.md).

## Nowości w 0.9.9

**Super Mario Bros. Wonder 1.2.1** znów wyświetla poprawny tytuł w bibliotece. NX Translate odczytuje także skompresowane nazwy gier i sprawdza poprawność tekstu przed wyświetleniem. Poprawkę potwierdziliśmy na Switchu.

[Instalacja i cofanie trzech paczek lokalnych](SPECIAL-PL.md) obejmuje Zeldę ToTK 1.4.3, Fire Emblem Three Houses 1.2.0 i Unicorn Overlord 1.05. Paczki są dostarczane osobno.

## Super Mario Bros. Wonder

**Super Mario Bros. Wonder** może korzystać z polskich tekstów wbudowanych w grę. Obie łatki IPS32 przygotował [masagrator na Graj Po Polsku](https://grajpopolsku.pl/forum/viewtopic.php?t=4656#p46660). Są wbudowane w NRO i działają offline.

1. Zamknij grę. W bibliotece NX Translate wybierz okładkę Wonder i naciśnij **A**.
2. Sprawdź wersję i potwierdź przyciskiem **A** lub anuluj przez **B**. Do gry **1.1.0** program wybierze łatkę **1.1.0**, a do **1.2.0 i 1.2.1** łatkę **1.2.0**. Inne wersje, w tym 1.0.0, są zablokowane.
3. Uruchom grę ponownie. Aby wyłączyć łatkę, zamknij grę i na tej samej okładce wybierz **A → Cofnij IPS → A**. Po zmianie wersji gry najpierw cofnij starą łatkę, jeśli aplikacja o to poprosi.

NX Translate przenosi własny folder między `atmosphere/exefs_patches/NXTranslate-WonderPL` i `switch/NXTranslate/ips/Wonder-<wersja łatki>`. Ręczne instalacje są tylko do odczytu. Zmodyfikowany folder blokuje cofanie. IPS działa osobno od „Spolszcz wszystkie”.

## Pokémon

- **Pokémon Legends: Arceus** (gra 1.1.1, a7), **Scarlet i Violet** (gra 4.0.0, standardowe a0) są dostępne przez Wi-Fi. Podziękowania dla DekodującySzyfr23, Voxara, tomx86 i Antrixa. [Źródła i wersje](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md).
- [Narzędzie PC dla FireRed i LeafGreen](docs/pokemon-delta.md) nakłada łatki XDelta na własne pliki gry.

- W [katalogu 44 gier](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md) są już **Pokémon Sword i Shield** (gra 1.3.2, spolszczenie b2) oraz **Let’s Go, Pikachu! i Eevee!** (gra 1.0.2, spolszczenie c05). Wszystkie cztery spolszczenia są w fazie testów.
- Naciśnij **R**, by odświeżyć katalog. **Wgrano ręcznie** oznacza, że pliki spolszczenia na karcie już pasują. Instalator ich nie nadpisze.

## Oficjalne polskie wydania

- **[Rozpoznawanie oficjalnego PL](OFFICIAL-PL.md)** obejmuje 376 identyfikatorów gier. Dla 341 baza wskazuje wbudowany język polski, 17 ma przypisany dodatek językowy, a 18 wymaga potwierdzenia na Switchu 1.
- W bibliotece naciśnij **Y**, aby zobaczyć gry z wpisem PL. Przy dodatkach aplikacja sprawdza obecność danych w pamięci konsoli lub na karcie SD. Wpisy oficjalne nie trafiają do kolejki instalacji spolszczeń fanowskich.

## Instalacja i zgodność

- **Instalacja próbna** obejmuje też 12 paczek bez ustalonej wersji docelowej. Zamknij grę, wybierz jej okładkę i naciśnij **A**. Po przeczytaniu ostrzeżenia wybierz **X**, aby spróbować, lub **B**, aby anulować. Gra może się zamknąć. Cofnij zmianę z okładki przez **X → ZR → A**.
- **[Baza zgodności](COMPATIBILITY.md)** pokazuje wskazówki autorów i zgłoszenia graczy dla konkretnych wydań. „Spolszcz wszystkie” nadal wymaga dokładnego dopasowania.
- **[Test instalatora 0.9.6](docs/test-0.9.6.md)** objął wszystkie 41 paczek i 8065 plików na symulowanej karcie SD.
- **Limit 50 000 ścieżek** dotyczy tylko skanera plików. Instalacja spolszczenia z katalogu nie wymaga skanu gry.

## Biblioteka

Po uruchomieniu widzisz okładki swoich gier. Pierwsze są tytuły gotowe do instalacji i aktualizacji. Dalej znajdziesz paczki w Inbox, istniejące spolszczenia i gry wymagające sprawdzenia. Szare okładki oznaczają brak wpisu w katalogu. Kolorowa okładka z żółtym opisem może oznaczać inną wersję gry.

- **Y** przełącza między całą biblioteką i grami z katalogu. **ZL / ZR** zmieniają strony.
- **A** dla gotowej gry odświeża katalog i otwiera potwierdzenie. Dla gry z inną lub nieustaloną wersją docelową może też otworzyć ostrzeżenie o próbie. W pozostałych przypadkach otwiera szczegóły. **X** otwiera listę i narzędzia. **B** wraca z listy do okładek.
- Pierwsze uruchomienie działa offline dzięki podpisanej kopii katalogu w NRO. Po odświeżeniu przez **R** program zapamiętuje katalog na SD.

- **R** sprawdza aktualizacje aplikacji przez Wi-Fi. **A** potwierdza pobranie podpisanego wydania, **B** odkłada aktualizację. Zachowana zostaje kopia poprzedniego NRO.
- **R → Y** otwiera katalog z okładkami z konsoli. Krzyżak wybiera grę, **L / R** przełączają strony, **Y** zmienia zakres, **X** zaznacza i **A** pokazuje listę do potwierdzenia. Przy braku okładki program używa lokalnego JPEG lub inicjałów.
- **Wgrano ręcznie** wskazuje spolszczenie rozpoznane po SHA-256 plików z podpisanego katalogu. Takie instalacje są tylko do odczytu.

W 0.9.0–0.11.0 naciśnij **R**, potwierdź aktualizację przyciskiem **A** i ponownie uruchom program w hbmenu. W 0.8.3 i starszych wersjach skopiuj nowy plik NRO ręcznie. [Instrukcja testów, aktualizacji i odzyskiwania](UPDATE-PL.md).

## Funkcje wydania 0.12.0

- **Dashboard biblioteki po naciśnięciu `R`:** automatyczne sprawdzenie zainstalowanych gier (`Title ID` i dokładna wersja gry) względem podpisanego katalogu online — od razu widzisz liczbę dostępnych spolszczeń, już zainstalowanych, dostępnych aktualizacji, zajętych folderów oraz wolne miejsce na karcie SD.
- **Spolszcz wszystkie (`A`) i Aktualizuj wszystkie (`X`):** zbiorcze pobieranie przez HTTPS z paskiem postępu, prędkością, szacowanym czasem i automatycznym wznawianiem przerwanych transferów (`HTTP Range`).
- **Zarządzaj spolszczeniami (`R → ZR`):** lista aktywnych spolszczeń NX i paczek w `Inbox` — jedno kliknięcie cofa tłumaczenie do `Inbox`, przywraca je albo bezpiecznie usuwa kopię z `Inbox`, zwalniając miejsce na SD.
- **Tryb offline z karty SD (`X → ZL`):** zbiorcza instalacja paczek znajdujących się już w `switch/NXTranslate/inbox/`.
- **Bezpieczeństwo i ochrona modów:**
  - Katalog `catalog-v4.nxt` jest weryfikowany podpisem cyfrowym **Ed25519**.
  - Każdy plik paczki jest weryfikowany przez **SHA-256** przed aktywacją.
  - Istniejące mody w `atmosphere/contents/<TitleID>/` **nigdy nie są nadpisywane** (puste foldery bez plików są bezpiecznie rozpoznawane jako wolne).
  - Przy cofaniu i aktualizacji aplikacja automatycznie czyści cache Atmosphère `romfs_metadata.bin` i przy błędzie przywraca poprzednią wersję.
  - Instalator obsługuje wyłącznie bezpieczne pliki danych w `romfs/` (bez wykonywalnego kodu `exefs`).

---

## Jak zainstalować i używać na Nintendo Switch (dla graczy)

### 1. Instalacja jednym plikiem

1. Pobierz [NXTranslate-0.12.0.nro](https://github.com/TieruYT/NXTranslate/releases/download/v0.12.0/NXTranslate-0.12.0.nro).
2. Skopiuj plik do `sdmc:/switch/`. Przy pierwszym użyciu funkcji online aplikacja sama utworzy katalog roboczy `switch/NXTranslate/`.

Przycisk **R** korzysta z adresu katalogu, klucza publicznego Ed25519 i certyfikatów HTTPS wbudowanych w NRO. Po pobraniu katalogu w nagłówku pojawi się **GitHub / NRO**. Poprzednie pliki `online.txt` i `cacert.pem` mogą pozostać na karcie. Tylko przy korzystaniu z [własnego serwera](ONLINE-PL.md) przytrzymaj **B** i naciśnij **R**.

### 2. Uruchomienie i instalacja spolszczeń
1. Upewnij się, że Switch jest połączony z Wi-Fi, a gry, które chcesz spolszczyć, są **zamknięte**.
2. Uruchom **dowolną grę z przytrzymanym przyciskiem `R`** (Title Override, aby hbmenu miało pełną pamięć RAM) i otwórz **NX Translate**.
3. W bibliotece naciśnij **`R`** — aplikacja pobierze podpisany katalog i wyświetli **Dashboard**.
4. Wybierz akcję:
   - **`A` (`Spolszcz wszystkie`)** — pokazuje listę zgodnych gier do instalacji (możesz odznaczać pojedyncze tytuły przyciskiem **`X`**), a kolejne **`A`** pobiera, weryfikuje SHA-256 i instaluje wszystkie zaznaczone spolszczenia.
   - **`X` (`Aktualizuj wszystkie`)** — bezpiecznie aktualizuje spolszczenia zainstalowane wcześniej przez NX Translate, gdy w katalogu pojawi się nowsza wersja.
   - **`Y` (`Przeglądaj katalog`)** — przegląd Twoich gier dopasowanych do katalogu; ponowne **`Y`** przełącza widok na cały katalog wszystkich spolszczeń.
   - **`ZR` (`Zarządzaj spolszczeniami`)** — wycofanie aktywnego spolszczenia do `Inbox` (`A`), ponowna instalacja z `Inbox` (`A`) lub usunięcie paczki z `Inbox` (`X`).
5. Po instalacji wyjdź z aplikacji (**`+`**), ustaw język konsoli zgodny z wymaganiami tłumaczenia (dla większości gier Nintendo: **English UK / US**) i uruchom grę normalnie bez `R`.

### Lista i narzędzia po naciśnięciu X na ekranie okładek

| Przycisk | Funkcja |
| :--- | :--- |
| **`R`** | Otwórz **Dashboard i katalog online (Wi-Fi)** |
| **`ZL`** | **Spolszcz wszystkie z karty SD** (tryb offline z `inbox/`) |
| **`ZR`** | Instalacja lub wycofanie spolszczenia dla wybranej gry |
| **`−`** | Zapisz raport listy gier (`switch/NXTranslate/reports/library-*.txt`) dla Studio |
| **`Y`** | Odśwież listę gier |
| **`L`** | Zmień język interfejsu (**Polski / English**) |
| **`A`** / **`X`** | *(Dla twórców)* Skanuj `RomFS` gry startowej (`A`) lub istniejący mod na SD (`X`) |
| **`+`** | Wyjdź do hbmenu |

---

## Dla autorów spolszczeń — jak zgłosić paczkę lub aktualizację?

Każde spolszczenie w katalogu zachowuje **pełne oznaczenie autora, wersji wydania i bezpośredni link do Twojego źródła** (GameBanana, MediaFire, Google Drive, wątek Discord itp.).

### Jak dodać nowe spolszczenie lub wysłać aktualizację do katalogu online:
1. Sprawdź aktualny stan swojej gry w **[KATALOG.md](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md)** (zobaczysz tam m.in., jaka wersja jest wgrana i czy brakuje potwierdzenia wersji gry `⚠️ brak wersji`).
2. Wejdź na **[Formularz zgłoszeń w repozytorium katalogu](https://github.com/TieruYT/NXTranslate-feed/issues/new/choose)** i wybierz **Zgłoszenie / aktualizacja spolszczenia PL**.
3. Podaj:
   - **Tytuł gry** i 16-znakowy **`Title ID`** (np. `0100FD8022DAA000`),
   - **Dokładną wersję gry** z konsoli (np. `1.3.1` lub `1.0.0, 1.0.1`),
   - **Numer wydania spolszczenia** (np. `v1.2`),
   - **Link do paczki ZIP** o strukturze `atmosphere/contents/<TitleID>/romfs/...` (obecnie automatyczny instalator obsługuje wyłącznie pliki w `romfs/`),
   - **Potwierdzenie zgody** na udostępnienie paczki w katalogu NX Translate.
4. Po zweryfikowaniu paczki opiekun katalogu generuje nowy podpisany `catalog-v4.nxt` oraz plik `<sha256>.nxt` i wrzuca zmienioną paczkę oraz indeks na Release `feed`.
5. Gracze z NX Translate 0.9.6 i zgodną instalacją zarządzaną przez aplikację zobaczą aktualizację pod **`[ X ] Aktualizuj wszystkie`** i zaktualizują jednym kliknięciem.

### Narzędzia dla twórców (skanowanie + NX Translate Studio na PC)
- **Wyciąganie plików tekstowych ze Switcha:** uruchom wybraną grę z przytrzymanym **`R`**, na ekranie okładek otwórz **X** (lista i narzędzia) i wybierz **`A`** (skan `RomFS` gry startowej) lub **`X`** (skan istniejącego moda na SD). Na ekranie wyników **`X`** kopiuje znalezione pliki na kartę SD (`switch/NXTranslate/exports/` lub `mods/`), a **`ZR`** przesyła je bezpośrednio po Wi-Fi do **NX Translate Studio** na PC (parowanie 6-cyfrowym kodem na ekranie, szyfrowane `libsodium crypto_kx` + `SecretBox`).
- **NX Translate Studio (`desktop/studio.py`):** lokalny edytor tekstów (obsługa m.in. `MSBT`/`SARC`/`Yaz0`/`BEA`/`Zstd`, `NLOC`, `DAT`, `TXT`), eksport zmian do JSON, opcjonalne tłumaczenie AI własnym kluczem API (OpenAI / Gemini) oraz przygotowanie paczek offline i katalogu.
- Dodatkowe instrukcje w repozytorium: [START-PL.md](./START-PL.md), [ONLINE-PL.md](./ONLINE-PL.md), [INSTALATOR-PL.md](./INSTALATOR-PL.md), [STUDIO-PL.md](./STUDIO-PL.md), [KATALOG-PL.md](./KATALOG-PL.md).

---

## Dla opiekuna katalogu — publikacja na GitHub Releases

Klucz prywatny Ed25519 (`*.seed`) oraz oryginalne ZIP-y **zawsze pozostają lokalnie poza Git**.

```powershell
# 1. Wygeneruj i podpisz statyczny katalog (catalog.nxt + pliki <sha256>.nxt)
python desktop/feed.py Katalog-PL.json .\feed prywatny.seed

# 2. Wyślij przyrostowo tylko nowe/zmienione paczki + zaktualizuj opis Release i KATALOG.md
python desktop/publish_gh.py .\feed TieruYT/NXTranslate-feed --tag feed --write-catalog-md ..\NXTranslate-feed\KATALOG.md
```

Oficjalny katalog dla 0.11.0 ma nazwę `catalog-v4.nxt`. Pliki `catalog-v3.nxt`, `catalog-v2.nxt` i `catalog.nxt` oraz ich paczki pozostają dostępne dla starszych wersji. Lokalny serwer nadal używa `catalog.nxt`.

Skrypt `desktop/publish_gh.py` pomija już wgrane paczki, wysyła równolegle nowe pliki `.nxt`, na samym końcu podmienia `catalog-v4.nxt` i automatycznie generuje czytelną tabelę gier i autorów w opisie Release'u.

---

## Budowanie ze źródeł i testy

Wymagania: **Python 3.13** (z Tk) oraz **Docker** (kontenery Linux).

```powershell
# Aplikacja na Switcha (build/NXTranslate.nro)
docker run --rm -v "${PWD}:/src" -w /src devkitpro/devkita64 make -j2

# Testy Python / Studio
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe -m unittest discover -s tests -v
.\.venv\Scripts\python.exe desktop/studio.py
```

Zbudowano z wykorzystaniem [libnx](https://github.com/switchbrew/libnx), [devkitPro](https://devkitpro.org/), FreeType, libjpeg-turbo, libcurl, mbedTLS, libsodium, PyNaCl, python-zstandard oraz Tk. Projekt niezależny, niepowiązany z Nintendo.

Certyfikaty Mozilla pochodzą z pakietu [certifi](https://pypi.org/project/certifi/2026.11.20/). [Licencja zestawu CA](assets/LICENSE-certifi).

---

## Licencja i współpraca

Projekt ma publicznie dostępny kod na warunkach [NX Translate Community License 1.0](LICENSE). Możesz bezpłatnie korzystać z oficjalnych wydań na własny użytek i udostępniać linki do pobrania.

Chcesz pomóc? Utwórz fork, przetestuj zmianę i [zgłoś ją przez pull request](CONTRIBUTING.md). Zachowujesz prawa do swojej pracy i udzielasz TieruYT zgody na jej modyfikację oraz publikację w ramach oficjalnego projektu.

Licencja nie zezwala na przypisywanie sobie cudzej pracy. Osobna dystrybucja kodu lub kompilacji, także bezpłatnie i pod zmienioną nazwą, wymaga pisemnej zgody uprawnionych poza wyjątkami opisanymi w punkcie 4. Prawa do spolszczeń i bibliotek zewnętrznych regulują odrębne warunki.

---

## Podziękowania i źródła spolszczeń

Dziękujemy autorom spolszczeń, korektorom i testerom ze społeczności [Bazarowe Spolszczenia](https://bazarowespolszczenia.pl/) oraz [ich serwera Discord](https://discord.com/invite/MtkRVHJ6g3) za przygotowanie, sprawdzanie i udostępnianie tłumaczeń. Autorów poszczególnych projektów znajdziesz w [katalogu spolszczeń](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md).
