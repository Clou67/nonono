#ifndef UPDATE_H
#define UPDATE_H

#include "stdint.h"

void update_stub(void);
void mode_creditsInit(void);
void mode_creditsUnInit(void);

// The credits slideshow: the slide being shown and the two buffers its images alternate between.
struct CreditsState {
    int16_t unk_00;
    int16_t slide;
    char unk_04[4];
    void *firstBuffer;  // 0x08
    void *secondBuffer; // 0x0C
};

extern CreditsState Credits;

struct MoviePlayer;

// Movie request StartMovie records for the cinematic mode to play, and the memory it reserved for the decoder and player.
extern int32_t PendingMovieSector;
extern int32_t PendingMovieLength;
extern int32_t PendingMovieLanguage;
extern uint8_t *PendingMovieDecoderMemory;
extern MoviePlayer *PendingMoviePlayerMemory;

void mode_cinematicInit(void);
void UpdateCinematic(void);
void StartMovie(int32_t sector, int32_t length, int32_t language);
void PlayHelpMovie(int32_t movie);
void PlaySpecialMovie(int32_t movie);
void PlayInfobotMovie(int32_t movie);

extern int32_t ControllerIdleFrames;
void UpdateGameCounters(void);

#endif
