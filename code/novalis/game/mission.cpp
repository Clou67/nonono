#include "common.h"
#include "vuchain.h"
#include "map.h"
#include "pause.h"
#include "memcard.h"
#include "hero.h"
#include "npc.h"
#include "font.h"
#include "gameglobals.h"


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", RefreshLevelMissionStatus);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", MissionCond);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", CheckMission);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262B40);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262B68);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262BA0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262BD0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262BF8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262C20);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262C48);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262C78);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262C90);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262CE8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262D18);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262D40);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262D68);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", func_00262D78);

void UpdateMissionDisplay(int level, int flag) {
    char            label_text[128];
    float             map_x;
    float             map_y;
    MapIcon *icon;
    int             icon_index;

    if (level < 19 && LevelVisited[level] != 0) {
        MapPage.icons = MapIconsByLevel[level];
    } else {
        MapPage.icons = 0;
    }

    if (Hero.position.z != 0.0f && level == Level && flag) {
        Map_WorldToMapCoords(Hero.position.x,
                            Hero.position.y,
                            &map_x,
                            &map_y,
                            MapUseAlternateLayer ? level + 100 : level);
        MapPage.panX[level] = (int)(map_x * 4096.0f) << 16;
        MapPage.panY[level] = (int)(map_y * 4096.0f) << 16;
    } else {
        
        int *pan_reset_base = MapPanReset;
        if (pan_reset_base == 0) {
            pan_reset_base[level] = 0x8000000;
            pan_reset_base[level + 20] = 0x8000000;
        }
    }

    if (MapPage.icons == 0) {
        return;
    }

    if (!(MapPage.icons->flags & 4)) {
        icon_index = 0;
        do {
            icon = &MapPage.icons[icon_index];
            if (icon->id == -1) {
                icon->x = 0.234375f;
                icon->y = 0.30078125f;
            } else if (icon->id == -2) {
                icon->x = 0.5390625f;
                icon->y = 0.365234375f;
            } else if (icon->id == -3) {
                icon->x = 0.58203125f;
                icon->y = 0.6875f;
            } else if (icon->id == -4) {
                icon->x = 0.720703125f;
                icon->y = 0.728515625f;
            } else if (icon->id == -5) {
                icon->x = 0.384765625f;
                icon->y = 0.396484375f;
            } else if (icon->id == -7) {
                icon->x = 0.8671875f;
                icon->y = 0.23046875f;
            } else if (icon->id == -8) {
                icon->x = 0.48046875f;
                icon->y = 0.5703125f;
            } else if (icon->id == -9) {
                icon->x = 0.625f;
                icon->y = 0.72265625f;
            } else {
                if (level == Level) {
                    if (LevelObjectMobys[icon->id] != 0) {
                        Map_WorldToMapCoords(LevelObjectMobys[icon->id]->pos.x,
                                            LevelObjectMobys[icon->id]->pos.y,
                                            &icon->x,
                                            &icon->y,
                                            level);
                        MapPage.icons[icon_index].angle =
                            LevelObjectMobys[icon->id]->rotation.z;
                    }
                } else {
                    Map_WorldToMapCoords(LevelObjectStates[icon->id].x,
                                        LevelObjectStates[icon->id].y,
                                        &icon->x,
                                        &icon->y,
                                        level);
                    MapPage.icons[icon_index].angle = LevelObjectStates[icon->id].z;
                }
            }
            icon_index++;
        } while (!(MapPage.icons[icon_index].flags & 4));
    }

    for (icon_index = 0; !(MapPage.icons[icon_index].flags & 4); icon_index++) {
        icon = &MapPage.icons[icon_index];
        icon->flags &= ~0x10;
        icon->active = 0;
        if (icon->link == -1) {
            icon->active = 1;
        } else {
            icon->active = MapLinks.links[icon->link].active == 1;
        }
        if ((icon->flags & 0x1000) && (LevelObjectStates[icon->id].state ^ 1) & 1) {
            icon->active = 0;
        }
        if (MapPage.icons[icon_index].labelTextId != 0) {
            int labelHeight_changed = 0;
            short previous_labelHeight;

            MapPage.icons[icon_index].flags |= 0x10;
            Map_GetIconLabel(icon_index, label_text);
            {
                FontWindow text_window = {
                    0, icon->labelHeight, 0, icon->labelWidth, 4, 4, 0, 0, 0xF, 4};
                FontPrintWindowSmall(&text_window, 0x80FFA888L, label_text, -1);
                previous_labelHeight = text_window.max_height;
                icon->labelHeight = text_window.max_height + 8;
                do {
                    text_window.win_right -= 4;
                    FontPrintWindowSmall(&text_window, 0x80FFA888L, label_text, -1);
                    if (text_window.max_height != previous_labelHeight) {
                        labelHeight_changed = 1;
                    }
                } while (!labelHeight_changed);
                icon->labelWidth = text_window.win_right + 4;
            }
        }
    }
}
