#include "common.h"
#include "camera.h"
#include "fastfunc.h"
#include "sound.h"
#include "vuchain.h"
#include "initlevel.h"
#include "collision.h"
#include "mathfunc_inline.h"
#include "mobyutil.h"

void sound_CamOfs(Vec4 *position)
{
    enum { SOUND_CAMERA_TRACE_FLAGS = 0x82 };
    MB_randVector(position, 0.5f, 6.0f);
    Vec4 *cameraPosition = &GameCamera.position;
    FastVec3Add(position, position, cameraPosition);

    if (CollLine(cameraPosition, position, SOUND_CAMERA_TRACE_FLAGS, audioState.occlusionIgnoreMoby, 0)) {
        FastSubVec3(position, &MemSlots.collisionPoint, cameraPosition);
        FastVec3Scale(position, position, 0.75f);
        FastVec3Add(position, position, cameraPosition);
    }
}

int sound_Occl(SoundVoice *voice, Vec4 *listenerPosition)
{
    Vec4 testPosition;
    FastSubVec3(&testPosition, &voice->pos, &GameCamera.position);
    FastVec3Scale(&testPosition, &testPosition, 0.75f);
    FastVec4ScaleLength(&testPosition, &testPosition, 64.0f);
    FastVec3Add(&testPosition, &testPosition, &GameCamera.position);
    return CollLine(listenerPosition, &testPosition, SOUND_OCCLUSION_QUERY, voice->pMoby, 0);
}

int sound_GetFade(SoundDef *sound, float distance, float nearRange, float farRange)
{
    int result;
    if (sound->flags & SOUND_DEF_SQUARED_FADE) {
        if (distance <= nearRange)
            result = sound->maxVolume;
        else if (farRange <= distance)
            result = sound->minVolume;
        else {
            float volume = FastIntToFloat(sound->maxVolume - sound->minVolume);
            float remaining = farRange - distance;
            float range = farRange - nearRange;
            result = sound->minVolume + FastFloatToInt(remaining * remaining * volume / (range * range));
        }
    }
    else {
        if (distance <= nearRange)
            result = sound->maxVolume;
        else if (farRange <= distance)
            result = sound->minVolume;
        else {
            float volume = FastIntToFloat(sound->maxVolume - sound->minVolume);
            result = sound->minVolume + FastFloatToInt((farRange - distance) * volume / (farRange - nearRange));
        }
    }
    return result;
}

int sound_GetFade(SoundDef *definition, float distance, float nearDistance, float farDistance);

int sound_GetFadeChannel(SoundVoice *channel, Vec4 *position)
{
    float distance = FastVec3Dist(position, &GameCamera.position);
    SoundDef *definition = channel->pSoundDef;
    return sound_GetFade(definition, distance, definition->minRange, definition->maxRange);
}

int sound_GetPan(int channel, Vec4 *position, Mtx4 *listenerMatrix)
{
    Vec4 relativePosition;
    FastSubVec3(&relativePosition, position, &GameCamera.position);
    FastTransformVec4(&relativePosition, &relativePosition, listenerMatrix);

    float panScale = FastClampFloat(FastVec3Length(&relativePosition.x) - 1.0f, 0.0f, 1.0f);
    return FastFloatToInt(-FastArcTan(relativePosition.x, relativePosition.y) * 180.0f * panScale * 0.31830987f);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", sound_Init);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", sound_Update);

