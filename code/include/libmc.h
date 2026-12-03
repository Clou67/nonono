#ifndef LIBMC_H
#define LIBMC_H

#include "stdint.h"

// Sony memory card library (libmc). Written in C, so it keeps C linkage.

// One directory entry filled in by sceMcGetDir.
struct sceMcTblGetDir {
    uint8_t Create[8];
    uint8_t Modify[8];
    uint32_t FileSizeByte;
    uint16_t AttrFile;
    uint16_t Reserve1;
    uint32_t Reserve2;
    uint32_t PdaAplNo;
    uint8_t EntryName[32];
};

// sceMcOpen modes.
#define SCE_RDONLY 0x0001
#define SCE_WRONLY 0x0002
#define SCE_CREAT 0x0200
#define SCE_RDWR_CREATE (SCE_WRONLY | SCE_CREAT | 0x0001)

// sceMcSeek origins.
#define SCE_SEEK_SET 0
#define SCE_SEEK_CUR 1

extern "C" {
int32_t sceMcInit(void);
int32_t sceMcSync(int32_t mode, int32_t *cmd, int32_t *result);
int32_t sceMcGetInfo(int32_t port, int32_t slot, int32_t *type, int32_t *free, int32_t *format);
int32_t sceMcFormat(int32_t port, int32_t slot);
int32_t sceMcUnformat(int32_t port, int32_t slot);
int32_t sceMcChdir(int32_t port, int32_t slot, const char *newDir, char *oldDir);
int32_t sceMcOpen(int32_t port, int32_t slot, const char *name, int32_t mode);
int32_t sceMcRead(int32_t fd, void *buffer, int32_t size);
int32_t sceMcWrite(int32_t fd, const void *buffer, int32_t size);
int32_t sceMcClose(int32_t fd);
int32_t sceMcSeek(int32_t fd, int32_t offset, int32_t mode);
int32_t sceMcMkdir(int32_t port, int32_t slot, const char *name);
int32_t sceMcDelete(int32_t port, int32_t slot, const char *name);
int32_t sceMcGetDir(int32_t port, int32_t slot, const char *name, uint32_t mode, int32_t maxent, sceMcTblGetDir *table);
}

#endif
