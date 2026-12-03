#include "stdint.h"
#include "audiodec.h"
#include "common.h"
#include "framebuf.h"
#include "sce.h"

extern uint8_t *movieAdpcmStagingBuffer;

int32_t snd_InitMovieSound(int32_t block_size, int32_t page_size, int32_t transfer_size, int32_t spu_address, int32_t left_voice, int32_t right_voice);

void snd_CloseMovieSound(void);

void snd_StartMovieSound(int32_t iop_buffer, int32_t buffer_size, int32_t iop_offset, int32_t rate, int32_t channels);

void snd_ResetMovieSound(void);

void sendADPCM(_AudioDec *decoder);

void snd_UpdateMovieADPCM(int32_t size, int32_t offset);

int32_t snd_GetMovieNAX(void);

enum {
    ADPCM_BLOCK_SIZE = 0x400,
    ADPCM_PAGE_SIZE = 0x1000,
    ADPCM_FRAME_SIZE = 0x10,
    ADPCM_FLAGS_OFFSET = 1,
    ADPCM_LOOP_END = 1,
    ADPCM_LOOP_REPEAT = 2,
    ADPCM_LOOP_START = 4,
    STREAM_HEADER_SIZE = sizeof(SpuStreamHeader) + sizeof(SpuStreamBody)
};

int32_t audioDecCreate(_AudioDec *decoder, uint8_t *buffer, int32_t bufferSize, uint8_t *stagingBuffer)
{
    FastMemSetZero(&decoder->sshd, sizeof(decoder->sshd));
    decoder->data = buffer;
    decoder->size = bufferSize;
    decoder->type = sceMpegStrADPCM;
    decoder->state = AUDIO_DEC_HEADER_PENDING;
    decoder->hdrCount = 0;
    decoder->put = 0;
    decoder->count = 0;
    decoder->totalBytes = 0;
    decoder->iopLastPos = 0;
    decoder->totalBytesSent = 0;
    decoder->iopZero = 0;
    decoder->spuPos = 0;
    movieAdpcmStagingBuffer = stagingBuffer;
    decoder->iopBuffSize = ADPCM_BLOCK_SIZE;
    int32_t movieHandle = snd_InitMovieSound(ADPCM_BLOCK_SIZE, ADPCM_PAGE_SIZE, ADPCM_BLOCK_SIZE, 0, 5, 3);
    decoder->iopBuff = movieHandle;

    if (movieHandle < 0)
        return 0;

    return 1;
}

int32_t audioDecDelete(_AudioDec *ad)
{
    snd_CloseMovieSound();
    return 1;
}

TEXT_PADDING(0x27BD0010, 0);

void audioDecStart(_AudioDec *ad)
{
    snd_StartMovieSound(ad->iopBuff, (ad->iopBuffSize / ADPCM_BLOCK_SIZE) * ADPCM_BLOCK_SIZE, ad->iopZero, ad->sshd.rate, ad->sshd.ch);
    ad->state = AUDIO_DEC_PLAYING;
}

void audioDecReset(_AudioDec *ad)
{
    snd_ResetMovieSound();
    ad->state = AUDIO_DEC_HEADER_PENDING;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->iopLastPos = 0;
    ad->totalBytesSent = 0;
    ad->iopZero = 0;
}

void audioDecBeginPut(_AudioDec *decoder, uint8_t **first, int32_t *firstSize, uint8_t **second, int32_t *secondSize)
{
    if (decoder->state == AUDIO_DEC_HEADER_PENDING) {
        if (decoder->type != sceMpegStrDATA) {
            *first = (uint8_t *)&decoder->sshd + decoder->hdrCount;
            *firstSize = STREAM_HEADER_SIZE - decoder->hdrCount;
            *second = decoder->data;
            *secondSize = decoder->size;
        }

        else {
            *first = decoder->data;
            *firstSize = decoder->size;
            *second = 0;
            *secondSize = 0;
        }
    }

    else {
        int32_t freeSpace = decoder->size - decoder->count;
        if (decoder->size - decoder->put >= freeSpace) {
            *first = decoder->data + decoder->put;
            *firstSize = freeSpace;
            *second = 0;
            *secondSize = 0;
        }

        else {
            *first = decoder->data + decoder->put;
            *firstSize = decoder->size - decoder->put;
            *second = decoder->data;
            *secondSize = freeSpace - (decoder->size - decoder->put);
        }
    }
}

