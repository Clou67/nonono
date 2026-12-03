#include "stdint.h"
#include "common.h"
#include "movie.h"
#include "read.h"

struct MoviePutSpans {
    uint8_t *first;
    int32_t firstSize;
    uint8_t *second;
    int32_t secondSize;
};

void ErrMessage(char *message);

int32_t videoCallback(sceMpeg *mpeg, sceMpegCbData *data, void *argument)
{
    sceMpegCbDataStr *stream = (sceMpegCbDataStr *)data;
    ReadBuf *buffer = (ReadBuf *)argument;
    MoviePutSpans spans;
    uint8_t *source = stream->data;
    int32_t total = stream->length;
    int32_t firstSize = buffer->data + buffer->size - source;
    if (total < firstSize)
        firstSize = total;
    int32_t remaining = total - firstSize;
    videoDecBeginPut(&moviePlayer->video_dec, &spans.first, &spans.firstSize, &spans.second, &spans.secondSize);
    int32_t copied = cpy2area((uint8_t *)(((uint32_t)spans.first & 0xFFFFFFF) | 0x20000000), spans.firstSize, (uint8_t *)(((uint32_t)spans.second & 0xFFFFFFF) | 0x20000000), spans.secondSize, source, firstSize, buffer->data, remaining);
    if (copied > 0) {
        if (!videoDecPutTs(&moviePlayer->video_dec, stream->pts, stream->dts, spans.first, copied))
            ErrMessage("pts buffer overflow\n");
    }
    videoDecEndPut(&moviePlayer->video_dec, copied);
    return copied > 0;
}

int32_t pcmCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *argument)
{
    const int32_t prefixSize = 4;
    ReadBuf *buffer = (ReadBuf *)argument;
    uint8_t *first;
    int32_t firstLength;
    uint8_t *second;
    int32_t secondLength;
    int32_t total = str->length - prefixSize;
    uint8_t *source = str->data + prefixSize;
    uint8_t *end = buffer->data + buffer->size;
    if (source >= end)
        source -= buffer->size;
    int32_t firstSize = end - source;
    if (total < firstSize)
        firstSize = total;
    int32_t remaining = total - firstSize;
    audioDecBeginPut(&moviePlayer->audio_dec, &first, &firstLength, &second, &secondLength);
    int32_t copied = cpy2area(first, firstLength, second, secondLength, source, firstSize, buffer->data, remaining);
    audioDecEndPut(&moviePlayer->audio_dec, copied);
    return copied > 0;
}

void *LibcMemcpy(void *destination, const void *source, uint32_t size);

int32_t cpy2area(uint8_t *first, int32_t firstSize, uint8_t *second, int32_t secondSize, uint8_t *source, int32_t sourceSize, uint8_t *wrapped, int32_t wrappedSize)
{
    if (firstSize + secondSize < sourceSize + wrappedSize)
        return 0;
    if (sourceSize >= firstSize) {
        LibcMemcpy(first, source, firstSize);
        LibcMemcpy(second, source + firstSize, sourceSize - firstSize);
        LibcMemcpy(second + sourceSize - firstSize, wrapped, wrappedSize);
    } else {
        int32_t remaining = firstSize - sourceSize;
        if (wrappedSize >= remaining) {
            LibcMemcpy(first, source, sourceSize);
            LibcMemcpy(first + sourceSize, wrapped, remaining);
            LibcMemcpy(second, wrapped + firstSize - sourceSize, wrappedSize - remaining);
        } else {
            LibcMemcpy(first, source, sourceSize);
            LibcMemcpy(first + sourceSize, wrapped, wrappedSize);
        }
    }
    return sourceSize + wrappedSize;
}