int sound_IsHandlePlaying(MobyInstance *moby, int channel)
{
    if (channel >= 0 && audioState.voices[channel].pMoby == moby) {
        unsigned int status = audioState.voices[channel].status;
        if (status - 1 < 2)
            return 1;
    }
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", func_002A1338);

enum { SOUND_VOICE_FREE = 0, SOUND_VOICE_STOP_REQUESTED = 4, SOUND_VOICE_STOP_PENDING = 6, SOUND_VOICE_START_QUEUED = 7 };

void sound_KillChannel(int handle)
{
    if (handle < 0)
        return;

    SoundVoiceWindow *window = (SoundVoiceWindow *)((unsigned char *)&audioState + handle * sizeof(SoundVoice));
    unsigned char status = window->voice.status;
    if (status == SOUND_VOICE_START_QUEUED) {
        window->voice.pMoby = 0;
        window->voice.ownerContext = 0;
        window->voice.status = SOUND_VOICE_FREE;
        return;
    }

    if (status != SOUND_VOICE_FREE && status != SOUND_VOICE_STOP_PENDING)
        window->voice.status = SOUND_VOICE_STOP_REQUESTED;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", sound_Play);

int sound_PlayMobySound(int sound, int flags, MobyInstance *moby)
{
    if (moby == 0)
        return -1;

    MobyClass *mobyClass = moby->pClass;

    if (mobyClass == 0)
        return -1;

    SoundDef *soundDefs = mobyClass->soundDefs;

    if (soundDefs == 0)
        return -1;

    if (sound >= mobyClass->soundCount)
        return -1;

    int handle = sound_Play(&soundDefs[sound], flags, moby, 0, 0x400);
    if (handle >= 0) {
        SoundVoiceWindow *window = (SoundVoiceWindow *)((unsigned char *)&audioState + handle * sizeof(SoundVoice));
        window->voice.pMoby = moby;
        window->voice.soundId = sound;
    }

    return handle;
}

int sound_MobyPlayByClass(int sound, int flags, MobyInstance *moby, int oClass)
{
    MobyClass *mobyClass = MobyClasses[(unsigned char)MobyClassLookup[oClass]];
    if (!mobyClass)
        return -1;

    if (sound >= mobyClass->soundCount)
        return -1;

    int handle = sound_Play(&mobyClass->soundDefs[sound], flags, moby, 0, 0x400);
    if (handle >= 0) {
        SoundVoiceWindow *window = (SoundVoiceWindow *)((unsigned char *)&audioState + handle * sizeof(SoundVoice));
        window->voice.pMoby = moby;
        window->voice.soundId = sound;
    }

    return handle;
}

int sound_LevelPlay(int entry, int flags, int owner)
{
    if (entry >= LevelSoundCount)
        return -1;

    int handle = sound_Play(&LevelSounds[entry], flags, (MobyInstance *)owner, 0, 0x400);
    if (handle >= 0) {
        SoundVoiceWindow *window = (SoundVoiceWindow *)((unsigned char *)&audioState + handle * sizeof(SoundVoice));
        window->voice.pMoby = (MobyInstance *)owner;
        window->voice.soundId = entry;
    }

    return handle;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", func_002A1800);

int sound_AmbientPlay(int entry, int flags, SoundInstance *sound, int volume)
{
    if (entry >= LevelSoundCnt)
        return -1;

    int handle = sound_Play(&LevelSounds[entry], flags, 0, &sound->cuboid.pos, volume);
    if (handle >= 0) {
        SoundVoiceWindow *window = (SoundVoiceWindow *)((unsigned char *)&audioState + handle * sizeof(SoundVoice));
        window->voice.ownerContext = (int)sound;
        window->voice.soundId = entry;
    }

    return handle;
}

int sound_FootstepPlay(int surface, int foot, int variant, int flags, MobyInstance *moby)
{
    int sound = FootstepLevelOffsets[Level] + surface * 4 + foot * 2 + variant + LevelSoundCount;
    if (sound >= LevelSoundCnt)
        return -1;

    int handle = sound_Play(&LevelSounds[sound], flags, moby, 0, 0x400);
    if (handle >= 0) {
        SoundVoiceWindow *window = (SoundVoiceWindow *)((unsigned char *)&audioState + handle * sizeof(SoundVoice));
        window->voice.pMoby = moby;
        window->voice.soundId = sound;
    }

    return handle;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", func_002A1960);

int sound_SetVol(int handle, int volume)
{
    unsigned int offset = handle * sizeof(SoundVoice);
    SoundVoiceWindow *window = (SoundVoiceWindow *)(offset + (unsigned int)&audioState);
    window->voice.volume = volume;
    return 1;
}

int sound_SetPitch(int handle, int pitch)
{
    unsigned int offset = handle * sizeof(SoundVoice);
    SoundVoiceWindow *window = (SoundVoiceWindow *)(offset + (unsigned int)&audioState);
    window->voice.pitch_bend = pitch;
    return 1;
}

void sound_SetupAmbientFunctions(SoundInstance *sound)
{
    int handler;
    for (handler = 0; soundupdate_vtbl[handler].oClass != -1 && soundupdate_vtbl[handler].oClass != sound->oClass; handler++) {}

    sound->mClass = handler;
    sound->pUpdate = soundupdate_vtbl[handler].pUpdate;
}

void sound_UpdateAmbient(void)
{
    for (int soundIndex = 0; soundIndex < audioState.soundInstanceCnt; soundIndex++) {
        SoundInstance *sound = (SoundInstance *)(soundIndex * sizeof(SoundInstance) + (int)audioState.soundInstances);
        if (sound->pUpdate)
            sound->pUpdate(sound);
    }
}

enum { REVERB_TYPE = 1, REVERB_DELAY_FEEDBACK = 2, REVERB_DEPTH = 4 };

void sound_SetReverb(int owner, int type, int depth, int delay, int feedback)
{
    audioState.reverb_owner = owner;
    if (audioState.reverb_type != type) {
        audioState.reverb_type = type;
        audioState.reverb_commands |= REVERB_TYPE;
    }

    if (audioState.reverb_depth != depth) {
        audioState.reverb_depth = depth;
        audioState.reverb_commands |= REVERB_DEPTH;
    }

    if (audioState.reverb_delay != delay || audioState.reverb_feedback != feedback) {
        audioState.reverb_feedback = feedback;
        audioState.reverb_delay = delay;
        audioState.reverb_commands |= REVERB_DELAY_FEEDBACK;
    }
}

void sound_StopAllSounds(void)
{
    snd_UnkFunction_0012eb00();
    snd_FlushSoundCommands();
    snd_StopAllSounds();

    while (snd_FlushSoundCommands()) {}

    for (int history = 0; history < 4; history++)
        ClearVec4Inline(&audioState.cam_history[history]);

    audioState.cam_history_pos = 0;

    for (int voice = 0; voice < 30; voice++) {
        audioState.voices[voice].handle = 0;
        audioState.voices[voice].status = 0;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", func_002A1BB0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", func_002A1BC8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/sound", func_002A1C10);
