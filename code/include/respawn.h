#ifndef RESPAWN_H
#define RESPAWN_H

#include "stdint.h"

struct MobyVarEntry {
    int32_t offset;
    uint8_t data[4];
    uint16_t size;
    int16_t isMoby;
    int16_t uid;
    int16_t oClass;
};

struct MobyVarList {
    int32_t count;
    MobyVarEntry entries[64];
};

struct Vec4;
void ClearCheckpointData(void);
void RestoreCheckpoint(void);
void SetSpawnPoint(Vec4 *position, Vec4 *rotation);

struct MobyInstance;
MobyInstance *FindMobyByUID(int32_t unused, int32_t uid);

void RestoreMobyVarList(MobyVarList *vars);
void LoadData(void);

void RegisterSaveData(void *data, int32_t size, MobyInstance *moby, int32_t isMoby, MobyVarList *list);

struct BoltSourceStats {
    int16_t uid;
    int16_t bolts;
};
extern BoltSourceStats BoltSources[][64];

int32_t FindOrAssignBoltSourceSlot(int32_t level, int32_t uid);

// One bit per moby uid: set at the checkpoint, and per level for every checkpoint reached.
extern int32_t CheckpointBits[64];
extern int32_t LevelCheckpointBits[][64];

#endif
