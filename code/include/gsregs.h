#ifndef GSREGS_H
#define GSREGS_H

#include "stdint.h"

// TEX0 texture descriptor, exposed as a register word or individual GS fields.
union GsTex0 {
    uint64_t bits;
    struct {
        uint64_t tbp0 : 14;
        uint64_t tbw : 6;
        uint64_t psm : 6;
        uint64_t tw : 4;
        uint64_t th : 4;
        uint64_t tcc : 1;
        uint64_t tfx : 2;
        uint64_t cbp : 14;
        uint64_t cpsm : 4;
        uint64_t csm : 1;
        uint64_t csa : 5;
        uint64_t cld : 3;
    } fields;
};

// GS register addresses written through packets (A+D).
#define GS_REG_RGBAQ 0x01
#define GS_REG_CLAMP_1 0x08
#define GS_REG_FOGCOL 0x3D
#define GS_REG_ALPHA_1 0x42
#define GS_REG_TEST_1 0x47
#define GS_REG_ZBUF_1 0x4E

// TEST_1 fields.
#define GS_TEST_ATE 1
#define GS_TEST_ATST_GEQUAL (5 << 1)
#define GS_TEST_AREF(ref) ((ref) << 4)
#define GS_TEST_AFAIL_FB_ONLY (1 << 12)
#define GS_TEST_AFAIL_RGB_ONLY (3 << 12)
#define GS_TEST_ZTE (1 << 16)
#define GS_TEST_ZTST_ALWAYS (1 << 17)
#define GS_TEST_ZTST_GEQUAL (2 << 17)

// ZBUF_1 fields: the Z buffer base pointer is in units of 8192 bytes.
#define GS_ZBUF_ZBP(address) ((address) >> 13)
#define GS_ZBUF_PSMZ24 (1 << 24)

// CLAMP_1 wrap modes: repeat both axes, or clamp both.
#define GS_CLAMP_REPEAT 0
#define GS_CLAMP_CLAMP 5

struct GsDisplaySettings { uint64_t smode2; uint64_t dispfb; uint64_t display; };
extern GsDisplaySettings gsDisplaySettings;
#define GS_PMODE (*(volatile uint64_t *)0x12000000)
#define GS_SMODE2 (*(volatile uint64_t *)0x12000020)
#define GS_DISPFB1 (*(volatile uint64_t *)0x12000070)
#define GS_DISPLAY1 (*(volatile uint64_t *)0x12000080)
#define GS_DISPFB2 (*(volatile uint64_t *)0x12000090)
#define GS_DISPLAY2 (*(volatile uint64_t *)0x120000A0)
#define GS_EXTWRITE (*(volatile uint64_t *)0x120000D0)
#define GS_BGCOLOR (*(volatile uint64_t *)0x120000E0)

#endif
