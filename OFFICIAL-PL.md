# Oficjalne polskie wersje na Switchu

Wersja testowa 0.9.2 rozróżnia katalog tłumaczeń fanowskich i informacje o oficjalnym języku gry. Lista w `source/official.hpp` przypisuje informacje do konkretnych identyfikatorów wydań. Sprawdzanie odbywa się lokalnie.

| Gra | Title ID | Podstawa oznaczenia |
| --- | --- | --- |
| Diablo III Eternal Collection | `01001B300B9BE000` | [Nintendo udostępnia polski pakiet](https://ec.nintendo.com/NZ/en/aocs/70050000008491). ID dodatku do testu to `01001B300B9BF00E`. |
| Diablo II Resurrected | `0100726014352000` | [Blizzard wymienia język polski](https://news.blizzard.com/en-us/article/23725471/diablo-ii-resurrectedtm-launch-guide). |
| Hades | `0100535012974000` | [Supergiant Games potwierdza polskie teksty](https://www.supergiantgames.com/blog/hades-faq/). |
| Disco Elysium – The Final Cut | `01006C5015E84000` | [ZA/UM opisuje dodanie polskiego i aktualizacje konsolowe](https://discoelysium.com/devblog/2022/02/07/jamais-vu-update-huge-thanks-for-2021). |

## Interpretacja

- **Oficjalne PL** oznacza, że wydawca potwierdził obsługę języka. Zależnie od wydania może być potrzebna aktualizacja gry lub zmiana języka w menu.
- **Wykryto DLC PL** oznacza, że system zwrócił rekord dokładnego dodatku dla danej gry na SD lub w pamięci użytkownika. Nie potwierdza aktywnego języka, kompletności danych ani uprawnień do dodatku.
- **Dostępne DLC PL** oznacza, że istnieje oficjalny dodatek, ale nie odnaleziono go w odczytanych metadanych. **DLC PL • sprawdź** oznacza błąd lub niepełny odczyt listy.
- **PL nieustalone** oznacza brak potwierdzenia w obu bazach. Gra może mieć język polski.

Filtr **Y** obejmuje gry z wpisem o oficjalnym PL lub paczce fanowskiej. Panel **R** nadal pokazuje oddzielne statystyki samych paczek. Rozpoznawanie języka nie pobiera DLC, nie zmienia ustawień gry i nie dodaje jej do kolejki instalacji. W razie pojawienia się paczki fanowskiej dla tego samego ID pierwszeństwo w interfejsie ma status paczki.

## Próba na konsoli

Zaznacz Diablo III w widoku okładek i porównaj wskazanie po prawej z listą zainstalowanych dodatków. Sprawdź ustawienia języka w grze osobno. Na kolejnych kafelkach sprawdź Hades, Diablo II i Disco Elysium. Po naciśnięciu **Y** te tytuły powinny pozostać widoczne.
