#ifndef TFRAG_H
#define TFRAG_H

#include "stdint.h"

#include "moby.h"
#include "vuchain.h"

// A tfrag (field names from the PS3 project, PS2 offsets). Positions are fixed point.
struct Tfrag {
    BSphere bSphere;
    char *data;                     // 0x10: relocated by ParseTfrag
    char unk14[8];
    uint16_t gifOffset;       // 0x1C: of the first TfragGifDef in data
    char unk1E[0xA];
    uint8_t gifCount;         // 0x28
    char unk29[0xC];
    // Set when no point light is left on it.
    char dir_lights_upd;
    // Four 4-bit point light slots, 0xF is empty.
    uint16_t point_lights;
    char unk38[2];
    // Occlusion bit as (byte << 8) | mask, or OCCL_NONE.
    uint16_t occlIndex;
    char unk3C;
    // The tfrag's id in the gameplay file's occlusion mapping.
    uint8_t occlId;
    char unk3E[2];
};

// Start of the level's tfrag data.
struct TfragHeader {
    int32_t tfragOffset;    // 0x00: from the header
    int32_t count;          // 0x04
    float lodDist;      // 0x08
};

// A tfrag texture's GIF register block before ParseTfrag fills in its GS register words.
struct TfragGifDef {
    int32_t texIndex;       // 0x00
    int32_t unk_04[3];
    int32_t mipDist;        // 0x10
    int32_t filter;         // 0x14
    int32_t unk_18[2];
    int32_t clampU;         // 0x20
    int32_t clampV;         // 0x24
    int32_t unk_28[10];
};

// A draw in a tfrag's DMA packet. Its texture is picked by stash_index.
struct TfragDraw {
    // GS texture address bits of the base texture.
    uint32_t base_tex;
    uint8_t pad_04[0x1F];
    uint8_t stash_index;
    uint8_t pad_24[0xC];
    // GS texture address bits of the mipmap level.
    uint32_t mip_tex;
    uint8_t pad_34[0x1C];
};

// A run of draws whose GS texture addresses need patching.
struct TfragGifGroup {
    TfragDraw *draws;
    int32_t count;
};

#define TFRAG_GS_LOC_MAX 192
#define TFRAG_GIF_GROUP_MAX 128

extern Tfrag *Tfrags;
extern int32_t TfragsCnt;

extern GsTextureLoc TfragGsLocStash[TFRAG_GS_LOC_MAX];
// Groups to patch, ended by a group with no draws.
extern TfragGifGroup TfragGifRectify[TFRAG_GIF_GROUP_MAX];
extern char TfragSprStash[0x400];
// Distances at which the tfrag level of detail changes, and the same scaled to fixed point.
extern float TfragDists[];
extern int32_t TfragIntDists[];
// Constants for the tfrag VU1 program. SetTfragDists rebuilds them.
extern float TfragSetupConsts[4][4];
// Chain packet that opens the tfrag DMA stage.
extern Vu1ChainCursor TfragVu1Marker;
extern int32_t TfragGsMax;

void TfragProc(void);
void ComputeTfragTextureUsage(void);
int32_t BuildTfragTextureDma(int32_t gsLocation);
void SetTfragDists(void);
void DmaTfragTextures(void);
void PatchTfragGifs(void);
void DrawTfrag(void);

void LightTfrags(void *sprStash);

#endif
