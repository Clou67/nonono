#ifndef STASH_H
#define STASH_H

#include "stdint.h"

void Stash_Init(void);
void Stash_InitOnce(void);

int32_t Stash_SendData(void *source, int32_t transferQwords, int32_t reserveQwords, char *comment);

int32_t Stash_Upload(void *source, uint32_t slot, int32_t offset, int32_t qwords);

int32_t Stash_GetSize(uint32_t slot);

int32_t Stash_Copy(void *destination, uint32_t slot, int32_t offset, int32_t qwords, int32_t mode);

#endif
