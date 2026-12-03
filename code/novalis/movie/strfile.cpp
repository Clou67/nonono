#include "stdint.h"
#include "sce.h"
#include "strfile.h"

int32_t strFileBegin(StrFile *file, int32_t sector, int32_t fileSize)
{
    file->sector = sector;
    file->size = fileSize;
    return 1;
}

int32_t strFileDelete(StrFile *file)
{
    return 1;
}

int32_t strFileRead(StrFile *file, uint8_t *destination, int32_t size, int32_t asynchronous)
{
    const int32_t sectorShift = 11;
    int32_t sectors = size >> sectorShift;
    int32_t bytesRead = 0;
    sceCdRMode mode;

    mode.trycount = 100;
    mode.spindlctrl = 0;
    mode.datapattern = 0;
    sceCdRead(file->sector, sectors, destination, &mode);

    if (!asynchronous) {
        file->sector += sectors;
        sceCdSync(0);
        bytesRead = size;
    }

    return bytesRead;
}
