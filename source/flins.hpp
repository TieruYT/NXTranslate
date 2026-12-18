#pragma once
// EU/US Switch 1 titles checked against TitleDB PL. No downloaded executable patches.
namespace localpl {
constexpr Profile oddworld{"01005E700ABB8000","Data/Managed/Metadata/global-metadata.dat",Kind::Oddworld};
constexpr Profile oddworldRoot{"01005E700ABB8000","Managed/Metadata/global-metadata.dat",Kind::Oddworld};
constexpr Profile probes[]={
    {"01000EC013EB0000","Data/resources.assets",Kind::Probe}, // Autonauts
    {"01007900080B6000","Data/resources.assets",Kind::Probe}, // Bomber Crew
    {"010022700E7D6000","Data/resources.assets",Kind::Probe}, // FAR Lone Sails
    {"0100434003C58000","Data/resources.assets",Kind::Probe}, // Firefighters The Simulation
    {"010031D013A4E000","Data/resources.assets",Kind::Probe}, // Happy Game
    {"0100ED90143F8000","Data/resources.assets",Kind::Probe}, // Harmony's Odyssey
    {"0100A0300D1A0000","Data/resources.assets",Kind::Probe}, // Hellmut The Badass From Hell
    {"010022A016250000","Data/resources.assets",Kind::Probe}, // Hokko Life
    {"010040900F032000","Data/resources.assets",Kind::Probe}, // Horse Farm
    {"01000CA004DCA000","Data/resources.assets",Kind::Probe}, // Human Fall Flat
    {"0100BF5006A7C000","Data/resources.assets",Kind::Probe}, // Layers of Fear Legacy
    {"010054600AC74000","Data/resources.assets",Kind::Probe}, // Lost Orbit Terminal Velocity
    {"0100ED9018B9E000","Data/resources.assets",Kind::Probe}, // My Fantastical Ranch
    {"0100D210177C6000","Data/resources.assets",Kind::Probe}, // Oddworld Soulstorm
    {"0100E5900F49A000","Data/resources.assets",Kind::Probe}, // Othercide
    {"01006FD0080B2000","Data/resources.assets",Kind::Probe}, // Overcooked 2
    {"0100F28011892000","Data/resources.assets",Kind::Probe}, // Overcooked! All You Can Eat
    {"010002100CDCC000","Data/resources.assets",Kind::Probe}, // Peaky Blinders Mastermind
    {"0100EC3012AAC000","Data/resources.assets",Kind::Probe}, // Replica
    {"0100EF200DA60000","Data/resources.assets",Kind::Probe}, // The Survivalists
    {"010095F010568000","Data/resources.assets",Kind::Probe}, // The Wanderer Frankenstein's Creature
};
constexpr const char* imports[]={
    "01008AF0160C4000", // A Boy and his Blob
    "01000EC013EB0000", // Autonauts
    "01007900080B6000", // Bomber Crew
    "0100DBF01000A000", // Burnout Paradise Remastered
    "01004AB00A260000", // Dark Souls Remastered
    "0100416004C00000", // DOOM
    "0100B1A00D8CE000", // DOOM Eternal
    "0100CDE00C87C000", // Ethan Meteor Hunter
    "010022700E7D6000", // FAR Lone Sails
    "0100EB600E914000", // Farming Simulator 20
    "0100434003C58000", // Firefighters The Simulation
    "01004200099F2000", // Fractured Minds
    "010032600C8CE000", // Goat Simulator
    "010031D013A4E000", // Happy Game
    "0100ED90143F8000", // Harmony's Odyssey
    "0100A0300D1A0000", // Hellmut The Badass From Hell
    "010022A016250000", // Hokko Life
    "010040900F032000", // Horse Farm
    "01000CA004DCA000", // Human Fall Flat
    "0100BF5006A7C000", // Layers of Fear Legacy
    "01009C8009026000", // LIMBO
    "010054600AC74000", // Lost Orbit Terminal Velocity
    "01000EB0181B0000", // McPixel 3
    "0100ED9018B9E000", // My Fantastical Ranch
    "0100D210177C6000", // Oddworld Soulstorm
    "0100E5900F49A000", // Othercide
    "01008D4007A1E000", // Outlast
    "0100DE70085E8000", // Outlast 2
    "01006FD0080B2000", // Overcooked 2
    "0100F28011892000", // Overcooked! All You Can Eat
    "010002100CDCC000", // Peaky Blinders Mastermind
    "01002EE00DC02000", // Railway Empire
    "0100EC3012AAC000", // Replica
    "0100EF200DA60000", // The Survivalists
    "010095F010568000", // The Wanderer Frankenstein's Creature
    "0100605008268000", // Titan Quest
};
}
