#include "stdint.h"
#include "pad.h"
#include "common.h"
#include "draw.h"
#include "debug.h"
#include "libc.h"
#include "font.h"
#include "hud.h"
#include "vuchain.h"
#include "pause.h"
#include "map.h"
#include "npc.h"
#include "help.h"
#include "gameglobals.h"
#include "hero.h"
#include "mathfunc_inline.h"
#include "fastfunc.h"
#include "wad.h"
#include "stash.h"
#include "music.h"

// map.cpp's small data, in retail order.
char MapLevelTimerLabel0[] __attribute__((section(".sdata"))) = "map level 0";
char MapLevelTimerLabel1[] __attribute__((section(".sdata"))) = "map level 1";
char MapLevelTimerLabel2[] __attribute__((section(".sdata"))) = "map level 2";
char MapLevelTimerLabel3[] __attribute__((section(".sdata"))) = "map level 3";
char MapLevelTimerLabel4[] __attribute__((section(".sdata"))) = "map level 4";
char MapLevelTimerLabel5[] __attribute__((section(".sdata"))) = "map level 5";
char MapLevelTimerLabel6[] __attribute__((section(".sdata"))) = "map level 6";
char MapLevelTimerLabel7[] __attribute__((section(".sdata"))) = "map level 7";
char MapLevelTimerLabel8[] __attribute__((section(".sdata"))) = "map level 8";
char MapLevelTimerLabel9[] __attribute__((section(".sdata"))) = "map level 9";
char MapLevelTimerLabel10[] __attribute__((section(".sdata"))) = "map level 10";
char MapLevelTimerLabel11[] __attribute__((section(".sdata"))) = "map level 11";
char MapLevelTimerLabel12[] __attribute__((section(".sdata"))) = "map level 12";
char MapLevelTimerLabel13[] __attribute__((section(".sdata"))) = "map level 13";
char MapLevelTimerLabel14[] __attribute__((section(".sdata"))) = "map level 14";
char MapLevelTimerLabel15[] __attribute__((section(".sdata"))) = "map level 15";
char MapLevelTimerLabel16[] __attribute__((section(".sdata"))) = "map level 16";
char MapLevelTimerLabel17[] __attribute__((section(".sdata"))) = "map level 17";
char MapLevelTimerLabel18[] __attribute__((section(".sdata"))) = "map level 18";
int32_t MapUseAlternateLayer __attribute__((section(".sdata"))) = 0;
int32_t MapSdata15FDFC __attribute__((section(".sdata"))) = 0;
char MapSourceFileName[] __attribute__((section(".sdata"))) = "map.cpp";
int32_t MapSdata15FE08[4] __attribute__((section(".sdata"))) = {(int32_t)0x80000000, 0, (int32_t)0x80AFFFFF, 0x00AFFFFF};
float MapShipIconWidth __attribute__((section(".sdata"))) = 100.0f;
float MapShipIconHeight __attribute__((section(".sdata"))) = 220.0f;
float MapVehicleIconWidth __attribute__((section(".sdata"))) = 100.0f;
float MapVehicleIconHeight __attribute__((section(".sdata"))) = 300.0f;
float MapWideIconWidth __attribute__((section(".sdata"))) = 300.0f;
float MapWideIconHeight __attribute__((section(".sdata"))) = 300.0f;
int32_t MapSdata15FE30[2] __attribute__((section(".sdata"))) = {0, 0};
// "%d" and "error", still carved as raw data.
extern char MapIconLabelFormat[];
extern char MapIconLabelError[];

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", map_LoadPlanetMap);

void Map_OnPauseMenuOpen(void)
{
    map_stub();
    UpdateMissionDisplay(Map.level, 1);

    int32_t firstBuffer = (int32_t)PauseMenu.firstBufferEnd;
    int32_t secondBuffer = (int32_t)PauseMenu.secondBufferEnd;
    uint8_t *mapBuffer = (uint8_t *)(firstBuffer + 0x9A800);

    PauseMenu.firstBufferEnd = mapBuffer + 0x48000;

    Map.header = (MapImageHeader *)firstBuffer;
    Map.cacheBuffers[0] = 0;
    Map.cacheBuffers[1] = mapBuffer;
    Map.cacheBuffers[2] = (void *)secondBuffer;
    PauseMenu.secondBufferEnd = (void *)(secondBuffer + 0x48000);
    Map.cacheBuffers[3] = 0;
    Map.cacheBuffers[4] = 0;
    Map.cacheIds[0] = -1;
    Map.cacheIds[1] = -1;
    Map.cacheIds[2] = -1;
    Map.cacheIds[3] = -1;
    Map.cacheIds[4] = -1;
    Map.loadingSlot = -1;

    if (Map.currentMapData != -1) {
        if (Map.currentMapShifted == 0 && UnlockableItems[GADGET_MAPOMATIC] != 0) {
            int32_t level = Map.level;
            int32_t size = bootAssets.mapArchivesShifted[level].length << 7;

            music_LoadFile(mapBuffer, bootAssets.mapArchivesShifted[level].offset, bootAssets.mapArchivesShifted[level].length);
            music_Sync(1);

            Map.currentMapShifted = 1;
            Map.currentMapSize = size;
            Stash_Upload(Map.cacheBuffers[1], Map.currentMapData, 0, size);

            Map.cacheIds[1] = Level + 0x100;
            Map.cacheSizes[1] = size;
            Map.mapReady = 1;
            Map.shownLevel = -2;
            return;
        }

        if (Map.currentMapData != -1) {
            Map.cacheSizes[1] = Map.currentMapSize;
            Stash_Copy(Map.cacheBuffers[1], Map.currentMapData, 0, Map.currentMapSize, 0);

            Map.cacheIds[1] = UnlockableItems[GADGET_MAPOMATIC] ? Level + 0x100 : Level;
            Map.mapReady = 1;
            Map.shownLevel = -2;
            return;
        }
    }

    Map.mapReady = 0;
}

