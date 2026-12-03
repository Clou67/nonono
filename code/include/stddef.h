#ifndef STDDEF_H
#define STDDEF_H

// The SN 2.95.3 toolchain ships no compiler headers, so the few standard ones the code uses live here.
typedef unsigned int size_t;
typedef int ptrdiff_t;

#define NULL 0
#define offsetof(type, member) ((size_t)&((type *)0)->member)

#endif
