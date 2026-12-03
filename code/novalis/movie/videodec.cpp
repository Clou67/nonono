#include "stdint.h"
#include "common.h"
#include "movie.h"

// MPEG sequence end code (as stream bytes) that videoDecFlush feeds the decoder.
uint8_t VideoSequenceEndCode[4] = { 0x00, 0x00, 0x01, 0xB7 };

enum {
    MPEG_CALLBACK_ERROR = 0,
    MPEG_CALLBACK_NO_DATA = 1,
    MPEG_CALLBACK_STOP_DMA = 2,
    MPEG_CALLBACK_RESTART_DMA = 3,
    MPEG_CALLBACK_TIMESTAMP = 5
};

int32_t videoDecCreate(VideoDec *decoder, uint8_t *work, int32_t workSize, uint64_t *input, uint64_t *tags, int32_t sectors, TimeStamp *timestamps, int32_t timestampCount)
{
    sceMpegCreate(&decoder->mpeg, work, workSize);
    sceMpegAddCallback(&decoder->mpeg, MPEG_CALLBACK_ERROR, (MpegStreamCallback)mpegError, 0);
    sceMpegAddCallback(&decoder->mpeg, MPEG_CALLBACK_NO_DATA, mpegNodata, 0);
    sceMpegAddCallback(&decoder->mpeg, MPEG_CALLBACK_STOP_DMA, (MpegStreamCallback)mpegStopVideoDMA, 0);
    sceMpegAddCallback(&decoder->mpeg, MPEG_CALLBACK_RESTART_DMA, (MpegStreamCallback)mpegRestartVideoDMA, 0);
    sceMpegAddCallback(&decoder->mpeg, MPEG_CALLBACK_TIMESTAMP, (MpegStreamCallback)mpegTimeStamp, 0);
    videoDecReset(decoder);
    viBufCreate(&decoder->vibuf, input, tags, sectors, timestamps, timestampCount);
    return 1;
}

TEXT_PADDING(0x27BD0010, 0x00000000);

int32_t videoDecSetStream(VideoDec *decoder, int32_t type, int32_t channel, MpegStreamCallback callback, void *argument)
{
    sceMpegAddStrCallback(&decoder->mpeg, type, channel, callback, argument);
    return 1;
}

int32_t videoDecBeginPut(VideoDec *decoder, uint8_t **first, int32_t *firstSize, uint8_t **second, int32_t *secondSize)
{
    return viBufBeginPut(&decoder->vibuf, first, firstSize, second, secondSize);
}

void videoDecEndPut(VideoDec *vd, int32_t size)
{
    viBufEndPut(&vd->vibuf, size);
}

void videoDecReset(VideoDec *vd)
{
    vd->state = 0;
}

int32_t videoDecDelete(VideoDec *vd)
{
    viBufDelete(&vd->vibuf);
    videoDecRelease(&vd->mpeg);
    return 1;
}

void videoDecAbort(VideoDec *vd)
{
    vd->state = 1;
}

uint32_t videoDecGetState(VideoDec *vd)
{
    return vd->state;
}

uint32_t videoDecSetState(VideoDec *decoder, uint32_t state)
{
    uint32_t oldState = decoder->state;
    decoder->state = state;
    return oldState;
}

int32_t videoDecPutTs(VideoDec *decoder, int64_t pts, int64_t dts, uint8_t *position, int32_t size)
{
    TimeStamp timestamp;
    timestamp.pts = pts;
    timestamp.dts = dts;
    timestamp.pos = position - (uint8_t *)decoder->vibuf.data;
    timestamp.len = size;
    return viBufPutTs(&moviePlayer->video_dec.vibuf, &timestamp);
}