int32_t Map_FindFreeCacheSlot(int32_t fromTop)
{
    for (int32_t index = 0; index < MAP_CACHE_SLOT_COUNT; ++index) {
        int32_t slot = fromTop ? MAP_CACHE_SLOT_COUNT - 1 - index : index;
        if (Map.cacheBuffers[slot] && Map.cacheIds[slot] == -1)
            return slot;
    }
    return -1;
}

int32_t Map_GetFreeCacheSlotCompact(void)
{
    int32_t slot = Map_FindFreeCacheSlot(1);
    if (slot != 0)
        return slot;

    for (slot = 1; slot < MAP_CACHE_SLOT_COUNT; ++slot) {
        if (!(Map.cacheIds[slot] & MAP_CACHE_KEEP_IN_SLOT) && Map.cacheBuffers[slot])
            break;
    }

    Map_MoveCacheSlot(0, slot);
    return slot;
}

void Map_MoveCacheSlot(int32_t destination, int32_t source)
{
    FastMemCopy16(Map.cacheBuffers[destination], Map.cacheBuffers[source], Map.cacheSizes[source] * 16);
    Map.cacheIds[destination] = Map.cacheIds[source];
    Map.cacheSizes[destination] = Map.cacheSizes[source];
    Map.cacheIds[source] = -1;
}

int32_t Map_FindCacheSlotById(int32_t id)
{
    for (int32_t slot = 0; slot < MAP_CACHE_SLOT_COUNT; ++slot) {
        if (Map.cacheBuffers[slot] && Map.cacheIds[slot] == id)
            return slot;
    }
    return -1;
}

enum { GALACTIC_MAP_LEVEL_COUNT = 20 };
extern int32_t *GalacticMapIds;

// Picks the next map to load into the cache: the current level's map, then the neighbouring
// levels of the galactic map, nearest first. Returns -1 once they are all cached.
int32_t Map_GetNextMapToPrefetch(void)
{
    int32_t shift = UnlockableItems[GADGET_MAPOMATIC] ? 0x100 : 0;

    int32_t id = Map.level + shift;
    if (Map_FindCacheSlotById(id) == -1)
        return id;

    int32_t index = 0;
    if (Map.level < GALACTIC_MAP_LEVEL_COUNT) {
        while (GalacticMapIds[index] != Map.level)
            index++;
    }

    int32_t step = 1;
    do {
        int32_t neighbour = index + step;
        if (neighbour >= 0) {
            if (neighbour < GALACTIC_MAP_LEVEL_COUNT && GalacticMapIds[neighbour] != 0) {
                id = GalacticMapIds[neighbour] + shift;
                if (Map_FindCacheSlotById(id) == -1)
                    return id;
            }
        }

        step = step > 0 ? -step : 1 - step;
    } while (step != 4);

    return -1;
}

int32_t Map_GetGalacticMapIndex(int32_t id)
{
    int32_t *entry = GalacticMapIds;
    for (int32_t index = 0; *entry && index < GALACTIC_MAP_LEVEL_COUNT; ++index, ++entry) {
        if (GalacticMapIds[index] == id)
            return index;
    }
    return -1;
}

int32_t Map_ChooseCacheSlotToEvict(void)
{
    int32_t farthest = 0;
    int32_t best = -1;
    if (Map.level == 0) {
        for (int32_t slot = MAP_CACHE_SLOT_COUNT - 1; slot >= 0; slot--) {
            if (Map.cacheBuffers[slot] != 0 && slot != Map.loadingSlot && Map.cacheIds[slot] == -1)
                return slot;
        }
    }

    int32_t currentIndex = Map_GetGalacticMapIndex(Map.level);
    if (currentIndex == -1)
        return 1;

    for (int32_t slot = 0; slot < MAP_CACHE_SLOT_COUNT; slot++) {
        if (Map.cacheBuffers[slot] != 0 && slot != Map.loadingSlot) {
            int32_t id = Map.cacheIds[slot];
            if (id == -1)
                return slot;

            int32_t distance = FastAbsI(Map_GetGalacticMapIndex(id & 0xFF) - currentIndex);
            if (farthest < distance) {
                farthest = distance;
                best = slot;
            }
        }
    }

    if (best == -1)
        best = 0;
    Map.cacheIds[best] = -1;
    return best;
}

void Map_MergeByMask(uint8_t *destination, uint8_t *setSource, uint8_t *clearSource, uint8_t *mask)
{
    int32_t maskIndex = 0;
    int32_t lastMaskIndex = 0x7FFF;
    do {
        int32_t bit = 1;
        uint8_t *nextMask = mask + 1;
        int32_t remainingBits = 7;
        do {
            uint8_t pixel;
            if (*mask & bit)
                pixel = *setSource;

            else
                pixel = *clearSource;

            *destination = pixel;
            setSource++;
            clearSource++;
            destination++;
            remainingBits--;
            bit <<= 1;
        } while (remainingBits >= 0);
        maskIndex++;
        mask = nextMask;
    } while (maskIndex <= lastMaskIndex);
}

int32_t Map_UpdateZoomPan(void)
{
    float *zoom;
    int32_t *panX;
    int32_t *panY;

    map_stub();
    if (padState.bitsOn & (PAD_SELECT | PAD_R3))
        return 1;
    if (Map.mapReady == 0)
        return 0;
    if (Map.shownLevel < 0)
        return 0;

    zoom = Map.zoom;
    zoom[Map.shownLevel] *= 1.0f - padState.analog[1] * 0.02f;
    if (zoom[Map.shownLevel] > 4.0f)
        zoom[Map.shownLevel] = 4.0f;
    if (zoom[Map.shownLevel] < 0.65f)
        zoom[Map.shownLevel] = 0.65f;

    panX = Map.panX;
    panY = Map.panY;
    {
        float scale = 3000000.0f / zoom[Map.shownLevel];
        panX[Map.shownLevel] += (int32_t)(padState.analog[2] * scale);
        panY[Map.shownLevel] += (int32_t)(padState.analog[3] * scale);
    }
    {
        float currentZoom = zoom[Map.shownLevel];
        int32_t minX = (int32_t)(0.0f / currentZoom) << 15;
        int32_t minY = (int32_t)(1280.0f / currentZoom) << 15;
        int32_t maxX = 0x10000000 - minX;
        int32_t maxY = 0x10000000 - minY;

        if (panX[Map.shownLevel] < minX)
            panX[Map.shownLevel] = minX;
        if (panX[Map.shownLevel] > maxX)
            panX[Map.shownLevel] = maxX;
        if (panY[Map.shownLevel] < minY)
            panY[Map.shownLevel] = minY;
        if (panY[Map.shownLevel] > maxY)
            panY[Map.shownLevel] = maxY;
    }

    return 0;
}


