#ifndef MOBYUPDATE_H
#define MOBYUPDATE_H

#include "stdint.h"

struct MobyInstance;
struct Vec4;

// The per-class callbacks a moby class can override. RC1 has six where DL's
// mobyfuncs has eight; the signatures are read off the asm and unconfirmed.
struct MobyHandlers {
    int32_t (*sucking)(MobyInstance *moby);    // the overrides call MB_Sucking here
    int32_t (*sucked)(MobyInstance *moby);
    int32_t (*blown)(MobyInstance *moby, int32_t arg1, int32_t arg2, float amount);
    int32_t (*abortSuck)(MobyInstance *moby);
    int32_t (*handler4)(MobyInstance *moby);
    void (*remove)(MobyInstance *moby);
};

struct MobyUpdateEntry {
    int32_t oClass;
    void (*update)(MobyInstance *moby);
    const MobyHandlers *handlers;
};

// Novalis's moby table: one entry per moby class (the last has oClass -1),
// followed by the handler sets the entries point at.
#define MOBY_UPDATE_ENTRY_COUNT 185
#define MOBY_HANDLER_SET_COUNT 5

struct MobyUpdateTable {
    MobyUpdateEntry entries[MOBY_UPDATE_ENTRY_COUNT];
    MobyHandlers handlerSets[MOBY_HANDLER_SET_COUNT];
};

extern const MobyUpdateTable mobyupdate_vtbl;

void FUN_00309bf8(MobyInstance *moby);
void UpdateMoby_1225(MobyInstance *moby);

void UpdateMoby_607(MobyInstance *moby);

MobyInstance *SpawnMoby_1007(Vec4 *position);

struct ThrusterFlameVars {
    int32_t emissionTimer;
    MobyInstance *parent;
    int32_t lifetime;
    int32_t phase;
    // The remaining private work area is not described here.
};
MobyInstance *ThrusterPack_SpawnFlame(MobyInstance *parent);

#endif
