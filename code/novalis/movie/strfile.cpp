#include "sce.h"
#include "strfile.h"

int strFileBegin(StrFile *file, int sector, int file_size)
{
    file->sector = sector;
    file->size = file_size;
    return 1;
}

int strFileDelete(StrFile *file)
{
    return 1;
}

int strFileRead(StrFile *file, unsigned char *destination, int size, int asynchronous)
{
    const int sectorShift = 11;
    int sectors = size >> sectorShift;
    int bytesRead = 0;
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
