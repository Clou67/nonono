#ifndef AUDIODEC_H
#define AUDIODEC_H

#include "stdint.h"

struct SpuStreamHeader {
    char id[4];
    int32_t size;
    int32_t type;
    int32_t rate;
    int32_t ch;
    int32_t interSize;
    int32_t loopStart;
    int32_t loopEnd;
};

struct SpuStreamBody {
    char id[4];
    int32_t size;
};

enum AudioDecState {
    AUDIO_DEC_HEADER_PENDING,
    AUDIO_DEC_PRESET,
    AUDIO_DEC_PLAYING,
    AUDIO_DEC_PAUSED
};

enum sceMpegStrType {
    sceMpegStrM2V,
    sceMpegStrIPU,
    sceMpegStrPCM,
    sceMpegStrADPCM,
    sceMpegStrDATA
};

struct _AudioDec {
    int32_t state;
    sceMpegStrType type;
    SpuStreamHeader sshd;
    SpuStreamBody ssbd;
    int32_t hdrCount;
    uint8_t *data;
    int32_t put;
    int32_t count;
    int32_t size;
    int32_t totalBytes;
    int32_t iopBuff;
    int32_t iopBuffSize;
    // The IOP/SPU fields follow the Novalis layout.
    int32_t iopLastPos;
    int32_t iopPausePos;
    int32_t totalBytesSent;
    int32_t iopZero;
    int32_t spuPos;
};

int32_t audioDecCreate(_AudioDec *decoder, uint8_t *buffer, int32_t buffer_size, uint8_t *staging_buffer);
int32_t audioDecDelete(_AudioDec *ad);
void audioDecStart(_AudioDec *ad);
void audioDecReset(_AudioDec *ad);
void audioDecBeginPut(_AudioDec *decoder, uint8_t **first, int32_t *first_size,
                      uint8_t **second, int32_t *second_size);
void audioDecEndPut(_AudioDec *ad, int32_t size);
int32_t audioDecIsPageFull(_AudioDec *decoder);
void audioDecSend(_AudioDec *ad);

#endif
