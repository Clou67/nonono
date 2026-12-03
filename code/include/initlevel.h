#ifndef INITLEVEL_H
#define INITLEVEL_H

#include "stdint.h"

#include "sce.h"

// Item each level adds to the vendor list when it is reached (0 for none).
extern int32_t LevelVendorItems[];

// Per-level class tables: the index of each moby, tie and shrub class in the level's
// class list (-1 when the level has no such class), its texture lookup and its mip distances.
#define COLL_JOINT_CACHE_KEYS_SIZE 0x10
extern char CollJointCacheKeys[];
extern char MobyClassLookup[0x800];
extern char MobyTexLookup[0xE00];
extern uint32_t MobyMipDists[0xE0 / 4];
extern uint8_t TieClassLookup[0xC00];
extern u_long128 TieTexLookup[0x800 / 16];
extern int32_t TieMipDists[0x80 / 4];
extern uint8_t ShrubClassLookup[0x400];
extern u_long128 ShrubTexLookup[0x400 / 16];
extern int32_t ShrubMipDists[0x40 / 4];

extern int32_t GSloc;
extern int32_t GSbase;

struct GsTextureAllocation {
    int32_t cursor;
    int32_t start;
};

extern GsTextureAllocation gsTextureAllocation;

void ResetParticles(void);

void InitLevel(void);
void UnlockPurchasableItems(void);
void AddToUnlockedList(int32_t level);

#endif
