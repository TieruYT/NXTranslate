# Pokémon FireRed i LeafGreen na PC

Narzędzie obsługuje angielskie wydania Nintendo Switch i łatki 0.4 z Poketto. Potrzebujesz własnego pliku gry oraz rozpakowanej łatki. Aplikacja na Switchu nie pobiera tych dwóch gier w opcji „Spolszcz wszystkie”.

| Gra i źródło | Własny plik z RomFS | Łatka z archiwum | Title ID |
| --- | --- | --- | --- |
| [FireRed](https://poketto.pl/pokemon-firered-spolszczenie-0-4/) | `FireRed_e.gba` | `fireeed0.4plswitch.xdelta` | `0100554023408000` |
| [LeafGreen](https://poketto.pl/pokemon-leafgreen-spolszczenie/) | `LeafGreen_e.gba` | `leafgreen0.4plswitch.xdelta` | `010034D02340E000` |

W archiwach obu gier pojawia się ten sam identyfikator. Narzędzie rozpoznaje właściwe angielskie wydanie po rozmiarze i sumie SHA-1 z [mapy plików RomFS](https://decryptu.github.io/pokeldn/frlg_rom_map.html). Sprawdza też SHA-256 łatki. Przy innym wydaniu lub błędnej łatce przerywa pracę.

## Użycie

W katalogu projektu, z Pythonem 3.13, zainstaluj opcjonalną bibliotekę i uruchom polecenie dla swojej gry. Dostosuj ścieżki do plików na PC.

```powershell
python -m pip install pyxdelta==0.3.0
python desktop/pokemon_delta.py FireRed_e.gba fireeed0.4plswitch.xdelta FireRed-PL.zip
python desktop/pokemon_delta.py LeafGreen_e.gba leafgreen0.4plswitch.xdelta LeafGreen-PL.zip
```

Skrypt tworzy nowy ZIP do ręcznej instalacji. Oryginał pozostaje bez zmian. **ZIP zawiera dane gry. Zachowaj go lokalnie i nie przesyłaj do katalogu.** Zamknij grę. Jeśli folder danego tytułu zawiera już mody, zatrzymaj się i sprawdź ich zgodność. W przeciwnym razie wypakuj ZIP do katalogu głównego karty SD. Aby cofnąć instalację, usuń wyłącznie dodany plik z `atmosphere/contents/<Title ID>/romfs/`.

Testy obejmują przykładowe dane, oba foldery wyjściowe, odrzucanie niezgodnych plików i ochronę istniejących ZIP-ów. Działanie łatek na oryginalnych plikach gier pozostaje do sprawdzenia.

Teksty przygotowali Dark Archon i Voxar. Za port odpowiada Antrix, za grafiki tomx86.

## English

Use an English Switch game file and the matching 0.4 Switch patch from the table. Run the Python commands above from the project directory. Keep the output ZIP private because it contains game data. With the game closed, check for conflicting mods before extracting to the SD root. To undo, remove only the added GBA file. Tests use synthetic data.
