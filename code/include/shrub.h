#ifndef SHRUB_H
#define SHRUB_H

#include "stdint.h"

#include "moby.h"
#include "vuchain.h"

// A shrub instance (DL's PS2 layout).
struct ShrubInstance {
    BSphere bSphere;
    float draw_dist;
    char pad[2];
    char flags;
    uint8_t bboard_dist;
    int16_t index;
    uint8_t s_class;
    // Set when no point light is left on it.
    char dir_lights_upd;
    uint16_t dir_lights;
    // Four 4-bit point light slots, 0xF is empty.
    uint16_t point_lights;
};

// Impostor drawn in place of a far shrub.
struct ShrubBillboard {
    float fade_dist;
    float width;
    float height;
    float z_ofs;
    uint64_t tex_1[2];
    uint64_t tex_0[2];
    uint64_t mip_1[2];
};

// One DMA packet of a shrub class: data and its size in bytes.
struct ShrubPacket {
    void *data;
    int32_t size;
};

// A shrub class, followed by its packets.
struct ShrubClass {
    BSphere bSphere;
    float mip_dist;
    int16_t mode_bits;
    int16_t instance_cnt;
    ShrubInstance *instances;
    ShrubBillboard *billboard;
    float scale;
    int16_t o_class;
    int16_t s_class;
    int16_t packet_cnt;
    int16_t pad;
    int32_t *palette;
    int32_t pad_i;
    int16_t drawn_cnt;
    int16_t scis_cnt;
    int16_t bboard_cnt;
    int16_t pad_s[3];
    ShrubPacket packets[0];
};

// Header of the draw list in a shrub packet, 0x10 bytes into its data.
struct ShrubDrawList {
    int32_t draw_cnt;
    // Quadwords between this header and the first draw.
    int32_t skip_qwords;
    int32_t pad[2];
};

// A draw in a shrub packet. Its texture is picked by stash_index.
struct ShrubDraw {
    uint8_t pad_00[0x13];
    uint8_t stash_index;
    uint8_t pad_14[0xC];
    // GS texture address bits of the mipmap level and of the base texture.
    uint32_t mip_tex;
    uint8_t pad_24[0xC];
    uint32_t base_tex;
    uint8_t pad_34[0xC];
};

#define SHRUB_CLASS_MAX 96
#define SHRUB_GS_LOC_MAX 256
#define SHRUB_GIF_RECTIFY_MAX 64

extern ShrubInstance *ShrubInstances;
extern ShrubInstance *ShrubInstanceEnd;

extern ShrubClass *ShrubClasses[SHRUB_CLASS_MAX];
extern GsTextureLoc ShrubGsLocStash[SHRUB_GS_LOC_MAX];
// Class indices whose GS texture addresses need patching, ended by a negative value.
extern int32_t ShrubGifRectify[SHRUB_GIF_RECTIFY_MAX];
extern char ShrubSprStash[0x400];
// Chain packet that opens the shrub DMA stage.
extern Vu1ChainCursor ShrubVu1Marker;
extern int32_t ShrubGsMax;

void ShrubProc(void);
int32_t BuildShrubTextureDma(int32_t gsLocation);
void DmaShrubTextures(void);
void PatchShrubGifs(void);
void DrawShrub(void);

void LightShrubs(void *sprStash);

#endif
