# Polski język na Switchu 1 w NX Translate 0.10.0

## Osiem gier z łatkami masagratora

Źródłem plików jest [PLSwitchPatches](https://github.com/masagrator/PLSwitchPatches/tree/1855c42a34cfdbec5d83d86d836cc474aaf3636b). W bibliotece wybierz okładkę i naciśnij **A**, następnie potwierdź przyciskiem **A**. Przy pierwszym pobraniu włącz Wi-Fi. Zamknij grę przed zmianą i uruchom ją ponownie po instalacji. **A → Cofnij IPS** przenosi własną łatkę do lokalnego folderu na SD. Możesz ją później przywrócić offline.

| Gra | Wersja gry | Title ID | Pliki IPS |
|---|---|---|---:|
| Sid Meier’s Civilization VI | 1.2.2 | `010044500C182000` | 1 |
| Divinity: Original Sin 2 – Definitive Edition | 1.0.5 | `010027400CDC6000` | 1 |
| Hotline Miami Collection | 1.0.3 | `0100D0E00E51E000` | 2 |
| Mages of Mystralia | 1.0.1 | `0100549008C9C000` | 1 |
| Serial Cleaner | 1.0.1 | `0100818008004000` | 1 |
| Sniper Elite V2 Remastered | 1.0.5 | `0100BB000A3AA000` | 1 |
| Torchlight II | 1.0.3 | `010090400D366000` | 1 |
| Wolfenstein II: The New Colossus | 1.2 | `01009040091E0000` | 1 |

Wersja wyświetlana w HOME musi pasować do tabeli. Aplikacja nie odczytuje Build ID uruchomionego programu. Atmosphère dopasowuje pliki po nazwach nadanych przez autora. Zestawienie z [TitleDB](https://github.com/blawar/titledb/blob/master/builds.json) potwierdziło co najmniej jeden identyfikator kompilacji dla każdej z ośmiu gier. Drugiego pliku Hotline Miami nie udało się potwierdzić niezależnie. Aplikacja instaluje oba pliki autora razem.

- **Civilization VI** może mieć niepełne teksty bez dodatkowego XML. Aplikacja pobiera wyłącznie IPS.
- **Torchlight II** zachowuje informację o wykrytym dodatku językowym. Jeśli dodatek jest na karcie, aplikacja nie proponuje dodatkowej instalacji IPS.
- Ręczne instalacje są tylko do odczytu. Niepełna para, obca zawartość w folderze NX lub niezgodna suma kontrolna blokują zmianę.
- Test na komputerze obejmował pobranie wszystkich 9 oryginalnych plików przez HTTPS, weryfikację SHA-256, instalację i cofanie na symulowanej karcie SD, ponowne włączenie offline, przerwanie transferu, konflikty i zmianę wersji gry. Testy w samych grach na Switchu pozostają do wykonania.

## Przegląd 60 opisów FLiNSGM

[FLiNSGM](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a) zawiera instrukcje w Markdown. Cztery tytuły z tej listy znalazły się już w tabeli powyżej. Wśród pozostałych 56 opisów 40 odwołuje się do ExeFS, a 16 opisuje pracę z danymi RomFS. To podział według treści instrukcji. Sam opis metody nie potwierdza zgodności z aktualnym wydaniem gry.

Pierwsze dwa prototypy do sprawdzenia na własnych plikach to **FIA European Truck Racing Championship** i **Castle of No Escape 2**. Potrzebne są przykładowe konfiguracje dla konkretnego wydania, sprawdzenie polskich znaków i test przywrócenia poprzednich ustawień. Dla gier z ExeFS potrzebujemy zweryfikowanej łatki dla danej kompilacji oraz potwierdzenia obecności tekstów PL.

| Gra i opis autora | Co sprawdzić |
|---|---|
| [A Boy and his Blob](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/A%20Boy%20and%20his%20Blob) | ExeFS • weryfikacja kompilacji |
| [American Fugitive](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/American%20Fugitive) | RomFS • zasoby Unity |
| [Autonauts](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Autonauts) | ExeFS • weryfikacja kompilacji |
| [Bad Dream Coma](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Bad%20Dream%20Coma) | RomFS • game.win |
| [Bomber Crew](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Bomber%20Crew) | ExeFS • weryfikacja kompilacji |
| [Boulder Dash - 30th Anniversary](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Boulder%20Dash%20-%2030th%20Anniversary) | RomFS • zasoby Unity |
| [Brawl](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Brawl) | RomFS • zasoby Unity i font |
| [Burnout Paradise Remastered](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Burnout%20Paradise%20Remastered) | ExeFS • weryfikacja kompilacji |
| [Castle of No Escape 2](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Castle%20of%20No%20Escape%202) | RomFS • locale.ini i brakujące znaki fontu |
| [City of Brass](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/City%20of%20Brass) | RomFS • archiwum PAK |
| [Civilization VI](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Civilization%20VI) | W 0.10.0 • IPS |
| [Dark Souls Remastered](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Dark%20Souls%20Remastered) | ExeFS • weryfikacja kompilacji |
| [DOOM](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/DOOM) | ExeFS • weryfikacja kompilacji |
| [DOOM Eternal](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/DOOM%20Eternal) | ExeFS • weryfikacja kompilacji |
| [Ethan Meteor Hunter](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Ethan%20Meteor%20Hunter) | ExeFS • niepełny zestaw znaków PL |
| [Everspace](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Everspace) | RomFS • archiwum PAK |
| [FAR Lone Sails](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/FAR%20Lone%20Sails) | ExeFS • weryfikacja kompilacji |
| [Farm Together](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Farm%20Together) | RomFS • zasoby Unity |
| [Farming Simulator 20](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Farming%20Simulator%2020) | ExeFS • rozbieżność nazwy folderu z nagłówkiem instrukcji |
| [FIA European Truck Racing Championship](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/FIA%20European%20Truck%20Racing%20Championship) | RomFS • konfiguracja SETTINGS.CFG |
| [Firefighters The Simulation](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Firefighters%20The%20Simulation) | ExeFS • weryfikacja kompilacji |
| [For The King](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/For%20The%20King) | RomFS • global-metadata.dat |
| [Fractured Minds](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Fractured%20Minds) | ExeFS • weryfikacja kompilacji |
| [Goat Simulator](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Goat%20Simulator) | ExeFS • weryfikacja kompilacji |
| [Happy Game](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Happy%20Game) | ExeFS • weryfikacja kompilacji |
| [Harmony's Odyssey](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Harmony%27s%20Odyssey) | ExeFS • weryfikacja kompilacji |
| [Headsnatchers](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Headsnatchers) | RomFS • archiwum PAK |
| [Hellblade Senua's Sacrifice](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Hellblade%20Senua%27s%20Sacrifice) | RomFS • archiwum PAK |
| [Hellmut The Badass From Hell](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Hellmut%20The%20Badass%20From%20Hell) | ExeFS • weryfikacja kompilacji |
| [Hokko Life](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Hokko%20Life) | ExeFS • weryfikacja kompilacji |
| [Horse Farm](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Horse%20Farm) | ExeFS • weryfikacja kompilacji |
| [Hotline Miami Collection](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Hotline%20Miami%20Collection) | W 0.10.0 • IPS |
| [Human Fall Flat](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Human%20Fall%20Flat) | ExeFS • weryfikacja kompilacji |
| [Layers of Fear Legacy](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Layers%20of%20Fear%20Legacy) | ExeFS • weryfikacja kompilacji |
| [LIMBO](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/LIMBO) | ExeFS • weryfikacja kompilacji |
| [Little Nightmares](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Little%20Nightmares) | RomFS • PAK, sprawdzić oznaczenie PL dla Complete Edition |
| [Lost Orbit Terminal Velocity](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Lost%20Orbit%20Terminal%20Velocity) | ExeFS • weryfikacja kompilacji |
| [Mages of Mystralia](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Mages%20of%20Mystralia) | W 0.10.0 • IPS |
| [Mars or Die](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Mars%20or%20Die) | RomFS • archiwum PAK |
| [McPixel 3](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/McPixel%203) | ExeFS • język może zależeć od istniejącego zapisu gry |
| [Minecraft Dungeons](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Minecraft%20Dungeons) | RomFS • PAK, sprawdzić oznaczenie PL w bazie NX |
| [Mutant Year Zero](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Mutant%20Year%20Zero) | RomFS • archiwum PAK |
| [My Fantastical Ranch](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/My%20Fantastical%20Ranch) | ExeFS • weryfikacja kompilacji |
| [Oddworld New 'n' Tasty](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Oddworld%20New%20%27n%27%20Tasty) | ExeFS • problemy z polskimi znakami w napisach |
| [Oddworld Soulstorm](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Oddworld%20Soulstorm) | ExeFS • weryfikacja kompilacji |
| [Othercide](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Othercide) | ExeFS • weryfikacja kompilacji |
| [Outlast](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Outlast) | ExeFS • weryfikacja kompilacji |
| [Outlast 2](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Outlast%202) | ExeFS • weryfikacja kompilacji |
| [Overcooked 2](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Overcooked%202) | ExeFS • weryfikacja kompilacji |
| [Overcooked! All You Can Eat](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Overcooked%21%20All%20You%20Can%20Eat) | ExeFS • weryfikacja kompilacji |
| [Peaky Blinders Mastermind](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Peaky%20Blinders%20Mastermind) | ExeFS • weryfikacja kompilacji |
| [Railway Empire](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Railway%20Empire) | ExeFS • weryfikacja kompilacji |
| [Replica](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Replica) | ExeFS • weryfikacja kompilacji |
| [SAINTS ROW IV](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/SAINTS%20ROW%20IV) | ExeFS • weryfikacja kompilacji |
| [Saints Row The Third](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Saints%20Row%20The%20Third) | ExeFS • weryfikacja kompilacji |
| [Serial Cleaner](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Serial%20Cleaner) | W 0.10.0 • IPS |
| [Sniper Elite 4](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Sniper%20Elite%204) | ExeFS • według autora brakuje plików PL w grze |
| [The Survivalists](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/The%20Survivalists) | ExeFS • weryfikacja kompilacji |
| [The Wanderer Frankenstein's Creature](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/The%20Wanderer%20Frankenstein%27s%20Creature) | ExeFS • weryfikacja kompilacji |
| [Titan Quest](https://github.com/masagrator/FLiNSGM/tree/b839004d655d88ee6f25fbd147fa7575cc39df2a/Titan%20Quest) | ExeFS • weryfikacja kompilacji |
