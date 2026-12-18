#pragma once
#include "batch.hpp"

// Advisory only. Never change selection, version checks or update eligibility.
// The hash covers the full manifest including title ID and all file digests.
// Empty version is a package note, never a test result. See COMPATIBILITY.md.
namespace compatibility {
enum class Kind { Started, Issue, Note };
struct Record {
    const char *id,*manifest,*version;
    Kind kind;
    const char *pl,*en;
};
inline constexpr Record records[]={
    // Super Mario 3D World + Bowser's Fury
    {"010028600EBDA000","12a0760d54c2753d259bbc6906df72fb2327050bfc3bc0360b5b20446836a7b1",
     "1.2.2",Kind::Started,"Start gry po polsku na Switchu","Started in Polish on Switch"},
    // New Super Mario Bros. U Deluxe
    {"0100EA80032EA000","b1eeae0856261bdd8df0faf73fd6345c674fd371e3684592902cd5b43e3a0f60",
     "1.0.2",Kind::Started,"Start gry po polsku na Switchu","Started in Polish on Switch"},
    // Animal Crossing: New Horizons
    {"01006F8002326000","6d3f5bebf0ae646a297944c90da44bc5453f0b3fccd31617044548df8bfd64d4",
     "3.0.1",Kind::Started,"Start gry po polsku na Switchu","Started in Polish on Switch"},
    // Super Mario Galaxy 2
    {"0100FD8022DAA000","3bfac2bbe1144f1c149ceffda839c8825f513956e0abe5745e06ccef45806aba",
     "1.3.1",Kind::Started,"Start gry po polsku na Switchu","Started in Polish on Switch"},
    // Chained Echoes
    {"0100C510166F0000","5180871e775c5e47fafb1fce38069c6c02216ba311e804d2c70bdb3e83f61a25",
     "1.1.7",Kind::Issue,"Zgłoszono czarny ekran","Black screen reported"},
    // Bluey's Quest for the Gold Pen
    {"0100EF802631A000","a714635b05b676f36dcc81a9ac9f7ccdd1e4108d5acca666657faec99711f51a",
     "1.0.4",Kind::Issue,"Zgłoszono błąd uruchamiania","Startup failure reported"},
    // Chained Echoes
    {"0100C510166F0000","5180871e775c5e47fafb1fce38069c6c02216ba311e804d2c70bdb3e83f61a25",
     "",Kind::Note,"Aktualizacja gry, bez DLC","Update the game, no DLC"},
    // Dragon Quest XI S
    {"01006C300E9F0000","3f1dfa4188cda822ec021148bd8f05c74d1fa0a5b6c41076cfecd691763e12f0",
     "",Kind::Note,"Definitive Edition, English","Definitive Edition, English"},
    // Game Center CX Arino's Challenge 1+2 Replay
    {"0100FE701B48E000","819f64ede01fe688aa6a3e717990aab4a15b88bfa50718f24278ba1dcb03272d",
     "",Kind::Note,"Wydanie japońskie, baza v0","Japan, base release v0"},
    // Octopath Traveler II
    {"0100A3501946E000","c7bb26e4a111e1008dca5e4dcc56bdfb6cd268816fee620a350ce50134c40ca9",
     "",Kind::Note,"Ustaw język English","Set game language to English"},
    // Pikmin 3 Deluxe
    {"0100F4C009322000","aeac5660ca51117dd26c6613a00dffbf9c7e175decb081418c20aac169c490c6",
     "",Kind::Note,"W opisie 1.1.3 • English","Readme lists 1.1.3 • English"},
    // Pikmin 4
    {"0100B7C00933A000","b6357056d025c13b690be1d60194443eac49ffb3f5c477e0d9211a9b143482e0",
     "",Kind::Note,"W opisie 1.1.1 • English","Readme lists 1.1.1 • English"},
    // Princess Peach: Showtime!
    {"01007A3009184000","7fe5cb1b8596eab18ed2dbe0f0079f57a60203b91d77147017cad97d4f7485c5",
     "",Kind::Note,"W opisie 1.0.0 • English","Readme lists 1.0.0 • English"},
    // Super Mario Party Jamboree
    {"0100965017338000","0e64e11b6372c48289d6fe292d47cb9721fa30588c0cea806f24a6cbe619d4df",
     "",Kind::Note,"Autor podaje 1.1.x • English","Author lists 1.1.x • English"},
    // Trails in the Sky 1st Chapter
    {"01002C9022770000","544e9ed2b49dcb79dac92f520d2f2ac7abeca5b186fd62deae018858f09ac473",
     "",Kind::Note,"Wymaga aktualizacji gry","Game update required"},

};
inline const Record* lookup(const batch::Item& row){
    const Record* note=nullptr;
    for(const auto& record:records){
        if(row.id!=record.id||row.manifest!=record.manifest)continue;
        if(!record.version[0])note=&record;
        else if(row.version==record.version)return &record;
    }
    return note;
}
}
