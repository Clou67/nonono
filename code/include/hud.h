#ifndef HUD_H
#define HUD_H

#include "stdint.h"

struct HudIconTableEntry {
    uint16_t id;
    uint16_t frameCount;
    // Also the index of the first frame in Hud.frameRefs.
    uint16_t variantCount;
    uint8_t baseIndex;
    uint8_t frameDelay;
};

extern HudIconTableEntry *HudIconTable;

struct HudEntry;
typedef void (*HudFunction)(HudEntry *entry);

struct HudIconState {
    int16_t tableIndex;
    uint8_t animationMode;
    uint8_t flags;
    int32_t frame;
    int16_t offsetX;
    int16_t offsetY;
    int32_t timer;
};

struct HudEntryFade {
    uint8_t inFrames;
    uint8_t outFrames;
    uint8_t unk_02;
    uint8_t counterRemainder;
};

struct HudCounterAnimation {
    int16_t frame;
    int16_t phase;
    int16_t velocity;
    int16_t acceleration;
};

struct HudEntry {
    int32_t iconId;
    uint32_t flags;
    int32_t maximum;
    void *value;
    HudFunction init;
    HudFunction update;
    HudFunction draw;
    int32_t unk1C;
    uint32_t registeredIcon;
    uint32_t registeredFlags;
    int32_t registeredMaximum;
    void *registeredValue;
    HudFunction registeredInit;
    HudFunction registeredUpdate;
    HudFunction registeredDraw;
    int32_t unk3C;
    union {
        HudIconState icon;
        struct {
            int16_t iconTableIndex;
            uint8_t iconBaseIndex;
            uint8_t unk43;
            int32_t iconVariantCount;
            int16_t offsetX;
            int16_t offsetY;
            char unk4C[4];
        };
    };
    int32_t baseX;
    int32_t baseY;
    int32_t width;
    int32_t height;
    uint32_t alignFlags;
    int32_t id;
    int32_t locked;
    int32_t slide; // 0x6C: entry slide offset
    // Quick-select wheel: frames the wheel has faded in and out, the highlighted slot and the wheel's phase.
    union {
        HudEntryFade fade;
        struct {
            uint8_t fadeInFrames;
            uint8_t fadeOutFrames;
        };
        int32_t fadeState; // 0x70: both fade counters at once
    };
    union {
        int32_t selectedSlot;
        int32_t shownValue;
        int32_t amount; // oxygen meter: air left, out of OXYGEN_FULL
    };
    union {
        int32_t selectorState;
        int32_t targetValue;
    };
    int32_t timer;
    union {
        int16_t *counter;
        HudCounterAnimation *animation;
    };
    char unk84[0xC];
};

// One slot of the quick-select wheel and the slots the d-pad moves to from it.
struct HudSelectorSlot {
    int32_t icon;
    int32_t iconFrame;
    int32_t leftSlot;
    int32_t rightSlot;
    int32_t upSlot;
    int32_t downSlot;
    int32_t command;
};

// UpdateQuickSelect's selectorState: the phase is in the top byte.
enum {
    HUD_SELECTOR_SLOT_UNINITIALIZED = -2,
    HUD_SELECTOR_PHASE_SHIFT = 24,
    HUD_SELECTOR_PHASE_IDLE = 0,
    HUD_SELECTOR_PHASE_ACTIVE = 1,
    HUD_SELECTOR_STATE_ACTIVE = 0x10000FF
};

extern int32_t HudSelectorMode;
extern int32_t HudSelectorFadeLimit;
extern float HudSelectorAngleOffset;
extern float HudSelectorEdgeFraction;
extern int32_t HudSelectorSlotCount;
extern int32_t HudSelectorSavedFrame;
extern int32_t HudSelectorSavedState;
extern int32_t HudSelectorSavedSlot;
extern HudSelectorSlot **HudSelectorTables;
extern HudSelectorSlot QuickSelectSlots[];
extern HudSelectorSlot QuickSelectAlternateSlots[];
extern HudSelectorSlot *QuickSelectSlotTables[4];
// The slots the d-pad starts from when nothing is highlighted yet.
struct HudSelectorDefaults {
    int32_t left;
    int32_t right;
    int32_t up;
    int32_t down;
    int32_t unk10[10];
};

extern HudSelectorDefaults HudSelectorDefaultSlots;
// Frames left of the quick-select's hold on the hud pad; it sits inside a larger core block, so it is not small data.
struct HudSelectorDivert {
    int16_t timer;
    char unk02[0x1E];
};

extern HudSelectorDivert HudSelectorDivertState;

