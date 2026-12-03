#include "stdint.h"
#include "readbuf.h"

void readBufCreate(ReadBuf *b)
{
    b->size = READ_BUF_CAPACITY;
    b->put = 0;
    b->count = 0;
}

void readBufDelete(ReadBuf *b)
{
}

int32_t readBufBeginPut(ReadBuf *buffer, uint8_t **destination)
{
    int32_t freeSpace = buffer->size - buffer->count;

    if (freeSpace != 0)
        *destination = buffer->data + buffer->put;

    return freeSpace;
}

void readBufEndPut(ReadBuf *b, int32_t size)
{
    int32_t freeSpace = b->size - b->count;
    int32_t written = size < freeSpace ? size : freeSpace;

    b->put = (b->put + written) % b->size;
    b->count += written;
}

int32_t readBufBeginGet(ReadBuf *buffer, uint8_t **source)
{
    if (buffer->count != 0) {
        int32_t getPos = (buffer->put - buffer->count + buffer->size) % buffer->size;
        *source = buffer->data + getPos;
    }

    return buffer->count;
}

int32_t readBufEndGet(ReadBuf *b, int32_t size)
{
    int32_t consumed = size < b->count ? size : b->count;
    b->count -= consumed;

    return consumed;
}
