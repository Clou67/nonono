#ifndef WAD_H
#define WAD_H

#include "stdint.h"

// Where a file lives on the disc: start sector and length in sectors.
struct WadEntry {
    int32_t offset;
    int32_t length;
};

// Disc sectors of one npc scene's chunks; chunk i spans [i, i + 1). Where the
// PAL table starts is known, the split of the rest of the 0x250 bytes is a guess.
struct NpcSceneSectors {
    int32_t chunkSectors[71];       // 0x000
    int32_t palChunkSectors[77];    // 0x11C
};

// The disc table of contents (DL g_wad.misc; Wrench RacWadInfo, whose offsets match);
// only the entries known so far.
struct BootAssets {
    int32_t version;                    // 0x0000
    int32_t headerSize;                 // 0x0004
    WadEntry debugFont;             // 0x0008
    WadEntry savegame;              // 0x0010
    char unk_18[0xF8 - 0x18];
    WadEntry miscAnimations[20]; // 0x00F8
    char unk_198[8];
    WadEntry vendorSpeech[37]; // 0x01A0
    WadEntry controlsHelpLeft[6];   // 0x02C8: per language
    WadEntry controlsHelpRight[6];  // 0x02F8
    char unk_328[0x4F8 - 0x328];
    WadEntry frontbin;              // 0x04F8
    char unk_500[0x8B8 - 0x500];
    WadEntry mapArchivesShifted[19]; // 0x08B8: per level, the images with the map-o-matic overlay
    char unk_950[0xF00 - 0x950];
    int32_t qwarkSpeech[40][6]; // 0x0F00
    WadEntry startupArchive; // 0x12C0
    WadEntry spaceships[4];         // 0x12C8
    WadEntry spaceScenes[10];       // 0x12E8 (Wrench anim_looking_thing_2[20]: NTSC then PAL)
    WadEntry palSpaceScenes[10];    // 0x1338
    WadEntry spacePlates[6];        // 0x1388
    WadEntry transition;            // 0x13B8
    WadEntry spaceSpeech[36]; // 0x13C0
    char unk_14E0[0x18];
    WadEntry hudHeader;             // 0x14F8
    WadEntry hudBanks[5];           // 0x1500
    WadEntry allText;               // 0x1528
    WadEntry weaponScenes[14];      // 0x1530 (Wrench things[28]: NTSC then PAL)
    WadEntry palWeaponScenes[14];   // 0x15A0
    WadEntry animationTable; // 0x1610
    union {
        WadEntry helpgirlSpeech[62]; // 0x1618
        struct {
            char unk_1618[0x90];
            WadEntry creditsSlides[20];    // 0x16A8: NTSC
            WadEntry palCreditsSlides[20]; // 0x1748
        };
    };
    WadEntry infobotMovies[19]; // 0x1808
    WadEntry palInfobotMovies[19]; // 0x18A0
    WadEntry specialMovies[12]; // 0x1938
    WadEntry palSpecialMovies[12]; // 0x1998
    char unk_19F8[0x30];
    WadEntry helpMovies[5]; // 0x1A28
    WadEntry palHelpMovies[5]; // 0x1A50
    char unk_1A78[0x2968 - 0x1A78];
    WadEntry soundBank;             // 0x2968 IOP sound bank archive
    WadEntry gameplayNtsc;          // 0x2970
    WadEntry gameplayPal;           // 0x2978
    char unk_2980[8];
    WadEntry bindataSpeech[36]; // 0x2988
    int32_t musicTracks[21]; // 0x2AA8
    NpcSceneSectors scenes[1];  // 0x2AFC; count unknown
};

extern BootAssets bootAssets;

#endif