struct MapIconBounds {
    int32_t x0;
    int32_t y0;
    int32_t x1;
    int32_t y1;
};

#define MAP_ICON_AT(offset) ((MapIcon *)((offset) + (uint32_t)Map.icons))

extern uint16_t occlCamParam1[];
extern uint8_t MapMirrored;
extern char MapNotAvailableText[];
void Hud_DrawTexQuadUV(int32_t frame, int32_t x, int32_t y, int32_t width, int32_t height, int32_t alpha);
void Map_DrawIcon(int32_t left, int32_t top, int32_t right, int32_t bottom);

void DrawMapFrame(void)
{
    union {
        uint8_t bytes[0x80];
        float floats[2];
    } labelBuffer;
    FontWindow textWindow;
    int32_t mapLeft, mapTop, mapRight, mapBottom;
    DmaTag *tag;
    uint64_t *packetWords;
    uint64_t backgroundTex0;
    uint64_t mapTex0;
    int32_t paletteBlock;
    int32_t mirrorSign;
    int32_t tileSize;
    int32_t leftTileCount, topTileCount, rightTileCount, bottomTileCount;
    int32_t backgroundLeft, backgroundTop, backgroundRight, backgroundBottom;
    int32_t backgroundU, backgroundV;
    int32_t mapWidth, mapHeight;
    int32_t iconIndex;
    int32_t cell, cellY, cellX;
    MapIconBounds *iconBounds;
    float zoom;
    float iconScale;
    float scale;
    int32_t panX, mapExtent, panY;
    int32_t iconTextureId, frameIndex, textureWidth;
    float angle, spriteWidth, spriteHeight, centerX, centerY;
    int16_t labelWidth;
    int32_t labelHeight, labelOffsetX, labelOffsetY;
    int32_t labelX, labelY;
    int32_t tileLimit;

    if (Map.mapReady == 0) {
        char *text = MapNotAvailableText;

        FlipAndExploreTimersVU1(0);
        DebugFontPrintCenter(0x100, (int16_t)occlCamParam1[0] >> 1, 0x80909090, text);
        FinalizeVU1FramePacketChain();
        return;
    }

    if (Map.shownLevel < 0)
        return;

    mapLeft = 0x1000;
    FlipAndExploreTimersVU1(0);
    mapTop = 0x800;
    mirrorSign = MapMirrored ? -1 : 1;
    zoom = Map.zoom[Map.shownLevel];
    panY = zoom * (float)(Map.panY[Map.shownLevel] >> 15);
    mapExtent = zoom * 8192.0f;
    panX = zoom * (float)(Map.panX[Map.shownLevel] >> 15);
    tileSize = zoom * 512.0f;
    tileLimit = tileSize + 0x2000;
    mapLeft -= panX * mirrorSign;
    mapTop -= panY;
    mapRight = mapLeft + mapExtent * mirrorSign;
    mapBottom = mapTop + mapExtent;
    leftTileCount = (mapLeft + tileSize - 1) / tileSize;
    topTileCount = (mapTop + tileSize - 1) / tileSize;
    rightTileCount = (tileLimit - mapRight - 1) / tileSize;
    bottomTileCount = (tileLimit - mapBottom - 1) / tileSize;
    backgroundLeft = mapLeft - tileSize * leftTileCount;
    backgroundTop = mapTop - tileSize * topTileCount;
    backgroundRight = mapRight + tileSize * rightTileCount;
    backgroundBottom = mapBottom + tileSize * bottomTileCount;
    backgroundU = ((leftTileCount + rightTileCount) << 9) + 0x2000;
    backgroundV = ((topTileCount + bottomTileCount) << 9) + 0x2000;

    VU1_addGSregister(8, 0);
    VU1_addGSregister(0x47, 0);
    vu1_bufPtr.tag->tag = 0x10000005;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = 0x50000005;
    vu1_bufPtr.tag++;
    backgroundTex0 = HudTex_Bind(HudTex_GetFrame(0xE999, Map.shownLevel));
    packetWords = (uint64_t *)vu1_bufPtr.tag;
    packetWords[0] = 0x7400000000008001;
    packetWords[1] = 0x5353106;
    packetWords[2] = backgroundTex0;
    packetWords[3] = 0x156;
    packetWords[4] = 0x80808080;
    packetWords[5] = 0;
    packetWords[6] = ((backgroundLeft + Scrn.minX) - 8) | ((uint64_t)((backgroundTop + Scrn.minY) - 8) << 16) | ((uint64_t)Map.z << 32);
    packetWords[7] = backgroundU | ((uint64_t)backgroundV << 16);
    packetWords[8] = ((backgroundRight + Scrn.minX) - 8) | ((uint64_t)((backgroundBottom + Scrn.minY) - 8) << 16) | ((uint64_t)Map.z << 32);
    packetWords[9] = 0;
    vu1_bufPtr.tag = (DmaTag *)((uint8_t *)vu1_bufPtr.tag + 0x50);
    VU1_addGSregister(8, 5);
    VU1_addGSregister(0x47, 0x60B);

    paletteBlock = (backgroundTex0 >> 37) & 0x3FFF;
    vu1_bufPtr.tag->tag = 0x10000005;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = 0x50000005;
    mapTex0 = (uint64_t)((Map.imageVram >> 8) | (8 << 14) | (0x13 << 20) | (9 << 26)) | ((uint64_t)9 << 30) | ((uint64_t)1 << 34) | ((uint64_t)paletteBlock << 37) | ((int64_t)0x8000000000000000ULL);
    tag = vu1_bufPtr.tag;
    vu1_bufPtr.tag = tag + 1;
    packetWords = (uint64_t *)(tag + 1);
    packetWords[0] = 0x7400000000008001;
    packetWords[1] = 0x5353106;
    packetWords[2] = mapTex0;
    packetWords[3] = 0x156;
    packetWords[4] = 0x80808080;
    packetWords[5] = 0;
    packetWords[6] = ((mapLeft + Scrn.minX) - 8) | ((uint64_t)((mapTop + Scrn.minY) - 8) << 16) | ((uint64_t)Map.z << 32);
    packetWords[7] = 0x20002000;
    packetWords[8] = ((mapRight + Scrn.minX) - 8) | ((uint64_t)((mapBottom + Scrn.minY) - 8) << 16) | ((uint64_t)Map.z << 32);
    packetWords[9] = 0;
    vu1_bufPtr.tag = (DmaTag *)((uint8_t *)vu1_bufPtr.tag + 0x50);
    VU1_addGSregister(0x47, 0x360B);

    if (Map.highlight != 0 && Map.scratch != 0) {
        mapWidth = mapRight - mapLeft;
        mapHeight = mapBottom - mapTop;

        for (iconIndex = 0; iconIndex < 8; iconIndex++) {
            cell = Map.highlighted[iconIndex].cell;

            if (cell >= 0) {
                cellX = cell % 16;
                cellY = cell / 16;
                Hud_DrawFlatRectFixed(mapLeft + cellX * mapWidth / 16, mapTop + cellY * mapHeight / 16, mapLeft + (cellX + 1) * mapWidth / 16, mapTop + (cellY + 1) * mapHeight / 16, 0x20000000, 1);
            }
        }
    }

    if (Map.icons != 0) {
        iconBounds = (MapIconBounds *)0x70000000;
        iconScale = (Map.zoom[Map.shownLevel] * 2.0f + 5.0f) / 13.0f;

        if (!(Map.icons[0].flags & 4)) {
            int32_t iconIndex;
            float iconSizeMultiplier;
            int32_t imageIndex;
            float iconCenterX, iconCenterY;
            HudTexPage *textureInfo;
            float scale;
            int32_t textureId;

            iconIndex = 0;

            do {
                if (Map.icons[iconIndex].active != 0 && (textureId = Map.icons[iconIndex].textureId) != 0 && (Map.icons[iconIndex].flags & 1) == 0) {
                    iconSizeMultiplier = 1.0f;

                    if (Map.icons[iconIndex].flags & 0x80)
                        iconSizeMultiplier = 1.5f;
                    imageIndex = HudTex_GetFrame(textureId, Map.icons[iconIndex].frameIndex);
                    iconCenterX = (float)mapLeft + Map.icons[iconIndex].x * (float)(mapRight - mapLeft);
                    iconCenterY = (float)mapTop + Map.icons[iconIndex].y * (float)(mapBottom - mapTop);
                    textureInfo = &Hud.imagePages[Hud.frameRefs[imageIndex].imageIndex];

                    if (Map.icons[iconIndex].flags & 0x200)
                        scale = Map.zoom[Map.shownLevel];

                    else
                        scale = iconScale;
                    iconBounds[iconIndex].x0 = iconCenterX - iconSizeMultiplier * scale * (float)(1 << (textureInfo->widthLog2 + 3));
                    iconBounds[iconIndex].x1 = (float)iconBounds[iconIndex].x0 + iconSizeMultiplier * scale * (float)(1 << (textureInfo->widthLog2 + 4));
                    iconBounds[iconIndex].y0 = iconCenterY - iconSizeMultiplier * scale * (float)(1 << (textureInfo->heightLog2 + 3));
                    iconBounds[iconIndex].y1 = (float)iconBounds[iconIndex].y0 + iconSizeMultiplier * scale * (float)(1 << (textureInfo->heightLog2 + 4));
                }

                iconIndex++;
            } while (!(Map.icons[iconIndex].flags & 4));
        }

        {
            int32_t iconIndex, otherIconIndex;
            int32_t overlapLeft, overlapRight, overlapTop, overlapBottom;
            int32_t firstDx, firstDy, secondDx, secondDy;
            MapIcon *icon;
            int32_t innerOffset;
            int32_t innerIconOffset;
            int32_t innerStride;
            int32_t outerStride;

            /* The flag-4 entry terminates the list. Separate overlapping icon
               bounds before either icon is drawn, using half of the smallest
               positive edge distance for each pair. */
            iconIndex = 0;

            if (!(Map.icons[1].flags & 4)) {
                /* Fakematch: the strides in variables keep retail's address arithmetic. */
                outerStride = sizeof(MapIcon);
                innerStride = sizeof(MapIcon);

                do {
                    if (MAP_ICON_AT(iconIndex * outerStride)->active == 0 || MAP_ICON_AT(iconIndex * outerStride)->textureId == 0 || (MAP_ICON_AT(iconIndex * outerStride)->flags & 3))
                        goto nextOuterIcon;
                    otherIconIndex = iconIndex + 1;

                    if (!(MAP_ICON_AT(otherIconIndex * outerStride)->flags & 4)) {
                        innerOffset = otherIconIndex * innerStride;
                        innerIconOffset = innerOffset;

                        do {
                            overlapLeft = iconBounds[otherIconIndex].x1 - iconBounds[iconIndex].x0;

                            if (overlapLeft <= 0)
                                goto nextInnerIcon;
                            overlapRight = iconBounds[iconIndex].x1 - iconBounds[otherIconIndex].x0;

                            if (overlapRight <= 0)
                                goto nextInnerIcon;
                            overlapTop = iconBounds[otherIconIndex].y1 - iconBounds[iconIndex].y0;

                            if (overlapTop <= 0)
                                goto nextInnerIcon;
                            overlapBottom = iconBounds[iconIndex].y1 - iconBounds[otherIconIndex].y0;

                            if (overlapBottom <= 0)
                                goto nextInnerIcon;
                            icon = MAP_ICON_AT(innerIconOffset);

                            if (icon->active == 0 || icon->textureId == 0 || (icon->flags & 3))
                                goto nextInnerIcon;
                            firstDx = 0;
                            firstDy = 0;
                            secondDx = 0;
                            secondDy = 0;

                            if (overlapLeft <= overlapRight && overlapLeft <= overlapTop && overlapLeft <= overlapBottom) {
                                firstDx = overlapLeft >> 1;
                                secondDx = firstDx - overlapLeft;
                            }

                            else if (overlapRight <= overlapTop && overlapRight <= overlapBottom) {
                                secondDx = overlapRight >> 1;
                                firstDx = secondDx - overlapRight;
                            }

                            else if (overlapTop <= overlapBottom) {
                                firstDy = overlapTop >> 1;
                                secondDy = firstDy - overlapTop;
                            }

                            else {
                                secondDy = overlapBottom >> 1;
                                firstDy = secondDy - overlapBottom;
                            }

                            iconBounds[iconIndex].x0 += firstDx;
                            iconBounds[iconIndex].x1 += firstDx;
                            iconBounds[iconIndex].y0 += firstDy;
                            iconBounds[iconIndex].y1 += firstDy;
                            iconBounds[otherIconIndex].x0 += secondDx;
                            iconBounds[otherIconIndex].x1 += secondDx;
                            iconBounds[otherIconIndex].y0 += secondDy;
                            iconBounds[otherIconIndex].y1 += secondDy;
                        nextInnerIcon:
                            otherIconIndex++;
                            innerOffset += innerStride;
                            innerIconOffset += sizeof(MapIcon);
                        } while (!(MAP_ICON_AT(innerOffset)->flags & 4));
                    }
                nextOuterIcon:
                    iconIndex++;
                } while (!(MAP_ICON_AT(iconIndex * outerStride)[1].flags & 4));
            }
        }

        {
            int32_t iconIndex;

            iconIndex = 0;

            if (!(Map.icons[0].flags & 4)) {
                do {
                    if (Map.icons[iconIndex].active != 0 && (Map.icons[iconIndex].flags & 1) == 0 && ((iconTextureId = Map.icons[iconIndex].textureId), (frameIndex = Map.icons[iconIndex].frameIndex), iconTextureId != 0)) {
                        if (Map.icons[iconIndex].flags & 0x40)
                            Hud_DrawFlatRectFixed(iconBounds[iconIndex].x0 - 0x20, iconBounds[iconIndex].y0 - 0x20, iconBounds[iconIndex].x1 + 0x20, iconBounds[iconIndex].y1 + 0x20, 0x80000000, 1);
                        if (Map.icons[iconIndex].flags & 0x200)
                            scale = Map.zoom[Map.shownLevel];

                        else
                            scale = iconScale;
                        if (Map.icons[iconIndex].flags & 0x100) {
                            angle = Map.icons[iconIndex].angle;
                            textureWidth = 0x20;
                            spriteHeight = scale * 256.0f;
                            spriteWidth = spriteHeight;

                            if (Map.icons[iconIndex].flags & 0x400) {
                                angle = FastAddRots(angle, 1.5707964f);
                                textureWidth = 0x40;
                                spriteWidth = scale * MapVehicleIconWidth;
                                spriteHeight = scale * MapVehicleIconHeight;

                                if (LevelObjectStates[Map.icons[iconIndex].id].state & 2)
                                    frameIndex++;
                            }

                            if (Map.icons[iconIndex].flags & 0x800) {
                                angle = FastAddRots(angle, 1.5707964f);
                                textureWidth = 0x40;
                                spriteWidth = scale * MapShipIconWidth;
                                spriteHeight = scale * MapShipIconHeight;

                                if (LevelObjectStates[Map.icons[iconIndex].id].state & 2)
                                    frameIndex++;
                            }

                            if (Map.icons[iconIndex].flags & 0x1000) {
                                angle = FastAddRots(angle, 1.5707964f);
                                spriteWidth = scale * MapWideIconWidth;
                                spriteHeight = scale * MapWideIconHeight;
                            }

                            centerX = (float)(iconBounds[iconIndex].x0 + iconBounds[iconIndex].x1) * 0.5f;
                            centerY = (float)(iconBounds[iconIndex].y0 + iconBounds[iconIndex].y1) * 0.5f;
                            Hud_DrawRotatedSprite16(centerX, centerY, spriteWidth, spriteHeight, angle, textureWidth, 0x20, HudTex_Bind(HudTex_GetFrame(iconTextureId, frameIndex)));
                        }

                        else
                            Hud_DrawTexQuadUV(HudTex_GetFrame(iconTextureId, frameIndex), iconBounds[iconIndex].x0, iconBounds[iconIndex].y0, iconBounds[iconIndex].x1 - iconBounds[iconIndex].x0, iconBounds[iconIndex].y1 - iconBounds[iconIndex].y0, 0x80);
                        if (Map.icons[iconIndex].flags & 0x10) {
                            labelWidth = Map.icons[iconIndex].labelWidth;
                            labelOffsetX = Map.icons[iconIndex].labelOffsetX;
                            labelHeight = (int16_t)Map.icons[iconIndex].labelHeight;
                            labelOffsetY = Map.icons[iconIndex].labelOffsetY;

                            if (labelOffsetX == 0)
                                labelX = ((iconBounds[iconIndex].x0 + iconBounds[iconIndex].x1) >> 5) - labelWidth / 2;

                            else {
                                if (labelOffsetX > 0)
                                    labelX = (iconBounds[iconIndex].x1 >> 4) - labelWidth / 2 + labelOffsetX;

                                else
                                    labelX = (iconBounds[iconIndex].x0 >> 4) - labelWidth / 2 + labelOffsetX;
                            }

                            if (labelOffsetY == 0)
                                labelY = ((iconBounds[iconIndex].y0 + iconBounds[iconIndex].y1) >> 5) - labelHeight / 2;

                            else {
                                if (labelOffsetY > 0)
                                    labelY = (iconBounds[iconIndex].y1 >> 4) - labelHeight / 2 + labelOffsetY;

                                else
                                    labelY = (iconBounds[iconIndex].y0 >> 4) - labelHeight / 2 + labelOffsetY;
                            }

                            DrawTextShadow(labelY, labelY + labelHeight, labelX, labelX + labelWidth, 0x40);
                            Map_GetIconLabel(iconIndex, (char *)&labelBuffer);
                            memset(&textWindow, 0, sizeof(textWindow));
                            textWindow.win_bot = labelY + labelHeight;
                            textWindow.win_right = labelX + labelWidth;
                            textWindow.text_x = labelX + labelWidth / 2;
                            textWindow.text_y = labelY + 4;
                            textWindow.line_spacing = 0xF;
                            textWindow.flags = 1;
                            textWindow.win_top = labelY;
                            textWindow.win_left = labelX;
                            FontPrintWindowSmall(&textWindow, 0x80FFA888, (char *)&labelBuffer, -1);
                        }
                    }

                    iconIndex++;
                } while (!(Map.icons[iconIndex].flags & 4));
            }
        }
    }

    {
        MapPageState *mapState = &Map;

        if (Level == mapState->shownLevel) {
            int32_t imageIndex;
            float scale;
            float angle;
            int32_t flip;

            imageIndex = HudTex_GetFrame(0xE99A, 5);
            scale = ((mapState->zoom[mapState->shownLevel] * 4.0f + 10.0f) * 0.75f) / 13.0f;
            angle = Hero.rotation.z;
            flip = Hero.stateType == HERO_STATE_TYPE_GRIND;

            if (flip)
                angle = FastAddRots(angle, 1.5707964f);
            if (MapUseAlternateLayer != 0) {
                Map_WorldToMapCoords(Hero.position.x, Hero.position.y, &labelBuffer.floats[0], &labelBuffer.floats[1], Level + 100);
                angle = FastAddRots(angle, 1.5707964f);
            }

            else
                Map_WorldToMapCoords(Hero.position.x, Hero.position.y, &labelBuffer.floats[0], &labelBuffer.floats[1], Level);
            labelBuffer.floats[0] = (float)mapLeft + labelBuffer.floats[0] * (float)(mapRight - mapLeft);
            labelBuffer.floats[1] = (float)mapTop + labelBuffer.floats[1] * (float)(mapBottom - mapTop);

            if (MapMirrored != 0)
                angle = FastSubRots(-FastAddRots(angle, 1.5707964f), 1.5707964f);
            {
                float spriteSize = scale * 256.0f;

                Hud_DrawRotatedSprite16(labelBuffer.floats[0], labelBuffer.floats[1], spriteSize, spriteSize, angle, 0x40, 0x40, HudTex_Bind(imageIndex));
            }
        }
    }

    FinalizeVU1FramePacketChain();

    if (Map.markers != 0) {
        FlipAndExploreTimersVU1(0);
        Map_DrawIcon(mapLeft, mapTop, mapRight, mapBottom);
        FinalizeVU1FramePacketChain();
    }
}

