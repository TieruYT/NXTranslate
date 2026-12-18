#pragma once
// Original files stay upstream. Pin both the revision and each binary digest.
namespace language {
constexpr char Base[]="https://raw.githubusercontent.com/masagrator/PLSwitchPatches/1855c42a34cfdbec5d83d86d836cc474aaf3636b";
constexpr unsigned char Burnout100[29]={
    0x49,0x50,0x53,0x33,0x32,0x00,0x0B,0x20,0x14,0x00,0x04,0x60,0x02,0x80,0x52,0x00,
    0x0B,0x20,0x24,0x00,0x04,0x60,0x02,0x80,0x52,0x45,0x45,0x4F,0x46
};
constexpr unsigned char Doom14[89]={
    0x49,0x50,0x53,0x33,0x32,0x01,0xE1,0x6D,0x28,0x00,0x04,0xA1,0xD3,0x00,0xF0,0x01,
    0xE1,0x6D,0x2C,0x00,0x04,0x21,0xB8,0x2D,0x91,0x01,0xE1,0x6D,0x40,0x00,0x04,0x61,
    0x3E,0x00,0xF0,0x01,0xE1,0x6D,0x44,0x00,0x04,0x21,0xC0,0x02,0x91,0x01,0xE1,0x6D,
    0x6C,0x00,0x04,0xA1,0xD3,0x00,0xF0,0x01,0xE1,0x6D,0x70,0x00,0x04,0x21,0xB8,0x2D,
    0x91,0x01,0xE1,0x6D,0x84,0x00,0x04,0x61,0x3E,0x00,0xF0,0x01,0xE1,0x6D,0x88,0x00,
    0x04,0x21,0xC0,0x02,0x91,0x45,0x45,0x4F,0x46
};
struct File {const char* name; unsigned size; const char* sha; const char* path; const unsigned char* embedded=nullptr;};
struct Profile {const char* id; const char* version; File files[2];};
inline bool offline(const Profile& p){return p.files[0].embedded!=nullptr;}
constexpr Profile profiles[]={
    // Burnout Paradise Remastered 1.0.0 (verified on Switch, offline)
    {"0100DBF01000A000","1.0.0",{
        {"74570FA2709ED714006CD65C42A97DC6FC56FDCE000000000000000000000000.ips",29,"89562126845d352b0c0258101e566855f42c0cf73b80d419cd28360b2eaa56cc",
         "",Burnout100}
    }},
    // DOOM (2017) 1.4 (verified on Switch with PL text & dubbing, offline)
    {"0100416004C00000","1.4",{
        {"2847991952B3D7ABD228624FCD3B077900000000000000000000000000000000.ips",89,"2dc8b65324ac0fc3c319cc38095ca75921952bb325201535c729ab5c13adb9e8",
         "",Doom14}
    }},
    // Civilization VI 1.2.2
    {"010044500C182000","1.2.2",{
        {"199E91FC40CB4F7D335EE223EB6F7005625151A1000000000000000000000000.ips",48,"e3bc39551ccbe65915a2f1f46c04719c551144610a4d225bf2894a0053ec940c",
         "Civilization%20VI%201.2.2/exefs_patches/CivVI-PL/199E91FC40CB4F7D335EE223EB6F7005625151A1000000000000000000000000.ips"}
    }},
    // Divinity II 1.0.5
    {"010027400CDC6000","1.0.5",{
        {"5154AB79261CD9C6CB06EB854F9D44BC1E462336000000000000000000000000.ips",34,"3e21625a09adfa33b82c8591ce00f620a708225ad4d6515acd5b97d30bfc1982",
         "Divinity%20II%201.0.5/exefs_patches/DivinityIIPL/5154AB79261CD9C6CB06EB854F9D44BC1E462336000000000000000000000000.ips"}
    }},
    // Hotline Miami 1.0.3
    {"0100D0E00E51E000","1.0.3",{
        {"68562FB79826AFC7932C2F23D831185B9F0CC6B6000000000000000000000000.ips",21,"9de8fca7181afb6d90557bed1a83f7f3ccee57ff3ac31711d73cf8be2f4ad0c2",
         "Hotline%20Miami%201.0.3/exefs_patches/HotlinePL/68562FB79826AFC7932C2F23D831185B9F0CC6B6000000000000000000000000.ips"},
        {"804979AA6E79AEC4EECB415083719732C817E491000000000000000000000000.ips",23,"c8b6ce951e08bf375c70ddc4ec6cfc74a8ccaddebded75f0c0dd4a93206f02cf",
         "Hotline%20Miami%201.0.3/exefs_patches/HotlinePL/804979AA6E79AEC4EECB415083719732C817E491000000000000000000000000.ips"}
    }},
    // Mages of Mystralia 1.0.1
    {"0100549008C9C000","1.0.1",{
        {"DE32B7731B63FE48BE0FD297041ADF64.ips",44,"16640cfc5d6e0848854e447254cba068b86be9d644a56810300346b8f6a54686",
         "Mages%20of%20Mystralia%201.0.1/exefs_patches/MagesPL/DE32B7731B63FE48BE0FD297041ADF64.ips"}
    }},
    // Serial Cleaner 1.0.1
    {"0100818008004000","1.0.1",{
        {"499F2422D2B62E42A43B77B9FF163276.ips",44,"ede66e37eaa780c51788736626669a3137fac1f87d67fda8245bec1ebb120e5b",
         "Serial%20Cleaner%201.0.1/exefs_patches/SerialCleanerPOL/499F2422D2B62E42A43B77B9FF163276.ips"}
    }},
    // Sniper Elite V2 1.0.5
    {"0100BB000A3AA000","1.0.5",{
        {"B61F280560A937D2D9BA13B6F3ED8786.ips",22,"18098dc9c195f6827dd18661fe409f4839710e2c8937bf6edc22155540025500",
         "Sniper%20Elite%20V2%201.0.5/exefs_patches/SniperPOL/B61F280560A937D2D9BA13B6F3ED8786.ips"}
    }},
    // Torchlight II 1.0.3
    {"010090400D366000","1.0.3",{
        {"36889440933F9B5F5BD34E9C9077D58F6043DC05000000000000000000000000.ips",20,"e0d4a450e1838d17cb0d3a16e8138db83a598800b2458e3c70dc28224342410c",
         "Torchlight%20II%201.0.3/exefs_patches/TorchlightPL/36889440933F9B5F5BD34E9C9077D58F6043DC05000000000000000000000000.ips"}
    }},
    // Wolfenstein II 1.2
    {"01009040091E0000","1.2",{
        {"F2FE5EF877839F4F9334388D278366B2.ips",22,"2c4dda2db12145cb520ad0518e60862138e8b506ad27fe4e0f728aa4ac3f12d4",
         "Wolfenstein%20II%201.2/exefs_patches/Wolf2PL/F2FE5EF877839F4F9334388D278366B2.ips"}
    }}
};
}
