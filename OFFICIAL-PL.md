# Rozpoznawanie języka polskiego na Switchu 1

Wersja 0.18.3+ wyszukuje lokalnie 382 identyfikatorów gier w [bazie aplikacji](source/official.hpp). Z tego 348 wpisów wskazuje język polski w grze, 17 dotyczy dodatków, a 17 wymaga sprawdzenia konkretnego wydania. Lista łączy zgłoszenia dotyczące gier (w tym potwierdzone: *NEW MONOPOLY®*, *PlateUp!*, *Team Sonic Racing*, *Tales of the Shire*, oraz *Sonic Racing: CrossWorlds* — w menu gry: `Extras -> Options -> Language Settings -> Polski`) i dane z [TitleDB](https://github.com/blawar/titledb/blob/master/PL.en.json). Nie wszystkie wydania przetestowano na konsoli.

## Jak odczytać status

- **Oficjalne PL** — baza wskazuje język polski w grze. Sprawdź ustawienia i aktualizacje. Zakres tłumaczenia może zależeć od wydania.
- **PL do sprawdzenia** — oznaczenie platformy lub lista języków budzi wątpliwości. Sprawdź język w opcjach gry na Switchu 1.
- **Wykryto DLC PL** — system zwrócił rekord dokładnego dodatku językowego na SD lub w pamięci wewnętrznej.
- **Dostępne DLC PL** — dla gry istnieje oficjalny dodatek językowy PL w eShopie, ale nie wykryto go w lokalnych metadanych. **DLC PL • sprawdź** oznacza błąd lub niepełny odczyt listy dodatków.
- **PL nieustalone** — brak wpisu w obu bazach (gra może nadal mieć polski język, jeśli nie trafiła jeszcze na listę).

Filtr **Y** obejmuje gry z oficjalnym PL oraz gry z katalogu spolszczeń fanowskich. W razie obecności paczki fanowskiej dla tego samego ID pierwszeństwo zawsze ma status paczki. Rozpoznawanie nie pobiera DLC, nie zmienia ustawień gry i nie dodaje gry do kolejki instalacji.

---

## 1. Gry z oficjalnym pakietem DLC PL (17)

| Gra | Title ID gry | Title ID DLC PL | Podstawa oznaczenia |
| :--- | :--- | :--- | :--- |
| **Baldur's Gate and Baldur's Gate II: Enhanced Editions** | `010010A00DA48000` | `010010A00DA49001` | Nintendo eShop: `International Voice Pack` (`010010A00DA49001`) |
| **Bee Simulator** | `01009E700DB2E000` | `01009E700DB2F002` | Nintendo eShop: `Voiceover Pack - Polish` (`01009E700DB2F002`) |
| **Biomutant** | `01004BA017CD6000` | `01004BA017CD7017` | Nintendo eShop: `Biomutant Polish Language DLC` (`01004BA017CD7017`) |
| **Diablo III: Eternal Collection** | `01001B300B9BE000` | `01001B300B9BF00E` | Nintendo eShop: Polish Language Pack (`01001B300B9BF00E`) |
| **EA SPORTS FC 24** | `0100BDB01A0E6000` | `0100BDB01A0E7008` | Nintendo eShop: `EA SPORTS FC 24 In-Game Commentary - Polish` (`0100BDB01A0E7008`) |
| **EA SPORTS FC 26** | `01004FF021942000` | `01004FF021943007` | Nintendo eShop: `EA SPORTS FC 26 Polish - In-Game Commentary` (`01004FF021943007`) |
| **FIFA 19** | `0100FFA0093E8000` | `0100FFA0093E9002` | Nintendo eShop: `Polish In-Game Commentary` (`0100FFA0093E9002`) |
| **FIFA 20 Legacy Edition** | `01005DE00D05C000` | `01005DE00D05D002` | Nintendo eShop: `Polish In-Game Commentary` (`01005DE00D05D002`) |
| **FIFA 21 Legacy Edition** | `01000A001171A000` | `01000A001171B002` | Nintendo eShop: `FIFA 21 In-Game Commentary – Polish` (`01000A001171B002`) |
| **FIFA 22 Legacy Edition** | `0100216014472000` | `0100216014473003` | Nintendo eShop: `FIFA 22 In-Game Commentary – Polish` (`0100216014473003`) |
| **FIFA 23 Legacy Edition** | `01001C8016B4E000` | `01001C8016B4F003` | Nintendo eShop: `EA SPORTS FIFA 23 In-Game Commentary – Polish` (`01001C8016B4F003`) |
| **LEGO Star Wars: The Skywalker Saga** | `010042D00D900000` | `010042D00D901011` | Nintendo eShop: `Polish Language Pack` (`010042D00D901011`) |
| **Neverwinter Nights: Enhanced Edition** | `010013700DA4A000` | `010013700DA4B001` | Nintendo eShop: `Premium Adventures and Language Pack` (`010013700DA4B001`) |
| **Planescape: Torment and Icewind Dale: Enhanced Editions** | `010030B00C316000` | `010030B00C317001` | Nintendo eShop: `International Voice Pack` (`010030B00C317001`) |
| **The Witcher 3: Wild Hunt** | `0100E67012924000` | `0100E67012925004` | Nintendo eShop: `(PL) The Witcher 3: Wild Hunt Language Pack` (`0100E67012925004`) |
| **Thronebreaker: The Witcher Tales** | `0100E910103B4000` | `0100E910103B5001` | Nintendo eShop: `(PL) Thronebreaker Language Pack` (`0100E910103B5001`) |
| **Torchlight II** | `010090400D366000` | `010090400D367002` | Nintendo eShop: `Polish Language Pack` (`010090400D367002`) |

## 2. Wpisy z informacją o wbudowanym PL (56)

| Gra | Title ID | Podstawa oznaczenia |
| :--- | :--- | :--- |
| **Assassin's Creed III Remastered** | `01007F600B134000` | Ubisoft — oficjalne polskie napisy |
| **Assassin's Creed: The Ezio Collection** | `0100670014482000` | Ubisoft — oficjalne polskie napisy |
| **Assassin's Creed: The Rebel Collection** | `010044700DEB0000` | Ubisoft — oficjalne polskie napisy |
| **Balatro** | `0100CD801CE5E000` | Playstack / LocalThunk — oficjalne polskie napisy |
| **Beyond Good & Evil 20th Anniversary Edition** | `0100E0A01DD20000` | Ubisoft — oficjalne polskie napisy |
| **Crash Bandicoot 4: It's About Time** | `010073401175E000` | Activision — oficjalne polskie napisy |
| **Crysis 2 Remastered** | `0100582010AE0000` | Crytek — oficjalne polskie napisy i dubbing |
| **Crysis 3 Remastered** | `0100CD3010AE2000` | Crytek — oficjalne polskie napisy i dubbing |
| **Crysis Remastered** | `0100E66010ADE000` | Crytek — oficjalne polskie napisy |
| **Cuphead** | `0100A5C00D162000` | Studio MDHR — oficjalne polskie napisy |
| **Darkest Dungeon** | `01008F1008DA6000` | Red Hook Studios — oficjalne polskie napisy |
| **DAVE THE DIVER** | `010097F018538000` | MINTROCKET — oficjalne polskie teksty (sprawdzone w wersji `1.0.6.1267`: Settings → Language → Polski) |
| **Diablo II: Resurrected** | `0100726014352000` | Blizzard — oficjalne polskie napisy i dubbing |
| **Disco Elysium – The Final Cut** | `01006C5015E84000` | ZA/UM — oficjalne polskie napisy (aktualizacja Jamais Vu) |
| **Divinity: Original Sin 2 – Definitive Edition** | `010027400CDC6000` | Larian Studios — polski do wyboru w menu od wersji 1.0.6 (informacja od @masagrator) |
| **Dying Light: Platinum Edition** | `01008C8012920000` | Techland — oficjalne polskie napisy |
| **Fall Guys** | `0100C3C015738000` | Mediatonic / Epic Games — oficjalne polskie napisy |
| **Fortnite** | `010025400AECE000` | Epic Games — oficjalne polskie napisy i interfejs |
| **Gothic Classic** | `01009B201A95E000` | THQ Nordic — oficjalne polskie napisy i dubbing |
| **Gothic II Complete Classic** | `0100AB001A960000` | THQ Nordic — oficjalne polskie napisy i dubbing |
| **Green Hell** | `0100453012FEA000` | Creepy Jar / Forever Entertainment — oficjalne polskie napisy |
| **Hades** | `0100535012974000` | Supergiant Games — oficjalne polskie napisy |
| **Hades II** | `0100A00019DE0000` | Supergiant Games — oficjalne polskie napisy |
| **Hogwarts Legacy** | `0100F7E00C70E000` | Warner Bros. Games — oficjalne polskie napisy |
| **Immortals Fenyx Rising** | `01004A600EC0A000` | Ubisoft — oficjalne polskie napisy |
| **INSIDE** | `0100D2D009028000` | Playdead — oficjalny polski interfejs |
| **It Takes Two** | `010092A0172E4000` | EA / Hazelight — oficjalne polskie napisy |
| **Kingdom Come: Deliverance – Royal Edition** | `0100650018FE0000` | Warhorse / Saber — oficjalne polskie napisy |
| **LEGO CITY Undercover** | `010085500130A000` | Warner Bros. Games — oficjalne polskie napisy |
| **LEGO DC Super-Villains** | `010070D009FEC000` | Warner Bros. Games — oficjalne polskie napisy i dubbing |
| **LEGO Jurassic World** | `01001C100E772000` | Warner Bros. Games — oficjalne polskie napisy |
| **LEGO Marvel Super Heroes** | `01006F600FFC8000` | Warner Bros. Games — oficjalne polskie napisy |
| **LEGO Marvel Super Heroes 2** | `01007690040A0000` | Warner Bros. Games — oficjalne polskie napisy i dubbing |
| **LEGO The Incredibles** | `0100F19006E04000` | Warner Bros. Games — oficjalne polskie napisy i dubbing |
| **LEGO Worlds** | `0100838002AEA000` | Warner Bros. Games — oficjalne polskie napisy i dubbing |
| **Little Nightmares Complete Edition** | `01002FC00412C000` | Bandai Namco — oficjalne polskie napisy |
| **Little Nightmares II** | `010097100EDD6000` | Bandai Namco — oficjalne polskie napisy |
| **Metro 2033 Redux** | `0100D4900E82C000` | Deep Silver — oficjalne polskie napisy |
| **Metro: Last Light Redux** | `0100F0400E850000` | Deep Silver — oficjalne polskie napisy |
| **Minecraft** | `0100D71004694000` | Mojang — oficjalne polskie napisy i interfejs |
| **Minecraft Dungeons** | `01006C100EC08000` | Mojang — oficjalne polskie napisy i interfejs |
| **Minecraft Legends** | `01007C6012CC8000` | Mojang — oficjalne polskie napisy i interfejs |
| **No Man's Sky** | `0100853015E86000` | Hello Games — oficjalne polskie napisy |
| **Ori and the Will of the Wisps** | `01008DD013200000` | Moon Studios / iam8bit — oficjalne polskie napisy |
| **Overwatch 2** | `0100F8600E21E000` | Blizzard — oficjalne polskie napisy i interfejs |
| **Prince of Persia: The Lost Crown** | `0100210019428000` | Ubisoft — oficjalne polskie napisy |
| **Rocket League** | `01005EE0036EC000` | Psyonix / Epic Games — oficjalne polskie napisy |
| **SnowRunner** | `0100FBD013AB6000` | Focus Entertainment — oficjalne polskie napisy |
| **South Park: The Fractured but Whole** | `01008F2005154000` | Ubisoft — oficjalne polskie napisy |
| **Spyro Reignited Trilogy** | `010077B00E046000` | Activision — oficjalny polski dubbing i napisy |
| **SUPERHOT** | `01001A500E8B4000` | SUPERHOT Team — oficjalne polskie napisy |
| **The Smurfs – Dreams** | `01008E401E6D0000` | Microids — oficjalne polskie napisy |
| **The Smurfs – Village Party** | `01007C101E334000` | Microids — oficjalne polskie napisy |
| **The Witcher 3: Wild Hunt — Complete Edition** | `010039400E8D6000` | CD PROJEKT RED — oficjalne polskie napisy i dubbing (wydanie EU) |
| **This War of Mine: Complete Edition** | `0100A8700BC2A000` | 11 bit studios — oficjalne polskie napisy |
| **Vampire Survivors** | `010089A0197E4000` | poncle — oficjalne polskie napisy |

## 3. Pozostałe wpisy z językiem `pl` w metadanych (287)

<details>
<summary>Rozwiń pełną listę 287 tytułów z Nintendo eShop PL (0100…000)</summary>

| Gra | Title ID |
| :--- | :--- |
| #DRIVE Rally | `010083802449A000` |
| 2048 Battles – Sylvan Sirens | `01000B6029B1A000` |
| A Storied Life: Tabitha | `0100440023F08000` |
| A Tower Full of Cats | `01003B2024F1A000` |
| Aarik And The Ruined Kingdom | `010013C0260B4000` |
| Adventure Reborn | `01007F9026144000` |
| AereA | `0100EAC027324000` |
| Akita: Legends Squad | `01006F0027E56000` |
| Amanda the Adventurer 3 | `01007D2027544000` |
| Angel Engine | `0100CF80284A4000` |
| Anime Fitness - Summer Sweat | `01004B70288F8000` |
| Artifact Seekers | `0100C98023684000` |
| Backrooms Level X | `01001E6026404000` |
| Battle Puzzle 2048 - Maidens of Steel | `010046702508E000` |
| Before Exit: Gas Station | `0100B7102999A000` |
| Beholder: Conductor | `01009A0027DB4000` |
| Beholgar 2 | `010041C027D94000` |
| Bibi & Tina – Ready, Set, Ride! | `0100190026FD8000` |
| Biplanes | `01008AE0250A6000` |
| Black Border 2 | `01004E7022A3A000` |
| Black Flower | `0100C5D02982C000` |
| Block Shop | `01001A5028118000` |
| Bloons TD 6 | `0100FE2020FFA000` |
| Call of the Elder Gods | `01005BE023056000` |
| Captive | `0100A6C0294D6000` |
| Caput Mortum | `010021602527C000` |
| Carnival Heroes | `0100B5D026A44000` |
| Case Solved: The London Files | `01003F5027A8A000` |
| Casual Sport Series: Boxing | `01003C40266DC000` |
| Cats Hidden Around the World | `01004E2024D2E000` |
| Chained Drivers | `010077B028A9E000` |
| ChainStaff | `01007BB0253C8000` |
| Chew Chew Mimic | `010085E01CEF8000` |
| Cleaning Up! | `0100A3E0268AA000` |
| Clockwork Rabbit | `0100622020F5A000` |
| Combat Ops: Arena | `010067F025CD2000` |
| Constance | `010030B01DC52000` |
| Cornfield | `0100D030284FA000` |
| Cosmic Coop | `0100BE40207CE000` |
| Countless Army | `0100C8B023378000` |
| Courier | `010044E01F95E000` |
| Cozy Cat Cafe | `0100ACE028048000` |
| Cute Animals | `0100E3E027ACC000` |
| Cute Finders | `0100491026508000` |
| D-topia | `0100FA2019CEE000` |
| Dark Reflection | `010083302911E000` |
| Death Attraction | `0100CB70280D4000` |
| Death by Scrolling | `01009C0024534000` |
| Death Howl | `0100CF70241E8000` |
| Death Run | `0100093027852000` |
| Deckline | `0100813027630000` |
| Deer & Boy | `0100A18021FCC000` |
| Defender of the Crown: The Legend Returns | `0100B11027658000` |
| Devil Jam | `0100C6A0235D4000` |
| Die in the Dungeon | `0100EE4027D52000` |
| Digging Simulator | `01001AC028D36000` |
| Disney/Pixar Toy Story 3 Complete Edition | `01001DC025BC4000` |
| Disney/Pixar Toy Story: Retro Roundup! | `0100F98025BC0000` |
| Do You even Forklift? | `0100B88028710000` |
| Dog Man: Bark in Action | `010092E02849A000` |
| Dollmaker | `010037C02716A000` |
| Don't Mess With Bober | `0100E7D02728A000` |
| Dr. Psycho: Hospital Escape | `0100817027720000` |
| Drift Club: Street Legends | `010010A02922A000` |
| Ducks In Disguise | `01006D10282E6000` |
| Dungeon Clawler | `0100A500257A4000` |
| DunHero | `01009C40263EC000` |
| Dwarves: Glory, Death and Loot | `01000FD02523A000` |
| EA SPORTS FC™ 27 | `0100C49025D3E000` |
| Easy Delivery Co. | `01000780260F6000` |
| Educational Family Games | `01001FF01E322000` |
| Emoji Battlefield - Island Warfare | `01000CA026592000` |
| Emoji Battlefield - Sky Massacre | `0100924026596000` |
| Emoji Battlefield - Summer Vacation | `010059A026594000` |
| Emoji Killer – Casino Massacre | `0100764027216000` |
| Escape from Vlogger: Runaway | `0100C32028780000` |
| Eternal Exodus | `0100CCD0139CA000` |
| Fairywood Survivors | `0100AC502747C000` |
| Farming Camp | `0100CE4026B60000` |
| Farming Simulator 26: Nintendo Switch™ Edition | `0100D440269E8000` |
| Find My Frogs | `0100D280276A2000` |
| Flamecraft | `01001060238B2000` |
| Floor 9 | `0100E280278F0000` |
| Fluffy Friends - Cute Preschool | `01000D4027F4E000` |
| FlyKnight | `01000AF026E86000` |
| Forgive Me Father 2 | `01006AB022E70000` |
| Fractured Worlds | `010003B00F466000` |
| Froggy Hates Snow | `0100F16025C3C000` |
| From the Bunker | `010043B026792000` |
| Gelatinous: Humanity Lost | `010072D028CC6000` |
| Geometry Shooter | `01003F0025B18000` |
| GET FIT - Beach Boys | `0100B49025F78000` |
| GET FIT - Beach Girls | `0100B72025F74000` |
| Get Fit - Beach Workout | `01001E60288EA000` |
| GET FIT - Furry Edition | `0100F2D0288F2000` |
| GET FIT - K-Pop Fitness | `0100F7D0288F0000` |
| GET FIT – Men’s Fitness | `0100E8C025F6E000` |
| GET FIT – Power Workout | `01009A6025F72000` |
| GET FIT – Women’s Fitness | `0100028025F70000` |
| Go! Go! Mister Chickums | `01008BD026C68000` |
| Golfish | `01000B1027F92000` |
| Graviators | `0100BED0250A4000` |
| Greedland | `0100963024A40000` |
| Greyhill Incident Re-probed Edition | `0100CEE0263A0000` |
| Grids of Thermometers | `01008330288D8000` |
| Grizzy and the Lemmings - Crazy Party | `0100DFA027504000` |
| Grumpy Driver | `010061F026064000` |
| Hamstory | `010093D0288A0000` |
| Harvest Cafe | `0100E04020D1E000` |
| Hasbro Games™ Junior Collection | `0100060027530000` |
| Heavy Duty | `0100FA5025B0A000` |
| Helix: Descent N Ascent | `01004A101F3F6000` |
| Heroes of Magic & Cards | `01007B602986C000` |
| Hexara | `0100EB1028498000` |
| Hidden Cats in Barcelona | `01006800284E8000` |
| Hidden Cats in Spooky Village | `0100F04026692000` |
| Hoomanz! | `010036B01F386000` |
| Horripilant | `010049A027FFA000` |
| Horror Cliche | `01001AE02931E000` |
| HORSE CLUB Ride West | `0100BB902537E000` |
| Hotel Empire - Check Inn | `0100CBB0287DA000` |
| Hotel Tycoon | `0100BAC029CCE000` |
| Hoversteppers | `0100C1302870A000` |
| Hunt the Night | `01009440164AE000` |
| I Hate This Place | `01002DE026100000` |
| Into the Slimy Mines | `0100F3E027A1C000` |
| Is Today Another Day? | `0100AB60285D4000` |
| Jane Austen's 8-bit Adventure | `01007DD028A3A000` |
| Junkyard Builder: King Of Scrap | `01006BA028B2C000` |
| Kamikaze Strike:FPV Drone | `0100AE6027516000` |
| Killer Toys | `01000ED027218000` |
| King of Tokyo - Richard Garfield | `0100204021538000` |
| Kitchen Wars | `0100DEB026A58000` |
| Kitty Farm Island | `01000C2028DA2000` |
| KLETKA | `0100B9E023D0A000` |
| Kong: Survivor Instinct | `0100D400244D4000` |
| Korean Drone Flying Tour Anmyeon-eup | `01006680275FE000` |
| Korean Drone Flying Tour Baekje Military Museum | `0100688027604000` |
| Korean Drone Flying Tour Daedunsan | `0100736025168000` |
| Korean Drone Flying Tour Hujeong Auditorium | `01007D702516C000` |
| Korean Drone Flying Tour Okgyecheon | `0100809027600000` |
| Korean Drone Flying Tour Tapjeong Lake | `01003BB02516E000` |
| Korean Drone Flying Tour Wanju-gun | `0100C0802516A000` |
| Korean Monorail Panorama Line Soisan | `010002502620A000` |
| KUBO 3 | `0100CA6018676000` |
| Laysara: Summit Kingdom | `010096602407A000` |
| Leafy Corner | `010006A026FE2000` |
| Legendary Tales V. Price of Power | `01000C402696C000` |
| Liquor Store Simulator | `0100713026906000` |
| Little Strays 2 | `0100D9C026438000` |
| Loaders, Inc. | `010020D026A7E000` |
| Lost Lands: Stories about the Sorceress, the Prince and the Minotaur | `0100C51027CF0000` |
| Machine Gun Fury | `0100E4E02402A000` |
| Mad Taxi Simulator | `010079F028A10000` |
| Magin: The Rat Project Stories | `0100ECF019C76000` |
| Mai: Child of Ages - Storms of Time | `0100E0802750E000` |
| Marupoyo: The Round Chick's Adventure | `0100D80024146000` |
| Max Speed | `010062C028802000` |
| Medieval Market Simulator | `0100613027F0E000` |
| MEGAMONK | `0100553026968000` |
| Menace from the Deep: Complete Edition | `010070F025D90000` |
| Minima | `0100F29026516000` |
| MIO: Memories in Orbit | `01000A001E978000` |
| Mist | `01003F50242E0000` |
| Monopoly: Star Wars™ Heroes vs. Villains | `010082B023166000` |
| Moorhuhn Winter Edition | `010079001A0F2000` |
| MotionRec | `0100C970269E0000` |
| Moto Racing Highway Traffic | `010092A02614A000` |
| Moto Rush Reborn | `01006EC024BD4000` |
| MULLET MADJACK | `01005D301EBA2000` |
| My Little Haven | `01003AD024BE0000` |
| My Little Puppy | `01005EB0269DE000` |
| My Mart | `0100147029884000` |
| My Supermarket Simulator | `0100DCC028FC4000` |
| Mystery Detective Adventure 2 | `0100391029546000` |
| N.E.R.D | `0100B02026556000` |
| Neon Warfare: CyberArena | `0100BAF027952000` |
| Night Strike Resistance: WW2 | `010092F026908000` |
| Night Swarm | `010016A0252C4000` |
| Nordic Ashes: The Complete Saga | `0100F2501DEB0000` |
| One Move Away | `010032B026BBA000` |
| Order Automatica | `0100BFA0295DC000` |
| Our Metal Bowl | `0100A520279F8000` |
| Outbound | `0100ED9024EB8000` |
| Outpath | `01002A7025978000` |
| Overpowered 2 - Crux of Fate | `0100AEC026BE8000` |
| P.I.S. File | `0100CEE02801C000` |
| Paperly | `0100C6F0279C0000` |
| Parcel Mania | `0100AAA02107C000` |
| PAW Patrol™: Dino World | `010091B022A8A000` |
| Pawbay | `01004E60278F6000` |
| Pawsky | `0100CE40230C0000` |
| Pets Survivors | `0100F960292C6000` |
| Pit Panic | `010036B02609E000` |
| Pixel Cross Stitch Color by Number: Miniatures | `0100DC00283D2000` |
| PLANET WOW Wildlife Adventure | `01000D40257D6000` |
| Primal Fray | `01009EF0213D8000` |
| Prison Escape Simulator | `0100B5002568A000` |
| Project City | `0100400029426000` |
| Protean fox | `0100B0D027ECE000` |
| PULMO | `010041E025E9A000` |
| RACE: Rocket Arena Car Extreme | `0100E390274B6000` |
| Rollick N' Roll | `0100D860296F4000` |
| Sapphire Tempest | `01000F60280D8000` |
| Scary Shawarma Shop | `0100864029210000` |
| Scritchy Scratchy | `01009F8028BB2000` |
| Seals from the frosty Bay | `010059A02734A000` |
| Sesame Street: Friends & Fun | `0100B8B027164000` |
| Shalnor: Silverwind Saga 2 | `0100FEC026AE0000` |
| Shardpunk | `010056C025FE0000` |
| SHIKA-Q | `01000CF01E752000` |
| Shrink Rooms | `0100582026010000` |
| Simpli Casa | `0100572025E86000` |
| Sizeable | `0100342026CFC000` |
| Skinwalker | `01003C1025A62000` |
| Sky Reach | `0100DF2028998000` |
| Smash Cat | `0100D5D029712000` |
| Smash it Wild | `0100BFB027084000` |
| Sniper Dan | `01008A6027CE8000` |
| Softly Placed | `01008B5025CC8000` |
| Spectator 2 | `010023A0246E8000` |
| SpongeBob SquarePants: Titans of the Tide | `0100A0902789A000` |
| SPORTAL | `0100293027A7C000` |
| Spy Guy Europe | `0100D2D0265AA000` |
| Star Freight | `010001002677C000` |
| Street Combat Fighting | `01008A40264A0000` |
| Street Food Simulator | `0100467029132000` |
| Streetdog BMX | `01003E902769E000` |
| Stuck Together | `0100C44027492000` |
| Sunset Motel | `010059C0257DA000` |
| Super Woden Rally Edge | `010066C027434000` |
| System Shock | `0100F18023E72000` |
| Task Force Ranger - Breakpoint | `0100D9D00F078000` |
| Task Force Ranger - Lead the way! | `01002B6026CF4000` |
| Tearscape | `0100FCF0280DA000` |
| The Artifactory | `0100035024EE0000` |
| The Cat in the Hat: Rainy Day Mayhem | `0100778022442000` |
| The Clubies | `0100BAE027EFE000` |
| The Confinement | `01003770225EC000` |
| The Day I Became a Bird | `010093C0275EA000` |
| The Grinch 2: Saving Christmas | `010009702250C000` |
| The King is Watching | `0100F2B023A26000` |
| The Knights of the Cross | `0100BAF0259CC000` |
| The Last Case of John Morley | `0100E7902765A000` |
| The Lord of the Rings: War in the North™ - Legacy Edition | `01004D501F078000` |
| The Royal Writ | `0100098025ADA000` |
| The Stairwell | `0100DF8027F52000` |
| There's No Differences: Cake | `0100ABD026548000` |
| There's No Differences: Dragons | `01007F7027546000` |
| Thief Simulator 2 | `010068B02630C000` |
| Tilt it! Golf | `010073A028ADC000` |
| Tiny Dino Learning Academy | `0100392027F4A000` |
| Tiny Paw Academy - Numbers + Fun | `0100783027F48000` |
| Tome of the Damned | `01009EF0291C6000` |
| Tower Dominion | `0100C7802833C000` |
| Trash Goblin | `0100ADB0259DA000` |
| Trials of Olympus | `0100FC10255FC000` |
| Tropicalia | `0100D97024890000` |
| TROX | `01008A6026DBA000` |
| True Fear: Forsaken Souls - Part 3 | `0100FF501DF18000` |
| Tyrant's Realm | `0100852026502000` |
| Ultimate Sheep Raccoon | `010095A0231E2000` |
| Unholy Adventure: Mystery | `0100A08026142000` |
| Urban Jungle | `0100304027592000` |
| US Conflict - Tank Battles | `010087A0264D6000` |
| Vampire Crawlers: The Turbo Wildcard from Vampire Survivors | `010040502453E000` |
| Veggie Warfare – Feast of Fury | `0100417026598000` |
| Verho - Curse of Faces | `0100E1402792A000` |
| VoidFront: Galactic Warfare | `010092A02747E000` |
| Wall World 2 | `0100416026718000` |
| We. The Refugees: Ticket to Europe | `01000690268EA000` |
| Werewolf Online | `01005D6016688000` |
| What have you done, father? | `0100F7F022830000` |
| Who's at the door? | `010051F026082000` |
| Worldly: Country & Maps Quiz | `0100FA5028606000` |
| X-MAS Bubble Mania | `0100AF9021B14000` |
| You All Know! Arm Tank Volley | `0100D700166F4000` |
| Yummy Yummy Cook Book | `0100AB5029FDA000` |
| Zed and Zee | `0100C87028A42000` |
| Zombie Brawl Slayer | `0100D7D027E06000` |
| Zombie Rollerz: The Last Ship | `0100D1200B940000` |
| Zumba - Galactic Marble Blast | `0100E62024012000` |
| Zumba - Marble Jungle Adventure | `0100B1E024018000` |
| Zumba - The Pharaoh's Marble Revenge | `0100B03028974000` |
| Zumba – Jurassic Marble Quest | `01007AF024016000` |
| Zumba – Magical Marble Saga | `01008AF028976000` |
| Zumba – Treasures of Marble Island | `0100634024014000` |

</details>

## 4. PL do sprawdzenia (18)

Nazwy 16 rekordów zawierają oznaczenie edycji Switch 2, chociaż ich identyfikatory zaczynają się od `0100`. Informacja o języku w takim rekordzie wymaga potwierdzenia na Switchu 1. Dla kolejnych dwóch gier listy języków Nintendo nie wymieniają polskiego w sprawdzonych regionach. Zobacz [Rayman Legends](https://www.nintendo.com/au/games/nintendo-switch/rayman-legends-definitive-edition/) oraz [Sonic X Shadow Generations](https://www.nintendo.com/en-gb/Games/Nintendo-Switch-games/SONIC-X-SHADOW-GENERATIONS-2622600.html).

| Gra lub nazwa rekordu | Title ID |
| --- | --- |
| **Rayman Legends: Definitive Edition** | `01005FF002E2A000` |
| **Sonic X Shadow Generations** | `01005EA01C0FC000` |
| Blood Dungeon - Nintendo Switch™ 2 Edition | `01000570268FC000` |
| Braid, Anniversary Edition – Nintendo Switch™ 2 Edition | `010089C00B026000` |
| Cozy Grove: Camp Spirit – Nintendo Switch™ 2 Edition | `0100D930279D8000` |
| LEGO® Party! - Nintendo Switch™ 2 Edition | `0100A760232D2000` |
| Lou's Lagoon – Nintendo Switch™ 2 Edition | `010018F021CB2000` |
| Minishoot' Adventures – Nintendo Switch™ 2 Edition | `010039F01FF3A000` |
| Moomintroll: Winter's Warmth – Nintendo Switch™ 2 Edition | `0100F1B026B30000` |
| Planet of Lana II: Nintendo Switch™ 2 Edition | `010015401F89E000` |
| Red Dead Redemption: Nintendo Switch 2™ Edition | `01007820196A6000` |
| Sayonara Wild Hearts - Nintendo Switch™ 2 Edition | `010010A00A95E000` |
| Subnautica - Nintendo Switch™ 2 Edition | `0100429011144000` |
| Subnautica: Below Zero - Nintendo Switch™ 2 Edition | `010014C011146000` |
| Tales of the Shire: A The Lord of The Rings™ Game – Nintendo Switch™ 2 Edition | `010094D01DC7E000` |
| Unrailed 2: Back on Track – Nintendo Switch™ 2 Edition | `01006D00241E6000` |
| Wobbly Life - Nintendo Switch™  2 Edition | `010039501F11C000` |
| Woodo – Nintendo Switch™ 2 Edition | `01001B90277BE000` |

## Jak zgłosić brakującą grę lub poprawkę

Jeśli na Switchu 1 masz grę z oficjalnymi polskimi napisami/dubbingiem, której nie ma jeszcze na powyższej liście (albo inne wydanie regionalne ma inny `Title ID`), zgłoś jej **16-znakowy `Title ID`** i nazwę w Issues repozytorium **NXTranslate**.
