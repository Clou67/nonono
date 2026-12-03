#include "common.h"
#include "vuchain.h"
#include "map.h"
#include "pause.h"
#include "memcard.h"
#include "hero.h"
#include "npc.h"
#include "font.h"
#include "gameglobals.h"
#include "galaxymap.h"
#include "mobyutil.h"


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/mission", RefreshLevelMissionStatus);

enum MissionCondKind {
    MISSION_COND_ALWAYS,
    MISSION_COND_PLANET_SEEN,
    MISSION_COND_ITEM_UNLOCKED,
    MISSION_COND_ITEM_OBTAINED,
    MISSION_COND_OBJECT_ACTIVE,
    MISSION_COND_OBJECT_DONE,
    MISSION_COND_ITEM_FLAG,
    MISSION_COND_CALLBACK,
    MISSION_COND_GOLD_BOLT,
    MISSION_COND_NEVER
};

enum { MISSION_OBJECT_STATE_COUNT = 121 };

int MissionCond(short kind, int operand)
{
    switch (kind) {
    case MISSION_COND_ALWAYS:
        return 1;

    case MISSION_COND_PLANET_SEEN:
        return g_SeenPlanets[operand] != 0;

    case MISSION_COND_ITEM_UNLOCKED:
        return UnlockableItems[operand] != 0;

    case MISSION_COND_ITEM_OBTAINED:
        return ObtainedItems[operand] != 0;

    case MISSION_COND_OBJECT_ACTIVE:
        if (operand < MISSION_OBJECT_STATE_COUNT)
            return LevelObjectStates[operand].state != 0;

        break;

    case MISSION_COND_OBJECT_DONE:
        if (operand < MISSION_OBJECT_STATE_COUNT)
            return LevelObjectStates[operand].state >= 2;

        break;

    case MISSION_COND_ITEM_FLAG:
        return ItemFlags[operand] != 0;

    case MISSION_COND_CALLBACK:
        return ((int (*)(void))operand)() != 0;

    case MISSION_COND_GOLD_BOLT:
        return GoldBoltFlags[operand >> 16][operand & 0xFFFF] != 0;

    case MISSION_COND_NEVER:
        return 0;
    }

    return 0;
}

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

void UpdateMissionDisplay(int level, int flag)
{
    char labelText[128];
    float mapX;
    float mapY;
    MapIcon *icon;
    int iconIndex;

    if (level < 19 && LevelVisited[level] != 0) {
        MapPage.icons = MapIconsByLevel[level];
    } else {
        MapPage.icons = 0;
    }

    if (Hero.position.z != 0.0f && level == Level && flag) {
        Map_WorldToMapCoords(Hero.position.x, Hero.position.y, &mapX, &mapY, MapUseAlternateLayer ? level + 100 : level);
        MapPage.panX[level] = (int)(mapX * 4096.0f) << 16;
        MapPage.panY[level] = (int)(mapY * 4096.0f) << 16;
    } else {
        
        int *panResetBase = MapPanReset;
        if (panResetBase == 0) {
            panResetBase[level] = 0x8000000;
            panResetBase[level + 20] = 0x8000000;
        }
    }

    if (MapPage.icons == 0) {
        return;
    }

    if (!(MapPage.icons->flags & 4)) {
        iconIndex = 0;
        do {
            icon = &MapPage.icons[iconIndex];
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
                        Map_WorldToMapCoords(LevelObjectMobys[icon->id]->pos.x, LevelObjectMobys[icon->id]->pos.y, &icon->x, &icon->y, level);
                        MapPage.icons[iconIndex].angle = LevelObjectMobys[icon->id]->rotation.z;
                    }
                } else {
                    Map_WorldToMapCoords(LevelObjectStates[icon->id].x, LevelObjectStates[icon->id].y, &icon->x, &icon->y, level);
                    MapPage.icons[iconIndex].angle = LevelObjectStates[icon->id].z;
                }
            }
            iconIndex++;
        } while (!(MapPage.icons[iconIndex].flags & 4));
    }

    for (iconIndex = 0; !(MapPage.icons[iconIndex].flags & 4); iconIndex++) {
        icon = &MapPage.icons[iconIndex];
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
        if (MapPage.icons[iconIndex].labelTextId != 0) {
            int labelHeight_changed = 0;
            short previous_labelHeight;

            MapPage.icons[iconIndex].flags |= 0x10;
            Map_GetIconLabel(iconIndex, labelText);
            {
                FontWindow textWindow = {
                    0, icon->labelHeight, 0, icon->labelWidth, 4, 4, 0, 0, 0xF, 4};
                FontPrintWindowSmall(&textWindow, 0x80FFA888L, labelText, -1);
                previous_labelHeight = textWindow.max_height;
                icon->labelHeight = textWindow.max_height + 8;
                do {
                    textWindow.win_right -= 4;
                    FontPrintWindowSmall(&textWindow, 0x80FFA888L, labelText, -1);
                    if (textWindow.max_height != previous_labelHeight) {
                        labelHeight_changed = 1;
                    }
                } while (!labelHeight_changed);
                icon->labelWidth = textWindow.win_right + 4;
            }
        }
    }
}
