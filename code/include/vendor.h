#ifndef VENDOR_H
#define VENDOR_H

#include "stdint.h"

// Items the vendor sells, ended by VENDOR_ITEM_NONE. The low bits are the item id;
// VENDOR_ITEM_AMMO marks an entry that sells ammo for that weapon.
#define VENDOR_ITEM_COUNT 12
#define VENDOR_ITEM_ID_MASK 0x3F
#define VENDOR_ITEM_AMMO 0x40
#define VENDOR_ITEM_NONE 0xFF

// Temporary: marks a core small-data variable until the core has its own build.
extern uint8_t PurchasableVendorItems[VENDOR_ITEM_COUNT] __attribute__((section(".sdata")));

#include "moby.h"
struct MobyInstance;

struct VendorMenuRow {
    int32_t item;
    int32_t isAmmo;
    int32_t state;
    int32_t unk_0C;
    int32_t sound;
};

struct VendorMenuState {
    int32_t state;                    // 0x00: 0 opening, 1 open, 2 closing, 3 exit cutscene
    int32_t frames;                   // 0x04: frames in the current state
    int32_t captureState;             // 0x08
    int32_t captureRequest;           // 0x0C
    int32_t captureBuffer;            // 0x10
    MobyInstance *mobyBuffer;     // 0x14
    uint32_t *animationData;  // 0x18
    MobyInstance *vendorMoby;     // 0x1C
    MobyInstance *menuMobys;      // 0x20
    MobyInstance *auxiliaryMoby;  // 0x24: the vendor dude
    MobyInstance *exitAnchorMoby; // 0x28
    char *scratchBuffer;          // 0x2C: the scrolling text
    int32_t auxiliaryReactionTime;    // 0x30
    int32_t unk_34;
    int32_t language;                 // 0x38
    int32_t auxiliaryReactionVariant; // 0x3C
    int32_t ammoDiscount;             // 0x40: nonzero: rows and prices are for ammo
    int32_t scrollOffset;             // 0x44: pixels the scroll text has moved
    int32_t purchasedItem;            // 0x48
    int32_t scroll;                   // 0x4C
    int32_t itemText;                 // 0x50: HUD entry of the item counter, -1 = none
    int32_t titleText;                // 0x54
    int32_t cursor;                   // 0x58
    int32_t purchaseState;            // 0x5C
    Vec4 eye;                     // 0x60
    Vec4 look;                    // 0x70
    Vec4 basis[4];                // 0x80
    Vec4 cutsceneOffset;          // 0xC0
    VendorMenuRow rows[16];       // 0xD0
    int32_t rowCount;                 // 0x210
    char unk_214[0xC];
};

extern VendorMenuState VendorMenu;
void Vendor_DrawItemInfo(MobyInstance *moby, int32_t x, int32_t y);
extern int32_t VendorAmmoQuantity;
extern char VendorBoltsFormat[];
extern char VendorArrowLeft[];
extern char VendorArrowRight[];

struct VendorRenderState {
    char unk_00[0x24];
    MobyInstance *dudeMoby;
    char unk_28[4];
    char *scrollText;
    char unk_30[0x14];
    int32_t scrollPosition;
};

extern VendorRenderState VendorRender;

void Vendor_ResetHUDPass(void);

void Vendor_CopyScrollString(char *text);
void Vendor_DrawScrollText(char *text, int32_t x, int32_t y, float scale);
extern int32_t VendorScrollMessages[];

void Vendor_DrawDudeMoby(MobyInstance *vendorMoby);
void Vendor_UpdateScrollText(MobyInstance *vendorMoby);
void DrawWeaponStrings(MobyInstance *vendorMoby);
void DrawBuyButton(MobyInstance *vendorMoby, int32_t x, int32_t y);
void DrawExitButton(MobyInstance *vendorMoby);
void DrawVendorHintFrame(MobyInstance *vendorMoby);
void Vendor_DrawFlickerText(int32_t panel, float x, float y);
void Vendor_SetupScreenRender(int32_t width, int32_t height, float scale);
void ProjectBoxToScreenInt(Vec4 *min, Vec4 *max, float *width, float *height, float *x, float *y);
void DrawSpriteF(float x, float y, float width, float height, int32_t u0, int32_t v0, int32_t u1, int32_t v1, uint64_t rgba, uint64_t tex0);

// Where each screen of the vendor sits inside the quad between its three joints.
struct VendorPanelInset {
    float offsetX;
    float offsetY;
    float marginX;
    float marginY;
};

enum { VENDOR_PANEL_COUNT = 6 };
extern VendorPanelInset VendorPanelInsets[VENDOR_PANEL_COUNT];

int32_t Vendor_FormatBolts(char *text, int32_t bolts);

void Vendor_ParseMobySeqs(void);

void Vendor_RestoreHero(int32_t exitCutsceneCompleted);

extern int32_t VendorDudeVisible;
extern int32_t VendorReactionStarted;
extern int32_t VendorReactionTimer;
void Vendor_PlayDudeSpeech(int32_t event);

#endif
