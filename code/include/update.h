#ifndef UPDATE_H
#define UPDATE_H

void update_stub(void);
void mode_creditsInit(void);
void mode_creditsUnInit(void);

// The credits slideshow: the slide being shown and the two buffers its images alternate between.
struct CreditsState {
    short unk_00;
    short slide;
    char unk_04[4];
    void *firstBuffer;  // 0x08
    void *secondBuffer; // 0x0C
};

extern CreditsState Credits;

struct MoviePlayer;

// Movie request StartMovie records for the cinematic mode to play, and the memory it reserved for the decoder and player.
extern int PendingMovieSector;
extern int PendingMovieLength;
extern int PendingMovieLanguage;
extern unsigned char *PendingMovieDecoderMemory;
extern MoviePlayer *PendingMoviePlayerMemory;

void mode_cinematicInit(void);
void UpdateCinematic(void);
void StartMovie(int sector, int length, int language);
void PlayHelpMovie(int movie);
void PlaySpecialMovie(int movie);
void PlayInfobotMovie(int movie);

#endif
