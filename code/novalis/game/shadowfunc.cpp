#include "common.h"
#include "shadowfunc.h"

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/shadowfunc", ShadowCalcBasis);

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
