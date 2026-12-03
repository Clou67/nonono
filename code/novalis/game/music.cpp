#include "stdint.h"
#include "common.h"
#include "vuchain.h"
#include "music.h"
#include "sound.h"
#include "fastfunc.h"
#include "wad.h"
#include "gameglobals.h"
#include "help.h"

// Device prefix for music files on the disc; nothing in the overlay reads it.
char MusicCdromDevice[] = "cdrom0:";

void music_Init(void)
{
    musicGlobals.cdReadMode.trycount = 32;
    musicGlobals.unk_00 = 0;
    musicGlobals.cdReadMode.spindlctrl = 0;
    musicGlobals.cdReadMode.datapattern = 0;
    musicGlobals.cdReadMode.pad = 0;
    musicGlobals.play.handle = 0;
    musicGlobals.play.status = 0;
    musicGlobals.speech.handle = 0;
    musicGlobals.speech.status = 0;
    musicGlobals.trans.handle = 0;
    musicGlobals.trans.status = 0;

    musicGlobals.queuedSpeech = -1;
    musicGlobals.requested_track = -1;

    snd_InitVAGStreamingEx(4, 0xF000, 0, 1);
    while (snd_FlushSoundCommands()) {}
    music_RegisterBankCB();
}

void snd_StreamSafeCdCallback(void (*callback)(int32_t reason));
void music_LoadBankCB(int32_t reason);

void music_RegisterBankCB(void)
{
    snd_StreamSafeCdCallback(music_LoadBankCB);
}

void music_StartSpeech_Helpgirl(int32_t speech, int32_t flags, int32_t volume)
{
    int32_t sector = bootAssets.helpgirlSpeech[speech - MUSIC_HELPGIRL_SPEECH_BASE].offset;
    if (sector && !musicGlobals.speech.handle) {
        musicGlobals.speech.handle = MUSIC_PENDING_HANDLE;
        musicGlobals.speech.status = MUSIC_PRESEEK_PENDING;
        musicGlobals.speech.track = speech;
        musicGlobals.speech.flags = flags;
        musicGlobals.speech.queuelen = MUSIC_STREAM_POLL_FRAMES;
        musicGlobals.speech.remain = MUSIC_INITIAL_SAMPLE_COUNT;
        musicGlobals.speech.volume = volume;
        musicGlobals.speech.transition = 0;
        snd_PlayVAGStreamByLocEx_CB(sector, 0, 0, 0, volume, 0, MUSIC_GROUP_SPEECH, 0, MUSIC_STREAM_PRESEEK_FLAGS, music_SpeechPreseekCB, (uint64_t)(uint32_t)&musicGlobals.speech);
    }
}

void music_StartSpeech_Qwark(int32_t speech, int32_t flags, int32_t volume)
{
    int32_t sector = bootAssets.qwarkSpeech[speech - MUSIC_QWARK_SPEECH_BASE][gameLanguage];
    if (sector && !musicGlobals.speech.handle) {
        musicGlobals.speech.handle = MUSIC_PENDING_HANDLE;
        musicGlobals.speech.status = MUSIC_PRESEEK_PENDING;
        musicGlobals.speech.track = speech;
        musicGlobals.speech.flags = flags;
        musicGlobals.speech.queuelen = MUSIC_STREAM_POLL_FRAMES;
        musicGlobals.speech.remain = MUSIC_INITIAL_SAMPLE_COUNT;
        musicGlobals.speech.volume = volume;
        musicGlobals.speech.transition = 0;
        snd_PlayVAGStreamByLocEx_CB(sector, 0, 0, 0, volume, 0, MUSIC_GROUP_SPEECH, 0, MUSIC_STREAM_PRESEEK_FLAGS, music_SpeechPreseekCB, (uint64_t)(uint32_t)&musicGlobals.speech);
    }
}

