#ifndef MAP_H
#define MAP_H

#include "stdint.h"

// Bytes of map reveal mask kept for each level.
#define MAP_REVEAL_MASK_SIZE 0x800

extern char MapRevealMasks[];

void map_SaveLevelObjectState(void);
void map_SaveRevealMask(char *mask);

int32_t Map_PointSideOfLine(int32_t endX, int32_t endY, int32_t startX, int32_t startY, int32_t pointX, int32_t pointY);

int32_t Map_RegionVisible_cc08(int32_t endX, int32_t endY);

void map_stub(void);

void Map_RevealAroundPos(char *mask);
extern int32_t LevelRevealCounts[];

int32_t Map_FindCacheSlotById(int32_t id);

void Map_MoveCacheSlot(int32_t destination, int32_t source);

int32_t Map_GetGalacticMapIndex(int32_t id);

int32_t Map_FindFreeCacheSlot(int32_t fromTop);

int32_t Map_GetFreeCacheSlotCompact(void);

void Map_WorldToMapCoords(float x, float y, float *outU, float *outV, int32_t level);

void Map_DecompressMapImage(uint8_t *out, uint8_t *data, int32_t layer);

struct MapIcon {
    int16_t id;
    int16_t link;
    uint16_t flags;
    uint16_t textureId;
    int16_t frameIndex;
    int16_t labelTextId;
    int16_t labelItem;
    uint16_t labelWidth;
    uint16_t labelHeight;
    int16_t labelOffsetX;
    int16_t labelOffsetY;
    char unk16[2];
    float x;
    float y;
    float angle;
    int32_t active;
};

struct MapIconLink {
    char unk0[0x24];
    int16_t active;
    char unk26[2];
};

struct MapMissionLinks {
    char unk0[0x10];
    MapIconLink *links;
};

extern MapIcon *MapIconsByLevel[19];
extern int32_t MapUseAlternateLayer;
extern int32_t MapPanReset[];
extern MapMissionLinks MapLinks;
void Map_GetIconLabel(int32_t index, char *text);
void UpdateMissionDisplay(int32_t level, int32_t flag);

void Map_RegisterLevelObject(MobyInstance *moby, int32_t index);

int32_t Map_RegionVisible_d648(int32_t x, int32_t y, float worldX, float worldY, float worldZ);

extern int32_t MapRegionUnlockedDca8 __attribute__((section(".data")));
int32_t Map_RegionVisible_dca8(int32_t x, int32_t y);

extern int32_t MapRegionUnlockedD590 __attribute__((section(".data")));
int32_t Map_RegionVisible_d590(int32_t x, int32_t y, float worldX, float worldY, float worldZ);

void Map_MergeByMask(uint8_t *destination, uint8_t *setSource, uint8_t *clearSource, uint8_t *mask);

int32_t Map_UpdateZoomPan(void);
int32_t Map_ChooseCacheSlotToEvict(void);
int32_t Map_GetNextMapToPrefetch(void);
void Map_DecodeLayer(uint8_t *out, uint8_t *data, uint8_t *end, uint8_t *header);
void RefreshLevelMissionStatus(void);
void BuildGifTextureDma(void);
uint64_t QueuePifLoad(int32_t width, int32_t height, char *palette, char *pixels, int32_t clutVram, int32_t vram);

void Map_DecompressMapImage_Raw(uint8_t *out, uint8_t *data);

#endif
