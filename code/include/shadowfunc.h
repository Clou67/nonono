#ifndef SHADOWFUNC_H
#define SHADOWFUNC_H

// Tagged shadow commands have different payload sizes; the cursor advances by the command kind.
enum { SHADOW_CLIP_EDGE = 0, SHADOW_CLIP_HULL = 1 };
struct ShadowClipRecord { short kind; char unk_02[0x1E]; };
struct ShadowHullRecord { short kind; char unk_02[0x2E]; };
void ShadowClipEdge(ShadowClipRecord *record);
void ShadowCalcHull(ShadowHullRecord *record);

ShadowClipRecord *ShadowClipTest(ShadowClipRecord *record);

#endif