void music_StartSpeech_Space(int32_t speech, int32_t flags, int32_t volume)
{
    int32_t sector = bootAssets.spaceSpeech[speech - MUSIC_SPACE_SPEECH_BASE].offset;
    if (sector && !musicGlobals.speech.handle) {
        musicGlobals.speech.handle = MUSIC_PENDING_HANDLE;
        musicGlobals.speech.status = MUSIC_PRESEEK_PENDING;
        musicGlobals.speech.track = speech;
        musicGlobals.speech.flags = flags;
        musicGlobals.speech.queuelen = MUSIC_STREAM_POLL_FRAMES;
        musicGlobals.speech.remain = MUSIC_INITIAL_SAMPLE_COUNT;
        musicGlobals.speech.volume = volume;
        musicGlobals.speech.transition = 0;
        snd_PlayVAGStreamByLocEx_CB(sector, 0, 0, 0, volume, 0, MUSIC_GROUP_SPEECH, 0, MUSIC_STREAM_PRESEEK_FLAGS, music_SpeechPreseekCB, (uint64_t)(uint32_t)&musicGlobals.speech);
    }
}

void music_StartSpeech_Help(int32_t speech, int32_t flags, int32_t volume)
{
    int32_t byteOffset = speech * (int32_t)sizeof(int32_t) + gameLanguage * (int32_t)sizeof(HelpSpeechSectors[0]);
    int32_t *sector = (int32_t *)((uint8_t *)HelpSpeechSectors + byteOffset);
    if (*sector && !musicGlobals.speech.handle) {
        musicGlobals.speech.handle = MUSIC_PENDING_HANDLE;
        musicGlobals.speech.status = MUSIC_PRESEEK_PENDING;
        musicGlobals.speech.track = speech;
        musicGlobals.speech.flags = flags;
        musicGlobals.speech.queuelen = MUSIC_STREAM_POLL_FRAMES;
        musicGlobals.speech.remain = MUSIC_INITIAL_SAMPLE_COUNT;
        musicGlobals.speech.volume = volume;
        musicGlobals.speech.transition = 0;
        snd_PlayVAGStreamByLocEx_CB(*sector, 0, 0, 0, sceneHelpMsgFlag0 ? volume : 0, 0, MUSIC_GROUP_SPEECH, 0, MUSIC_STREAM_PRESEEK_FLAGS, music_SpeechPreseekCB, (uint64_t)(uint32_t)&musicGlobals.speech);
    }
}

void music_StartSpeech_Bindata(int32_t speech, int32_t flags, int32_t volume)
{
    int32_t sector = bootAssets.bindataSpeech[speech - MUSIC_BINDATA_SPEECH_BASE].offset;
    if (sector && !musicGlobals.speech.handle) {
        musicGlobals.speech.handle = MUSIC_PENDING_HANDLE;
        musicGlobals.speech.status = MUSIC_PRESEEK_PENDING;
        musicGlobals.speech.track = speech;
        musicGlobals.speech.flags = flags;
        musicGlobals.speech.queuelen = MUSIC_STREAM_POLL_FRAMES;
        musicGlobals.speech.remain = MUSIC_INITIAL_SAMPLE_COUNT;
        musicGlobals.speech.volume = volume;
        musicGlobals.speech.transition = 0;
        snd_PlayVAGStreamByLocEx_CB(sector, 0, 0, 0, volume, 0, MUSIC_GROUP_SPEECH, 0, MUSIC_STREAM_PRESEEK_FLAGS, music_SpeechPreseekCB, (uint64_t)(uint32_t)&musicGlobals.speech);
    }
}

