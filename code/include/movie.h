#ifndef MOVIE_H
#define MOVIE_H

#include "stdint.h"

#include "audiodec.h"
#include "readbuf.h"
#include "sce.h"
#include "strfile.h"
#include "videodec.h"
#include "vobuf.h"

enum {
    MOVIE_INPUT_SECTOR_SIZE = 0x800,
    MOVIE_INPUT_SECTORS = 0x100,
    MOVIE_TIMESTAMP_COUNT = 0x200,
    MOVIE_AUDIO_BUFFER_SIZE = 0x2000,
    MOVIE_DECODER_STACK_SIZE = 0x4000
};

struct MoviePlayer {
    ReadBuf read_buf;
    uint8_t unk_5000c[0x34];
    uint8_t audio_buf[MOVIE_AUDIO_BUFFER_SIZE];
    uint8_t vi_buf_data[MOVIE_INPUT_SECTORS][MOVIE_INPUT_SECTOR_SIZE];
    uint8_t decoder_stack[MOVIE_DECODER_STACK_SIZE];
    TimeStamp vi_buf_ts[MOVIE_TIMESTAMP_COUNT];
    StrFile str_file;
    VideoDec video_dec;
    _AudioDec audio_dec;
    uint8_t unk_d9164[4];
    VoBuf vo_buf;
};

// Layout of the decoder buffer passed to playMpegMovie.
struct MovieDecoderMemory {
    VoData output_frames[2];
    VoTag output_tags[2];
    u_long128 input_tags[MOVIE_INPUT_SECTORS + 1];
    uint8_t adpcm_staging[0x400];
    uint8_t unk_1c8590[0x30];
    uint8_t mpeg_work[0xEB768];
};

extern MoviePlayer *moviePlayer;
extern uint8_t *movieDecoderBuffer;
extern int32_t movieDecoderThread;

// How the movie can be skipped: MOVIE_SKIP_DISABLED, 0 for Start only, or MOVIE_SKIP_ANY_BUTTON.
// Sampled again when checking whether Start is allowed.
extern volatile int32_t decodeMode;
extern int32_t GoodiesMenuUnlocked;

int32_t playMpegMovie(int32_t sector, int32_t size, uint8_t *decoder_buffer, MoviePlayer *player, int32_t language);
int32_t readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file);
void switchThread(void);
int32_t isAudioOK(void);
int32_t initAll(int32_t lsn, int32_t size, int32_t language);
void termAll(void);
void ErrMessage(char *message);
void proceedAudio(void);

#endif
