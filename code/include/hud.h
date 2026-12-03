#ifndef HUD_H
#define HUD_H

struct HudIconTableEntry {
    unsigned short id;
    unsigned short frameCount;
    // Also the index of the first frame in HudState.frameRefs.
    unsigned short variantCount;
    unsigned char baseIndex;
    unsigned char frameDelay;
};

extern HudIconTableEntry *HudIconTable;

struct HudEntry;
typedef void (*HudFunction)(HudEntry *entry);

struct HudIconState {
    short tableIndex;
    unsigned char animationMode;
    unsigned char flags;
    int frame;
    short offsetX;
    short offsetY;
    int timer;
};

struct HudEntryFade {
    unsigned char inFrames;
    unsigned char outFrames;
};

struct HudEntry {
    int iconId;
    unsigned int flags;
    int maximum;
    void *value;
    HudFunction init;
    HudFunction update;
    HudFunction draw;
    int unk1C;
    unsigned int registeredIcon;
    unsigned int registeredFlags;
    int registeredMaximum;
    void *registeredValue;
    HudFunction registeredInit;
    HudFunction registeredUpdate;
    HudFunction registeredDraw;
    int unk3C;
    union {
        HudIconState icon;
        struct {
            short iconTableIndex;
            unsigned char iconBaseIndex;
            unsigned char unk43;
            int iconVariantCount;
            short offsetX;
            short offsetY;
            char unk4C[4];
        };
    };
    int baseX;
    int baseY;
    int width;
    int height;
    unsigned int alignFlags;
    int id;
    int locked;
    int slide; // 0x6C: entry slide offset
    // Quick-select wheel: frames the wheel has faded in and out, the highlighted slot and the wheel's phase.
    union {
        HudEntryFade fade;
        struct {
            unsigned char fadeInFrames;
            unsigned char fadeOutFrames;
        };
        int fadeState; // 0x70: both fade counters at once
    };
    union {
        int selectedSlot;
        int amount; // oxygen meter: air left, out of OXYGEN_FULL
    };
    int selectorState;
    int timer;
    short *counter;
    char unk84[0xC];
};

// One slot of the quick-select wheel and the slots the d-pad moves to from it.
struct HudSelectorSlot {
    int icon;
    int iconFrame;
    int leftSlot;
    int rightSlot;
    int upSlot;
    int downSlot;
    int command;
};

// UpdateQuickSelect's selectorState: the phase is in the top byte.
enum {
    HUD_SELECTOR_PHASE_SHIFT = 24,
    HUD_SELECTOR_PHASE_IDLE = 0,
    HUD_SELECTOR_PHASE_ACTIVE = 1,
    HUD_SELECTOR_STATE_ACTIVE = 0x10000FF
};

extern int HudSelectorMode;
extern int HudSelectorFadeLimit;
extern float HudSelectorAngleOffset;
extern float HudSelectorEdgeFraction;
extern int HudSelectorSlotCount;
extern int HudSelectorSavedFrame;
extern int HudSelectorSavedState;
extern int HudSelectorSavedSlot;
extern HudSelectorSlot **HudSelectorTables;
// The slots the d-pad starts from when nothing is highlighted yet.
struct HudSelectorDefaults {
    int left;
    int right;
    int up;
    int down;
    int unk10[10];
};

extern HudSelectorDefaults HudSelectorDefaultSlots;
// Frames left of the quick-select's hold on the hud pad; it sits inside a larger core block, so it is not small data.
struct HudSelectorDivert {
    short timer;
    char unk02[0x1E];
};

extern HudSelectorDivert HudSelectorDivertState;

enum { HUD_ENTRY_COUNT = 13 };
extern HudEntry HudEntries[HUD_ENTRY_COUNT];

int HudTex_GetFrame(int texture, int frame);
void Hud_ClearBank(int bank);
void Hud_LoadBankData(int bank);
struct MobyInstance;

extern MobyInstance *HudBankedMobyInstances;
extern MobyInstance *HudBankedMobyPermEnd;
extern MobyInstance *HudBankedMobyEnd;
extern char *HudBankedMobyVars;
extern int HudMobyBank;

void Hud_SwapMobyBank(int bank);
void HudEntry_GetSlideOffset(HudEntry *entry, int *x, int *y, int slide, int step);
void Hud_DrawEffectTexQuad(int frame, int x, int y, int width, int height, int alpha);
void Hud_DrawTexQuadUV(int frame, int x, int y, int width, int height, int alpha);

enum { OXYGEN_FULL = 10000, OXYGEN_BUBBLE_COUNT = 100 };

extern float OxygenBubbleSizeLarge;
extern float OxygenBubbleSizeMedium;
extern float OxygenBubbleSizeSmall;
extern int OxygenMeterWidth;
extern int OxygenMeterHeight;
extern float OxygenMeterScaleX;
extern float OxygenMeterScaleY;
void Hud_DrawFlatRect(int left, int top, int right, int bottom, unsigned long rgba, int mode);
void Hud_DrawFlatRectFixed(int left, int top, int right, int bottom, unsigned long rgba, int mode);
void Hud_DrawTexQuad(int frame, int x, int y, int width, int height, int alpha);
void Hud_DrawTexQuadF(int frame, int x, int y, int width, int height, int u, int v, int alpha);
unsigned long HudTex_Bind(int frame);
void Hud_DrawRotatedSprite16(float cx, float cy, float width, float height, float theta, int texW, int texH, unsigned long tex0);
void Hud_SetEntryValueById(int id, int value);
void HudStub(void);