void music_StartSpeech_Vendor(int32_t speech, int32_t flags, int32_t volume)
{
    int32_t sector = bootAssets.vendorSpeech[speech - MUSIC_VENDOR_SPEECH_BASE].offset;
    if (sector && !musicGlobals.speech.handle) {
        musicGlobals.speech.handle = MUSIC_PENDING_HANDLE;
        musicGlobals.speech.status = MUSIC_PRESEEK_PENDING;
        musicGlobals.speech.track = speech;
        musicGlobals.speech.flags = flags;
        musicGlobals.speech.queuelen = MUSIC_STREAM_POLL_FRAMES;
        musicGlobals.speech.remain = MUSIC_INITIAL_SAMPLE_COUNT;
        musicGlobals.speech.volume = volume;
        musicGlobals.speech.transition = 0;
        snd_PlayVAGStreamByLocEx_CB(sector, 0, 0, 0, volume, 0, MUSIC_GROUP_SPEECH, 0, MUSIC_STREAM_PRESEEK_FLAGS, music_SpeechPreseekCB, (uint64_t)(uint32_t)&musicGlobals.speech);
    }
}

void music_StartSpeech(int32_t speech, int32_t flags, int32_t volume)
{
    if (speech >= MUSIC_HELPGIRL_SPEECH_BASE)
        music_StartSpeech_Helpgirl(speech, flags, volume);

    else if (speech >= MUSIC_QWARK_SPEECH_BASE)
        music_StartSpeech_Qwark(speech, flags, volume);

    else if (speech >= MUSIC_SPACE_SPEECH_BASE)
        music_StartSpeech_Space(speech, flags, volume);

    else if (speech >= MUSIC_SPEECH_ID_BASE)
        music_StartSpeech_Help(speech, flags, volume);

    else if (speech >= MUSIC_BINDATA_SPEECH_BASE)
        music_StartSpeech_Bindata(speech, flags, volume);

    else if (speech >= MUSIC_VENDOR_SPEECH_BASE)
        music_StartSpeech_Vendor(speech, flags, volume);

    else {
        int32_t byteOffset = speech * (int32_t)sizeof(SceneSpeechSectors[0]) + gameLanguage * (int32_t)sizeof(int32_t);
        int32_t sector = *(int32_t *)((uint8_t *)SceneSpeechSectors + byteOffset);
        if (sector && !musicGlobals.speech.handle) {
            musicGlobals.speech.handle = MUSIC_PENDING_HANDLE;
            musicGlobals.speech.status = MUSIC_PRESEEK_PENDING;
            musicGlobals.speech.track = speech;
            musicGlobals.speech.flags = flags;
            musicGlobals.speech.queuelen = MUSIC_STREAM_POLL_FRAMES;
            musicGlobals.speech.remain = MUSIC_INITIAL_SAMPLE_COUNT;
            musicGlobals.speech.volume = volume;
            musicGlobals.speech.transition = 0;
            snd_PlayVAGStreamByLocEx_CB(sector, 0, 0, 0, (int16_t)volume, 0, MUSIC_GROUP_SPEECH, 0, MUSIC_STREAM_PRESEEK_FLAGS, music_SpeechPreseekCB, (uint64_t)(uint32_t)&musicGlobals.speech);
        }
    }
}


enum { MUSIC_STATE_PLAYING = 4 };

void snd_ContinueVAGStream(uint32_t handle);

int32_t music_PlayPreseekedSpeech(void)
{
    if (musicGlobals.speech.handle && musicGlobals.speech.status == MUSIC_STATE_READY) {
        snd_ContinueVAGStream(musicGlobals.speech.handle);
        musicGlobals.speech.status = MUSIC_STATE_PLAYING;
        return 1;
    }

    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/music", music_PreseekTrack);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/music", music_StartTrack);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/music", music_StartTrackBody);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/music", music_Transition);

void music_SetTransition(int32_t track, int32_t transition)
{
    if (musicGlobals.play.track == track && musicGlobals.requested_track == -1)
        return;

    if (!musicGlobals.play.status && !musicGlobals.trans.status)
        musicGlobals.play.track = track;

    else {
        musicGlobals.requested_track = track;
        musicGlobals.requested_transition = transition;
    }
}

