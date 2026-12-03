#ifndef MUSIC_H
#define MUSIC_H

#include "stdint.h"

#include "sce.h"

enum { MUSIC_PRESEEK_PENDING = 1, MUSIC_PRESEEK_COMPLETE = 2 };

// RaC1 playback channel; DL's music_Playing later gained more fields.
struct MusicPlaying {
    uint32_t handle; // 0x00
    int16_t track;
    int16_t volume;
    int16_t flags;
    int16_t status; // 0x0A: playback state, not a bank number
    int16_t pause;
    int16_t unpause;
    int16_t transition; // 0x10: remaining-time callback may start a crossfade
    int16_t unk_12;
    int32_t queuelen; // 0x14: remaining-time polling interval
    int32_t remain;
};

// Resident music state at 0x1516D0, with three 0x1C-byte channel records.
struct MusicGlobals {
    int32_t unk_00;
    int32_t unk_04;
    int16_t read_state; // 0x08
    uint8_t cancel_read;
    uint8_t updatesSuspended;
    int32_t readSector;
    int32_t readSectorCount;
    void *readDestination;
    int32_t unk_18;
    int32_t queuedSpeech;
    union {
        uint32_t transitionRequest; // Retail also tests these four state/request bytes together.
        struct {
            int16_t crossfadeState;
            int8_t requested_track;
            int8_t requested_transition;
        };
    };
    int32_t crossfadeRemainingTime; // 0x24
    int32_t crossfadeInterval;
    int32_t retryTimer;
    sceCdRMode cdReadMode; // 0x30
    MusicPlaying play; // 0x34
    MusicPlaying speech; // 0x50
    MusicPlaying trans; // 0x6C
};

// Speech ids are offset by this much from the ids stored in the help messages.
#define MUSIC_SPEECH_ID_BASE 30000
#define MUSIC_SCENE_SPEECH_BASE 40000

// Values of MusicGlobals::speech.status seen so far; 6 and 7 are the finishing states.
#define MUSIC_STATE_READY 3
#define MUSIC_STATE_STOPPING 5
#define MUSIC_STATE_FINISHING 6

extern MusicGlobals musicGlobals;

int32_t music_LoadBankFromEE(void *buffer, int32_t sector, int32_t sectorCount);

int32_t music_Sync(int32_t wait);
void music_Pause(int32_t speech);
void music_Unpause(void);
void music_RegisterBankCB(void);
int32_t music_PlayPreseekedSpeech(void);
// Nonzero while a music_LoadFile read is still streaming in.
extern int16_t CdReadActive[];

// Returns the byte count when the asynchronous read starts, or zero on failure.
int32_t music_LoadFile(void *destination, int32_t sector, int32_t length);
int32_t music_LoadFileSync(void *destination, int32_t sector, int32_t length);

void music_UnpauseDelay(int32_t time);

void music_LoadBankCB(int32_t reason);

void music_StopLoad(void);

void music_SetTransition(int32_t track, int32_t transition);

void music_PreseekTrackCB(uint32_t result, uint64_t data);

void music_SpeechPreseekCB(uint32_t result, uint64_t data);

void music_StopCB(uint32_t result, uint64_t data);

void music_Stop(void);

void music_Update(void);

void music_Init(void);

extern int32_t cdSpindleControl;
extern int32_t cdStallFrames;
extern int32_t cdSlowedDown __attribute__((section(".sdata")));

void music_StartSpeech_Vendor(int32_t speech, int32_t flags, int32_t volume);
#define MUSIC_PENDING_HANDLE 0xFFFFFFFFU
enum {
    MUSIC_VENDOR_SPEECH_BASE = 10000,
    MUSIC_BINDATA_SPEECH_BASE = 20000,
    MUSIC_SPACE_SPEECH_BASE = 40000,
    MUSIC_QWARK_SPEECH_BASE = 50000,
    MUSIC_HELPGIRL_SPEECH_BASE = 60000,
    MUSIC_HELP_SPEECH_COUNT = 150,
    MUSIC_STREAM_POLL_FRAMES = 10,
    MUSIC_INITIAL_SAMPLE_COUNT = 48000,
    MUSIC_STREAM_PRESEEK_FLAGS = 0x21,
    MUSIC_GROUP_SPEECH = 2
};

void music_StartSpeech_Bindata(int32_t speech, int32_t flags, int32_t volume);

void music_StartSpeech_Space(int32_t speech, int32_t flags, int32_t volume);

void music_StartSpeech_Helpgirl(int32_t speech, int32_t flags, int32_t volume);

void music_StartSpeech_Qwark(int32_t speech, int32_t flags, int32_t volume);

void music_StartSpeech_Help(int32_t speech, int32_t flags, int32_t volume);
extern int32_t HelpSpeechSectors[][MUSIC_HELP_SPEECH_COUNT];

enum { MUSIC_STATE_IDLE = 0, MUSIC_STATE_TRACK_STARTED = 8, MUSIC_STATE_REPLACE_PENDING = 9, MUSIC_CROSSFADE_ARMED = 1, MUSIC_CROSSFADE_RUNNING = 2 };
void music_FreshenCB(uint32_t result, uint64_t data);

void music_StartCB(uint32_t result, uint64_t data);

void music_StartBodyCB(uint32_t result, uint64_t data);

void music_PlayTrackCB(uint32_t result, uint64_t data);

void music_TimeRemainingCB(uint32_t result, uint64_t data);

// One scene speech row spans 148 words in the resident table.
enum { MUSIC_SCENE_SPEECH_WORDS = 148 };
extern int32_t SceneSpeechSectors[][MUSIC_SCENE_SPEECH_WORDS];
void music_StartSpeech(int32_t speech, int32_t flags, int32_t volume);

#endif
