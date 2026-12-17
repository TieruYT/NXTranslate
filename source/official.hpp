#pragma once
#include "batch.hpp"
#include <algorithm>

namespace official {
using batch::State;
struct Listing {
    uint64_t game,pack;
    bool needsCheck=false;
};
// Sorted by Title ID. Ambiguous platform or language evidence is marked separately.
constexpr Listing titles[]={
    {0x010001002677C000ULL,0}, // Star Freight
    {0x010002502620A000ULL,0}, // Korean Monorail Panorama Line Soisan
    {0x0100028025F70000ULL,0}, // GET FIT – Women’s Fitness
    {0x0100035024EE0000ULL,0}, // The Artifactory
    {0x010003B00F466000ULL,0}, // Fractured Worlds
    {0x01000570268FC000ULL,0,true}, // Blood Dungeon - Nintendo Switch™ 2 Edition
    {0x0100060027530000ULL,0}, // Hasbro Games™ Junior Collection
    {0x01000690268EA000ULL,0}, // We. The Refugees: Ticket to Europe
    {0x010006A026FE2000ULL,0}, // Leafy Corner
    {0x01000780260F6000ULL,0}, // Easy Delivery Co.
    {0x0100093027852000ULL,0}, // Death Run
    {0x010009702250C000ULL,0}, // The Grinch 2: Saving Christmas
    {0x0100098025ADA000ULL,0}, // The Royal Writ
    {0x01000A001171A000ULL,0x01000A001171B002ULL}, // FIFA 21 Legacy Edition
    {0x01000A001E978000ULL,0}, // MIO: Memories in Orbit
    {0x01000AF026E86000ULL,0}, // FlyKnight
    {0x01000B1027F92000ULL,0}, // Golfish
    {0x01000B6029B1A000ULL,0}, // 2048 Battles – Sylvan Sirens
    {0x01000C2028DA2000ULL,0}, // Kitty Farm Island
    {0x01000C402696C000ULL,0}, // Legendary Tales V. Price of Power
    {0x01000CA026592000ULL,0}, // Emoji Battlefield - Island Warfare
    {0x01000CF01E752000ULL,0}, // SHIKA-Q
    {0x01000D40257D6000ULL,0}, // PLANET WOW Wildlife Adventure
    {0x01000D4027F4E000ULL,0}, // Fluffy Friends - Cute Preschool
    {0x01000ED027218000ULL,0}, // Killer Toys
    {0x01000F60280D8000ULL,0}, // Sapphire Tempest
    {0x01000FD02523A000ULL,0}, // Dwarves: Glory, Death and Loot
    {0x01001060238B2000ULL,0}, // Flamecraft
    {0x010010A00A95E000ULL,0,true}, // Sayonara Wild Hearts - Nintendo Switch™ 2 Edition
    {0x010010A00DA48000ULL,0x010010A00DA49001ULL}, // Baldur's Gate and Baldur's Gate II: Enhanced Editions
    {0x010010A02922A000ULL,0}, // Drift Club: Street Legends
    {0x010013700DA4A000ULL,0x010013700DA4B001ULL}, // Neverwinter Nights: Enhanced Edition
    {0x010013C0260B4000ULL,0}, // Aarik And The Ruined Kingdom
    {0x0100147029884000ULL,0}, // My Mart
    {0x010014C011146000ULL,0,true}, // Subnautica: Below Zero - Nintendo Switch™ 2 Edition
    {0x010015401F89E000ULL,0,true}, // Planet of Lana II: Nintendo Switch™ 2 Edition
    {0x010016A0252C4000ULL,0}, // Night Swarm
    {0x010018F021CB2000ULL,0,true}, // Lou's Lagoon – Nintendo Switch™ 2 Edition
    {0x0100190026FD8000ULL,0}, // Bibi & Tina – Ready, Set, Ride!
    {0x01001A500E8B4000ULL,0}, // SUPERHOT
    {0x01001A5028118000ULL,0}, // Block Shop
    {0x01001AC028D36000ULL,0}, // Digging Simulator
    {0x01001AE02931E000ULL,0}, // Horror Cliche
    {0x01001B300B9BE000ULL,0x01001B300B9BF00EULL}, // Diablo III: Eternal Collection
    {0x01001B90277BE000ULL,0,true}, // Woodo – Nintendo Switch™ 2 Edition
    {0x01001C100E772000ULL,0}, // LEGO Jurassic World
    {0x01001C8016B4E000ULL,0x01001C8016B4F003ULL}, // FIFA 23 Legacy Edition
    {0x01001DC025BC4000ULL,0}, // Disney/Pixar Toy Story 3 Complete Edition
    {0x01001E6026404000ULL,0}, // Backrooms Level X
    {0x01001E60288EA000ULL,0}, // Get Fit - Beach Workout
    {0x01001FF01E322000ULL,0}, // Educational Family Games
    {0x0100204021538000ULL,0}, // King of Tokyo - Richard Garfield
    {0x010020D026A7E000ULL,0}, // Loaders, Inc.
    {0x0100210019428000ULL,0}, // Prince of Persia: The Lost Crown
    {0x0100216014472000ULL,0x0100216014473003ULL}, // FIFA 22 Legacy Edition
    {0x010021602527C000ULL,0}, // Caput Mortum
    {0x010023A0246E8000ULL,0}, // Spectator 2
    {0x010025400AECE000ULL,0}, // Fortnite
    {0x0100293027A7C000ULL,0}, // SPORTAL
    {0x01002A7025978000ULL,0}, // Outpath
    {0x01002B6026CF4000ULL,0}, // Task Force Ranger - Lead the way!
    {0x01002DE026100000ULL,0}, // I Hate This Place
    {0x01002FC00412C000ULL,0}, // Little Nightmares Complete Edition
    {0x0100304027592000ULL,0}, // Urban Jungle
    {0x010030B00C316000ULL,0x010030B00C317001ULL}, // Planescape: Torment and Icewind Dale: Enhanced Editions
    {0x010030B01DC52000ULL,0}, // Constance
    {0x010032B026BBA000ULL,0}, // One Move Away
    {0x0100342026CFC000ULL,0}, // Sizeable
    {0x010036B01F386000ULL,0}, // Hoomanz!
    {0x010036B02609E000ULL,0}, // Pit Panic
    {0x01003770225EC000ULL,0}, // The Confinement
    {0x010037C02716A000ULL,0}, // Dollmaker
    {0x0100391029546000ULL,0}, // Mystery Detective Adventure 2
    {0x0100392027F4A000ULL,0}, // Tiny Dino Learning Academy
    {0x010039400E8D6000ULL,0}, // The Witcher 3: Wild Hunt — Complete Edition
    {0x010039501F11C000ULL,0,true}, // Wobbly Life - Nintendo Switch™  2 Edition
    {0x010039F01FF3A000ULL,0,true}, // Minishoot' Adventures – Nintendo Switch™ 2 Edition
    {0x01003AD024BE0000ULL,0}, // My Little Haven
    {0x01003B2024F1A000ULL,0}, // A Tower Full of Cats
    {0x01003BB02516E000ULL,0}, // Korean Drone Flying Tour Tapjeong Lake
    {0x01003C1025A62000ULL,0}, // Skinwalker
    {0x01003C40266DC000ULL,0}, // Casual Sport Series: Boxing
    {0x01003E902769E000ULL,0}, // Streetdog BMX
    {0x01003F0025B18000ULL,0}, // Geometry Shooter
    {0x01003F50242E0000ULL,0}, // Mist
    {0x01003F5027A8A000ULL,0}, // Case Solved: The London Files
    {0x0100400029426000ULL,0}, // Project City
    {0x010040502453E000ULL,0}, // Vampire Crawlers: The Turbo Wildcard from Vampire Survivors
    {0x0100416026718000ULL,0}, // Wall World 2
    {0x0100417026598000ULL,0}, // Veggie Warfare – Feast of Fury
    {0x010041C027D94000ULL,0}, // Beholgar 2
    {0x010041E025E9A000ULL,0}, // PULMO
    {0x0100429011144000ULL,0,true}, // Subnautica - Nintendo Switch™ 2 Edition
    {0x010042D00D900000ULL,0x010042D00D901011ULL}, // LEGO Star Wars: The Skywalker Saga
    {0x010043B026792000ULL,0}, // From the Bunker
    {0x0100440023F08000ULL,0}, // A Storied Life: Tabitha
    {0x010044700DEB0000ULL,0}, // Assassin's Creed: The Rebel Collection
    {0x010044E01F95E000ULL,0}, // Courier
    {0x0100453012FEA000ULL,0}, // Green Hell
    {0x010046702508E000ULL,0}, // Battle Puzzle 2048 - Maidens of Steel
    {0x0100467029132000ULL,0}, // Street Food Simulator
    {0x0100491026508000ULL,0}, // Cute Finders
    {0x010049A027FFA000ULL,0}, // Horripilant
    {0x01004A101F3F6000ULL,0}, // Helix: Descent N Ascent
    {0x01004A600EC0A000ULL,0}, // Immortals Fenyx Rising
    {0x01004B70288F8000ULL,0}, // Anime Fitness - Summer Sweat
    {0x01004BA017CD6000ULL,0x01004BA017CD7017ULL}, // Biomutant
    {0x01004D501F078000ULL,0}, // The Lord of the Rings: War in the North™ - Legacy Edition
    {0x01004E2024D2E000ULL,0}, // Cats Hidden Around the World
    {0x01004E60278F6000ULL,0}, // Pawbay
    {0x01004E7022A3A000ULL,0}, // Black Border 2
    {0x01004FF021942000ULL,0x01004FF021943007ULL}, // EA SPORTS FC 26
    {0x010051F026082000ULL,0}, // Who's at the door?
    {0x0100535012974000ULL,0}, // Hades
    {0x0100553026968000ULL,0}, // MEGAMONK
    {0x010056C025FE0000ULL,0}, // Shardpunk
    {0x0100572025E86000ULL,0}, // Simpli Casa
    {0x0100582010AE0000ULL,0}, // Crysis 2 Remastered
    {0x0100582026010000ULL,0}, // Shrink Rooms
    {0x010059A026594000ULL,0}, // Emoji Battlefield - Summer Vacation
    {0x010059A02734A000ULL,0}, // Seals from the frosty Bay
    {0x010059C0257DA000ULL,0}, // Sunset Motel
    {0x01005BE023056000ULL,0}, // Call of the Elder Gods
    {0x01005D301EBA2000ULL,0}, // MULLET MADJACK
    {0x01005D6016688000ULL,0}, // Werewolf Online
    {0x01005DE00D05C000ULL,0x01005DE00D05D002ULL}, // FIFA 20 Legacy Edition
    {0x01005EA01C0FC000ULL,0,true}, // Sonic X Shadow Generations
    {0x01005EB0269DE000ULL,0}, // My Little Puppy
    {0x01005EE0036EC000ULL,0}, // Rocket League
    {0x01005FF002E2A000ULL,0,true}, // Rayman Legends: Definitive Edition
    {0x0100613027F0E000ULL,0}, // Medieval Market Simulator
    {0x010061F026064000ULL,0}, // Grumpy Driver
    {0x0100622020F5A000ULL,0}, // Clockwork Rabbit
    {0x010062C028802000ULL,0}, // Max Speed
    {0x0100634024014000ULL,0}, // Zumba – Treasures of Marble Island
    {0x0100650018FE0000ULL,0}, // Kingdom Come: Deliverance – Royal Edition
    {0x01006680275FE000ULL,0}, // Korean Drone Flying Tour Anmyeon-eup
    {0x010066C027434000ULL,0}, // Super Woden Rally Edge
    {0x0100670014482000ULL,0}, // Assassin's Creed: The Ezio Collection
    {0x010067F025CD2000ULL,0}, // Combat Ops: Arena
    {0x01006800284E8000ULL,0}, // Hidden Cats in Barcelona
    {0x0100688027604000ULL,0}, // Korean Drone Flying Tour Baekje Military Museum
    {0x010068B02630C000ULL,0}, // Thief Simulator 2
    {0x01006AB022E70000ULL,0}, // Forgive Me Father 2
    {0x01006BA028B2C000ULL,0}, // Junkyard Builder: King Of Scrap
    {0x01006C100EC08000ULL,0}, // Minecraft Dungeons
    {0x01006C5015E84000ULL,0}, // Disco Elysium – The Final Cut
    {0x01006D00241E6000ULL,0,true}, // Unrailed 2: Back on Track – Nintendo Switch™ 2 Edition
    {0x01006D10282E6000ULL,0}, // Ducks In Disguise
    {0x01006EC024BD4000ULL,0}, // Moto Rush Reborn
    {0x01006F0027E56000ULL,0}, // Akita: Legends Squad
    {0x01006F600FFC8000ULL,0}, // LEGO Marvel Super Heroes
    {0x010070D009FEC000ULL,0}, // LEGO DC Super-Villains
    {0x010070F025D90000ULL,0}, // Menace from the Deep: Complete Edition
    {0x0100713026906000ULL,0}, // Liquor Store Simulator
    {0x0100726014352000ULL,0}, // Diablo II: Resurrected
    {0x010072D028CC6000ULL,0}, // Gelatinous: Humanity Lost
    {0x010073401175E000ULL,0}, // Crash Bandicoot 4: It's About Time
    {0x0100736025168000ULL,0}, // Korean Drone Flying Tour Daedunsan
    {0x010073A028ADC000ULL,0}, // Tilt it! Golf
    {0x0100764027216000ULL,0}, // Emoji Killer – Casino Massacre
    {0x01007690040A0000ULL,0}, // LEGO Marvel Super Heroes 2
    {0x0100778022442000ULL,0}, // The Cat in the Hat: Rainy Day Mayhem
    {0x010077B00E046000ULL,0}, // Spyro Reignited Trilogy
    {0x010077B028A9E000ULL,0}, // Chained Drivers
    {0x01007820196A6000ULL,0,true}, // Red Dead Redemption: Nintendo Switch 2™ Edition
    {0x0100783027F48000ULL,0}, // Tiny Paw Academy - Numbers + Fun
    {0x010079001A0F2000ULL,0}, // Moorhuhn Winter Edition
    {0x010079F028A10000ULL,0}, // Mad Taxi Simulator
    {0x01007AF024016000ULL,0}, // Zumba – Jurassic Marble Quest
    {0x01007B602986C000ULL,0}, // Heroes of Magic & Cards
    {0x01007BB0253C8000ULL,0}, // ChainStaff
    {0x01007C101E334000ULL,0}, // The Smurfs – Village Party
    {0x01007C6012CC8000ULL,0}, // Minecraft Legends
    {0x01007D2027544000ULL,0}, // Amanda the Adventurer 3
    {0x01007D702516C000ULL,0}, // Korean Drone Flying Tour Hujeong Auditorium
    {0x01007DD028A3A000ULL,0}, // Jane Austen's 8-bit Adventure
    {0x01007F600B134000ULL,0}, // Assassin's Creed III Remastered
    {0x01007F7027546000ULL,0}, // There's No Differences: Dragons
    {0x01007F9026144000ULL,0}, // Adventure Reborn
    {0x0100809027600000ULL,0}, // Korean Drone Flying Tour Okgyecheon
    {0x0100813027630000ULL,0}, // Deckline
    {0x0100817027720000ULL,0}, // Dr. Psycho: Hospital Escape
    {0x010082B023166000ULL,0}, // Monopoly: Star Wars™ Heroes vs. Villains
    {0x01008330288D8000ULL,0}, // Grids of Thermometers
    {0x010083302911E000ULL,0}, // Dark Reflection
    {0x0100838002AEA000ULL,0}, // LEGO Worlds
    {0x010083802449A000ULL,0}, // #DRIVE Rally
    {0x0100852026502000ULL,0}, // Tyrant's Realm
    {0x0100853015E86000ULL,0}, // No Man's Sky
    {0x010085500130A000ULL,0}, // LEGO CITY Undercover
    {0x010085E01CEF8000ULL,0}, // Chew Chew Mimic
    {0x0100864029210000ULL,0}, // Scary Shawarma Shop
    {0x010087A0264D6000ULL,0}, // US Conflict - Tank Battles
    {0x010089A0197E4000ULL,0}, // Vampire Survivors
    {0x010089C00B026000ULL,0,true}, // Braid, Anniversary Edition – Nintendo Switch™ 2 Edition
    {0x01008A40264A0000ULL,0}, // Street Combat Fighting
    {0x01008A6026DBA000ULL,0}, // TROX
    {0x01008A6027CE8000ULL,0}, // Sniper Dan
    {0x01008AE0250A6000ULL,0}, // Biplanes
    {0x01008AF028976000ULL,0}, // Zumba – Magical Marble Saga
    {0x01008B5025CC8000ULL,0}, // Softly Placed
    {0x01008BD026C68000ULL,0}, // Go! Go! Mister Chickums
    {0x01008C8012920000ULL,0}, // Dying Light: Platinum Edition
    {0x01008DD013200000ULL,0}, // Ori and the Will of the Wisps
    {0x01008E401E6D0000ULL,0}, // The Smurfs – Dreams
    {0x01008F1008DA6000ULL,0}, // Darkest Dungeon
    {0x01008F2005154000ULL,0}, // South Park: The Fractured but Whole
    {0x010090400D366000ULL,0x010090400D367002ULL}, // Torchlight II
    {0x010091B022A8A000ULL,0}, // PAW Patrol™: Dino World
    {0x0100924026596000ULL,0}, // Emoji Battlefield - Sky Massacre
    {0x010092A0172E4000ULL,0}, // It Takes Two
    {0x010092A02614A000ULL,0}, // Moto Racing Highway Traffic
    {0x010092A02747E000ULL,0}, // VoidFront: Galactic Warfare
    {0x010092E02849A000ULL,0}, // Dog Man: Bark in Action
    {0x010092F026908000ULL,0}, // Night Strike Resistance: WW2
    {0x010093C0275EA000ULL,0}, // The Day I Became a Bird
    {0x010093D0288A0000ULL,0}, // Hamstory
    {0x01009440164AE000ULL,0}, // Hunt the Night
    {0x010094D01DC7E000ULL,0,true}, // Tales of the Shire: A The Lord of The Rings™ Game – Nintendo Switch™ 2 Edition
    {0x010095A0231E2000ULL,0}, // Ultimate Sheep Raccoon
    {0x0100963024A40000ULL,0}, // Greedland
    {0x010096602407A000ULL,0}, // Laysara: Summit Kingdom
    {0x010097100EDD6000ULL,0}, // Little Nightmares II
    {0x01009A0027DB4000ULL,0}, // Beholder: Conductor
    {0x01009A6025F72000ULL,0}, // GET FIT – Power Workout
    {0x01009B201A95E000ULL,0}, // Gothic Classic
    {0x01009C0024534000ULL,0}, // Death by Scrolling
    {0x01009C40263EC000ULL,0}, // DunHero
    {0x01009E700DB2E000ULL,0x01009E700DB2F002ULL}, // Bee Simulator
    {0x01009EF0213D8000ULL,0}, // Primal Fray
    {0x01009EF0291C6000ULL,0}, // Tome of the Damned
    {0x01009F8028BB2000ULL,0}, // Scritchy Scratchy
    {0x0100A00019DE0000ULL,0}, // Hades II
    {0x0100A08026142000ULL,0}, // Unholy Adventure: Mystery
    {0x0100A0902789A000ULL,0}, // SpongeBob SquarePants: Titans of the Tide
    {0x0100A18021FCC000ULL,0}, // Deer & Boy
    {0x0100A3E0268AA000ULL,0}, // Cleaning Up!
    {0x0100A500257A4000ULL,0}, // Dungeon Clawler
    {0x0100A520279F8000ULL,0}, // Our Metal Bowl
    {0x0100A5C00D162000ULL,0}, // Cuphead
    {0x0100A6C0294D6000ULL,0}, // Captive
    {0x0100A760232D2000ULL,0,true}, // LEGO® Party! - Nintendo Switch™ 2 Edition
    {0x0100A8700BC2A000ULL,0}, // This War of Mine: Complete Edition
    {0x0100AAA02107C000ULL,0}, // Parcel Mania
    {0x0100AB001A960000ULL,0}, // Gothic II Complete Classic
    {0x0100AB5029FDA000ULL,0}, // Yummy Yummy Cook Book
    {0x0100AB60285D4000ULL,0}, // Is Today Another Day?
    {0x0100ABD026548000ULL,0}, // There's No Differences: Cake
    {0x0100AC502747C000ULL,0}, // Fairywood Survivors
    {0x0100ACE028048000ULL,0}, // Cozy Cat Cafe
    {0x0100ADB0259DA000ULL,0}, // Trash Goblin
    {0x0100AE6027516000ULL,0}, // Kamikaze Strike:FPV Drone
    {0x0100AEC026BE8000ULL,0}, // Overpowered 2 - Crux of Fate
    {0x0100AF9021B14000ULL,0}, // X-MAS Bubble Mania
    {0x0100B02026556000ULL,0}, // N.E.R.D
    {0x0100B03028974000ULL,0}, // Zumba - The Pharaoh's Marble Revenge
    {0x0100B0D027ECE000ULL,0}, // Protean fox
    {0x0100B11027658000ULL,0}, // Defender of the Crown: The Legend Returns
    {0x0100B1E024018000ULL,0}, // Zumba - Marble Jungle Adventure
    {0x0100B49025F78000ULL,0}, // GET FIT - Beach Boys
    {0x0100B5002568A000ULL,0}, // Prison Escape Simulator
    {0x0100B5D026A44000ULL,0}, // Carnival Heroes
    {0x0100B7102999A000ULL,0}, // Before Exit: Gas Station
    {0x0100B72025F74000ULL,0}, // GET FIT - Beach Girls
    {0x0100B88028710000ULL,0}, // Do You even Forklift?
    {0x0100B8B027164000ULL,0}, // Sesame Street: Friends & Fun
    {0x0100B9E023D0A000ULL,0}, // KLETKA
    {0x0100BAC029CCE000ULL,0}, // Hotel Tycoon
    {0x0100BAE027EFE000ULL,0}, // The Clubies
    {0x0100BAF0259CC000ULL,0}, // The Knights of the Cross
    {0x0100BAF027952000ULL,0}, // Neon Warfare: CyberArena
    {0x0100BB902537E000ULL,0}, // HORSE CLUB Ride West
    {0x0100BDB01A0E6000ULL,0x0100BDB01A0E7008ULL}, // EA SPORTS FC 24
    {0x0100BE40207CE000ULL,0}, // Cosmic Coop
    {0x0100BED0250A4000ULL,0}, // Graviators
    {0x0100BFA0295DC000ULL,0}, // Order Automatica
    {0x0100BFB027084000ULL,0}, // Smash it Wild
    {0x0100C0802516A000ULL,0}, // Korean Drone Flying Tour Wanju-gun
    {0x0100C1302870A000ULL,0}, // Hoversteppers
    {0x0100C32028780000ULL,0}, // Escape from Vlogger: Runaway
    {0x0100C3C015738000ULL,0}, // Fall Guys
    {0x0100C44027492000ULL,0}, // Stuck Together
    {0x0100C49025D3E000ULL,0}, // EA SPORTS FC™ 27
    {0x0100C51027CF0000ULL,0}, // Lost Lands: Stories about the Sorceress, the Prince and the Minotaur
    {0x0100C5D02982C000ULL,0}, // Black Flower
    {0x0100C6A0235D4000ULL,0}, // Devil Jam
    {0x0100C6F0279C0000ULL,0}, // Paperly
    {0x0100C7802833C000ULL,0}, // Tower Dominion
    {0x0100C87028A42000ULL,0}, // Zed and Zee
    {0x0100C8B023378000ULL,0}, // Countless Army
    {0x0100C970269E0000ULL,0}, // MotionRec
    {0x0100C98023684000ULL,0}, // Artifact Seekers
    {0x0100CA6018676000ULL,0}, // KUBO 3
    {0x0100CB70280D4000ULL,0}, // Death Attraction
    {0x0100CBB0287DA000ULL,0}, // Hotel Empire - Check Inn
    {0x0100CCD0139CA000ULL,0}, // Eternal Exodus
    {0x0100CD3010AE2000ULL,0}, // Crysis 3 Remastered
    {0x0100CD801CE5E000ULL,0}, // Balatro
    {0x0100CE40230C0000ULL,0}, // Pawsky
    {0x0100CE4026B60000ULL,0}, // Farming Camp
    {0x0100CEE0263A0000ULL,0}, // Greyhill Incident Re-probed Edition
    {0x0100CEE02801C000ULL,0}, // P.I.S. File
    {0x0100CF70241E8000ULL,0}, // Death Howl
    {0x0100CF80284A4000ULL,0}, // Angel Engine
    {0x0100D030284FA000ULL,0}, // Cornfield
    {0x0100D1200B940000ULL,0}, // Zombie Rollerz: The Last Ship
    {0x0100D280276A2000ULL,0}, // Find My Frogs
    {0x0100D2D009028000ULL,0}, // INSIDE
    {0x0100D2D0265AA000ULL,0}, // Spy Guy Europe
    {0x0100D400244D4000ULL,0}, // Kong: Survivor Instinct
    {0x0100D440269E8000ULL,0}, // Farming Simulator 26: Nintendo Switch™ Edition
    {0x0100D4900E82C000ULL,0}, // Metro 2033 Redux
    {0x0100D5D029712000ULL,0}, // Smash Cat
    {0x0100D700166F4000ULL,0}, // You All Know! Arm Tank Volley
    {0x0100D71004694000ULL,0}, // Minecraft
    {0x0100D7D027E06000ULL,0}, // Zombie Brawl Slayer
    {0x0100D80024146000ULL,0}, // Marupoyo: The Round Chick's Adventure
    {0x0100D860296F4000ULL,0}, // Rollick N' Roll
    {0x0100D930279D8000ULL,0,true}, // Cozy Grove: Camp Spirit – Nintendo Switch™ 2 Edition
    {0x0100D97024890000ULL,0}, // Tropicalia
    {0x0100D9C026438000ULL,0}, // Little Strays 2
    {0x0100D9D00F078000ULL,0}, // Task Force Ranger - Breakpoint
    {0x0100DC00283D2000ULL,0}, // Pixel Cross Stitch Color by Number: Miniatures
    {0x0100DCC028FC4000ULL,0}, // My Supermarket Simulator
    {0x0100DEB026A58000ULL,0}, // Kitchen Wars
    {0x0100DF2028998000ULL,0}, // Sky Reach
    {0x0100DF8027F52000ULL,0}, // The Stairwell
    {0x0100DFA027504000ULL,0}, // Grizzy and the Lemmings - Crazy Party
    {0x0100E04020D1E000ULL,0}, // Harvest Cafe
    {0x0100E0802750E000ULL,0}, // Mai: Child of Ages - Storms of Time
    {0x0100E0A01DD20000ULL,0}, // Beyond Good & Evil 20th Anniversary Edition
    {0x0100E1402792A000ULL,0}, // Verho - Curse of Faces
    {0x0100E280278F0000ULL,0}, // Floor 9
    {0x0100E390274B6000ULL,0}, // RACE: Rocket Arena Car Extreme
    {0x0100E3E027ACC000ULL,0}, // Cute Animals
    {0x0100E4E02402A000ULL,0}, // Machine Gun Fury
    {0x0100E62024012000ULL,0}, // Zumba - Galactic Marble Blast
    {0x0100E66010ADE000ULL,0}, // Crysis Remastered
    {0x0100E67012924000ULL,0x0100E67012925004ULL}, // The Witcher 3: Wild Hunt
    {0x0100E7902765A000ULL,0}, // The Last Case of John Morley
    {0x0100E7D02728A000ULL,0}, // Don't Mess With Bober
    {0x0100E8C025F6E000ULL,0}, // GET FIT – Men’s Fitness
    {0x0100E910103B4000ULL,0x0100E910103B5001ULL}, // Thronebreaker: The Witcher Tales
    {0x0100EAC027324000ULL,0}, // AereA
    {0x0100EB1028498000ULL,0}, // Hexara
    {0x0100ECF019C76000ULL,0}, // Magin: The Rat Project Stories
    {0x0100ED9024EB8000ULL,0}, // Outbound
    {0x0100EE4027D52000ULL,0}, // Die in the Dungeon
    {0x0100F0400E850000ULL,0}, // Metro: Last Light Redux
    {0x0100F04026692000ULL,0}, // Hidden Cats in Spooky Village
    {0x0100F16025C3C000ULL,0}, // Froggy Hates Snow
    {0x0100F18023E72000ULL,0}, // System Shock
    {0x0100F19006E04000ULL,0}, // LEGO The Incredibles
    {0x0100F1B026B30000ULL,0,true}, // Moomintroll: Winter's Warmth – Nintendo Switch™ 2 Edition
    {0x0100F2501DEB0000ULL,0}, // Nordic Ashes: The Complete Saga
    {0x0100F29026516000ULL,0}, // Minima
    {0x0100F2B023A26000ULL,0}, // The King is Watching
    {0x0100F2D0288F2000ULL,0}, // GET FIT - Furry Edition
    {0x0100F3E027A1C000ULL,0}, // Into the Slimy Mines
    {0x0100F7D0288F0000ULL,0}, // GET FIT - K-Pop Fitness
    {0x0100F7E00C70E000ULL,0}, // Hogwarts Legacy
    {0x0100F7F022830000ULL,0}, // What have you done, father?
    {0x0100F8600E21E000ULL,0}, // Overwatch 2
    {0x0100F960292C6000ULL,0}, // Pets Survivors
    {0x0100F98025BC0000ULL,0}, // Disney/Pixar Toy Story: Retro Roundup!
    {0x0100FA2019CEE000ULL,0}, // D-topia
    {0x0100FA5025B0A000ULL,0}, // Heavy Duty
    {0x0100FA5028606000ULL,0}, // Worldly: Country & Maps Quiz
    {0x0100FBD013AB6000ULL,0}, // SnowRunner
    {0x0100FC10255FC000ULL,0}, // Trials of Olympus
    {0x0100FCF0280DA000ULL,0}, // Tearscape
    {0x0100FE2020FFA000ULL,0}, // Bloons TD 6
    {0x0100FEC026AE0000ULL,0}, // Shalnor: Silverwind Saga 2
    {0x0100FF501DF18000ULL,0}, // True Fear: Forsaken Souls - Part 3
    {0x0100FFA0093E8000ULL,0x0100FFA0093E9002ULL}, // FIFA 19
};
struct Entry { uint64_t id; bool addon,local; };
template<class Read>
State classify(uint64_t id,State original,Read read){
    // Leave all fan-catalog decisions, including conflicts, to the installer.
    if(original!=State::NoCatalog&&original!=State::Unchecked)return original;
    auto end=std::end(titles);
    auto it=std::lower_bound(std::begin(titles),end,id,
        [](const Listing& item,uint64_t value){return item.game<value;});
    if(it==end||it->game!=id)return original;
    if(it->needsCheck)return State::OfficialCheck;
    if(!it->pack)return State::Official;
    // A storage record is evidence of local data, never of game settings.
    constexpr int page=16;
    Entry entries[page]{};
    for(int pos=0;pos<4096;){
        int count=read(id,pos,entries,page);
        if(count<0||count>page)return State::PackUnknown;
        for(int i=0;i<count;i++){
            const auto& e=entries[i];
            if(e.id==it->pack&&e.addon&&e.local)return State::PackDetected;
        }
        if(count<page)return State::PackAvailable;
        pos+=count;
    }
    return State::PackUnknown;
}
// These fingerprints identify the exact masagrator patches. Read only.
inline State wonder(const std::string& sd,const std::string& version){
    const bool first=version=="1.1.0";
    if(!first&&version!="1.2.0"&&version!="1.2.1")return State::WonderVersion;
    const auto name=first?"CDD6A04E8603C221AAF2A7060550B3581B96EF38000000000000000000000000.ips":
                          "FF773E90972D544EB79406EAA65396D53C43EFB9000000000000000000000000.ips";
    const auto digest=first?"a6b621c401e741ea2f64d3aee2b3949cb21f6b4a3dcb27d0319489ced063c82a":
                            "64770bba10ae619d819f09ca1e1869e188b59b1b729a02bf6e23e5c2dc480dbc";
    const auto path=sd+"/atmosphere/exefs_patches/SuperMarioBrosWonderPL/"+name;
    struct stat st{};
    if(installer::info(path,st)||!S_ISREG(st.st_mode)||st.st_size!=23||!installer::initCrypto())
        return State::WonderPatch;
    std::vector<unsigned char> buffer(32);
    uint64_t bytes=0;
    auto go=[](uint64_t){return true;};
    return installer::checkFile(path,{digest,23},bytes,buffer,go)?State::WonderDetected:State::WonderPatch;
}
inline bool known(State s){
    if(s==State::WonderVersion||s==State::WonderPatch||s==State::WonderDetected)return true;
    return s==State::Official||s==State::OfficialCheck||s==State::PackAvailable||s==State::PackDetected||s==State::PackUnknown;
}
#ifdef __SWITCH__
inline int readMeta(uint64_t id,int pos,Entry* out,int size){
    NsApplicationContentMetaStatus entries[16]{};
    s32 count=0;
    if(size!=16||R_FAILED(nsListApplicationContentMetaStatus(id,pos,entries,size,&count))||
       count<0||count>size)return -1;
    for(int i=0;i<count;i++){
        const auto& e=entries[i];
        out[i]={e.application_id,e.meta_type==NcmContentMetaType_AddOnContent,
            e.storageID==NcmStorageId_BuiltInUser||e.storageID==NcmStorageId_SdCard};
    }
    return count;
}
#endif
}
