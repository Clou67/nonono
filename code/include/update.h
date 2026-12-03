#ifndef UPDATE_H
#define UPDATE_H

void update_stub(void);
void mode_creditsUnInit(void);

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
