#ifndef DEBUG_H
#define DEBUG_H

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
    int update;
    int selectedCol;
    int unk_10;
    int freezeCamera;
    int profile;
    // How occlusion data is used: 0 none, 2 from the gameplay file.
    int occlusionMode;
    char unk_20[0x10];
    int tvMode;
    char unk_34[0x4];
    int scene;
    char unk_3C[0x48];
    // Where the debug camera puts the hero: yaw and placement relative to the camera.
    float heroYawOffset;
    float heroAngleOffset;
    float heroDistance;
    float heroHeight;
    char unk_94[0x60];
    int actuator;
};

extern DebugSettings Debug;

struct DebugFontEntry {
    int x;
    int y;
    unsigned int color;
    char *text;
};
extern DebugFontEntry DebugFontEntries[];
extern int DebugFontEntryCount;
extern char DebugFontText[];
extern char *DebugFontTextCursor;
void DebugFontDrawString(int x, int y, unsigned int color, char *text);
void DebugFontFlush(void);

void DebugFontQueue(int x, int y, unsigned int color, char *text);

extern int DebugFontCharWidths[];
int DebugFontPrintCenter(int x, int y, unsigned int color, char *text);

#endif
