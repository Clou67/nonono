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
#include "gameglobals.h"
#include "hero.h"
#include "mathfunc_inline.h"
#include "fastfunc.h"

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
int MapUseAlternateLayer __attribute__((section(".sdata"))) = 0;
int MapSdata15FDFC __attribute__((section(".sdata"))) = 0;
char MapSourceFileName[] __attribute__((section(".sdata"))) = "map.cpp";
int MapSdata15FE08[4] __attribute__((section(".sdata"))) = {(int)0x80000000, 0, (int)0x80AFFFFF, 0x00AFFFFF};
float MapShipIconWidth __attribute__((section(".sdata"))) = 100.0f;
float MapShipIconHeight __attribute__((section(".sdata"))) = 220.0f;
float MapVehicleIconWidth __attribute__((section(".sdata"))) = 100.0f;
float MapVehicleIconHeight __attribute__((section(".sdata"))) = 300.0f;
float MapWideIconWidth __attribute__((section(".sdata"))) = 300.0f;
float MapWideIconHeight __attribute__((section(".sdata"))) = 300.0f;
int MapSdata15FE30[2] __attribute__((section(".sdata"))) = {0, 0};
char MapIconLabelFormat[] __attribute__((section(".sdata"))) = "%d";

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", map_LoadPlanetMap);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_OnPauseMenuOpen);

int Map_FindFreeCacheSlot(int fromTop)
{
    for (int index = 0; index < MAP_CACHE_SLOT_COUNT; ++index) {
        int slot = fromTop ? MAP_CACHE_SLOT_COUNT - 1 - index : index;
        if (MapPage.cacheBuffers[slot] && MapPage.cacheIds[slot] == -1)
            return slot;
    }
    return -1;
}

enum { MAP_CACHE_KEEP_IN_SLOT = 0x1000 };

int Map_GetFreeCacheSlotCompact(void)
{
    int slot = Map_FindFreeCacheSlot(1);
    if (slot != 0)
        return slot;

    for (slot = 1; slot < MAP_CACHE_SLOT_COUNT; ++slot) {
        if (!(MapPage.cacheIds[slot] & MAP_CACHE_KEEP_IN_SLOT) && MapPage.cacheBuffers[slot])
            break;
    }

    Map_MoveCacheSlot(0, slot);
    return slot;
}

void Map_MoveCacheSlot(int destination, int source)
{
    FastMemCopy16(MapPage.cacheBuffers[destination], MapPage.cacheBuffers[source], MapPage.cacheSizes[source] * 16);
    MapPage.cacheIds[destination] = MapPage.cacheIds[source];
    MapPage.cacheSizes[destination] = MapPage.cacheSizes[source];
    MapPage.cacheIds[source] = -1;
}

int Map_FindCacheSlotById(int id)
{
    for (int slot = 0; slot < MAP_CACHE_SLOT_COUNT; ++slot) {
        if (MapPage.cacheBuffers[slot] && MapPage.cacheIds[slot] == id)
            return slot;
    }
    return -1;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_GetNextMapToPrefetch);

enum { GALACTIC_MAP_LEVEL_COUNT = 20 };
extern int *GalacticMapIds;

int Map_GetGalacticMapIndex(int id)
{
    int *entry = GalacticMapIds;
    for (int index = 0; *entry && index < GALACTIC_MAP_LEVEL_COUNT; ++index, ++entry) {
        if (GalacticMapIds[index] == id)
            return index;
    }
    return -1;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_ChooseCacheSlotToEvict);

