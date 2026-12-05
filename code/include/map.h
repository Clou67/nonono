#ifndef MAP_H
#define MAP_H

#include "stdint.h"

struct Vec4;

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

void Map_DecompressMapImage(uint8_t *destination, uint8_t *controlStream, uint8_t *spanStream);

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
    int16_t id; // 0x00
    int16_t kind1;
    int32_t value1;
    int16_t kind2;
    char unk_0A[2];
    int32_t value2;
    uint16_t flags; // 0x10
    int16_t base;
    int16_t textIds[4];
    int32_t (*callback)(void *argument);
    void *argument;
    int16_t active; // 0x24: mission state
    int16_t result;
};

struct MapMissionLinks {
    char unk_00[0xC];
    int32_t available;
    MapIconLink *links;
};

int32_t MissionCond(int16_t kind, int32_t operand);
extern MapIconLink *MissionListsByLevel[20];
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
int32_t RefreshLevelMissionStatus(void);
void BuildGifTextureDma(void);
uint64_t QueuePifLoad(int32_t width, int32_t height, char *palette, char *pixels, int32_t clutVram, int32_t vram);

void Map_DecompressMapImage_Raw(uint8_t *out, uint8_t *data);



enum { MISSION_STATE_UNAVAILABLE = 0, MISSION_STATE_AVAILABLE = 1, MISSION_STATE_COMPLETE = 2 };
enum { MISSION_HIDE_WHEN_DONE = 1, MISSION_UNCOUNTED = 2, MISSION_NEEDS_VISIT = 4, MISSION_COMPLETE_TEXT = 0x523E };
int32_t CheckMission(int32_t *missionIds, int32_t *completedMask, int32_t *numbers, int32_t useSelectedIds);

void Map_DecompressMapImage_Rle(uint8_t *destination, uint8_t *controlStream, uint8_t *spanStream);


void DrawMapFrame_Part2(Vec4 *position);

#endif
