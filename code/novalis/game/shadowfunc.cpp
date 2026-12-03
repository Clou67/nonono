#include "stdint.h"
#include "common.h"
#include "shadowfunc.h"
#include "fastfunc.h"
#include "vuchain.h"
#include "framebuf.h"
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

int32_t ShadowVolumeColors[2] = {0x7F8080FF, (int32_t)0x8280FF80};
void ShadowVisibleTest(int32_t selector, int32_t colorSlot, int32_t depthTest)
{
    vu1_bufPtr.tag->tag = DMA_TAG_REF | 3;
    vu1_bufPtr.tag->addr = (uint32_t)&ShadowDepthTestPackets[depthTest];
    vu1_bufPtr.tag->vif0 = VIF_FLUSHA;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 3;
    vu1_bufPtr.tag++;
    ShadowRasterizeTri(selector, ShadowVolumeColors[colorSlot]);
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/shadowfunc", ShadowSetupGsState);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/shadowfunc", ShadowDrawPolyList);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/shadowfunc", DrawShadow);
