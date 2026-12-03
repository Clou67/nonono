#ifndef READ_H
#define READ_H

#include "stdint.h"

#include "videodec.h"

int32_t videoCallback(sceMpeg *mpeg, sceMpegCbData *event, void *argument);
int32_t pcmCallback(sceMpeg *mp, sceMpegCbDataStr *event, void *argument);

int32_t cpy2area(uint8_t *first, int32_t firstSize, uint8_t *second, int32_t secondSize,
             uint8_t *source, int32_t sourceSize, uint8_t *wrapped, int32_t wrappedSize);

#endif