void Map_DecodeLayerRow(uint8_t *decodedRow, int32_t row, uint8_t *compressedData, int16_t *rowEnds);

// Decodes the 256 rows of a map layer and packs each into one bit per pixel: a pixel is set when
// its nibble is not zero. The rows are laid out in 16 by 16 blocks of 32 words.
void Map_DecodeLayer(uint8_t *out, uint8_t *data, uint8_t *end, uint8_t *header)
{
    uint8_t *decodedRow = (uint8_t *)0x70000000;

    for (int32_t row = 0; row < 0x100; row++) {
        Map_DecodeLayerRow((uint8_t *)0x70000000, row, data, (int16_t *)end);

        int32_t rowInBlock = row % 0x10;
        uint8_t *word = out + ((rowInBlock + (row / 0x10) * 0x200) * 4);
        for (int32_t column = 0; column < 0x20; column++) {
            int32_t bits = 0;

            for (int32_t pixel = 0; pixel < 0x20; pixel++) {
                int32_t nibble = decodedRow[column * 0x10 + (pixel >> 1)];
                if (pixel & 1)
                    nibble = (uint32_t)nibble >> 4;

                else
                    nibble = (uint32_t)nibble & 0xF;

                if (nibble != 0)
                    bits |= 1 << pixel;

                if ((pixel & 0x1F) == 0x1F) {
                    *(int32_t *)word = bits;
                    word += 4;
                    bits = 0;
                }
            }

            word += 0x3C;
        }
    }
}

