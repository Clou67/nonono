#ifndef READBUF_H
#define READBUF_H

#include "stdint.h"

enum { READ_BUF_CAPACITY = 0x50000 };

struct ReadBuf {
    uint8_t data[READ_BUF_CAPACITY];
    int32_t put;
    int32_t count;
    int32_t size;
};

void readBufCreate(ReadBuf *b);
void readBufDelete(ReadBuf *b);
int32_t readBufBeginPut(ReadBuf *buffer, uint8_t **destination);
void readBufEndPut(ReadBuf *b, int32_t size);
int32_t readBufBeginGet(ReadBuf *buffer, uint8_t **source);
int32_t readBufEndGet(ReadBuf *b, int32_t size);

#endif