enum { HUD_ENTRY_COUNT = 13 };
extern HudEntry HudEntries[HUD_ENTRY_COUNT];

int32_t HudTex_GetFrame(int32_t texture, int32_t frame);
void Hud_ClearBank(int32_t bank);
void Hud_LoadBankData(int32_t bank);
struct MobyInstance;

extern MobyInstance *HudBankedMobyInstances;
extern MobyInstance *HudBankedMobyPermEnd;
extern MobyInstance *HudBankedMobyEnd;
extern char *HudBankedMobyVars;
extern int32_t HudMobyBank;

void Hud_SwapMobyBank(int32_t bank);
void HudEntry_GetSlideOffset(HudEntry *entry, int32_t *x, int32_t *y, int32_t slide, int32_t step);
void Hud_DrawEffectTexQuad(int32_t frame, int32_t x, int32_t y, int32_t width, int32_t height, int32_t alpha);
void Hud_DrawTexQuadUV(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t alpha);

enum { OXYGEN_FULL = 10000, OXYGEN_BUBBLE_COUNT = 100 };

extern float OxygenBubbleSizeLarge;
extern float OxygenBubbleSizeMedium;
extern float OxygenBubbleSizeSmall;
extern int32_t OxygenMeterWidth;
extern int32_t OxygenMeterHeight;
extern float OxygenMeterScaleX;
extern float OxygenMeterScaleY;
void Hud_DrawFlatRect(int32_t left, int32_t top, int32_t right, int32_t bottom, uint64_t rgba, int32_t mode);
void Hud_DrawFlatRectFixed(int32_t left, int32_t top, int32_t right, int32_t bottom, uint64_t rgba, int32_t mode);
void Hud_DrawTexQuad(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t alpha);
void Hud_DrawTexQuadF(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t u, int32_t v, int32_t alpha);
uint64_t HudTex_Bind(int32_t frame);
void Hud_DrawRotatedSprite16(float centerX, float centerY, float width, float height, float angle, int32_t textureWidth, int32_t textureHeight, uint64_t texture);
void Hud_SetEntryValueById(int32_t id, int32_t value);
void HudStub(void);

// Adds a HUD entry with its init, update and draw functions; returns its handle.
int32_t RegisterHUDCallback(int32_t type, int32_t texture, HudFunction init, HudFunction update, HudFunction draw, void *value, int32_t maximum);
// Keeps the entry on screen for the given frames; nonzero when it is no longer registered.
int32_t Hud_SetEntryMinValueById(int32_t handle, int32_t frames);
int32_t Hud_SetEntryIconById(int32_t handle);
void HudEntry_InitCounterSlide(HudEntry *entry);

void Draw_PromptMsg(HudEntry *entry);

void QuickSelectHud_Init(HudEntry *entry);
void UpdateQuickSelect(HudEntry *entry);
int32_t Draw_QuickSelectHud(HudEntry *entry);
void BoltHud_Update(HudEntry *entry);
void Draw_BoltCountUI(HudEntry *entry);
// Shows a help prompt with the given text.
void GetHelpLen(char *text);

void Hud_GetTexIndex(HudEntry *entry);

void HudEntry_UpdateCounterWrap(HudEntry *entry);

void HudEntry_InitCounter(HudEntry *entry);

void HudEntry_RoundFixed(HudEntry *entry);

void Hud_DrawTexQuadUV_Fixed(HudEntry *entry);

void HudEntry_InitCounter32(HudEntry *entry);

void HudHeap_Reset(void);

void *HudHeap_Alloc(int32_t size);

void HudEntry_SetIcon(HudEntry *entry, uint32_t id);

void HudEntry_Restore(HudEntry *entry);

// Header of the loaded HUD image; only the fields known so far.
// Header of the level's HUD data, followed by the tables its offsets point to.
struct HudBankHeader {
    int32_t unk_00;
    int32_t icons;                // 0x04: offsets from the header
    int32_t frameRefs;            // 0x08
    int32_t palettePages;         // 0x0C
    int32_t imagePages;           // 0x10
    int32_t paletteEnds[8]; // 0x14: cumulative palette page counts per bank
    int32_t imageEnds[8]; // 0x34: cumulative image page counts per bank
    int32_t hasBank0;             // 0x54: banks 0, 2, 3 and 4 are sent to the IOP stash
    int32_t bank1Size;            // 0x58: bank 1 lives in the HUD heap
    int32_t hasBank2;             // 0x5C
    int32_t hasBank3;             // 0x60
    int32_t hasBank4;             // 0x64
    char unk_68[0xC];
    void *bankData[6];        // 0x74: cleared by LoadCompressedHudBank
    char unk_8C[0x8];
    int32_t bankStash[5];         // 0x94: stash slots of the sent banks
};

