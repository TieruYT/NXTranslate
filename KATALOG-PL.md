# Katalog NX Translate 0.5.1

Zacznij od [formularza autora i instalatora](INSTALATOR-PL.md). Poniżej opisano katalog dostępny dla graczy.

## Jak zbierać paczki

Zachowaj oryginalny ZIP, nazwę projektu, autorów i adres strony wydania albo posta na Discordzie. Dopisz wersję **gry**, osobno wersję **spolszczenia**, język, wymagania i informację o zgodzie na dystrybucję. Nie mieszaj tłumaczeń wielu gier w jednym ZIP-ie. Prowadź prywatne archiwum zgód poza publicznym repozytorium i serwerem pobrań.

1. **Odnośnik do źródła** umożliwia przejście na stronę projektu. Używaj publicznej strony wydania lub linku do posta zgodnie z zasadami społeczności. Prywatny kanał nadal wymaga dostępu. Adresy załączników [Discorda](https://docs.discord.com/developers/reference#signed-attachment-cdn-urls) wygasają.
2. **Bezpośrednie pobranie od autora** sprawdzi się, gdy autor pozwala na taki sposób dystrybucji i oferuje stały adres HTTPS do ZIP-a. Nie trzeba kopiować pliku na własny serwer.
3. **Kopia na naszym serwerze** wymaga sprawdzenia uprawnień do udostępnienia całej paczki. Samo podanie autora i źródła nie zastępuje odpowiednich uprawnień. Zgoda tłumacza może nie obejmować praw do oryginalnych tekstów, fontów i grafik. Zobacz art. 2 i 17 [polskiej ustawy o prawie autorskim](https://eli.gov.pl/eli/DU/2025/24/ogl). W razie wątpliwości pozostaw opis bez pobierania i wyjaśnij zakres praw przed publikacją. Preferuj własne poprawki bez zbędnych zasobów gry.

### Wiadomość do autora

> Cześć! Tworzymy NX Translate, darmowy katalog tłumaczeń na Switcha. Chcemy pokazać Twoje spolszczenie [tytuł, wersja], wymienić wszystkich autorów i odesłać graczy do [źródło]. Którą formę udostępniania akceptujesz — link do strony, pobieranie w aplikacji z Twojego serwera czy własną kopię ZIP? Czy zgoda obejmuje przyszłe aktualizacje? Podaj proszę wymagane oznaczenia, wersje gry i ograniczenia dotyczące zawartości. Udostępnimy też kontakt do aktualizacji i usunięcia wpisu.

## Hosting i aktualizacje

Kod programu i zmiany publicznych metadanych można prowadzić na GitHubie. Dla małych wydań użyj [GitHub Releases](https://docs.github.com/en/repositories/releasing-projects-on-github/linking-to-releases) powiązanych z projektem. Większy katalog i dozwolone ZIP-y mogą znajdować się w [Cloudflare R2](https://developers.cloudflare.com/r2/pricing/) pod [własną domeną](https://developers.cloudflare.com/cache/interaction-cloudflare-products/r2/). Oddziel miejsce publiczne od prywatnych materiałów. Dostęp do publicznego pliku ma każdy dysponujący adresem.

- Przykładowy katalog ma adres `https://mods.example.org/v1/catalog.json`, a jego podpis `https://mods.example.org/v1/catalog.json.sig`.
- Każde wydanie ZIP-a powinno mieć stały, unikalny adres, np. `/pl/<ID>/1.2.0/mod.zip`. Publikuj najpierw ZIP, następnie nowy katalog i podpis. Ogranicz pamięć podręczną dla zmienianego katalogu i podpisu. Po wycofaniu zgody usuń wpis, podpisz katalog ponownie i usuń własne kopie publiczne.
- W tej wersji aplikacja nie wykrywa powrotu do starego, poprawnie podpisanego katalogu. Zaufany adres z kluczem publicznym przekazuj niezależnie od serwera plików. Podpis potwierdza zgodność z podanym kluczem. Nie weryfikuje praw do paczki ani jej działania.

## Format pliku

Zacznij od kopii `desktop/catalog.json` lub załączonego `catalog.json`. To lista startowa z odnośnikami do [Bazarowych Spolszczeń](https://bazarowespolszczenia.pl/). Wpisy z samym źródłem wymagają pól `game`, `language`, `author` i `source`. Pole `title_id` pozwala dopasować grę po ID. Wersje porównujemy dokładnie, bez prefiksu v. Nie zgaduj wersji. Brak danych nie potwierdza zgodności.

Poniższy szablon ilustruje wariant z pobieraniem. Zastąp przykładowe dane rzeczywistymi. Wpisz w `permission` krótki publiczny opis licencji lub zakresu uzgodnienia, bez prywatnej korespondencji.

```json
{
  "format": "nxt-catalog-1",
  "entries": [{
    "game": "Przykładowa gra",
    "language": "pl",
    "author": "Autorzy przekładu",
    "source": "https://example.org/project",
    "title_id": "0100ABCDEF123000",
    "versions": ["1.0.0"],
    "release": "1.2.0",
    "permission": "Opis podstawy dystrybucji",
    "download": "https://mods.example.org/pl/0100ABCDEF123000/1.2.0/mod.zip",
    "sha256": "tu wpisz 64 małe znaki szesnastkowe"
  }]
}
```

Studio rozpoznaje m.in. `[switch/]atmosphere/contents/<ID>/romfs/` i `<ID>/<nazwa>/romfs/`. Obsługuje jedną grę i jeden wariant RomFS, do 1 GiB na ZIP i 512 MiB na pojedynczy plik, 1 GiB łącznie po rozpakowaniu i do 4096 plików RomFS. Pomija m.in. manual_html i warianty emulatora. Dla modów wymagających ExeFS, loadera lub łączenia plików pozostaw opis i instrukcję autora.

## Narzędzie dla wydawcy

Poniższe polecenia uruchom w katalogu źródłowym z Pythonem 3.13 i zależnościami z requirements.txt. Skrypt działa lokalnie i nic nie publikuje. Użyj własnych ścieżek do paczek.

```powershell
python desktop/publisher.py inspect "D:\Paczki\gra.zip"
python desktop/publisher.py keygen "$HOME\nxt-private.seed"
python desktop/publisher.py sign "$HOME\nxt-private.seed" "D:\Wydanie\catalog.json"
```

Polecenie inspect wypisze ID, SHA-256, liczbę plików RomFS i pominiętych pozycji. Sprawdź każdy ZIP i opis przed publikacją. Klucz utwórz raz, przechowuj prywatnie i wykonaj bezpieczną kopię. Do każdej publikacji użyj nowego folderu wydania. Podpis powstaje obok JSON-u i nie nadpisuje starszego pliku. Zmiana nawet końców linii po podpisaniu unieważnia podpis.

Publicznie udostępniaj tylko JSON, odpowiadający mu plik .sig, publiczny klucz oraz dopuszczone ZIP-y. W Studio wybierz **Katalog → Katalog online** i wklej adres w postaci `https://mods.example.org/v1/catalog.json#KLUCZ_PUBLICZNY`. Studio zapamięta adres do zamknięcia programu. Plik lokalny wczytany przez **Otwórz JSON** nie przechodzi weryfikacji podpisu, dlatego używaj tylko własnych lub zaufanych plików. Podpisany katalog i pliki ZIP muszą być dostępne bez logowania. Obsługiwane są przekierowania w obrębie hosta oraz z github.com do serwerów plików wydań GitHuba.

W razie wątpliwości sprawdź źródło, ID, wersję gry i stan moda na karcie. Import biblioteki jest migawką. Studio nie ma bieżącego wglądu w urządzenie MTP.