int32_t videoDecInputCount(VideoDec *vd)
{
    return viBufCount(&vd->vibuf);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/movie/videodec", func_0031CBA8);

#ifdef ALLOW_NON_MATCHING
enum {
    MPEG_PHYSICAL_ADDRESS_MASK = 0x0FFFFFFF,
    MPEG_UNCACHED_ACCELERATED_BASE = 0x20000000,
    VIDEO_DECODER_FLUSHING = 2
};

int32_t videoDecFlush(VideoDec *vd)
{
    uint8_t sequenceEnd[4] = { 0x00, 0x00, 0x01, 0xB7 };
    uint8_t *first;
    int32_t firstSize;
    uint8_t *second;
    int32_t secondSize;

    videoDecBeginPut(vd, &first, &firstSize, &second, &secondSize);

    if (firstSize + secondSize < (int32_t)sizeof(sequenceEnd))
        return 0;

    int32_t copied = cpy2area((uint8_t *)(((uint32_t)first & MPEG_PHYSICAL_ADDRESS_MASK) | MPEG_UNCACHED_ACCELERATED_BASE), firstSize, (uint8_t *)(((uint32_t)second & MPEG_PHYSICAL_ADDRESS_MASK) | MPEG_UNCACHED_ACCELERATED_BASE), secondSize, sequenceEnd, sizeof(sequenceEnd), 0, 0);
    videoDecEndPut(&moviePlayer->video_dec, copied);
    viBufFlush(&vd->vibuf);

    if (vd->state == 0)
        vd->state = VIDEO_DECODER_FLUSHING;
    return 1;
}
#else
INCLUDE_ASM("code/_generated/novalis/nonmatchings/movie/videodec", videoDecFlush__FP8VideoDec);
#endif

int32_t videoDecIsFlushed(VideoDec *vd)
{
    int32_t flushed = 0;
    if (videoDecInputCount(vd) == 0)
        flushed = videoDecIsDecoderEmpty(&vd->mpeg) > 0;
    return flushed;
}

enum {
    VIDEO_DECODER_ABORTED = 1,
    VIDEO_DECODER_FINISHED = 3
};

void videoDecMain(void *pvd)
{
    VideoDec *decoder = (VideoDec *)pvd;
    viBufReset(&decoder->vibuf);
    voBufReset(&moviePlayer->vo_buf);
    decBs0(decoder);

    while (moviePlayer->vo_buf.count != 0 && videoDecGetState(decoder) != VIDEO_DECODER_ABORTED) {
    }

    videoDecSetState(decoder, VIDEO_DECODER_FINISHED);
}

void setImageTag(uint32_t (*packets)[2], VoData *frame, int32_t width, int32_t height);
void printf_stub(const char *format, ...);

int32_t decBs0(VideoDec *vd)
{
    int32_t result = 1;
    while (!sceMpegIsEnd(&vd->mpeg)) {
        if (videoDecGetState(vd) == VIDEO_DECODER_ABORTED) {
            result = -1;
            printf_stub("decode thread: aborted\n");
            break;
        }

        VoData *frame;
        while ((frame = voBufGetData(&moviePlayer->vo_buf)) == 0) {
            switchThread();
        }
        if (sceMpegGetPicture(&vd->mpeg, frame, 0x340) < 0)
            ErrMessage("sceMpegGetPicture() decode error");

        if (vd->mpeg.frameCount == 0) {
            int32_t width = vd->mpeg.width;
            int32_t height = vd->mpeg.height;
            for (int32_t index = 0; index < moviePlayer->vo_buf.size; index++) {
                setImageTag(moviePlayer->vo_buf.tag[index].v, &moviePlayer->vo_buf.data[index], width, height);
            }
        }
        voBufIncCount(&moviePlayer->vo_buf);
        switchThread();
    }

    sceMpegReset(&vd->mpeg);
    return result;
}

void printf_stub(const char *format, ...);

int32_t mpegError(sceMpeg *mp, sceMpegCbDataError *cberror, void *anyData)
{
    printf_stub("%s\n", cberror->message);
    return 1;
}

int32_t mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *anyData)
{
    switchThread();
    viBufAddDMA(&moviePlayer->video_dec.vibuf);
    return 1;
}

int32_t mpegStopVideoDMA(void)
{
    viBufStopDMA(&moviePlayer->video_dec.vibuf);
    return 1;
}

int32_t mpegRestartVideoDMA(void)
{
    viBufRestartDMA(&moviePlayer->video_dec.vibuf);
    return 1;
}

int32_t mpegTimeStamp(sceMpeg *mpeg, sceMpegCbDataTimeStamp *data, void *argument)
{
    TimeStamp timestamp;
    viBufGetTs(&moviePlayer->video_dec.vibuf, &timestamp);
    data->pts = timestamp.pts;
    data->dts = timestamp.dts;
    return 1;
}