void music_Stop(void)
{
    if (musicGlobals.play.handle == 0xFFFFFFFF) {
        do {
            snd_FlushSoundCommands();
        } while (musicGlobals.play.handle == 0xFFFFFFFF);
    }

    if (musicGlobals.trans.handle == 0xFFFFFFFF) {
        do {
            snd_FlushSoundCommands();
        } while (musicGlobals.trans.handle == 0xFFFFFFFF);
    }

    if (musicGlobals.speech.handle == 0xFFFFFFFF) {
        do {
            snd_FlushSoundCommands();
        } while (musicGlobals.speech.handle == 0xFFFFFFFF);
    }

    snd_StopAllStreams();
    while (snd_FlushSoundCommands() != 0) {
    }

    snd_StreamSafeCheckCDIdle(1);
    int32_t requestedTrack = musicGlobals.requested_track;
    musicGlobals.play.status = 0;
    musicGlobals.play.flags = 0;
    musicGlobals.play.handle = 0;
    if (requestedTrack != -1)
        musicGlobals.play.track = requestedTrack;

    musicGlobals.speech.status = 0;
    musicGlobals.speech.flags = 0;
    musicGlobals.speech.handle = 0;
    musicGlobals.trans.status = 0;
    musicGlobals.trans.flags = 0;
    musicGlobals.trans.handle = 0;
    musicGlobals.crossfadeState = 0;
    musicGlobals.requested_track = -1;
    musicGlobals.requested_transition = -1;
}

enum { MUSIC_COMMAND_PAUSE = -0x8000 };

void music_Pause(int32_t speech)
{
    if (speech) {
        musicGlobals.speech.pause = MUSIC_COMMAND_PAUSE;
        musicGlobals.speech.unpause = 0;
    }

    musicGlobals.play.pause = MUSIC_COMMAND_PAUSE;
    musicGlobals.play.unpause = 0;
    musicGlobals.trans.pause = MUSIC_COMMAND_PAUSE;
    musicGlobals.trans.unpause = 0;
}

enum { MUSIC_COMMAND_RESUME = 4 };

void music_Unpause(void)
{
    musicGlobals.play.pause = MUSIC_COMMAND_RESUME;
    musicGlobals.trans.pause = MUSIC_COMMAND_RESUME;
    musicGlobals.speech.pause = MUSIC_COMMAND_RESUME;
}

enum { MUSIC_PAUSED_FLAG = 0x8000 };