void audioDecEndPut(_AudioDec *ad, int32_t size)
{
    if (ad->state == AUDIO_DEC_HEADER_PENDING) {
        if (ad->type != sceMpegStrDATA) {
            int32_t headerSpace = STREAM_HEADER_SIZE - ad->hdrCount;
            int32_t headerBytes = headerSpace < size ? headerSpace : size;
            ad->hdrCount += headerBytes;
            if (ad->hdrCount >= STREAM_HEADER_SIZE)
                ad->state = AUDIO_DEC_PRESET;

            size -= headerBytes;
        }

        else {
            ad->state = AUDIO_DEC_PRESET;
        }
    }

    ad->size = ad->size / ADPCM_BLOCK_SIZE * ADPCM_BLOCK_SIZE;
    ad->put = (ad->put + size) % ad->size;
    ad->count += size;
    ad->totalBytes += size;
}

int32_t audioDecIsPageFull(_AudioDec *decoder)
{
    return decoder->iopLastPos >= ADPCM_PAGE_SIZE;
}

void audioDecSend(_AudioDec *ad)
{
    if (ad->state != AUDIO_DEC_HEADER_PENDING)
        sendADPCM(ad);
}

void sendToSPU(_AudioDec *decoder, uint8_t *source, int32_t size, int32_t offset)
{
    SifDmaTransfer transfer;
    int32_t dmaId;

    FlushCache(0);
    transfer.source = source;
    transfer.destination = (void *)decoder->iopBuff;
    transfer.size = size;
    transfer.attributes = 0;

    do {
        dmaId = sceSifSetDma(&transfer, 1);
    } while (dmaId == 0);

    while (sceSifDmaStat(dmaId) >= 0) {
    }

    snd_UpdateMovieADPCM(size, offset);
}

void sendADPCM(_AudioDec *ad)
{
    int32_t available = 0;

    switch (ad->state) {
    case AUDIO_DEC_PRESET:
        if (ad->count < ADPCM_PAGE_SIZE)
            return;

        available = ADPCM_PAGE_SIZE - ad->iopLastPos;
        break;

    case AUDIO_DEC_PLAYING:
        available = (snd_GetMovieNAX() - ad->spuPos) & (ADPCM_PAGE_SIZE - 1);
        break;

    case AUDIO_DEC_PAUSED:
        return;
    }

    while (available >= ADPCM_BLOCK_SIZE && ad->count >= ad->sshd.ch * ADPCM_BLOCK_SIZE) {
        for (int32_t channel = 0; channel < ad->sshd.ch; channel++) {
            uint8_t *readCursor = ad->data + (ad->put - ad->count + ad->size) % ad->size;
            readCursor += channel * ad->sshd.interSize;
            uint8_t *writeCursor = movieAdpcmStagingBuffer;
            int32_t copied = 0;

            while (copied < ADPCM_BLOCK_SIZE) {
                for (int32_t byteIndex = 0; byteIndex < ad->sshd.interSize; byteIndex++) {
                    *writeCursor++ = *readCursor++;
                    copied++;
                }
                readCursor += ad->sshd.interSize * (ad->sshd.ch - 1);
            }

            if (ad->spuPos + ADPCM_BLOCK_SIZE == ADPCM_PAGE_SIZE)
                movieAdpcmStagingBuffer[ADPCM_BLOCK_SIZE - ADPCM_FRAME_SIZE + ADPCM_FLAGS_OFFSET] = ADPCM_LOOP_END | ADPCM_LOOP_REPEAT;

            if (ad->spuPos == 0) {
                uint8_t *stagingBuffer = movieAdpcmStagingBuffer;
                stagingBuffer[ADPCM_FLAGS_OFFSET] = ADPCM_LOOP_START | ADPCM_LOOP_REPEAT;
                stagingBuffer[ADPCM_FRAME_SIZE + ADPCM_FLAGS_OFFSET] = ADPCM_LOOP_REPEAT;
            }
            sendToSPU(ad, movieAdpcmStagingBuffer, ADPCM_BLOCK_SIZE, channel * ADPCM_PAGE_SIZE + ad->spuPos);
        }

        ad->spuPos = (ad->spuPos + ADPCM_BLOCK_SIZE) % ADPCM_PAGE_SIZE;
        ad->count -= ad->sshd.ch * ADPCM_BLOCK_SIZE;
        ad->iopLastPos += ADPCM_BLOCK_SIZE;
        available -= ADPCM_BLOCK_SIZE;
    }
}
