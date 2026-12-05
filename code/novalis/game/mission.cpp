#include "stdint.h"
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


int32_t RefreshLevelMissionStatus(void)
{
    MapIconLink *mission;
    MapIconLink *items;

    items = MissionListsByLevel[Map.level];
    MapLinks.links = items;
    if (items == 0)
        return 0;

    for (mission = items; mission->id != 0; mission++) {
        if ((mission->flags & MISSION_NEEDS_VISIT) && LevelVisited[Map.level] == 0)
            mission->active = MISSION_STATE_UNAVAILABLE;

        else if (!MissionCond(mission->kind1, mission->value1))
            mission->active = MISSION_STATE_UNAVAILABLE;

        else if (!MissionCond(mission->kind2, mission->value2))
            mission->active = MISSION_STATE_AVAILABLE;

        else
            mission->active = MISSION_STATE_COMPLETE;
    }

    for (mission = MapLinks.links; mission->id != 0; mission++) {
        if (mission->callback != 0)
            mission->result = mission->callback(mission->argument);
    }

    MapLinks.available = 0;
    for (mission = MapLinks.links; mission->id != 0; mission++) {
        if (mission->active == MISSION_STATE_AVAILABLE && !(mission->flags & MISSION_UNCOUNTED))
            MapLinks.available++;
    }

    return MapLinks.available == 0;
}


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

int32_t MissionCond(int16_t kind, int32_t operand)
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
        return ((int32_t (*)(void))operand)() != 0;

    case MISSION_COND_GOLD_BOLT:
        return GoldBoltFlags[operand >> 16][operand & 0xFFFF] != 0;

    case MISSION_COND_NEVER:
        return 0;
    }

    return 0;
}

int32_t CheckMission(int32_t *missionIds, int32_t *completedMask, int32_t *numbers, int32_t useSelectedIds)
{
    MapIconLink *mission = MapLinks.links;
    int32_t missionCount = 0;
    int32_t allCompleted = 1;

    *missionIds = 0;
    if (completedMask != 0)
        *completedMask = 0;

    if (numbers != 0)
        *numbers = -1;

    if (mission == 0)
        return 0;

    while (mission->id != 0) {
        uint16_t flags = mission->flags;
        int16_t state = mission->active;

        if (state != MISSION_STATE_COMPLETE && !(flags & MISSION_UNCOUNTED))
            allCompleted = 0;

        if (!(flags & MISSION_UNCOUNTED) && state != MISSION_STATE_UNAVAILABLE && ((flags & MISSION_HIDE_WHEN_DONE) == 0 || state != MISSION_STATE_COMPLETE)) {
            missionIds[missionCount] = mission->id;
            if (useSelectedIds != 0)
                missionIds[missionCount] = mission->active == MISSION_STATE_COMPLETE ? MISSION_COMPLETE_TEXT : mission->textIds[mission->result];

            if (completedMask != 0 && mission->active == MISSION_STATE_COMPLETE)
                *completedMask |= 1 << missionCount;

            if (numbers != 0)
                *numbers++ = mission->base + mission->result;

            missionCount++;
        }

        mission++;
    }

    if (completedMask != 0 && allCompleted != 0)
        *completedMask |= 0x80000000;

    return missionCount;
}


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

void UpdateMissionDisplay(int32_t level, int32_t flag)
{
    char labelText[128];
    float mapX;
    float mapY;
    MapIcon *icon;
    int32_t iconIndex;

    if (level < 19 && LevelVisited[level] != 0) {
        Map.icons = MapIconsByLevel[level];
    } else {
        Map.icons = 0;
    }

    if (Hero.position.z != 0.0f && level == Level && flag) {
        Map_WorldToMapCoords(Hero.position.x, Hero.position.y, &mapX, &mapY, MapUseAlternateLayer ? level + 100 : level);
        Map.panX[level] = (int32_t)(mapX * 4096.0f) << 16;
        Map.panY[level] = (int32_t)(mapY * 4096.0f) << 16;
    } else {
        
        int32_t *panResetBase = MapPanReset;
        if (panResetBase == 0) {
            panResetBase[level] = 0x8000000;
            panResetBase[level + 20] = 0x8000000;
        }
    }

    if (Map.icons == 0) {
        return;
    }

    if (!(Map.icons->flags & 4)) {
        iconIndex = 0;
        do {
            icon = &Map.icons[iconIndex];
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
                        Map.icons[iconIndex].angle = LevelObjectMobys[icon->id]->rotation.z;
                    }
                } else {
                    Map_WorldToMapCoords(LevelObjectStates[icon->id].x, LevelObjectStates[icon->id].y, &icon->x, &icon->y, level);
                    Map.icons[iconIndex].angle = LevelObjectStates[icon->id].z;
                }
            }
            iconIndex++;
        } while (!(Map.icons[iconIndex].flags & 4));
    }

    for (iconIndex = 0; !(Map.icons[iconIndex].flags & 4); iconIndex++) {
        icon = &Map.icons[iconIndex];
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
        if (Map.icons[iconIndex].labelTextId != 0) {
            int32_t labelHeight_changed = 0;
            int16_t previous_labelHeight;

            Map.icons[iconIndex].flags |= 0x10;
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
