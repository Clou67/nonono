#ifndef MAP_H
#define MAP_H

// Bytes of map reveal mask kept for each level.
#define MAP_REVEAL_MASK_SIZE 0x800

extern char MapRevealMasks[];

void map_SaveLevelObjectState(void);
void map_SaveRevealMask(char *mask);

int Map_PointSideOfLine(int endX, int endY, int startX, int startY, int pointX, int pointY);

int Map_RegionVisible_cc08(int endX, int endY);

void map_stub(void);

void Map_RevealAroundPos(char *mask);
extern int LevelRevealCounts[];

int Map_FindCacheSlotById(int id);

void Map_MoveCacheSlot(int destination, int source);

int Map_GetGalacticMapIndex(int id);

int Map_FindFreeCacheSlot(int fromTop);

int Map_GetFreeCacheSlotCompact(void);

void Map_WorldToMapCoords(float x, float y, float *outU, float *outV, int level);

void Map_DecompressMapImage(unsigned char *out, unsigned char *data, int layer);

struct MapIcon {
    short id;
    short link;
    unsigned short flags;
    unsigned short textureId;
    short frameIndex;
    short labelTextId;
    short labelItem;
    unsigned short labelWidth;
    unsigned short labelHeight;
    short labelOffsetX;
    short labelOffsetY;
    char unk16[2];
    float x;
    float y;
    float angle;
    int active;
};

struct MapIconLink {
    char unk0[0x24];
    short active;
    char unk26[2];
};

struct MapMissionLinks {
    char unk0[0x10];
    MapIconLink *links;
};

extern MapIcon *MapIconsByLevel[19];
extern int MapUseAlternateLayer;
extern int MapPanReset[];
extern MapMissionLinks MapLinks;
void Map_GetIconLabel(int index, char *text);
void UpdateMissionDisplay(int level, int flag);

void Map_RegisterLevelObject(MobyInstance *moby, int index);

int Map_RegionVisible_d648(int x, int y, float worldX, float worldY, float worldZ);

extern int MapRegionUnlockedDca8 __attribute__((section(".data")));
int Map_RegionVisible_dca8(int x, int y);

extern int MapRegionUnlockedD590 __attribute__((section(".data")));
int Map_RegionVisible_d590(int x, int y, float worldX, float worldY, float worldZ);

void Map_MergeByMask(unsigned char *destination, unsigned char *setSource, unsigned char *clearSource, unsigned char *mask);

int Map_UpdateZoomPan(void);
int Map_ChooseCacheSlotToEvict(void);
int Map_GetNextMapToPrefetch(void);
void Map_DecodeLayer(unsigned char *out, unsigned char *data, unsigned char *end, unsigned char *header);
void RefreshLevelMissionStatus(void);
void BuildGifTextureDma(void);
unsigned long QueuePifLoad(int width, int height, char *palette, char *pixels, int clutVram, int vram);

void Map_DecompressMapImage_Raw(unsigned char *out, unsigned char *data);

#endif