void Map_MergeByMask(unsigned char *destination, unsigned char *setSource, unsigned char *clearSource, unsigned char *mask)
{
    int maskIndex = 0;
    int lastMaskIndex = 0x7FFF;
    do {
        int bit = 1;
        unsigned char *nextMask = mask + 1;
        int remainingBits = 7;
        do {
            unsigned char pixel;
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_UpdateZoomPan);

struct MapIconBounds {
    int x0;
    int y0;
    int x1;
    int y1;
};

#define MAP_ICON_AT(offset) ((MapIcon *)((offset) + (unsigned int)MapPage.icons))

extern unsigned short occlCamParam1[];
extern unsigned char MapMirrored;
extern char MapNotAvailableText[];
void Hud_DrawTexQuadUV(int frame, int x, int y, int width, int height, int alpha);
void Map_DrawIcon(int left, int top, int right, int bottom);

void DrawMapFrame(void)
{
    union {
        unsigned char  b[0x80];
        float f[2];
    } label_buffer;
    FontWindow text_window;
    int               map_left, map_top, map_right, map_bottom;
    DmaTag           *tag;
    unsigned long              *packet_words;
    unsigned long               background_tex0;
    unsigned long               map_tex0;
    int               palette_block;
    int               mirror_sign;
    int               tile_size;
    int               left_tile_count, top_tile_count, right_tile_count, bottom_tile_count;
    int               x0, y0, x1, y1;
    int               u, v;
    int               dx, dy;
    int               i;
    int               cell, cell_y, cell_x;
    MapIconBounds    *icon_bounds;
    float               zoom;
    float               icon_scale;
    float               scale;
    int               pan_x, map_extent, pan_y;
    int               id, frame_index, texture_width;
    float               angle, sprite_width, sprite_height, center_x, center_y;
    short               label_width;
    int               label_height, label_offset_x, label_offset_y;
    int               label_x, label_y;
    int               tile_limit;

    if (MapPage.mapReady == 0) {
        char *text = MapNotAvailableText;

        FlipAndExploreTimersVU1(0);
        DebugFontPrintCenter(0x100, (short)occlCamParam1[0] >> 1, 0x80909090, text);
        FinalizeVU1FramePacketChain();
        return;
    }
    if (MapPage.shownLevel < 0) {
        return;
    }

    map_left = 0x1000;
    FlipAndExploreTimersVU1(0);
    map_top = 0x800;
    mirror_sign = MapMirrored ? -1 : 1;
    zoom = MapPage.zoom[MapPage.shownLevel];
    pan_y = zoom * (float)(MapPage.panY[MapPage.shownLevel] >> 15);
    map_extent = zoom * 8192.0f;
    pan_x = zoom * (float)(MapPage.panX[MapPage.shownLevel] >> 15);
    tile_size = zoom * 512.0f;
    tile_limit = tile_size + 0x2000;
    map_left -= pan_x * mirror_sign;
    map_top -= pan_y;
    map_right = map_left + map_extent * mirror_sign;
    map_bottom = map_top + map_extent;
    left_tile_count = (map_left + tile_size - 1) / tile_size;
    top_tile_count = (map_top + tile_size - 1) / tile_size;
    right_tile_count = (tile_limit - map_right - 1) / tile_size;
    bottom_tile_count = (tile_limit - map_bottom - 1) / tile_size;
    x0 = map_left - tile_size * left_tile_count;
    y0 = map_top - tile_size * top_tile_count;
    x1 = map_right + tile_size * right_tile_count;
    y1 = map_bottom + tile_size * bottom_tile_count;
    u = ((left_tile_count + right_tile_count) << 9) + 0x2000;
    v = ((top_tile_count + bottom_tile_count) << 9) + 0x2000;

    VU1_addGSregister(8, 0);
    VU1_addGSregister(0x47, 0);
    vu1_bufPtr.tag->tag = 0x10000005;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = 0x50000005;
    vu1_bufPtr.tag++;
    background_tex0 = HudTex_Bind(HudTex_GetFrame(0xE999, MapPage.shownLevel));
    packet_words = (unsigned long *)vu1_bufPtr.tag;
    packet_words[0] = 0x7400000000008001;
    packet_words[1] = 0x5353106;
    packet_words[2] = background_tex0;
    packet_words[3] = 0x156;
    packet_words[4] = 0x80808080;
    packet_words[5] = 0;
    packet_words[6] = ((x0 + Scrn.minX) - 8) |
                      ((unsigned long)((y0 + Scrn.minY) - 8) << 16) |
                      ((unsigned long)MapPage.z << 32);
    packet_words[7] = u | ((unsigned long)v << 16);
    packet_words[8] = ((x1 + Scrn.minX) - 8) |
                      ((unsigned long)((y1 + Scrn.minY) - 8) << 16) |
                      ((unsigned long)MapPage.z << 32);
    packet_words[9] = 0;
    vu1_bufPtr.tag = (DmaTag *)((unsigned char *)vu1_bufPtr.tag + 0x50);
    VU1_addGSregister(8, 5);
    VU1_addGSregister(0x47, 0x60B);

    palette_block = (background_tex0 >> 37) & 0x3FFF;
    vu1_bufPtr.tag->tag = 0x10000005;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = 0x50000005;
    map_tex0 =
        (unsigned long)((MapPage.imageVram >> 8) | (8 << 14) | (0x13 << 20) | (9 << 26)) |
        ((unsigned long)9 << 30) | ((unsigned long)1 << 34) | ((unsigned long)palette_block << 37) |
        ((long)0x8000000000000000ULL);
    tag = vu1_bufPtr.tag;
    vu1_bufPtr.tag = tag + 1;
    packet_words = (unsigned long *)(tag + 1);
    packet_words[0] = 0x7400000000008001;
    packet_words[1] = 0x5353106;
    packet_words[2] = map_tex0;
    packet_words[3] = 0x156;
    packet_words[4] = 0x80808080;
    packet_words[5] = 0;
    packet_words[6] = ((map_left + Scrn.minX) - 8) |
                      ((unsigned long)((map_top + Scrn.minY) - 8) << 16) |
                      ((unsigned long)MapPage.z << 32);
    packet_words[7] = 0x20002000;
    packet_words[8] = ((map_right + Scrn.minX) - 8) |
                      ((unsigned long)((map_bottom + Scrn.minY) - 8) << 16) |
                      ((unsigned long)MapPage.z << 32);
    packet_words[9] = 0;
    vu1_bufPtr.tag = (DmaTag *)((unsigned char *)vu1_bufPtr.tag + 0x50);
    VU1_addGSregister(0x47, 0x360B);

    if (MapPage.highlight != 0 && MapPage.scratch != 0) {
        dx = map_right - map_left;
        dy = map_bottom - map_top;
        for (i = 0; i < 8; i++) {
            cell = MapPage.highlighted[i].cell;
            if (cell >= 0) {
                cell_x = cell % 16;
                cell_y = cell / 16;
                Hud_DrawFlatRectFixed(map_left + cell_x * dx / 16,
                                          map_top + cell_y * dy / 16,
                                          map_left + (cell_x + 1) * dx / 16,
                                          map_top + (cell_y + 1) * dy / 16,
                                          0x20000000,
                                          1);
            }
        }
    }

    if (MapPage.icons != 0) {
        icon_bounds = (MapIconBounds *)0x70000000;
        icon_scale = (MapPage.zoom[MapPage.shownLevel] * 2.0f + 5.0f) / 13.0f;
        if (!(MapPage.icons[0].flags & 4)) {
            int                i;
            float                icon_size_multiplier;
            int                image_index;
            float                icon_center_x, icon_center_y;
            HudTexPage *texture_info;
            float                scale;
            int                texture_id;

            i = 0;
            do {
                if (MapPage.icons[i].active != 0 &&
                    (texture_id = MapPage.icons[i].textureId) != 0 &&
                    (MapPage.icons[i].flags & 1) == 0) {
                    icon_size_multiplier = 1.0f;
                    if (MapPage.icons[i].flags & 0x80) {
                        icon_size_multiplier = 1.5f;
                    }
                    image_index =
                        HudTex_GetFrame(texture_id, MapPage.icons[i].frameIndex);
                    icon_center_x = (float)map_left +
                                    MapPage.icons[i].x * (float)(map_right - map_left);
                    icon_center_y =
                        (float)map_top + MapPage.icons[i].y * (float)(map_bottom - map_top);
                    texture_info =
                        &HudState.imagePages[HudState.frameRefs[image_index].imageIndex];
                    if (MapPage.icons[i].flags & 0x200) {
                        scale = MapPage.zoom[MapPage.shownLevel];
                    } else {
                        scale = icon_scale;
                    }
                    icon_bounds[i].x0 =
                        icon_center_x -
                        icon_size_multiplier * scale * (float)(1 << (texture_info->widthLog2 + 3));
                    icon_bounds[i].x1 =
                        (float)icon_bounds[i].x0 +
                        icon_size_multiplier * scale * (float)(1 << (texture_info->widthLog2 + 4));
                    icon_bounds[i].y0 =
                        icon_center_y -
                        icon_size_multiplier * scale * (float)(1 << (texture_info->heightLog2 + 3));
                    icon_bounds[i].y1 =
                        (float)icon_bounds[i].y0 +
                        icon_size_multiplier * scale * (float)(1 << (texture_info->heightLog2 + 4));
                }
                i++;
            } while (!(MapPage.icons[i].flags & 4));
        }

        {
            int             i, j;
            int             overlap_left, overlap_right, overlap_top, overlap_bottom;
            int             first_dx, first_dy, second_dx, second_dy;
            MapIcon *icon;
            int             inner_offset;
            int             inner_icon_offset;
            int             inner_stride;
            int             outer_stride;

            /* The flag-4 entry terminates the list. Separate overlapping icon
               bounds before either icon is drawn, using half of the smallest
               positive edge distance for each pair. */
            i = 0;
            if (!(MapPage.icons[1].flags & 4)) {
                /* Fakematch: the strides in variables keep retail's address arithmetic. */
                outer_stride = sizeof(MapIcon);
                inner_stride = sizeof(MapIcon);
                do {
                    if (MAP_ICON_AT(i * outer_stride)->active == 0 ||
                        MAP_ICON_AT(i * outer_stride)->textureId == 0 ||
                        (MAP_ICON_AT(i * outer_stride)->flags & 3)) {
                        goto next_outer_icon;
                    }
                    j = i + 1;
                    if (!(MAP_ICON_AT(j * outer_stride)->flags & 4)) {
                        inner_offset = j * inner_stride;
                        inner_icon_offset = inner_offset;
                        do {
                            overlap_left = icon_bounds[j].x1 - icon_bounds[i].x0;
                            if (overlap_left <= 0)
                                goto next_inner_icon;
                            overlap_right = icon_bounds[i].x1 - icon_bounds[j].x0;
                            if (overlap_right <= 0)
                                goto next_inner_icon;
                            overlap_top = icon_bounds[j].y1 - icon_bounds[i].y0;
                            if (overlap_top <= 0)
                                goto next_inner_icon;
                            overlap_bottom = icon_bounds[i].y1 - icon_bounds[j].y0;
                            if (overlap_bottom <= 0)
                                goto next_inner_icon;
                            icon = MAP_ICON_AT(inner_icon_offset);
                            if (icon->active == 0 || icon->textureId == 0 || (icon->flags & 3)) {
                                goto next_inner_icon;
                            }
                            first_dx = 0;
                            first_dy = 0;
                            second_dx = 0;
                            second_dy = 0;
                            if (overlap_left <= overlap_right && overlap_left <= overlap_top &&
                                overlap_left <= overlap_bottom) {
                                first_dx = overlap_left >> 1;
                                second_dx = first_dx - overlap_left;
                            } else if (overlap_right <= overlap_top &&
                                       overlap_right <= overlap_bottom) {
                                second_dx = overlap_right >> 1;
                                first_dx = second_dx - overlap_right;
                            } else if (overlap_top <= overlap_bottom) {
                                first_dy = overlap_top >> 1;
                                second_dy = first_dy - overlap_top;
                            } else {
                                second_dy = overlap_bottom >> 1;
                                first_dy = second_dy - overlap_bottom;
                            }
                            icon_bounds[i].x0 += first_dx;
                            icon_bounds[i].x1 += first_dx;
                            icon_bounds[i].y0 += first_dy;
                            icon_bounds[i].y1 += first_dy;
                            icon_bounds[j].x0 += second_dx;
                            icon_bounds[j].x1 += second_dx;
                            icon_bounds[j].y0 += second_dy;
                            icon_bounds[j].y1 += second_dy;
                        next_inner_icon:
                            j++;
                            inner_offset += inner_stride;
                            inner_icon_offset += sizeof(MapIcon);
                        } while (!(MAP_ICON_AT(inner_offset)->flags & 4));
                    }
                next_outer_icon:
                    i++;
                } while (!(MAP_ICON_AT(i * outer_stride)[1].flags & 4));
            }
        }

        {
            int i;

            i = 0;
            if (!(MapPage.icons[0].flags & 4)) {
                do {
                    if (MapPage.icons[i].active != 0 &&
                        (MapPage.icons[i].flags & 1) == 0 &&
                        ((id = MapPage.icons[i].textureId),
                         (frame_index = MapPage.icons[i].frameIndex),
                         id != 0)) {
                        if (MapPage.icons[i].flags & 0x40) {
                            Hud_DrawFlatRectFixed(icon_bounds[i].x0 - 0x20,
                                                      icon_bounds[i].y0 - 0x20,
                                                      icon_bounds[i].x1 + 0x20,
                                                      icon_bounds[i].y1 + 0x20,
                                                      0x80000000,
                                                      1);
                        }
                        if (MapPage.icons[i].flags & 0x200) {
                            scale = MapPage.zoom[MapPage.shownLevel];
                        } else {
                            scale = icon_scale;
                        }
                        if (MapPage.icons[i].flags & 0x100) {
                            angle = MapPage.icons[i].angle;
                            texture_width = 0x20;
                            sprite_height = scale * 256.0f;
                            sprite_width = sprite_height;
                            if (MapPage.icons[i].flags & 0x400) {
                                angle = FastAddRots(angle, 1.5707964f);
                                texture_width = 0x40;
                                sprite_width = scale * MapVehicleIconWidth;
                                sprite_height = scale * MapVehicleIconHeight;
                                if (*(int *)((char *)&LevelObjectStates[0].state + MapPage.icons[i].id * 16) &
                                    2) {
                                    frame_index++;
                                }
                            }
                            if (MapPage.icons[i].flags & 0x800) {
                                angle = FastAddRots(angle, 1.5707964f);
                                texture_width = 0x40;
                                sprite_width = scale * MapShipIconWidth;
                                sprite_height = scale * MapShipIconHeight;
                                if (*(int *)((char *)&LevelObjectStates[0].state + MapPage.icons[i].id * 16) &
                                    2) {
                                    frame_index++;
                                }
                            }
                            if (MapPage.icons[i].flags & 0x1000) {
                                angle = FastAddRots(angle, 1.5707964f);
                                sprite_width = scale * MapWideIconWidth;
                                sprite_height = scale * MapWideIconHeight;
                            }
                            center_x = (float)(icon_bounds[i].x0 + icon_bounds[i].x1) * 0.5f;
                            center_y = (float)(icon_bounds[i].y0 + icon_bounds[i].y1) * 0.5f;
                            Hud_DrawRotatedSprite16(center_x,
                                                center_y,
                                                sprite_width,
                                                sprite_height,
                                                angle,
                                                texture_width,
                                                0x20,
                                                HudTex_Bind(HudTex_GetFrame(id, frame_index)));
                        } else {
                            Hud_DrawTexQuadUV(HudTex_GetFrame(id, frame_index),
                                                     icon_bounds[i].x0,
                                                     icon_bounds[i].y0,
                                                     icon_bounds[i].x1 - icon_bounds[i].x0,
                                                     icon_bounds[i].y1 - icon_bounds[i].y0,
                                                     0x80);
                        }
                        if (MapPage.icons[i].flags & 0x10) {
                            label_width = MapPage.icons[i].labelWidth;
                            label_offset_x = MapPage.icons[i].labelOffsetX;
                            label_height = (short)MapPage.icons[i].labelHeight;
                            label_offset_y = MapPage.icons[i].labelOffsetY;
                            if (label_offset_x == 0) {
                                label_x = ((icon_bounds[i].x0 + icon_bounds[i].x1) >> 5) -
                                          label_width / 2;
                            } else {
                                if (label_offset_x > 0) {
                                    label_x =
                                        (icon_bounds[i].x1 >> 4) - label_width / 2 + label_offset_x;
                                } else {
                                    label_x =
                                        (icon_bounds[i].x0 >> 4) - label_width / 2 + label_offset_x;
                                }
                            }
                            if (label_offset_y == 0) {
                                label_y = ((icon_bounds[i].y0 + icon_bounds[i].y1) >> 5) -
                                          label_height / 2;
                            } else {
                                if (label_offset_y > 0) {
                                    label_y = (icon_bounds[i].y1 >> 4) - label_height / 2 +
                                              label_offset_y;
                                } else {
                                    label_y = (icon_bounds[i].y0 >> 4) - label_height / 2 +
                                              label_offset_y;
                                }
                            }
                            DrawTextShadow(label_y,
                                          label_y + label_height,
                                          label_x,
                                          label_x + label_width,
                                          0x40);
                            Map_GetIconLabel(i, (char *)&label_buffer);
                            memset(&text_window, 0, sizeof(text_window));
                            text_window.win_bot = label_y + label_height;
                            text_window.win_right = label_x + label_width;
                            text_window.text_x = label_x + label_width / 2;
                            text_window.text_y = label_y + 4;
                            text_window.line_spacing = 0xF;
                            text_window.flags = 1;
                            text_window.win_top = label_y;
                            text_window.win_left = label_x;
                            FontPrintWindowSmall(&text_window, 0x80FFA888, (char *)&label_buffer, -1);
                        }
                    }
                    i++;
                } while (!(MapPage.icons[i].flags & 4));
            }
        }
    }

    {
        MapPageState *map_state = &MapPage;

        if (Level == map_state->shownLevel) {
            int image_index;
            float scale;
            float angle;
            int flip;

            image_index = HudTex_GetFrame(0xE99A, 5);
            scale = ((map_state->zoom[map_state->shownLevel] * 4.0f + 10.0f) * 0.75f) / 13.0f;
            angle = Hero.rotation.z;
            flip = Hero.stateType == 15;
            if (flip) {
                angle = FastAddRots(angle, 1.5707964f);
            }
            if (MapUseAlternateLayer != 0) {
                Map_WorldToMapCoords(Hero.position.x,
                                    Hero.position.y,
                                    &label_buffer.f[0],
                                    &label_buffer.f[1],
                                    Level + 100);
                angle = FastAddRots(angle, 1.5707964f);
            } else {
                Map_WorldToMapCoords(Hero.position.x,
                                    Hero.position.y,
                                    &label_buffer.f[0],
                                    &label_buffer.f[1],
                                    Level);
            }
            label_buffer.f[0] = (float)map_left + label_buffer.f[0] * (float)(map_right - map_left);
            label_buffer.f[1] = (float)map_top + label_buffer.f[1] * (float)(map_bottom - map_top);
            if (MapMirrored != 0) {
                angle = FastSubRots(-FastAddRots(angle, 1.5707964f), 1.5707964f);
            }
            {
                float sprite_size = scale * 256.0f;

                Hud_DrawRotatedSprite16(label_buffer.f[0],
                                    label_buffer.f[1],
                                    sprite_size,
                                    sprite_size,
                                    angle,
                                    0x40,
                                    0x40,
                                    HudTex_Bind(image_index));
            }
        }
    }
    FinalizeVU1FramePacketChain();
    if (MapPage.markers != 0) {
        FlipAndExploreTimersVU1(0);
        Map_DrawIcon(map_left, map_top, map_right, map_bottom);
        FinalizeVU1FramePacketChain();
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_DecodeLayer);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_DecodeLayerRow);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", DrawMapFrame_Part2);

int Map_RegionVisible_cc08(int endX, int endY)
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

int Map_RegionVisible_d590(int x, int y, float worldX, float worldY, float worldZ)
{
    int inWater = 0;
    if ((unsigned int)(Hero.stateType - HERO_STATE_TYPE_SWIM) < 2 || Hero.hotSpotWater == 1)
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

int Map_RegionVisible_d648(int x, int y, float worldX, float worldY, float worldZ)
{
    int inWater = 0;
    if ((unsigned int)(Hero.stateType - HERO_STATE_TYPE_SWIM) < 2 || Hero.hotSpotWater == 1)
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

int Map_RegionVisible_dca8(int x, int y)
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", map_SaveRevealMask);

enum { MAP_IMAGE_RLE = 1 };
void Map_DecompressMapImage_Rle(unsigned char *out, unsigned char *data, int layer);
void Map_DecompressMapImage_Raw(unsigned char *out, unsigned char *data);

void Map_DecompressMapImage(unsigned char *out, unsigned char *data, int layer)
{
    map_stub();
    if (MapPage.available) {
        if (*data & MAP_IMAGE_RLE)
            Map_DecompressMapImage_Rle(out, data, layer);
        else
            Map_DecompressMapImage_Raw(out, data);
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_DecompressMapImage_Rle);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_DecompressMapImage_Raw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", func_0025E3D8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_RevealAroundPos);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/map", Map_GetIconLabel);

void Map_RegisterLevelObject(MobyInstance *moby, int index)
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

void Map_WorldToMapCoords(float x, float y, float *outU, float *outV, int level)
{
    int rotated = 0;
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
    if ((unsigned int)Level < 19) {
        for (int objectIndex = LevelObjectStart[Level]; objectIndex < LevelObjectStart[Level + 1]; objectIndex++) {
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

int Map_PointSideOfLine(int endX, int endY, int startX, int startY, int pointX, int pointY)
{
    int relativeX = pointX - startX;
    int lineX = endX - startX;
    int relativeY = pointY - startY;
    int lineY = endY - startY;
    if ((relativeX * lineY - relativeY * lineX) < 0) return 1;
    return 0;
}
