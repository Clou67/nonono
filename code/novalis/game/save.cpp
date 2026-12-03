#include "stdint.h"
#include "common.h"
#include "fastfunc.h"
#include "hero.h"
#include "mathfunc_inline.h"
#include "music.h"
#include "sound.h"
#include "respawn.h"

int32_t FindOrAssignBoltSourceSlot(int32_t level, int32_t uid)
{
    int32_t index = -1;

    if (uid >= 0) {
        uid++;
        index = 63;
        while (index >= 0 && BoltSources[level][index].uid != uid && BoltSources[level][index].uid != 0) {
            index--;
        }

        if (index >= 0)
            BoltSources[level][index].uid = uid;
    }

    return index;
}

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
extern MobyVarList LiveMobyVars;
extern MobyVarList SavedMobyVars;
extern int32_t Level;

void ClearCheckpointData(void)
{
    FastMemSet(&LiveCheckpoint, 0, sizeof(LiveCheckpoint));
    FastMemSet(&CheckpointSet, 0, sizeof(CheckpointSet));
    FastMemSet(CheckpointBits, 0, sizeof(CheckpointBits));
}

void SetSpawnPoint(Vec4 *position, Vec4 *rotation)
{
    MobyVarList *savedVars = &SavedMobyVars;
    MobyVarList *liveVars = &LiveMobyVars;
    FastMemCopy32(savedVars, liveVars, sizeof(MobyVarList));

    int32_t level = Level;
    uint8_t *source = (uint8_t *)(liveVars + 1);
    uint8_t *destination = (uint8_t *)(savedVars + 1);

    for (int32_t index = 0; index < 0x7FF; index++, source++) {
        int32_t state = *source;
        uint8_t objectState = state;
        if (objectState != 0 && (objectState == 1 || occlCharTable[level][objectState - 2] == 0xFF)) {
            uint32_t mask = 1 << (index & 31);
            *((uint8_t *)(index + (uint32_t)destination)) = state;
            LevelCheckpointBits[level][index >> 5] |= mask;
            CheckpointBits[index >> 5] |= mask;
        }
    }

    CheckpointSet.set = 1;
    CopyVec4Inline(&CheckpointSet.position, position);
    CopyVec4Inline(&CheckpointSet.rotation, rotation);

    MobyInstance *moby = Hero.moby;
    CheckpointSet.color = moby->color;
    CheckpointSet.light = moby->light;
    CheckpointSet.colorManipulator = moby->colorManipulator;
    CheckpointSet.heroType = Hero.type;
    CheckpointSet.hero = moby;
    CheckpointSet.heroState = Hero.requestedState;
    CheckpointSet.reverbDepth = audioState.reverb_depth;
    CheckpointSet.reverbType = audioState.reverb_type;
    CheckpointSet.reverbDelay = audioState.reverb_delay;
    CheckpointSet.reverbFeedback = audioState.reverb_feedback;

    if (musicGlobals.requested_track != -1)
        CheckpointSet.musicTrack = musicGlobals.requested_track;
    else
        CheckpointSet.musicTrack = musicGlobals.play.track;
}

extern MobyInstance *MobyInstances;
extern MobyInstance *MobyInstancePermEnd;
void PostUpdateMoby(MobyInstance *moby);
void SetHeroType(int32_t type, int32_t state, MobyInstance *moby);
void FastEulerToMtx(Mtx4 *transform, Vec4 *rotation);
void Camera_resetToFollow(void);

void RestoreCheckpoint(void)
{
    if (!CheckpointSet.set) {
        FastMemSet(&LiveCheckpoint, 0, sizeof(CheckpointData));
        return;
    }

    FastMemCopy32(&LiveCheckpoint, &CheckpointSet, sizeof(CheckpointData));

    CopyVec4Inline(&Hero.position, &CheckpointSet.position);
    CopyVec4Inline(&Hero.rotation, &CheckpointSet.rotation);

    Hero.moby->color = CheckpointSet.color;
    Hero.moby->light = CheckpointSet.light;
    Hero.moby->colorManipulator = CheckpointSet.colorManipulator;

    audioState.reverb_depth = CheckpointSet.reverbDepth;
    audioState.reverb_type = CheckpointSet.reverbType;
    audioState.reverb_delay = CheckpointSet.reverbDelay;
    audioState.reverb_feedback = CheckpointSet.reverbFeedback;
    audioState.reverb_commands |= 7;
    musicGlobals.play.track = CheckpointSet.musicTrack;
    int32_t type = CheckpointSet.heroType;

    if (type != 0 && type != 3) {
        int32_t oClass = 0;
        switch (type) {
        case 1:
            oClass = 0x57;
            break;
        case 2:
            oClass = 0x1A3;
            break;
        default:
            FastTrap();
            break;
        }

        for (int32_t index = 0; &MobyInstances[index] < MobyInstancePermEnd; index++) {
            MobyInstance *moby = &MobyInstances[index];
            if ((int16_t)moby->oClass == oClass) {
                SetHeroType(CheckpointSet.heroType, CheckpointSet.heroState, moby);
                break;
            }
        }
    }

    PostUpdateMoby(Hero.moby);
    FastEulerToMtx(&Hero.moby->transform, &Hero.rotation);
    Camera_resetToFollow();
    LoadData();
}


MobyInstance *FindMobyByUID(int32_t unused, int32_t uid)
{
    for (MobyInstance *moby = MobyInstances; moby != MobyInstancePermEnd; moby++) {
        if ((int16_t)moby->uid == uid)
            return moby;
    }

    return 0;
}

void RestoreMobyVarList(MobyVarList *list)
{
    for (int32_t index = 0; index < list->count; index++) {
        MobyVarEntry *entry = &list->entries[index];
        MobyInstance *moby = FindMobyByUID(entry->oClass, entry->uid);
        if (moby != 0) {
            uint8_t *destination;
            if (entry->isMoby == 1)
                destination = (uint8_t *)(entry->offset + (int32_t)moby);
            else
                destination = (uint8_t *)(entry->offset + (int32_t)moby->pVar);
            FastMemCopy32(destination, entry->data, entry->size);
        }
    }
}

void LoadData(void)
{
    RestoreMobyVarList(&SavedMobyVars);
}

void RegisterSaveData(void *data, int32_t size, MobyInstance *moby, int32_t isMoby, MobyVarList *list)
{
    int16_t uid = moby->uid;
    int16_t oClass = moby->oClass;
    int32_t offset = (int16_t)(isMoby == 1 ? (uint32_t)data - (uint32_t)moby : (uint32_t)data - (uint16_t)(uint32_t)moby->pVar);

    for (int32_t index = 0; index < list->count; index++) {
        MobyVarEntry *entry = &list->entries[index];
        if (entry->offset == offset && entry->size == size && uid == entry->uid && oClass == entry->oClass) {
            // A matching entry can change where a newly appended value will be restored.
            isMoby = entry->isMoby;
            if (isMoby != 0) {
                FastMemCopy32(entry->data, data, size);
                return;
            }
        }
    }

    MobyVarEntry *entry = &list->entries[list->count++];
    entry->offset = offset;
    FastMemCopy32(entry->data, data, size);
    entry->size = size;
    entry->isMoby = isMoby;
    entry->uid = uid;
    entry->oClass = oClass;
}
