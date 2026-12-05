#ifndef DEBUG_H
#define DEBUG_H

#include "stdint.h"

struct MobyInstance;

void STUB_002187f8(void);

void STUB_00218800(void);

void STUB_00218808(void);

void STUB_00218810(void);

void STUB_00218818(void);

void STUB_00218820(void);

void STUB_00218828(void);

void STUB_00218830(void);


// Debug switches set up for each level (DL's debug globals).
struct DebugSettings {
    char unk_00[0x8];
    int32_t update;
    int32_t selectedCol;
    int32_t unk_10;
    int32_t freezeCamera;
    int32_t profile;
    // How occlusion data is used: 0 none, 2 from the gameplay file.
    int32_t occlusionMode;
    char unk_20[0x10];
    int32_t tvMode;
    char unk_34[0x4];
    int32_t scene;
    char unk_3C[0x48];
    // Where the debug camera puts the hero: yaw and placement relative to the camera.
    float heroYawOffset;
    float heroAngleOffset;
    float heroDistance;
    float heroHeight;
    char unk_94[0x60];
    int32_t actuator;
};

extern DebugSettings Debug;

struct DebugFontEntry {
    int32_t x;
    int32_t y;
    uint32_t color;
    char *text;
};
extern DebugFontEntry DebugFontEntries[];
extern int32_t PrintIndex;
extern char PrintBuffer[];
extern char *pPBuf;
void DebugFontDrawString(int32_t x, int32_t y, uint32_t color, char *text);
void DebugFontFlush(void);

void DebugFontQueue(int32_t x, int32_t y, uint32_t color, char *text);

extern int32_t DebugFontCharWidths[];
int32_t DebugFontPrintCenter(int32_t x, int32_t y, uint32_t color, char *text);


void STUB_00218820(MobyInstance *moby);

#endif
