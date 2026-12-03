#ifndef SHADOWFUNC_H
#define SHADOWFUNC_H

#include "moby.h"

// Tagged shadow commands have different payload sizes; the cursor advances by the command kind.
enum { SHADOW_CLIP_EDGE = 0, SHADOW_CLIP_HULL = 1 };
struct ShadowClipRecord { short kind; char unk_02[0x1E]; };
struct ShadowHullRecord { short kind; char unk_02[0x2E]; };
void ShadowClipEdge(ShadowClipRecord *record);
void ShadowCalcHull(ShadowHullRecord *record);

// The shadow volume's basis: the light direction, a perpendicular and the scaled direction.
extern Vec4 ShadowDirection;
extern Vec4 ShadowSide;
extern Vec4 ShadowDirectionScaled;

void ShadowCalcBasis(Vec4 *direction, float scale);

ShadowClipRecord *ShadowClipTest(ShadowClipRecord *record);

struct ShadowDepthTestPacket {
    unsigned long words[6];
};
extern ShadowDepthTestPacket ShadowDepthTestPackets[];
void ShadowRasterizeTri(int selector, int color);
extern int ShadowVolumeColors[2];
void ShadowVisibleTest(int selector, int colorSlot, int depthTest);

#endif