void Map_DecodeLayerRow(uint8_t *decodedRow, int32_t row, uint8_t *compressedData, int16_t *rowEnds)
{
    uint8_t *out = decodedRow;
    int32_t halfFilled = 0;
    uint8_t *rowStart;

    if (row != 0)
        rowStart = compressedData + rowEnds[row - 1];

    else
        rowStart = compressedData + 0x200;

    int32_t runCount = ((compressedData + rowEnds[row]) - rowStart) * 2 / 3;

    for (int32_t run = 0; run < runCount; run++) {
        int32_t bitOffset = run * 3;
        uint8_t *source = rowStart + (bitOffset >> 1);
        uint32_t value = source[0];
        uint32_t length = source[1];

        if (bitOffset & 1) {
            value = value >> 4;
        }

        else {
            length = ((length << 4) | (value >> 4)) & 0xFF;
            value = value & 0xF;
        }

        int32_t nibbles = 0x100;

        if (length != 0)
            nibbles = length;

        uint32_t pair = (value | (value << 4)) & 0xFF;

        if (halfFilled) {
            *out = *out | (value << 4);
            halfFilled = 0;
            nibbles--;
            out++;
        }

        if (nibbles != 0) {
            do {
                *out++ = pair;
                nibbles -= 2;
            } while (nibbles > 0);

            if (nibbles != 0) {
                out--;
                halfFilled = 1;
                *out = value;
            }
        }
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", DrawMapFrame_Part2);

int32_t Map_RegionVisible_cc08(int32_t endX, int32_t endY)
{
    return Map_PointSideOfLine(endX, endY, 211, 219, 297, 249);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CC30);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CC40);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CC50);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CC60);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CD20);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CDA0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CE08);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CE18);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CE28);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CE38);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CE48);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025CE58);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_RegionVisible_ce68);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_RegionVisible_d0a8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_RegionVisible_d1e0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_RegionVisible_d390);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_RegionVisible_d450);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D4E0);

