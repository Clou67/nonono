#include "common.h"
#include "shadowfunc.h"
#include "fastfunc.h"
#include "mathfunc_inline.h"

void ShadowCalcBasis(Vec4 *direction, float scale)
{
    Vec4 lightCopy;
    CopyVec4(&lightCopy, direction);
    Vec4 *light = &lightCopy;

    FastVec3Normalize(&ShadowDirection, light, 1.0f);

    ShadowDirectionScaled.x = ShadowDirection.x * scale;
    ShadowDirectionScaled.y = ShadowDirection.y * scale;
    ShadowDirectionScaled.z = ShadowDirection.z * scale;

    if (light->x < light->y) {
        if (light->x < light->z) {
            ShadowSide.x = light->x;
            ShadowSide.y = light->z;
            ShadowSide.z = light->y;
        }

        else {
            ShadowSide.x = light->y;
            ShadowSide.y = light->x;
            ShadowSide.z = light->z;
        }
    }

    else if (light->y < light->z) {
        ShadowSide.x = light->z;
        ShadowSide.y = light->y;
        ShadowSide.z = light->x;
    }

    else {
        ShadowSide.x = light->y;
        ShadowSide.y = light->x;
        ShadowSide.z = light->z;
    }

    FastVec3Cross(&ShadowSide, &ShadowSide, &ShadowDirection);
    FastVec3Normalize(&ShadowSide, &ShadowSide, 1.0f);
}

ShadowClipRecord *ShadowClipTest(ShadowClipRecord *record)
{
    if (record->kind == SHADOW_CLIP_EDGE) {
        ShadowClipEdge(record);
        record++;
    }
    else if (record->kind == SHADOW_CLIP_HULL) {
        ShadowHullRecord *hull = (ShadowHullRecord *)record;
        ShadowCalcHull(hull);
        record = (ShadowClipRecord *)(hull + 1);
    }
    return record;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/shadowfunc", ShadowVisibleTest);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/shadowfunc", ShadowSetupGsState);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/shadowfunc", ShadowDrawPolyList);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/shadowfunc", DrawShadow);
