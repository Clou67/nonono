#ifndef GAMEGLOBALS_H
#define GAMEGLOBALS_H

#include "stdint.h"

// Values of gameMode.
enum gameMode_t {
    GAME_MODE_NONE = -2,
    GAME_MODE_DEBUG = -1,
    GAME_MODE_NORMAL = 0,
    GAME_MODE_MOVIE = 1,
    GAME_MODE_SCENE = 2,
    GAME_MODE_PAUSE = 3,
    GAME_MODE_FREEZE = 4,
    GAME_MODE_VENDOR = 5,
    GAME_MODE_SPACE = 6,
    GAME_MODE_CREDITS = 7
};

extern int32_t gameMode;
extern int32_t CutscenePlaying;
// Game time in frames.
extern int32_t worldUpdateTime;
extern int32_t gameLanguage;
// Play time in game frames.
extern int32_t TotalPlayTime;

extern float transStepScale;
extern float transStepScaleSq;
// Scale from a frame count to the per-frame animation playback rate (moby->animIScale).
extern float animationSpeed;
// Seconds the last frame took, as a fraction of a 60Hz frame.
extern float frameTime;
extern float frameTimeSq;
extern float frameTimeCube;
// 5 at 60Hz, 6 at 50Hz.
extern int32_t BlinkFrames;
extern float frameSeconds;
extern float FrameLoad;
extern float PerfLoad;

extern uint8_t MapMirrored;

#endif