int32_t Map_RegionVisible_d590(int32_t x, int32_t y, float worldX, float worldY, float worldZ)
{
    int32_t inWater = 0;
    if ((uint32_t)(Hero.stateType - HERO_STATE_TYPE_SWIM) < 2 || Hero.hotSpotWater == 1)
        inWater = 1;
    if (y >= 261) {
        if (MapRegionUnlockedD590) {
            if (worldZ >= 47.7f)
                return 1;
        }
        return 0;
    }
    if (y < 193)
        return inWater;
    if (Map_PointSideOfLine(x, y, 217, 184, 342, 210))
        inWater = 0;
    return inWater;
}

int32_t Map_RegionVisible_d648(int32_t x, int32_t y, float worldX, float worldY, float worldZ)
{
    int32_t inWater = 0;
    if ((uint32_t)(Hero.stateType - HERO_STATE_TYPE_SWIM) < 2 || Hero.hotSpotWater == 1)
        inWater = 1;
    if (inWater)
        return 0;
    if (worldZ < 71.5f)
        return 0;
    if (Map_PointSideOfLine(x, y, 305, 226, 198, 147))
        return 0;
    return Map_PointSideOfLine(x, y, 400, 137, 209, 251) == 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D710);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D740);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D798);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D810);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D888);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D8C0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D8D0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D8E0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D8F0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D900);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D910);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D920);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D960);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D970);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D980);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D990);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D9A0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025D9B0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DA30);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DA90);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DB10);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DBC0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DC58);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DC68);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DC98);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DCA0);