// Palette and image page of one HUD frame.
struct HudFrameRef {
    int16_t paletteIndex;
    int16_t imageIndex;
};

// One palette or image page of the HUD bank.
struct HudTexPage {
    uint32_t sourceAddress;
    uint16_t gsBlockOffset;
    uint8_t widthLog2;
    uint8_t heightLog2;
};

enum { HUD_HEAP_SIZE = 0x64000 };
struct HudStateData {
    int32_t nextEntryHandle; // 0x00: the id given to the next registered HUD entry
    int32_t forceVisible; // 0x04
    char unk_08[4];
    int32_t depth; // 0x0C
    uint8_t *heapCursor;
    uint8_t *heapEnd;
    HudBankHeader *header;
    HudIconTableEntry *icons;   // 0x1C
    HudFrameRef *frameRefs;     // 0x20
    HudTexPage *imagePages;     // 0x24
    HudTexPage *palettePages;   // 0x28
    char unk_2C[0xC];
    int32_t bankSizes[5];           // 0x38: of the level WAD's HUD banks, rounded up to 0x40
};
extern HudStateData Hud;

void HudEntry_InitNanotech(HudEntry *entry);
void HudEntry_CalcNumberSize(HudEntry *entry);
void HudEntry_DrawIcon(HudEntry *entry);
void Draw_NanotechUI(HudEntry *entry);
extern int16_t NanotechHudCount;
extern int16_t NanotechHudPrevious;
extern int16_t NanotechHudTimer;
extern int16_t NanotechHudActive;

enum { HUD_ALIGN_TOP = 1, HUD_ALIGN_BOTTOM = 2, HUD_ALIGN_LEFT = 4, HUD_ALIGN_RIGHT = 8 };
int32_t HudEntry_ApplyAlignment(HudEntry *entry, int32_t *x, int32_t *y);

extern int32_t AmmoHudClearDelay;

void Hud_UnregisterById(void);
void Hud_ClearAmmoEntry(void);
extern int32_t AmmoHudState;
extern int32_t AmmoHudHandle;

extern char PromptMessageText[];

void HudEntry_UpdateCounter(HudEntry *entry);
void Moby849Hud_Update(HudEntry *entry);

void Hud_DrawTextBoxFrame(int32_t x, int32_t y, int32_t width, int32_t height, int32_t alpha);
void Hud_DrawTextBoxCentered(int32_t x, int32_t y, int32_t color, char *text);

void Hud_DrawTexHeaderQuad(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t alpha);
void Hud_DrawTextBoxFrame(int32_t x, int32_t y, int32_t width, int32_t height, int32_t alpha);

void Hud_ClearBank(int32_t bank);

void Hud_SetupBank(int32_t bank, void *data);

void Hud_DrawTexQuadOffset(HudEntry *entry, int32_t frame, int32_t x, int32_t y, int32_t flags, int32_t alpha);

int32_t Hud_ResetAllEntries(int32_t runUpdates);
void Hud_RegisterGameplayEntries(void);

int32_t HudIcon_GetAnimFrame(HudIconState *icon);
void HudEntry_UpdateCounterSlide(HudEntry *entry);

extern float HudSlideInCurve[24];
extern float HudSlideOutCurve[24];



void Hud_DrawEffectTexQuadUV(int32_t frame, int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t minU, int32_t minV, int32_t maxU, int32_t maxV, int32_t alpha);

void Hud_DrawFlatOverlay(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t alpha);

void Hud_DrawTexQuad4Pt(uint64_t texture, int32_t xPos, int32_t yPos, int32_t widthLog2, int32_t heightLog2, int32_t width, int32_t height, int32_t minU, int32_t minV, int32_t alpha);

void Hud_DrawTexQuadF(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t minU, int32_t minV, int32_t alpha);

struct OxygenBubble {
    float x;
    float y;
    float velocityX;
    float velocityY;
};

extern OxygenBubble OxygenBubbles[OXYGEN_BUBBLE_COUNT];


void OxygenHud_Update(HudEntry *entry);

void HudBubbles_Init(HudEntry *entry);

extern int32_t OxygenBubbleBands;
extern int32_t HudNanotechFadeLimit;

void Hud_UpdateMetalDetector(HudEntry *entry);
void Draw_MetalDetectorHud(HudEntry *entry);

#endif
