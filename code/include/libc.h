#ifndef LIBC_H
#define LIBC_H

#include "stdint.h"

// C library routines from the SDK's libc, so they keep C linkage.
extern "C" {
char *strncpy(char *destination, const char *source, uint32_t count);
int32_t memcmp(const void *first, const void *second, uint32_t count);
void *memset(void *destination, int32_t value, uint32_t count);
char *strcpy(char *destination, const char *source);
char *strstr(const char *string, const char *search);
int32_t sprintf(char *buffer, const char *format, ...);
void srand(uint32_t seed);
int32_t rand(void);
uint32_t strlen(const char *text);
}

#endif