int32_t Map_RegionVisible_dca8(int32_t x, int32_t y)
{
    if (!MapRegionUnlockedDca8) {
        Vec4 position;
        Vec4 center;
        ClearVec4(&position);
        ClearVec4(&center);
        position.x = (float)x;
        position.y = (float)y;
        center.x = 161.5f;
        center.y = 249.0f;
        return FastVec3DistLen(&position, &center) <= 35.0f;
    }
    return 1;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DD48);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DD58);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DD68);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DD78);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025DD88);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_FindDecodedLayer);

void map_SaveRevealMask(char *mask)
{
    map_stub();

    if (Map.available == 0) {
        FastMemSet(mask, 0, MAP_REVEAL_MASK_SIZE);

        return;
    }

    int32_t scanned = FastCharScan(mask, MAP_REVEAL_MASK_SIZE, Map.scanLength, Map.mask);

    if (scanned == -1)
        Map_RevealAroundPos(mask);

    if (LevelRevealCounts[Level] < scanned)
        LevelRevealCounts[Level] = scanned;
}

enum { MAP_IMAGE_RLE = 1 };

void Map_DecompressMapImage(uint8_t *destination, uint8_t *controlStream, uint8_t *spanStream)
{
    map_stub();
    if (Map.available) {
        if (*controlStream & MAP_IMAGE_RLE)
            Map_DecompressMapImage_Rle(destination, controlStream, spanStream);
        else
            Map_DecompressMapImage_Raw(destination, controlStream);
    }
}

void Map_DecompressMapImage_Rle(uint8_t *destination, uint8_t *controlStream, uint8_t *spanStream)
{
    uint8_t *destinationEnd;
    uint8_t *expandedCursor;
    uint8_t *nextStart;
    uint8_t *bitRead;
    uint8_t *packedWrite;
    uint8_t *carryRead;
    uint8_t *carryWrite;
    uint8_t bitValue;
    int32_t runLength;
    uint32_t packed;
    uint32_t controlRemaining;
    uint8_t *scratchpadEnd;

    destinationEnd = destination + 0x8000;
    scratchpadEnd = (uint8_t *)0x70002000;
    controlRemaining = *controlStream >> 1;
    controlStream++;
    FastMemSet((void *)0x70000000, 0, 0x2400);
    bitValue = 1;
    expandedCursor = (uint8_t *)0x70000000;

    for (;;) {
        nextStart = destination + 0x400;
        do {
            expandedCursor += *spanStream++;
            runLength = *spanStream++;
            while (runLength != 0) {
                runLength--;
                if (controlRemaining == 0) {
                    do {
                        controlRemaining = *controlStream++;
                        bitValue = !bitValue;
                    } while (controlRemaining == 0);
                }
                *expandedCursor++ = bitValue;
                controlRemaining--;
            }
        } while (expandedCursor < scratchpadEnd);

        bitRead = (uint8_t *)0x70000000;
        packedWrite = (uint8_t *)0x70000000;
        do {
            packed = *bitRead++;
            *packedWrite = packed;
            packed |= (uint32_t)*bitRead++ << 1;
            *packedWrite = packed;
            packed |= (uint32_t)*bitRead++ << 2;
            *packedWrite = packed;
            packed |= (uint32_t)*bitRead++ << 3;
            *packedWrite = packed;
            packed |= (uint32_t)*bitRead++ << 4;
            *packedWrite = packed;
            packed |= (uint32_t)*bitRead++ << 5;
            *packedWrite = packed;
            packed |= (uint32_t)*bitRead++ << 6;
            *packedWrite = packed;
            packed |= (uint32_t)*bitRead++ << 7;
            *packedWrite = packed;
            packedWrite++;
        } while (bitRead < scratchpadEnd);

        FastMemCopy16(destination, (void *)0x70000000, 0x400);
        destination = nextStart;
        if (destination == destinationEnd)
            return;

        nextStart = (uint8_t *)expandedCursor - 0x2000;
        FastMemSet((void *)0x70000000, 0, 0x2000);
        carryRead = (uint8_t *)0x70002000;
        carryWrite = (uint8_t *)0x70000000;
        if (expandedCursor > scratchpadEnd) {
            do {
                *carryWrite++ = *carryRead++;
            } while (carryRead < expandedCursor);
        }
        FastMemSet((void *)0x70002000, 0, 0x400);
        expandedCursor = nextStart;
    }
}


