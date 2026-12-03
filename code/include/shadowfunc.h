#ifndef SHADOWFUNC_H
#define SHADOWFUNC_H

#include "stdint.h"

#include "moby.h"

// Tagged shadow commands have different payload sizes; the cursor advances by the command kind.
enum { SHADOW_CLIP_EDGE = 0, SHADOW_CLIP_HULL = 1 };
struct ShadowClipRecord { int16_t kind; char unk_02[0x1E]; };
struct ShadowHullRecord { int16_t kind; char unk_02[0x2E]; };
void ShadowClipEdge(ShadowClipRecord *record);
void ShadowCalcHull(ShadowHullRecord *record);

// The shadow volume's basis: the light direction, a perpendicular and the scaled direction.
extern Vec4 ShadowDirection;
extern Vec4 ShadowSide;
extern Vec4 ShadowDirectionScaled;

void ShadowCalcBasis(Vec4 *direction, float scale);

ShadowClipRecord *ShadowClipTest(ShadowClipRecord *record);

struct ShadowDepthTestPacket {
    uint64_t words[6];
};
extern ShadowDepthTestPacket ShadowDepthTestPackets[];
void ShadowRasterizeTri(int32_t selector, int32_t color);
extern int32_t ShadowVolumeColors[2];
void ShadowVisibleTest(int32_t selector, int32_t colorSlot, int32_t depthTest);

#endif
