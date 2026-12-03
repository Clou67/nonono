#ifndef TIE_H
#define TIE_H

#include "stdint.h"

#include "moby.h"
#include "vuchain.h"

// A tie instance (field names from the PS3 project, PS2 offsets).
struct TieInstance {
    BSphere bSphere;
    struct TieMatrix *matrix;
    float drawDist;
    // The occlusion id from the gameplay file, then its occlusion bit as (byte << 8) | mask.
    uint16_t occlIndex;
    uint8_t tieClass;
    // Set when no point light is left on it.
    char dir_lights_upd;
    uint16_t dirLights;
    // Four 4-bit point light slots, 0xF is empty.
    uint16_t point_lights;
};

// A draw in a tie class's DMA packets. Its texture is picked by stash_index.
struct TieDraw {
    // GS texture address bits of the base texture.
    uint32_t base_tex;
    uint8_t pad_04[0x1C];
    // GS texture address bits of the mipmap level.
    uint32_t mip_tex;
    uint8_t pad_24[0xF];
    uint8_t stash_index;
    uint8_t pad_34[0x1C];
};

// One entry of a tie class's packet list (offset relocated by ParseTieClass).
struct TiePacket {
    int32_t offset;
    char pad_04[0xC];
};

// A tie class (RC1 layout; DL's TieClass differs).
struct TieClass {
    TiePacket *packets[3];
    int32_t vert_norms;
    uint8_t pad_10[0x10];
    uint8_t packet_cnt[3];
    uint8_t draw_cnt;
    // Bit 3 hides the class from the current draw pass.
    int16_t mode_bits;
    uint16_t instance_cnt;
    TieInstance *instances;
    TieDraw *draws;
    BSphere bsphere;
    float scale;
    uint8_t pad_44[2];
    uint16_t class_slot;
    float mip_dist;
};

#define TIE_CLASS_MAX 128
#define TIE_GS_LOC_MAX 256
#define TIE_CLASS_HIDDEN 8

// A tie instance's transform (w of the rows: inverse row lengths, then the class scale),
// followed by its vertex colours.
struct TieMatrix {
    Mtx4 mtx;
    char unk40[0x100];
    char colors[0x80];
};

extern TieInstance *TieInstances;
extern TieMatrix *TieMatrices;
extern int32_t TieCnt;
extern float TieDrawDist;
extern TieInstance *TieInstanceEnd;

extern int32_t TieClassIndex;
extern TieClass *TieClasses[TIE_CLASS_MAX];
extern GsTextureLoc TieGsLocStash[TIE_GS_LOC_MAX];
// Classes whose GS texture addresses need patching, ended by a negative value.
extern int32_t TieClassRectify[TIE_CLASS_MAX];
extern char TieSprStash[0x400];
// The draw pass that handles the odd classes keeps its own copies of the three above.
extern GsTextureLoc TieGsLocStashOdd[TIE_GS_LOC_MAX];
extern int32_t TieClassRectifyOdd[TIE_CLASS_MAX];
extern char TieSprStashOdd[0x400];
// Closes the tie chain packet.
extern uint8_t TieChainEnd[0x20];
// Chain packet that opens the tie DMA stage.
extern Vu1ChainCursor TieVu1Marker;
extern int32_t TieGsMax;

void TieProc(void);
int32_t BuildTieTextureDma(int32_t gsLocation);
void LightTies(void *sprStash);
void DmaTieTextures(void);
void PatchTieGifs(void);
void UpdateTieTextures(void);
void RefreshTieLights(void);
void DrawTie(void);
void DrawTiesEx(void);

#endif
