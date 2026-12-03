#ifndef MOBYUPDATE_H
#define MOBYUPDATE_H

struct MobyInstance;
struct Vec4;

// The per-class callbacks a moby class can override. RC1 has six where DL's
// mobyfuncs has eight; the signatures are read off the asm and unconfirmed.
struct MobyHandlers {
    int (*handler0)(MobyInstance *moby);    // the overrides call MB_Sucking here
    int (*handler1)(MobyInstance *moby);
    int (*handler2)(MobyInstance *moby, int arg1, int arg2, float amount);
    int (*handler3)(MobyInstance *moby);
    int (*handler4)(MobyInstance *moby);
    void (*remove)(MobyInstance *moby);
};

struct MobyUpdateEntry {
    int oClass;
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
    int emissionTimer;
    MobyInstance *parent;
    int lifetime;
    int phase;
    // The remaining private work area is not described here.
};
MobyInstance *ThrusterPack_SpawnFlame(MobyInstance *parent);

#endif
