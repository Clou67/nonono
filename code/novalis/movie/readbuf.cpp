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

int readBufBeginPut(ReadBuf *buffer, unsigned char **destination)
{
    int freeSpace = buffer->size - buffer->count;

    if (freeSpace != 0)
        *destination = buffer->data + buffer->put;

    return freeSpace;
}

void readBufEndPut(ReadBuf *b, int size)
{
    int freeSpace = b->size - b->count;
    int written = size < freeSpace ? size : freeSpace;

    b->put = (b->put + written) % b->size;
    b->count += written;
}

int readBufBeginGet(ReadBuf *buffer, unsigned char **source)
{
    if (buffer->count != 0) {
        int getPos = (buffer->put - buffer->count + buffer->size) % buffer->size;
        *source = buffer->data + getPos;
    }

    return buffer->count;
}

int readBufEndGet(ReadBuf *b, int size)
{
    int consumed = size < b->count ? size : b->count;
    b->count -= consumed;

    return consumed;
}
