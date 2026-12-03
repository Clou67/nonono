#ifndef SOUND_H
#define SOUND_H

#include "stdint.h"

#include "moby.h"
#include "volume.h"

void sound_LoadBankCB(uint32_t bank, uint64_t userData);

void snd_PauseAllSoundsInGroup(int32_t group);
void snd_ContinueAllSoundsInGroup(int32_t group);
extern "C" int32_t snd_FlushSoundCommands(void);
extern "C" void snd_StopAllStreams(void);
extern "C" void snd_StreamSafeCheckCDIdle(int32_t wait);
void snd_StopAllSounds(void);
void snd_UnloadBank(int32_t bank);
void snd_ResolveBankXREFS(void);
typedef void (*SndCompleteProc)(uint32_t result, uint64_t userData);
void snd_BankLoadFromEE_CB(void *eeLocation, SndCompleteProc callback, uint64_t userData);
void snd_SetMasterVolume(int32_t group, int32_t volume);

// Sound system state (only the fields known so far).
struct SoundDef {
    float minRange;
    float maxRange;
    int32_t minVolume;
    int32_t maxVolume;
    int32_t minPitch;
    int32_t maxPitch;
    char loop;
    uint8_t flags;
    int16_t index;
    int32_t bank_index;
};

struct Vec4;

struct SoundVoice {
    uint32_t handle; // 0x00
    uint8_t status;
    uint8_t flags;
    uint8_t unk_06[2];
    SoundDef *pSoundDef;
    uint16_t soundIndex;
    int16_t soundId;
    int32_t volume; // 0x10
    int32_t pitch_bend;
    MobyInstance *pMoby;
    int32_t ownerContext;
    Vec4 pos; // 0x20
    Vec4 offset;
    uint32_t occlpos; // 0x40
    uint8_t occl[36];
    uint8_t unk_68[8];
};

// An ambient sound placed in the level (PS3 / DL names).
struct SoundInstance;
typedef void (*SoundUpdateFunc)(SoundInstance *sound);

struct SoundInstance {
    int16_t oClass;
    int16_t mClass;
    SoundUpdateFunc pUpdate;
    // An index into the gameplay file's pVar table until the level is loaded.
    void *pVar;
    float range; // 0x0C
    Cuboid cuboid; // 0x10
};

struct SoundAudioState {
    Vec4 cam_history[4]; // 0x00
    int32_t cam_history_pos;
    int32_t load_busy;
    int32_t group_volume[6]; // 0x48
    int32_t reverb_owner;
    int32_t reverb_depth;
    uint8_t reverb_type;
    uint8_t reverb_delay;
    uint8_t reverb_feedback;
    uint8_t reverb_commands;
    union {
        int32_t pending_commands;
        MobyInstance *occlusionIgnoreMoby; // ignored by camera-offset collision traces
    };
    SoundVoice voices[30]; // 0x70
    int32_t soundInstanceCnt; // 0xD90
    SoundInstance *soundInstances;
    int32_t occlFrame;
    int32_t unk_D9C;
    Vec4 occlSamples[6]; // 0xDA0
};

// Retail indexes from the pool base and accesses a voice one stride later.
// This is an overlapping access window, not an array of headers or a second pool layout.
struct SoundVoiceWindow {
    uint8_t preceding[sizeof(SoundVoice)];
    SoundVoice voice;
};

extern SoundAudioState audioState;
// The sound options: the stereo/mono choice and the music and sound effect sliders.
extern int32_t SoundPlaybackMode;
extern int32_t MusicVolumeSetting;
extern int32_t SoundVolumeSetting;
extern "C" void snd_StartSoundSystem(void);
extern "C" void snd_SetPlaybackMode(int32_t mode);
extern "C" void snd_SetMixerMode(int32_t mode, int32_t enable);
extern "C" void snd_PreAllocReverbWorkArea(int32_t cores, int32_t size);
extern "C" void snd_SetGroupVoiceRange(int32_t group, int32_t first, int32_t last);
char sound_Update(void);
void sound_SetupAmbientFunctions(SoundInstance *sound);
int32_t sound_LevelPlay(int32_t entry, int32_t flags, int32_t owner);

int32_t sound_SetVol(int32_t handle, int32_t volume);

int32_t sound_SetPitch(int32_t handle, int32_t pitch);

void sound_SetReverb(int32_t owner, int32_t type, int32_t depth, int32_t delay, int32_t feedback);

int32_t sound_GetFadeChannel(SoundVoice *channel, Vec4 *position);

void sound_KillChannel(int32_t handle);
int32_t sound_PlayMobySound(int32_t sound, int32_t flags, MobyInstance *moby);
extern SoundDef *LevelSounds;
extern uint32_t levelSoundBank;

void snd_SetReverbEx(int32_t cores, int32_t type, int32_t depth, int32_t delay, int32_t feedback);
void snd_ResetStateAndFlushCommands(void);
void snd_StreamSafeCdCallback(void (*callback)(int32_t reason));
int32_t snd_StreamSafeCdSync(int32_t wait);
void sound_StopAllSounds(void);

int32_t sound_IsHandlePlaying(MobyInstance *moby, int32_t channel);

enum { SOUND_DEF_SQUARED_FADE = 1 };
int32_t sound_GetFade(SoundDef *sound, float distance, float nearRange, float farRange);

int32_t sound_GetPan(int32_t channel, Vec4 *position, Mtx4 *listenerMatrix);

enum { SOUND_OCCLUSION_QUERY = 0x82 };
int32_t sound_Occl(SoundVoice *voice, Vec4 *listenerPosition);

struct SoundUpdateEntry {
    int32_t oClass;
    SoundUpdateFunc pUpdate;
};
extern SoundUpdateEntry soundupdate_vtbl[];

void sound_UpdateAmbient(void);

extern int32_t LevelSoundCount;
int32_t sound_Play(SoundDef *sound, int32_t flags, MobyInstance *moby, Vec4 *position, int32_t volume);

extern int32_t LevelSoundCnt;
int32_t sound_AmbientPlay(int32_t entry, int32_t flags, SoundInstance *sound, int32_t volume);

extern uint8_t FootstepLevelOffsets[];
int32_t sound_FootstepPlay(int32_t surface, int32_t foot, int32_t variant, int32_t flags, MobyInstance *moby);
int32_t sound_MobyPlayByClass(int32_t sound, int32_t flags, MobyInstance *moby, int32_t oClass);

void sound_CamOfs(Vec4 *position);

void sound_StopAllSounds(void);

#endif
