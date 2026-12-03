#ifndef HELP_H
#define HELP_H

#include "stdint.h"

// An entry of the help message table loaded with the level.
struct HelpMsg {
    char *text;
    int32_t id;
    int32_t vag;
    int32_t unk;
};

#define HELP_NO_VAG -1
#define HELP_NO_MESSAGE -1

// How often a message has been shown, when it was last shown (in time buckets) and
// the levels it was shown in (one bit per level).
struct HelpDatum {
    uint16_t timesUsed;
    uint16_t lastTime;
    uint32_t level_die;
};

#define HELP_DATUM_COUNT 0x94

// Values of HelpDef::state.
enum help_state {
    HELP_STATE_IDLE,
    HELP_STATE_BOX_OPENING,
    HELP_STATE_PROMPT,
    HELP_STATE_PROMPT_TO_BOX,
    HELP_STATE_TEXT_FADE_IN,
    HELP_STATE_TEXT_SHOWN,
    HELP_STATE_TEXT_FADE_OUT,
    HELP_STATE_BOX_CLOSING,
    HELP_STATE_SUSPENDED
};

struct HelpDef {
    int32_t state;
    int32_t counter;
    int32_t half_width;
    int32_t half_height;
    int32_t center_x;
    int32_t center_y;
    int32_t frame_half_width;
    int32_t frame_half_height;
    int32_t message_index;
    int32_t message_id;
    int32_t message_flg;
    int32_t num_message;
    int32_t ready;
    int32_t ready_timer;
    int16_t suspend;
    int16_t text_shown;
    int32_t suspend_timer;
};

// A row of the table tying help ids to their messages; either column can be searched.
struct HelpPair {
    int16_t column[2];
};

#define HELP_PAIR_COUNT 150

extern HelpDef Help;
extern HelpMsg *HelpMsgs;
extern HelpDatum HelpDataMessages[];
extern HelpPair HelpPairs[];

// Set while the scene allows the help box to be drawn and heard.
extern uint8_t sceneHelpMsgFlag0;
extern uint8_t sceneHelpMsgFlag1;

// Log of the help messages shown, most recent last.
extern uint8_t activeMessageRecords[];
extern int32_t activeMessageRecordCount;

void Help_Skip(void);
int32_t Help_QueueMessage(int32_t id, int32_t flag);
void Help_Kill(void);
void Help_ClearUsedSinceDeath(void);
int32_t Help_FindIndex(int32_t id);
char *msg_string(int32_t id);
void Help_Suspend(void);
void Help_Resume(void);
void Help_StartMessageBox(void);
void Help_Update(void);
void Help_DrawIconBox(void);
void Help_Draw(void);
int32_t Help_FindPairIndex(int16_t id, int32_t reverse, uint16_t *other);
void Help_AddToLog(int32_t id);

#endif
