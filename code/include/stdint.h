#ifndef STDINT_H
#define STDINT_H

// Fixed-width integer types for the EE (SN GCC 2.95.3): int is 32 bits, long is 64 bits and
// long long is 128 bits, so the 64-bit types are long.
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef long int64_t;
typedef unsigned long uint64_t;

#endif
