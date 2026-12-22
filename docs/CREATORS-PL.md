# NX Translate dla twórców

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
4. Po zweryfikowaniu paczki opiekun katalogu generuje nowy podpisany `catalog-v5.nxt` oraz plik `<sha256>.nxt` i wrzuca zmienioną paczkę oraz indeks na Release `feed`.
5. Gracze z NX Translate 0.18.0 lub nowszym i zgodną instalacją zarządzaną przez aplikację zobaczą aktualizację pod **`[ X ] Aktualizuj wszystkie`** i zaktualizują jednym kliknięciem.

### Narzędzia dla twórców (skanowanie + NX Translate Studio na PC)
- **Wyciąganie plików tekstowych ze Switcha:** uruchom wybraną grę z przytrzymanym **`R`**, na ekranie okładek otwórz **X** (lista i narzędzia) i wybierz **`A`** (skan `RomFS` gry startowej) lub **`X`** (skan istniejącego moda na SD). Na ekranie wyników **`X`** kopiuje znalezione pliki na kartę SD (`switch/NXTranslate/exports/` lub `mods/`), a **`ZR`** przesyła je bezpośrednio po Wi-Fi do **NX Translate Studio** na PC (parowanie 6-cyfrowym kodem na ekranie, szyfrowane `libsodium crypto_kx` + `SecretBox`).
- **NX Translate Studio (`desktop/studio.py`):** lokalny edytor tekstów (obsługa m.in. `MSBT`/`SARC`/`Yaz0`/`BEA`/`Zstd`, `NLOC`, `DAT`, `TXT`), eksport zmian do JSON, opcjonalne tłumaczenie AI własnym kluczem API (OpenAI / Gemini) oraz przygotowanie paczek offline i katalogu.
- Dodatkowe instrukcje w repozytorium: [START-PL.md](../START-PL.md), [ONLINE-PL.md](../ONLINE-PL.md), [INSTALATOR-PL.md](../INSTALATOR-PL.md), [STUDIO-PL.md](../STUDIO-PL.md), [KATALOG-PL.md](../KATALOG-PL.md).

---

## Dla opiekuna katalogu — publikacja na GitHub Releases

Klucz prywatny Ed25519 (`*.seed`) oraz oryginalne ZIP-y **zawsze pozostają lokalnie poza Git**.

```powershell
# 1. Wygeneruj i podpisz statyczny katalog (catalog.nxt + pliki <sha256>.nxt)
python desktop/feed.py Katalog-PL.json .\feed prywatny.seed

# 2. Wyślij przyrostowo tylko nowe/zmienione paczki + zaktualizuj opis Release i KATALOG.md
python desktop/publish_gh.py .\feed TieruYT/NXTranslate-feed --tag feed --write-catalog-md ..\NXTranslate-feed\KATALOG.md
```

Oficjalny katalog od wersji 0.18.0 ma nazwę `catalog-v5.nxt`. Pliki `catalog-v4.nxt`, `catalog-v3.nxt`, `catalog-v2.nxt` i `catalog.nxt` oraz ich paczki pozostają dostępne dla starszych wersji. Lokalny serwer nadal używa `catalog.nxt`.

Skrypt `desktop/publish_gh.py` pomija już wgrane paczki, wysyła równolegle nowe pliki `.nxt`, na samym końcu podmienia `catalog-v5.nxt` i automatycznie generuje czytelną tabelę gier i autorów w opisie Release'u.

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

Certyfikaty Mozilla pochodzą z pakietu [certifi](https://pypi.org/project/certifi/2026.11.20/). [Licencja zestawu CA](../assets/LICENSE-certifi).