// Adds a HUD entry with its init, update and draw functions; returns its handle.
int RegisterHUDCallback(int type, int texture, HudFunction init, HudFunction update, HudFunction draw, void *value, int maximum);
// Keeps the entry on screen for the given frames; nonzero when it is no longer registered.
int Hud_SetEntryMinValueById(int handle, int frames);
int Hud_SetEntryIconById(int handle);
void HudEntry_InitCounterSlide(HudEntry *entry);

void Draw_PromptMsg(HudEntry *entry);

void QuickSelectHud_Init(HudEntry *entry);
void UpdateQuickSelect(HudEntry *entry);
int Draw_QuickSelectHud(HudEntry *entry);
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

void *HudHeap_Alloc(int size);

void HudEntry_SetIcon(HudEntry *entry, unsigned int id);

void HudEntry_Restore(HudEntry *entry);

// Header of the loaded HUD image; only the fields known so far.
// Header of the level's HUD data, followed by the tables its offsets point to.
struct HudBankHeader {
    int unk_00;
    int icons;                // 0x04: offsets from the header
    int frameRefs;            // 0x08
    int palettePages;         // 0x0C
    int imagePages;           // 0x10
    int paletteEnds[8]; // 0x14: cumulative palette page counts per bank
    int imageEnds[8]; // 0x34: cumulative image page counts per bank
    int hasBank0;             // 0x54: banks 0, 2, 3 and 4 are sent to the IOP stash
    int bank1Size;            // 0x58: bank 1 lives in the HUD heap
    int hasBank2;             // 0x5C
    int hasBank3;             // 0x60
    int hasBank4;             // 0x64
    char unk_68[0xC];
    void *bankData[6];        // 0x74: cleared by LoadCompressedHudBank
    char unk_8C[0x8];
    int bankStash[5];         // 0x94: stash slots of the sent banks
};

// Palette and image page of one HUD frame.
struct HudFrameRef {
    short paletteIndex;
    short imageIndex;
};

// One palette or image page of the HUD bank.
struct HudTexPage {
    unsigned int sourceAddress;
    unsigned short gsBlockOffset;
    unsigned char widthLog2;
    unsigned char heightLog2;
};

enum { HUD_HEAP_SIZE = 0x64000 };
struct HudStateData {
    int nextEntryHandle; // 0x00: the id given to the next registered HUD entry
    int forceVisible; // 0x04
    char unk_08[8];
    unsigned char *heapCursor;
    unsigned char *heapEnd;
    HudBankHeader *header;
    HudIconTableEntry *icons;   // 0x1C
    HudFrameRef *frameRefs;     // 0x20
    HudTexPage *imagePages;     // 0x24
    HudTexPage *palettePages;   // 0x28
    char unk_2C[0xC];
    int bankSizes[5];           // 0x38: of the level WAD's HUD banks, rounded up to 0x40
};
extern HudStateData HudState;

void HudEntry_InitNanotech(HudEntry *entry);
void HudEntry_CalcNumberSize(HudEntry *entry);
void HudEntry_DrawIcon(HudEntry *entry);
void Draw_NanotechUI(HudEntry *entry);
extern short NanotechHudCount;
extern short NanotechHudPrevious;
extern short NanotechHudTimer;
extern short NanotechHudActive;

enum { HUD_ALIGN_TOP = 1, HUD_ALIGN_BOTTOM = 2, HUD_ALIGN_LEFT = 4, HUD_ALIGN_RIGHT = 8 };
int HudEntry_ApplyAlignment(HudEntry *entry, int *x, int *y);

extern int AmmoHudClearDelay;

void Hud_UnregisterById(void);
void Hud_ClearAmmoEntry(void);
extern int AmmoHudState;
extern int AmmoHudHandle;

extern char PromptMessageText[];

void HudEntry_UpdateCounter(HudEntry *entry);
void Moby849Hud_Update(HudEntry *entry);

void Hud_DrawTextBoxFrame(int x, int y, int width, int height, int alpha);
void Hud_DrawTextBoxCentered(int x, int y, int color, char *text);

void Hud_DrawTexHeaderQuad(int frame, int x, int y, int width, int height, int alpha);
void Hud_DrawTextBoxFrame(int x, int y, int width, int height, int alpha);

void Hud_ClearBank(int bank);

void Hud_SetupBank(int bank, void *data);

void Hud_DrawTexQuadOffset(HudEntry *entry, int frame, int x, int y, int flags, int alpha);

int Hud_ResetAllEntries(int runUpdates);
void Hud_RegisterGameplayEntries(void);

int HudIcon_GetAnimFrame(HudIconState *icon);
void HudEntry_UpdateCounterSlide(HudEntry *entry);

extern float HudSlideInCurve[24];
extern float HudSlideOutCurve[24];

#endif