void Map_DecompressMapImage_Raw(uint8_t *out, uint8_t *data)
{
    uint32_t masks[256];
    uint32_t rowWords[16];
    int32_t value = 0;
    uint32_t *word;
    int32_t column;
    int32_t row;

    for (; value < 256; value++) {
        masks[value] = 0;
        if (value & 0x1)
            masks[value] = 0xF;

        if (value & 0x2)
            masks[value] |= 0xF0;

        if (value & 0x4)
            masks[value] |= 0xF00;

        if (value & 0x8)
            masks[value] |= 0xF000;

        if (value & 0x10)
            masks[value] |= 0xF0000;

        if (value & 0x20)
            masks[value] |= 0xF00000;

        if (value & 0x40)
            masks[value] |= 0xF000000;

        if (value & 0x80)
            masks[value] |= 0xF0000000;

    }
    for (row = 0; row < 128; row++) {
        word = rowWords;
        for (column = 0; column < 16; column++) {
            *word = masks[*data];
            word++;
            data++;
        }
        FastMemCopy16(out, rowWords, 64);
        out += 64;
        FastMemCopy16(out, rowWords, 64);
        out += 64;
        FastMemCopy16(out, rowWords, 64);
        out += 64;
        FastMemCopy16(out, rowWords, 64);
        out += 64;
    }
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025E3D8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_RevealAroundPos);

void Map_GetIconLabel(int32_t index, char *text)
{
    char buffer[16];
    uint8_t *message = (uint8_t *)msg_string(Map.icons[index].labelTextId);
    uint8_t *cursor = (uint8_t *)buffer;
    if (message != 0) {
        while (*message != 0 && *message != '%')
            *text++ = *message++;

        if (*message == 0) {
            *text = *message;
        } else {
            message++;
            if (*message == 'b')
                sprintf(buffer, MapIconLabelFormat, VendorPrices[Map.icons[index].labelItem].bolts);
            else
                sprintf(buffer, MapIconLabelError);

            message++;
            for (; *cursor != 0; cursor++)
                *text++ = *cursor;

            while (*message != 0)
                *text++ = *message++;

            *text = 0;
        }
    }
}

void Map_RegisterLevelObject(MobyInstance *moby, int32_t index)
{
    if (Level < 19) {
        index += LevelObjectStart[Level];
        LevelObjectMobys[index] = moby;
    }
}

enum { MAP_ROTATED_LEVEL_OFFSET = 100, MAP_ROTATED_LEVEL = 6, MAP_TRANSFORM_LAST_LEVEL = 18 };
static const float MAP_COORD_SCALE = 1.0f / 512.0f;
struct MapTransform {
    float offsetU;
    float scaleU;
    float offsetV;
    float scaleV;
};
extern MapTransform MapWorldToMap[];

void Map_WorldToMapCoords(float x, float y, float *outU, float *outV, int32_t level)
{
    int32_t rotated = 0;
    if (level >= MAP_ROTATED_LEVEL_OFFSET) {
        level -= MAP_ROTATED_LEVEL_OFFSET;
        rotated = 1;
    }
    if (level == -1)
        level = Level;
    if (level < 0)
        level = 0;
    if (level > MAP_TRANSFORM_LAST_LEVEL)
        level = 0;

    if (level == MAP_ROTATED_LEVEL && rotated) {
        *outU = (MapWorldToMap[MAP_ROTATED_LEVEL].scaleV * y + 1053.0f) * MAP_COORD_SCALE;
        *outV = (740.0f - MapWorldToMap[MAP_ROTATED_LEVEL].scaleU * x) * MAP_COORD_SCALE;
    }
    else {
        *outU = (MapWorldToMap[level].offsetU + MapWorldToMap[level].scaleU * x) * MAP_COORD_SCALE;
        *outV = (MapWorldToMap[level].offsetV + MapWorldToMap[level].scaleV * y) * MAP_COORD_SCALE;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025E8F8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_DrawIcon);

void map_SaveLevelObjectState(void)
{
    if ((uint32_t)Level < 19) {
        for (int32_t objectIndex = LevelObjectStart[Level]; objectIndex < LevelObjectStart[Level + 1]; objectIndex++) {
            MobyInstance *moby = LevelObjectMobys[objectIndex];
            if (moby) {
                LevelObjectStates[objectIndex].x = moby->pos.x;
                LevelObjectStates[objectIndex].y = moby->pos.y;
                LevelObjectStates[objectIndex].z = moby->rotation.z;
            }
        }
    }
}

void map_stub(void)
{
}

int32_t Map_PointSideOfLine(int32_t endX, int32_t endY, int32_t startX, int32_t startY, int32_t pointX, int32_t pointY)
{
    int32_t relativeX = pointX - startX;
    int32_t lineX = endX - startX;
    int32_t relativeY = pointY - startY;
    int32_t lineY = endY - startY;
    if ((relativeX * lineY - relativeY * lineX) < 0) return 1;
    return 0;
}
