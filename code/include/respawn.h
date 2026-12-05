#ifndef RESPAWN_H
#define RESPAWN_H

#include "stdint.h"
#include "moby.h"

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

struct CheckpointData {
    int32_t set;
    uint8_t padding[12];
    Vec4 position;
    Vec4 rotation;
    uint32_t color;
    uint32_t light;
    int32_t colorManipulator;
    int32_t reverbDepth;
    uint8_t reverbType;
    uint8_t reverbDelay;
    uint8_t reverbFeedback;
    uint8_t unk_43;
    int32_t heroType;
    MobyInstance *hero;
    int32_t heroState;
    MobyVarList vars;
    uint8_t objectState[0x800];
    int32_t musicTrack;
    uint8_t trailingPadding[8];
};

extern CheckpointData LiveCheckpoint;
extern CheckpointData CheckpointSet;

extern uint8_t occlCharTable[][16];
#endif
