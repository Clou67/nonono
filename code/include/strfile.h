#ifndef STRFILE_H
#define STRFILE_H

#include "stdint.h"

struct StrFile {
    uint32_t size;
    uint32_t sector;
};

int32_t strFileBegin(StrFile *file, int32_t sector, int32_t file_size);
int32_t strFileDelete(StrFile *file);
int32_t strFileRead(StrFile *file, uint8_t *destination, int32_t size, int32_t asynchronous);

#endif
