#ifndef VENDOR_H
#define VENDOR_H

// Items the vendor sells, ended by VENDOR_ITEM_NONE. The low bits are the item id;
// VENDOR_ITEM_AMMO marks an entry that sells ammo for that weapon.
#define VENDOR_ITEM_COUNT 12
#define VENDOR_ITEM_ID_MASK 0x3F
#define VENDOR_ITEM_AMMO 0x40
#define VENDOR_ITEM_NONE 0xFF

// Temporary: marks a core small-data variable until the core has its own build.
extern unsigned char PurchasableVendorItems[VENDOR_ITEM_COUNT] __attribute__((section(".sdata")));

#include "moby.h"
struct MobyInstance;

struct VendorMenuRow {
    int item;
    int isAmmo;
    int state;
    int unk_0C;
    int sound;
};

struct VendorMenuState {
    int state;                    // 0x00: 0 opening, 1 open, 2 closing, 3 exit cutscene
    int frames;                   // 0x04: frames in the current state
    int captureState;             // 0x08
    int captureRequest;           // 0x0C
    int captureBuffer;            // 0x10
    MobyInstance *mobyBuffer;     // 0x14
    unsigned int *animationData;  // 0x18
    MobyInstance *vendorMoby;     // 0x1C
    MobyInstance *menuMobys;      // 0x20
    MobyInstance *auxiliaryMoby;  // 0x24: the vendor dude
    MobyInstance *exitAnchorMoby; // 0x28
    char *scratchBuffer;          // 0x2C: the scrolling text
    int auxiliaryReactionTime;    // 0x30
    int unk_34;
    int language;                 // 0x38
    int auxiliaryReactionVariant; // 0x3C
    int ammoDiscount;             // 0x40: nonzero: rows and prices are for ammo
    int scrollOffset;             // 0x44: pixels the scroll text has moved
    int purchasedItem;            // 0x48
    int scroll;                   // 0x4C
    int itemText;                 // 0x50: HUD entry of the item counter, -1 = none
    int titleText;                // 0x54
    int cursor;                   // 0x58
    int purchaseState;            // 0x5C
    Vec4 eye;                     // 0x60
    Vec4 look;                    // 0x70
    Vec4 basis[4];                // 0x80
    Vec4 cutsceneOffset;          // 0xC0
    VendorMenuRow rows[16];       // 0xD0
    int rowCount;                 // 0x210
    char unk_214[0xC];
};

extern VendorMenuState VendorMenu;
void Vendor_DrawItemInfo(MobyInstance *moby, int x, int y);
extern int VendorAmmoQuantity;
extern char VendorBoltsFormat[];
extern char VendorArrowLeft[];
extern char VendorArrowRight[];

struct VendorRenderState {
    char unk_00[0x24];
    MobyInstance *dudeMoby;
    char unk_28[4];
    char *scrollText;
    char unk_30[0x14];
    int scrollPosition;
};

extern VendorRenderState VendorRender;

void Vendor_ResetHUDPass(void);

void Vendor_CopyScrollString(char *text);
void Vendor_DrawScrollText(char *text, int x, int y, float scale);
extern int VendorScrollMessages[];

void Vendor_DrawDudeMoby(MobyInstance *vendorMoby);
void Vendor_UpdateScrollText(MobyInstance *vendorMoby);
void DrawWeaponStrings(MobyInstance *vendorMoby);
void DrawBuyButton(MobyInstance *vendorMoby, int x, int y);
void DrawExitButton(MobyInstance *vendorMoby);
void DrawVendorHintFrame(MobyInstance *vendorMoby);
void Vendor_DrawFlickerText(int panel, float x, float y);
void Vendor_SetupScreenRender(int width, int height, float scale);
void ProjectBoxToScreenInt(Vec4 *min, Vec4 *max, float *width, float *height, float *x, float *y);
void DrawSpriteF(float x, float y, float width, float height, int u0, int v0, int u1, int v1, unsigned long rgba, unsigned long tex0);

// Where each screen of the vendor sits inside the quad between its three joints.
struct VendorPanelInset {
    float offsetX;
    float offsetY;
    float marginX;
    float marginY;
};

enum { VENDOR_PANEL_COUNT = 6 };
extern VendorPanelInset VendorPanelInsets[VENDOR_PANEL_COUNT];

int Vendor_FormatBolts(char *text, int bolts);

void Vendor_ParseMobySeqs(void);

void Vendor_RestoreHero(int exitCutsceneCompleted);

extern int VendorDudeVisible;
extern int VendorReactionStarted;
extern int VendorReactionTimer;
void Vendor_PlayDudeSpeech(int event);

#endif