void music_UnpauseDelay(int32_t time)
{
    if (musicGlobals.play.pause & MUSIC_PAUSED_FLAG)
        musicGlobals.play.unpause = time;
    if (musicGlobals.trans.pause & MUSIC_PAUSED_FLAG)
        musicGlobals.trans.unpause = time;
    if (musicGlobals.speech.pause & MUSIC_PAUSED_FLAG)
        musicGlobals.speech.unpause = time;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/music", music_UpdateStream);

void music_StartTrack(int32_t track, int32_t flags, int32_t volume);
void music_StartTrackBody(int32_t track, int32_t flags, int32_t volume);
int32_t music_Transition(int32_t track, int32_t transitionTrack, int32_t flags, int32_t volume);
void music_UpdateStream(MusicPlaying *stream);
void music_PreseekTrack(int32_t track, int32_t flags, int32_t volume);
void music_StopCB(uint32_t result, uint64_t data);
int32_t snd_StreamSafeCdSync(int32_t wait);
void snd_ContinueVAGStream(uint32_t handle);

enum {
    MUSIC_CROSSFADE_IDLE = 0,
    MUSIC_CROSSFADE_FADE_OUT_PRIMARY = 2,
    MUSIC_CROSSFADE_WAIT_TO_PRESEEK_PRIMARY = 3,
    MUSIC_CROSSFADE_WAIT_TO_CONTINUE_PRIMARY = 4,
    MUSIC_CROSSFADE_WAIT_TO_RESET = 5,
    MUSIC_READ_PENDING_RETRY = 2
};

void music_Update(void)
{
    int8_t requestedTrack;
    int32_t fadeVolume;
    int32_t handle;
    int16_t pendingState;

    if (musicGlobals.updatesSuspended != 0)
        return;

    if (!(musicGlobals.play.pause & 0x8000) && !(musicGlobals.play.status & 0x8000)) {
        if (musicGlobals.play.handle == 0 && (musicGlobals.play.flags & 1) && musicGlobals.requested_track == -1) {
            music_StartTrack(musicGlobals.play.track, (int16_t)musicGlobals.play.flags, musicGlobals.play.volume);
        } else if (musicGlobals.play.status != 9 && musicGlobals.play.handle != 0) {
            if (musicGlobals.play.handle != 0xFFFFFFFF && musicGlobals.play.status == 8)
                music_StartTrackBody(musicGlobals.play.track, musicGlobals.play.flags, musicGlobals.play.volume);
        }
    }

    if (FastDecTimer(musicGlobals.retryTimer) != 0) {
        requestedTrack = musicGlobals.requested_track;
        if (requestedTrack != -1 && musicGlobals.crossfadeState == MUSIC_CROSSFADE_IDLE) {
            if (musicGlobals.play.track != requestedTrack) {
                if (musicGlobals.requested_transition == -1 || music_Transition(requestedTrack, musicGlobals.requested_transition, musicGlobals.play.flags, musicGlobals.play.volume) != 0) {
                    musicGlobals.retryTimer = FastScaleRoundInt(7) * 60.0f;
                }
            } else {
                musicGlobals.requested_track = -1;
            }
        }
    }

    if (musicGlobals.queuedSpeech >= 0) {
        if (musicGlobals.speech.handle != 0) {
            if ((uint16_t)musicGlobals.speech.status - 6 >= 2U)
                musicGlobals.speech.status = 5;
        } else {
            music_StartSpeech(musicGlobals.queuedSpeech, 0, 0x400);
            musicGlobals.queuedSpeech = -1;
        }
    }

    if (musicGlobals.play.status != 9 && musicGlobals.play.handle != 0xFFFFFFFF && !(musicGlobals.play.pause & 0x8000) && !(musicGlobals.play.status & 0x8000) && !(musicGlobals.trans.pause & 0x8000) && !(musicGlobals.trans.status & 0x8000)) {
        switch (musicGlobals.crossfadeState) {
        case MUSIC_CROSSFADE_FADE_OUT_PRIMARY:
            fadeVolume = musicGlobals.play.volume * (musicGlobals.crossfadeInterval - (musicGlobals.crossfadeRemainingTime - musicGlobals.trans.remain)) / musicGlobals.crossfadeInterval;
            if (fadeVolume <= 0 || ((musicGlobals.trans.status != 4 || musicGlobals.trans.transition == 0) && musicGlobals.trans.handle == 0) || (handle = musicGlobals.play.handle) == 0) {
                musicGlobals.crossfadeState = MUSIC_CROSSFADE_WAIT_TO_PRESEEK_PRIMARY;
                musicGlobals.play.status = 5;
            } else if (musicGlobals.play.status != 9) {
                *(uint32_t *)&musicGlobals.play.handle = 0xFFFFFFFF;
                snd_SetSoundParams_CB(handle, 5, fadeVolume, 0, 0, 0, music_StopCB, (uint64_t)&musicGlobals.play.handle);
            }
            break;
        case MUSIC_CROSSFADE_WAIT_TO_PRESEEK_PRIMARY:
            if (musicGlobals.play.status == 0 && (musicGlobals.trans.transition != 0 || musicGlobals.trans.handle == 0)) {
                music_PreseekTrack(musicGlobals.requested_track, musicGlobals.play.flags, musicGlobals.play.volume);
                musicGlobals.requested_track = -1;
                musicGlobals.crossfadeState = MUSIC_CROSSFADE_WAIT_TO_CONTINUE_PRIMARY;
            }
            break;
        case MUSIC_CROSSFADE_WAIT_TO_CONTINUE_PRIMARY:
            if (musicGlobals.play.status == 3) {
                if (musicGlobals.trans.remain < musicGlobals.crossfadeInterval || musicGlobals.trans.status != 4 || (musicGlobals.trans.transition == 0 && musicGlobals.trans.handle == 0)) {
                    snd_ContinueVAGStream(musicGlobals.play.handle);
                    musicGlobals.play.status = 8;
                    musicGlobals.crossfadeState = MUSIC_CROSSFADE_WAIT_TO_RESET;
                }
            }
            break;
        case MUSIC_CROSSFADE_WAIT_TO_RESET:
            if (musicGlobals.trans.status != 4 || musicGlobals.trans.transition == 0)
                musicGlobals.crossfadeState = MUSIC_CROSSFADE_IDLE;
            break;
        }
    }

    music_UpdateStream(&musicGlobals.play);
    music_UpdateStream(&musicGlobals.trans);
    music_UpdateStream(&musicGlobals.speech);

    if (musicGlobals.cancel_read != 0) {
        if (snd_StreamSafeCdSync(1) == 0) {
            musicGlobals.read_state = 0;
            musicGlobals.cancel_read = 0;
        }
    } else {
        pendingState = musicGlobals.read_state;
        if (pendingState == MUSIC_READ_PENDING_RETRY) {
            musicGlobals.read_state = 0;
            music_LoadFile(musicGlobals.readDestination, musicGlobals.readSector, musicGlobals.readSectorCount);
            if (musicGlobals.read_state == 0)
                musicGlobals.read_state = pendingState;
        }
    }
}

int32_t snd_StreamSafeCdBreak(void);

void music_StopLoad(void)
{
    if (musicGlobals.read_state != 0) {
        snd_StreamSafeCdBreak();
        musicGlobals.cancel_read = 1;
    }
}

int32_t music_LoadBankFromEE(void *buffer, int32_t sector, int32_t sectorCount)
{
    sceCdRMode mode = musicGlobals.cdReadMode;
    mode.spindlctrl = cdSpindleControl;
    cdStallFrames = 0;
    cdSlowedDown = 0;
    sceCdRead(sector, sectorCount, buffer, &mode);
    return 1;
}

int32_t music_LoadFile(void *destination, int32_t sector, int32_t length)
{
    if (!musicGlobals.read_state && length) {
        if (snd_StreamSafeCdRead(sector, length, destination, &musicGlobals.cdReadMode)) {
            musicGlobals.readDestination = destination;
            musicGlobals.read_state = 1;
            musicGlobals.readSector = sector;
            musicGlobals.readSectorCount = length;
            return length << 11;
        }

        printf_stub("****Load file failed to start!****\n");
        FastTrap();
    }

    return 0;
}

int32_t music_LoadFileSync(void *destination, int32_t sector, int32_t length)
{
    int32_t result = music_LoadFile(destination, sector, length);
    if (result) {
        while (musicGlobals.read_state) {
            sceGsSyncV(0);
            music_Update();
            snd_UnkFunction_0012eb00();
            snd_FlushSoundCommands();
            snd_UnkFunction_0012eaf0();
        }
    }
    return result;
}

int32_t music_Sync(int32_t wait)
{
    if (wait) {
        while (musicGlobals.read_state) {
            sceGsSyncV(0);
            music_Update();
            snd_UnkFunction_0012eb00();
            snd_FlushSoundCommands();
            snd_UnkFunction_0012eaf0();
        }
    }

    else {
        music_Update();
        snd_UnkFunction_0012eb00();
        snd_FlushSoundCommands();
        snd_UnkFunction_0012eaf0();
    }

    return musicGlobals.read_state;
}

int32_t snd_StreamSafeCdGetError(void);
enum { MUSIC_READ_COMPLETE = 1, MUSIC_READ_IDLE = 0, MUSIC_READ_FAILED = 2 };

void music_LoadBankCB(int32_t reason)
{
    if (reason == MUSIC_READ_COMPLETE) {
        musicGlobals.read_state = MUSIC_READ_IDLE;
        if (snd_StreamSafeCdGetError() != 0)
            musicGlobals.read_state = MUSIC_READ_FAILED;
    }
}

void music_FreshenCB(uint32_t result, uint64_t data)
{
    MusicPlaying *playing = (MusicPlaying *)(int32_t)data;
    if (playing && result) {
        if (playing->status == MUSIC_PRESEEK_COMPLETE)
            playing->status = MUSIC_STATE_READY;
    }
}


void music_SpeechPreseekCB(uint32_t result, uint64_t data)
{
    MusicPlaying *playing = (MusicPlaying *)(int32_t)data;
    if (playing) {
        playing->handle = result;
        if (result) {
            if (playing->status == MUSIC_PRESEEK_PENDING)
                playing->status = MUSIC_PRESEEK_COMPLETE;
        }

        else
            music_StartSpeech(musicGlobals.speech.track, musicGlobals.speech.flags, musicGlobals.speech.volume);
    }
}

void music_PreseekTrack(int32_t track, int32_t flags, int32_t volume);

void music_PreseekTrackCB(uint32_t result, uint64_t data)
{
    MusicPlaying *playing = (MusicPlaying *)(int32_t)data;
    if (playing) {
        playing->handle = result;
        if (result) {
            if (playing->status == MUSIC_PRESEEK_PENDING)
                playing->status = MUSIC_PRESEEK_COMPLETE;
        }

        else
            music_PreseekTrack(musicGlobals.play.track, musicGlobals.play.flags, musicGlobals.play.volume);
    }
}

void music_StartCB(uint32_t result, uint64_t data)
{
    MusicPlaying *playing = (MusicPlaying *)(int32_t)data;
    if (playing) {
        playing->handle = result;
        if (result) {
            if (playing->status == MUSIC_PRESEEK_PENDING) {
                playing->status = MUSIC_STATE_PLAYING;
                if (playing->transition)
                    musicGlobals.crossfadeState = MUSIC_CROSSFADE_ARMED;
            }
        }

        else
            playing->status = MUSIC_STATE_IDLE;
    }
}

void music_StartBodyCB(uint32_t result, uint64_t data)
{
    MusicPlaying *playing = (MusicPlaying *)(int32_t)data;
    if (playing) {
        if ((int32_t)result < 0)
            playing->handle = result;

        if (result) {
            if (playing->status == MUSIC_STATE_REPLACE_PENDING) {
                playing->status = MUSIC_STATE_PLAYING;
                if (playing->transition)
                    musicGlobals.crossfadeState = MUSIC_CROSSFADE_ARMED;
            }
        }

        else
            playing->status = MUSIC_STATE_IDLE;
    }
}

void music_PlayTrackCB(uint32_t result, uint64_t data)
{
    MusicPlaying *playing = (MusicPlaying *)(int32_t)data;
    if (playing) {
        playing->handle = result;
        if (result) {
            if (playing->status == MUSIC_PRESEEK_PENDING)
                playing->status = MUSIC_STATE_TRACK_STARTED;
        }

        else
            playing->status = MUSIC_STATE_IDLE;
    }
}

static const uint32_t MUSIC_STOP_PENDING = 0xFFFFFFFF;
enum { MUSIC_STOP_COMPLETE = 7 };

void music_StopCB(uint32_t result, uint64_t data)
{
    MusicPlaying *playing = (MusicPlaying *)(int32_t)data;
    if (playing) {
        if (playing->handle != MUSIC_STOP_PENDING)
            printf_stub("wtf\n");

        else {
            playing->handle = result;
            if (!result)
                playing->status = MUSIC_STOP_COMPLETE;
        }
    }
}

void music_TimeRemainingCB(uint32_t result, uint64_t data)
{
    MusicPlaying *playing = (MusicPlaying *)(int32_t)data;
    if (playing) {
        playing->remain = result;
        if (playing->transition && musicGlobals.crossfadeState == MUSIC_CROSSFADE_ARMED && result) {
            musicGlobals.crossfadeState = MUSIC_CROSSFADE_RUNNING;
            musicGlobals.crossfadeRemainingTime = playing->remain;
            musicGlobals.crossfadeInterval = playing->remain / 4;
        }
    }
}
