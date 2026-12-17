# Zgodność spolszczeń w NX Translate 0.9.3

**Polski** · [English summary](#english)

Wybierz okładkę gry, żeby zobaczyć wersję na konsoli, wymagania katalogu i dostępne uwagi. [Wyniki testu instalatora](docs/test-0.9.3.md) obejmują 32 paczki. Testy rozgrywki opisujemy oddzielnie.

## Jak czytać wyniki

- **Zgodna wg katalogu** oznacza, że identyfikator i wersja gry pasują do podpisanego wpisu. Przy wolnym folderze moda i braku kopii w Inbox gra kwalifikuje się do instalacji zbiorczej.
- **Start gry po polsku na Switchu** oznacza, że gracz uruchomił tę wersję gry z tłumaczeniem. Stabilność w kolejnych etapach pozostaje do sprawdzenia.
- **Zgodność niepotwierdzona** oznacza brak potwierdzenia dla tej kombinacji. Wskazówki z instrukcji mogą pomóc w wyborze języka i wydania.
- **Zgłoszony problem** oznacza ostrzeżenie od graczy. Przed instalacją sprawdź wersję. Zalecamy pominięcie próby, jeśli wcześniej zgłaszano awarię.

| Gra | Wersja gry | Obserwacja | Źródło |
|---|---|---|---|
| Animal Crossing: New Horizons | 3.0.1 | Gra wystartowała po polsku z paczką ACNH 303 dla 3.0.3. Wymaga ręcznej próby. | Test na Switchu z NX Translate 0.9.2 |
| Super Mario Galaxy 2 | 1.3.1 | Gra wystartowała po polsku, widoczne polskie znaki. | Test na Switchu z paczką v1.1 |
| Chained Echoes | 1.1.7 | Zgłoszono czarny ekran. Gracz potwierdził uruchomienie po aktualizacji gry bez podania nowego numeru. | Wątek społeczności z 15.10.2026 |
| Bluey's Quest for the Gold Pen | 1.0.4 | Zgłoszono problem z uruchomieniem. Katalog wskazuje 1.0.2. | Zestawienie wątków społeczności z listopada 2026 |

Wpisy o problemach są ostrzeżeniami historycznymi. Wersja plików użyta przez zgłaszających mogła się różnić. Oznaczenia w [bazie aplikacji](source/compatibility.hpp) są przypisane do Title ID i SHA-256 manifestu bieżącej paczki. Wynik rozgrywki wymaga również dokładnej wersji gry. Po zmianie paczki wpis trzeba ponownie sprawdzić. Aplikacja nie wysyła raportów automatycznie.

## 11 paczek bez dokładnej wersji docelowej

Porównaliśmy sumy SHA-256 plików tłumaczeń z oryginalnymi archiwami. Poniższe uwagi pochodzą z ich instrukcji oraz opisów autorów i graczy. [Lista autorów i źródeł paczek](https://github.com/TieruYT/NXTranslate-feed/blob/main/KATALOG.md)

| Gra | Co udało się ustalić |
|---|---|
| Bye Sweet Carole | Brak numeru gry w materiałach. Oznaczenie v2 dotyczy paczki. |
| Chained Echoes | Autor zaleca aktualizację gry. Tłumaczenie v6 obejmuje podstawkę bez DLC. |
| Dragon Quest XI S | Definitive Edition, język English. 0.84 to wydanie tłumaczenia. |
| Game Center CX Arino’s Challenge 1+2 Replay | Japońskie wydanie bazowe v0. Brak potwierdzonego odpowiednika w numeracji widocznej w menu konsoli. |
| Octopath Traveler II | Instrukcja wskazuje Title ID i język English. Brak numeru gry. |
| Pikmin 3 Deluxe | Nagłówek instrukcji podaje 1.1.3. Ustaw English. |
| Pikmin 4 | Nagłówek instrukcji podaje 1.1.1. Ustaw English. |
| Princess Peach: Showtime! | Nagłówek instrukcji podaje 1.0.0. Ustaw English. |
| Signalis | Brak numeru gry w materiałach. |
| Super Mario Party Jamboree | Autor paczki v1.1 wskazuje grę 1.1.x z aktualizacją i język angielski EU lub US. Wydanie 1.0.0 wymaga innej paczki. |
| Trails in the Sky 1st Chapter | Instrukcja zakłada grę z aktualizacją. 3-Switch-test3 oznacza wersję moda. |

W obu grach Pikmin i w Princess Peach nagłówek nie wyjaśnia jednoznacznie, czy numer dotyczy gry czy spolszczenia. Pozostawiliśmy go jako wskazówkę. Dla całej jedenastki instalacja wymaga [osobnego potwierdzenia](UPDATE-PL.md). Brak odczytu wersji z konsoli blokuje próbę.

## English

The catalog checks the exact game ID and display version. A successful launch in Polish is limited evidence. The two Switch launch reports cover Animal Crossing 3.0.1 with the 3.0.3 pack and Super Mario Galaxy 2 on 1.3.1. Players reported startup problems with Chained Echoes 1.1.7 and Bluey's Quest 1.0.4.

The app displays package-specific notes in Polish and English. A changed manifest invalidates the previous note. Each of the 11 packages without a precise version requires an individual trial. A missing console version blocks the trial. No reports are uploaded automatically.
