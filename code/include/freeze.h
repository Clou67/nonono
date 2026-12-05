#ifndef FREEZE_H
#define FREEZE_H

#include "stdint.h"

#include "font.h"
extern int32_t freezeStatsTimeRefA[2];
extern int32_t freezeStatsScoreRefA[2];

// Values of freeze_t::mode.
enum freeze_mode {
    FREEZE_MODE_CONFIRM_CANCEL,
    FREEZE_MODE_TRIANGLE_SET_SHIP_FLAG,
    FREEZE_MODE_AWAIT_CROSS,
    FREEZE_MODE_STATE_DISPATCH,
    FREEZE_MODE_TRIANGLE_HIDE_HERO,
    FREEZE_MODE_DELAYED_CONTINUE,
    FREEZE_MODE_VIDEO_MODE_TEST
};

// Dialog ids for mode_freezeInit.
#define FREEZE_DIALOG_CONFIRM 0
#define FREEZE_DIALOG_SAVE_FAILED 3
#define FREEZE_DIALOG_LOG_HELP 5
#define FREEZE_DIALOG_60HZ_CONFIRM 6

// State of the dialog shown while the game is frozen.
struct freeze_t {
    int32_t mode;
    int32_t countdown;
    char *query;
    char *ans1;
    char *ans2;
    int32_t prevGameMode;
    int32_t restorePage;
    int32_t updTimers[4];
};

extern freeze_t Freeze;

// Which occlusion the frozen scene is drawn with.
extern int32_t OcclMode;

// Nonzero while the video mode test wants PAL.
extern uint8_t PalModeRequest;

extern int16_t LevelChangePending[];
extern int32_t RilgarRetryCount;
extern int32_t KaleboRetryCount;

// Pending level load and its destination level.
extern int32_t g_newlevel;
extern int32_t g_newlevelnum;

void ChangeLevel(int32_t level);

int32_t GetLastFreezeDialogType(void);
void DrawDialogText(void);
void mode_freezeInit(int32_t dialog, int32_t restorePage);

#endif
