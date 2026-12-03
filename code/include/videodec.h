#ifndef VIDEODEC_H
#define VIDEODEC_H

#include "stdint.h"

#include "readbuf.h"
#include "sce.h"

struct MpegDecoder;
struct sceMpegCbData;

struct sceMpeg {
    int32_t width;
    int32_t height;
    int32_t frameCount;
    int64_t pts;
    int64_t dts;
    uint64_t flags;
    int64_t pts2nd;
    int64_t dts2nd;
    uint64_t flags2nd;
    MpegDecoder *sys;
};

struct TimeStamp {
    int64_t pts;
    int64_t dts;
    int32_t pos;
    int32_t len;
};

struct ViBuf {
    u_long128 *data;
    u_long128 *tag;
    int32_t n;
    int32_t dmaStart;
    int32_t dmaN;
    int32_t readBytes;
    int32_t buffSize;
    sceIpuDmaEnv env;
    int32_t sema;
    int32_t isActive;
    int64_t totalBytes;
    TimeStamp *ts;
    int32_t n_ts;
    int32_t count_ts;
    int32_t wt_ts;
};

struct VideoDec {
    sceMpeg mpeg;
    ViBuf vibuf;
    uint32_t state;
    int32_t sema;
    int32_t hid_endimage;
    int32_t hid_vblank;
};

struct sceMpegCbDataStr;

typedef int32_t (*MpegStreamCallback)(sceMpeg *, sceMpegCbData *, void *);

int32_t videoDecCreate(VideoDec *decoder, uint8_t *work, int32_t work_size, uint64_t *input,
                   uint64_t *tags, int32_t sectors, TimeStamp *timestamps, int32_t timestamp_count);
int32_t videoDecSetStream(VideoDec *decoder, int32_t type, int32_t channel, MpegStreamCallback callback, void *argument);
void videoDecAbort(VideoDec *vd);
uint32_t videoDecGetState(VideoDec *vd);
int32_t videoDecFlush(VideoDec *vd);
int32_t videoDecIsFlushed(VideoDec *vd);
int32_t videoDecDelete(VideoDec *vd);
// Entry point of the decoder thread.
void videoDecMain(void *pvd);

int32_t videoDecBeginPut(VideoDec *decoder, uint8_t **first, int32_t *firstSize, uint8_t **second, int32_t *secondSize);

int32_t viBufBeginPut(ViBuf *buffer, uint8_t **first, int32_t *firstSize, uint8_t **second, int32_t *secondSize);

void videoDecEndPut(VideoDec *vd, int32_t size);

void viBufEndPut(ViBuf *f, int32_t size);

void videoDecReset(VideoDec *vd);

int32_t viBufDelete(ViBuf *f);

uint32_t videoDecSetState(VideoDec *decoder, uint32_t state);

int32_t videoDecPutTs(VideoDec *decoder, int64_t pts, int64_t dts, uint8_t *position, int32_t size);

int32_t viBufPutTs(ViBuf *f, TimeStamp *timestamp);

int32_t videoDecInputCount(VideoDec *vd);

int32_t viBufCount(ViBuf *f);

int32_t mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData);

int32_t viBufAddDMA(ViBuf *f);

int32_t mpegRestartVideoDMA(void);

int32_t viBufRestartDMA(ViBuf *buffer);

int32_t mpegError(sceMpeg *mp, sceMpegCbDataError *cberror, void *anyData);

int32_t mpegStopVideoDMA(void);

int32_t viBufStopDMA(ViBuf *f);

int32_t mpegTimeStamp(sceMpeg *mpeg, sceMpegCbDataTimeStamp *data, void *argument);

int32_t viBufGetTs(ViBuf *f, TimeStamp *timestamp);

int32_t viBufCreate(ViBuf *buffer, uint64_t *input, uint64_t *tags, int32_t sectors, TimeStamp *timestamps, int32_t timestampCount);

int32_t viBufReset(ViBuf *f);

int32_t decBs0(VideoDec *vd);

int32_t viBufFlush(ViBuf *f);

// Copies the source bytes into the free space of a two-part ring buffer, returning the number of bytes written.
int32_t cpy2area(uint8_t *first, int32_t firstSize, uint8_t *second, int32_t secondSize,
             uint8_t *source, int32_t sourceSize, uint8_t *unused, int32_t unusedSize);

uint32_t getFIFOindex(ViBuf *f, void *addr);

void scTag2(uint64_t *tag, uint32_t address, uint32_t id, uint32_t count);

int32_t viBufModifyPts(ViBuf *f, TimeStamp *new_ts);

void setD3_CHCR(uint32_t value);

void setD4_CHCR(uint32_t value);

#endif
