#ifndef VOBUF_H
#define VOBUF_H

#include "stdint.h"

struct VoData {
    uint8_t v[0xD0000];
};

struct VoTag {
    int32_t status;
    int32_t buffer;
    int32_t dummy[14];
    uint32_t v[10000][2];  // Novalis GS image packet storage.
};

struct VoBuf {
    VoData *data;
    VoTag *tag;
    volatile int32_t write;
    volatile int32_t count;
    int32_t size;
};

void voBufCreate(VoBuf *f, VoData *data, VoTag *tag, int32_t size);
void voBufDelete(VoBuf *f);
void voBufReset(VoBuf *f);
int32_t voBufIsFull(VoBuf *f);
void voBufIncCount(VoBuf *f);
VoData *voBufGetData(VoBuf *f);
int32_t voBufIsEmpty(VoBuf *f);
VoTag *voBufGetTag(VoBuf *f);
void voBufDecCount(VoBuf *f);

#endif
