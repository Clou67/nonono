#ifndef PAUSE_H
#define PAUSE_H

#include "stdint.h"

#include "moby.h"

struct MobyInstance;
struct FontWindow;

struct MenuScreen;
struct WadEntry;

struct MenuPage {
    int32_t backdropAnimations[14];      // animation of each page backdrop moby
    MenuPage *back;
    int32_t state;                       // 0x3C: pause state the page opens in
    MenuScreen *focus;
    MenuScreen *screens[14];         // 0x44: the screen drawn on each page backdrop
    char unk7C[4];
    MenuScreen *pendingFocus;        // 0x80: screen to move the focus to
    int32_t confirmed;
};

struct MenuTextItem {
    int16_t text;
    int16_t action;
    union {
        int32_t value;
        struct {
            uint16_t lo;
            int16_t hi;
        } half;
    } param;
    int16_t subtext;
    int16_t fadeTimer;
};

// What choosing a text list item does.
enum {
    MENU_ITEM_NONE = 0,
    MENU_ITEM_LABEL = 1,
    MENU_ITEM_BACK_SOUND = 2,
    MENU_ITEM_OPEN_PAGE = 3,
    MENU_ITEM_SAVE = 4,
    MENU_ITEM_LOAD = 5,
    MENU_ITEM_TRAVEL = 6,
    MENU_ITEM_CLOSE_3 = 7,
    MENU_ITEM_CLOSE_4 = 8,
    MENU_ITEM_LANGUAGE = 9,
    MENU_ITEM_CLOSE_6 = 10,
    MENU_ITEM_CLOSE_7 = 11
};

// MenuTextListData::flags
enum {
    MENU_LIST_DIGITAL_PAD = 0x1,
    MENU_LIST_SET_LEVEL = 0x20,
    MENU_LIST_SHOULDER_SCROLL = 0x100,
    MENU_LIST_WRAP = 0x1000
};

struct MenuTextListData {
    int32_t flags;
    MenuTextItem *items;
    MenuScreen *up;
    MenuScreen *down;
    int32_t selected;
    int32_t scroll;
};

// A vertical list of icons; the list scrolls to keep the cursor in view.
struct MenuIconListData {
    char unk00[0xC];
    int32_t cursor;
    int32_t count;
    char unk14[0x18];
    int32_t firstY;     // 0x2C: y of the first icon row
    int32_t firstShown; // 0x30: first icon row that is visible
};

struct WeaponMenuItem {
    int16_t icon;
    int16_t frame;
    int16_t kind;
    int16_t item;
    int16_t index; // position in the full list of gold weapon candidates
};

struct WeaponMenuListData {
    char unk00[0xC];
    int32_t selected;
    int32_t count;
    char unk14[4];
    WeaponMenuItem *items;
};

// A grid of cells; each cell can name the resource to stream while it is selected.
struct MenuGridCell {
    char unk00[6];
    int16_t itemId;
    int16_t resource;
};

struct MenuGridData {
    char unk00[0xC];
    int32_t selectedCell;
    int32_t rows;
    char unk14[4];
    MenuGridCell *cells;
};

struct MenuChoice {
    int32_t label;
    uint8_t *value;
    int32_t options[4];
};

struct MenuOption {
    int32_t label;
    uint8_t *flag;
    int32_t enabledText;
    int32_t disabledText;
    uint32_t flags;
};

struct MenuOptionListData {
    uint32_t flags;
    MenuOption *list;
    int32_t selection;
    int32_t fadeTimer;
};

enum { MENU_OPTION_VIDEO_MODE = 1 };

struct MenuChoiceListData {
    char unk_00[4];
    MenuChoice *list;
    int32_t selected;
};

struct MenuSaveSlotData {
    char unk00[0x10];
    int32_t slot;
};

// Where a menu stream widget takes the index of the resource to show from.
enum {
    MENU_STREAM_FIXED = 0x1,
    MENU_STREAM_SELECTED_LEVEL = 0x2,
    MENU_STREAM_GRID_CELL = 0x4,
    MENU_STREAM_GRID_GROUP = 0x8,
    MENU_STREAM_MUSIC_READ = 0x10,
    MENU_STREAM_COMPRESSED = 0x20,
    MENU_STREAM_SAVE_SLOT = 0x100,
    MENU_STREAM_CYCLE = 0x400,
    MENU_STREAM_LANGUAGE = 0x1000,
    MENU_STREAM_SKILL_POINT = 0x2000,
    MENU_STREAM_LIST_ITEM = 0x4000
};

// States of a menu stream widget: it reads the first resource, then alternates its two buffers.
enum {
    MENU_STREAM_READ_FIRST = 0,
    MENU_STREAM_WAIT_FIRST = 1,
    MENU_STREAM_FIRST_READY = 2,
    MENU_STREAM_WAIT_SECOND = 3,
    MENU_STREAM_SECOND_READY = 4,
    MENU_STREAM_WAIT_REPLACEMENT = 5,
    MENU_STREAM_REPLACEMENT_DONE = 6
};

// A widget that streams one disc resource per selection into two alternating buffers.
struct MenuStreamData {
    WadEntry *entries;
    int32_t flags;
    char unk08[8];
    int32_t *languageBase;
    int32_t state;
    void *buffers[2];
    int32_t loadedEntry[2];
    int32_t fixedEntry;
    int32_t elapsedFrames;
    int32_t readOffset;
};

// MenuScreen::data.map.flags
enum { MENU_MAP_NO_INPUT = 0x40, MENU_MAP_NO_TEXTURE_UPLOAD = 0x80 };

struct MenuScreen {
    int32_t (*update)(MenuScreen *);
    int32_t (*draw)(MenuScreen *);
    void (*enter)(MenuScreen *, int32_t);
    void (*leave)(MenuScreen *, int32_t);
    int32_t flags;
    MobyInstance *moby;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
    char unk_28[8];
    union {
        struct {
            int32_t flags;
            int32_t textId;
        } label;
        MenuTextListData list;
        WeaponMenuListData weapons;
        MenuGridData grid;
        MenuSaveSlotData save;
        MenuChoiceListData choices;
        MenuOptionListData options;
        struct {
            uint8_t unk_00[8];
            int32_t side; // MenuScreen + 0x38
        } cycle;
        MenuStreamData stream;
        MenuIconListData icons;
        struct {
            char unk00[0x14];
            MobyInstance *moby;
            MobyInstance *secondMoby;
        } preview;
        struct {
            int32_t unk00;
            int32_t flags;
        } map;
    } data;
};

// Shared pause-menu state and stream-loading status.
// A queued request to play a preview animation, filled by MenuHero_FreeResources.
struct MenuPreviewRequest {
    int32_t status;
    int32_t animation;
    int32_t triggerMode;
    int32_t delayFrames;
    int32_t itemIndex;
    int32_t itemAnimation;
    int32_t attachment0Class;
    int32_t attachment0Animation;
    int32_t attachment1Class;
    int32_t attachment1Animation;
    int32_t attachment2Class;
    int32_t attachment2Animation;
    int32_t firstResource;
    int32_t resourceCount;
};

enum { MENU_PREVIEW_REQUEST_COUNT = 8 };

extern MenuPreviewRequest MenuPreviewRequests[];

struct PauseMenuState {
    int32_t state;                      // 0x000
    MenuPage *current;               // 0x004
    MenuPage *next;
    int32_t closeAction;                // 0x00C
    void *graphicsWorkspace;        // 0x010: where the GS memory is stashed while the menu is open
    int32_t transitionTimer;            // 0x014: frames left of the page or closing transition
    int32_t savedTextureStart;          // 0x018
    int32_t previewGadget;              // 0x01C: item whose animation the preview hero plays
    char unk_020[0x10];
    int32_t equippedItems[4];           // 0x030
    Vec4 savedCameraPosition;       // 0x040
    Vec4 savedCameraAngles;         // 0x050
    char unk_060[0x40];
    void *streamBuffers[2];         // 0x0A0
    int32_t firstAnimationResource; // 0xA8
    int32_t animationResourceCount; // 0xAC
    void *previewBuffers[3];        // 0x0B0
    int32_t readOffset;                 // 0x0BC: where the archive sits inside the stream buffer
    char unk_0C0[8];
    uint8_t loadedAnimation[2]; // 0x0C8: animation held by each stream buffer
    uint8_t readBufferIndex;
    uint8_t pendingBuffer;
    int32_t streamedAnimationBase;      // 0x0CC: first animation that comes from the streamed archive
    MenuPage *previousPage;         // 0x0D0
    int32_t savePromptVariant; // 0x0D4
    int32_t goodiesPageShown;           // 0x0D8: the goodies backdrop is drawn
    char unk_0DC[4];
    char *saveSlot;                 // 0x0E0: the game block restored from
    int32_t travelLevel;                // 0x0E4
    float savedTanHalfFov;          // 0x0E8
    MobyInstance *targetMoby;       // 0x0EC: moby the closing action points the camera at
    MenuPage *pendingPage;          // 0x0F0: page to open instead of the state's default one
    int32_t pendingState;               // 0x0F4
    char unk_0F8[4];
    void *firstBufferEnd;           // 0x0FC
    void *secondBufferEnd;          // 0x100
    void *previewWorkspace;         // 0x104
    void *helpTextBuffer;           // 0x108
    void *streamBufferBase;         // 0x10C
    int32_t frameCount;                 // 0x110
    char unk_114[4];
    int32_t modelRefBuffer;             // 0x118: reference buffer of the preview item's model
    int32_t requestedItemClass;         // 0x11C
    int32_t loadedItemClass;            // 0x120: class whose model has finished loading
    int32_t closeLocked;
    char unk_128[8];
    int32_t savedDecodeMode;            // 0x130
    char unk_134[8];
    int32_t hideActivityIcon;           // 0x13C
    int32_t modelClass;                 // 0x140
    int32_t lastModelRefBuffer;         // 0x144
    int32_t animationStash[20]; // 0x148
};

// The page backdrop mobys of the open pause menu.
extern MobyInstance *PauseMenuPageMobys[14];

extern PauseMenuState PauseMenu;

// Level highlighted on the galaxy map and level select.
extern int32_t SelectedLevel[];

// Levels in galaxy map order, zero terminated.
extern int32_t GalacticMap[];
extern int32_t *GalacticMapIds;

enum {
    PREVIEW_REQUEST_IDLE = 0,
    PREVIEW_REQUEST_LOADING = 1,
    PREVIEW_REQUEST_READY = 2,
    PREVIEW_REQUEST_RESIDENT = 3
};

enum {
    PREVIEW_TRIGGER_NOW = 0,
    PREVIEW_TRIGGER_ANIMATION_END = 1,
    PREVIEW_TRIGGER_DELAY = 2,
    PREVIEW_TRIGGER_CANCEL = 3
};

struct PreviewAttachment {
    int32_t oClass;
    int32_t animation;
};

// A queued change of the menu hero's preview animation, its item and the item's attachments.
struct PreviewRequest {
    int32_t status;
    int32_t animation;
    int32_t triggerMode;
    int32_t delayFrames;
    int32_t itemIndex;
    int32_t itemAnimation;
    PreviewAttachment attachments[3];
    int32_t firstResource;
    int32_t resourceCount;
};

extern PreviewRequest MenuPreviewQueued;
extern PreviewRequest MenuPreviewActive;

int32_t LoadMenuRatchetModel(MobyInstance *sourceMoby, MobyInstance *primaryItemMoby, MobyInstance *secondaryItemMoby, MobyInstance **attachment0, MobyInstance **attachment1, MobyInstance **attachment2);

// The menu's preview hero, the item mobys it holds and their per-frame timers.
struct MenuHeroState {
    char unk00[0x44];
    union {
        MobyInstance *mobys[24];                 // 0x44: everything the preview draws
        struct {
            MobyInstance *sourceMoby;            // 0x44: the preview hero itself
            MobyInstance *unk48;
            MobyInstance *extraItemMoby;         // 0x4C: equipped item 3
            MobyInstance *secondaryItemMoby;     // 0x50: equipped item 2
            MobyInstance *primaryItemMoby;       // 0x54: equipped item 0
            MobyInstance *pairedItemMobys[2];    // 0x58: equipped item 1, one per hand joint
            MobyInstance *previewAttachments[3]; // 0x60
            MobyInstance *persuaderMoby;         // 0x6C
            MobyInstance *mapperMoby;            // 0x70
            MobyInstance *magnetizerMoby;        // 0x74
            MobyInstance *droneMobys[8];         // 0x78
        };
    };
    uint8_t timers[0x18];                  // 0xA4: frames each moby stays hidden
};

// The menu animations and attachments of one gadget.
struct MenuGadgetAnimation {
    int32_t firstResource;
    int32_t resourceCount;
    int32_t animation;
    int32_t secondAnimationDelay;
    int32_t itemAnimation;
    int32_t secondAnimation;
    PreviewAttachment attachments[3];
};

extern MenuGadgetAnimation MenuGadgetAnimations[];
extern Manipulator MenuItemManipulator;
extern Manipulator MenuPairManipulatorA;
extern Manipulator MenuPairManipulatorB;
extern float MenuDroneOffsets[8];
extern float MenuDroneVelocities[8];

int32_t MenuHero_Update(MenuHeroState *hero);
int32_t MenuHero_Draw(MenuHeroState *hero);
void MenuHero_MobyUpdateA(MobyInstance *moby);
void MenuHero_MobyUpdateB(MobyInstance *moby);
void MenuHero_MobyUpdateC(MobyInstance *moby);
void MenuHero_MobyUpdateD(MobyInstance *moby);
void MenuHero_MobyUpdateF(MobyInstance *moby);
int32_t MenuHero_FreeResources(int32_t animation, int32_t triggerMode, int32_t delayFrames, int32_t itemIndex, int32_t itemAnimation, int32_t attachment0Class, int32_t attachment0Animation, int32_t attachment1Class, int32_t attachment1Animation, int32_t attachment2Class, int32_t attachment2Animation, int32_t firstResource, int32_t resourceCount);

enum { GAME_COMPLETE_MOBY_COUNT = 24 };

struct GameCompleteWidget {
    char unk_00[0x3C];
    void *streamBuffer;
    char unk_40[4];
    MobyInstance *mobys[GAME_COMPLETE_MOBY_COUNT];
};

struct GoldBoltWidget {
    char unk_00[0x44];
    MobyInstance *moby;
};

// Screen that previews the help desk lady moby while a stream buffer loads.
struct HelpdeskLadyWidget {
    char unk_00[0x34];
    int32_t state;
    char unk_38[4];
    void *streamBuffer;
    char unk_40[4];
    MobyInstance *moby;
};

struct HelpdeskLadyPreviewVars {
    HelpdeskLadyWidget *widget;
    int32_t unk_04;
    int32_t unk_08;
};

enum { HELPDESK_LADY_SETUP_FAILED = 3 };

enum { MENU_IMAGE_FORCE_LARGE_STREAM = 0x200 };

struct ImageWidget {
    char unk_00[0x34];
    int32_t flags;
    int32_t width;
    int32_t height;
    char unk_40[4];
    int32_t image;
    void *streamBuffers[2];
    int32_t unk_50;
    int32_t unk_54;
    char unk_58[4];
    int32_t unk_5C;
};

enum { MENU_STREAM_BUFFER_COUNT = 5, MENU_STREAM_LARGE = 1, MENU_STREAM_BUSY = 2, MENU_STREAM_LOCKED = 4 };

// Skill point and gold weapon pages of the hud tables screen.
extern MenuTextItem HudTableItems[10];

struct HudTableTextData {
    int32_t labels[5];
    int32_t unlockTexts[4];
    int32_t unk_24;
};

extern HudTableTextData HudTableTexts;

void BeginMenu_InitHudTables(void);

struct MenuStreamBuffer {
    void *data;
    int32_t flags;
};

extern MenuStreamBuffer MenuStreamBuffers[MENU_STREAM_BUFFER_COUNT];

struct MenuClipWidget {
    char unk_00[0x18];
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
};

struct HelpMsg;
enum { MUSIC_WIDGET_HIDDEN = 4 };

struct MusicWidget {
    char unk00[0x10];
    int32_t flags;
    char unk14[0x24];
    int32_t previousHelpSize;
    char unk3C[0x14];
    int32_t state;
    HelpMsg *previousHelpMessages;
};

struct MessageBoxWidget {
    char unk_00[0x54];
    void *streamBuffer;
};

struct SaveLoadWidget {
    char unk_00[0x48];
    void *streamBuffer;
    int32_t unk_4C;
};

struct ItemViewWidget {
    char unk_00[0x44];
    MobyInstance *moby;
    MobyInstance *otherMoby;
};

extern int32_t pauseActionListMode;

enum { MAP_CACHE_SLOT_COUNT = 5 };
struct MapIcon;
struct MapHighlightCell {
    int32_t cell;              // grid cell (y * 16 + x), -1 = none
    char unk4[0xC];
};

// Offsets of the parts of a level map image, from the start of its header.
struct MapImageHeader {
    int32_t maskOffset;
    int32_t coverageOffset;
    int32_t pixelsOffset;
    int32_t paletteOffset;
    int32_t textureOffsets[3];
};

struct MapPageState {
    char unk0[8];
    void *scratch;         // 0x08
    uint8_t *mask;   // 0x0C: reveal mask of the current level
    char unk10[4];
    int32_t scanLength;        // 0x14: bytes of the reveal mask that FastCharScan covers
    int32_t z;                 // 0x18: sprite Z for the map quads
    int32_t markers;           // 0x1C: draw the mission markers over the map
    MapIcon *icons;
    int32_t mapReady;
    int32_t available;
    int32_t highlight;         // 0x2C: draw the highlighted cells
    MapHighlightCell highlighted[8]; // 0x30
    char unkB0[4];
    float zoom[20];        // 0xB4
    int32_t panX[20];
    int32_t panY[20];
    char unk1A4[0x80];
    int32_t level;
    int32_t shownLevel;        // 0x228: level whose map is shown, -1 = none
    int32_t currentMapData;    // 0x22C: stash slot of the current level's map
    int32_t currentMapShifted; // 0x230
    int32_t currentMapSize;    // 0x234
    char unk238[4];
    MapImageHeader *header; // 0x23C
    int32_t imageVram;         // 0x240: GS address of the map image
    int32_t clutVram;          // 0x244
    int32_t textureVram[4];    // 0x248
    uint64_t textures[3]; // 0x258
    char unk270[8];
    void *cacheBuffers[MAP_CACHE_SLOT_COUNT];
    int32_t cacheIds[MAP_CACHE_SLOT_COUNT];
    int32_t loadingSlot;       // 0x2A0: cache slot being streamed in, -1 = none
    int32_t cacheSizes[MAP_CACHE_SLOT_COUNT];
};

enum { MAP_CACHE_KEEP_IN_SLOT = 0x1000 };

extern MapPageState Map;
extern int32_t pauseActionList[];

int32_t MenuText_OnEnterResetBuffers(void);

void ItemView_SpinMobyUpdate(MobyInstance *moby);

void GoldBolt_SpinMobyUpdate(MobyInstance *moby);

int32_t MapPage_Draw(void);

int32_t GameComplete_Draw(GameCompleteWidget *widget);

int32_t GoldBoltWidget_DeleteMoby(GoldBoltWidget *widget);

int32_t ImageWidget_OnExit(ImageWidget *widget);

int32_t Menu_GetStreamBufferSize(void *data);

int32_t Menu_SetClipRect(MenuClipWidget *widget);

int32_t MessageBox_OnExit(MessageBoxWidget *widget);

int32_t SaveLoad_OnEnter(SaveLoadWidget *widget);

int32_t SaveLoad_OnExit(SaveLoadWidget *widget);

int32_t ItemView_OnExit(ItemViewWidget *widget);

void Menu_InitSpriteRect(FontWindow *window, MenuClipWidget *widget);

void Respawn_IncCounter(void);

int32_t DrawSkillPointsFrame(MenuScreen *menu);
void DrawFlatOverlay(int32_t x, int32_t y, int32_t enabled);

int32_t GetMenuFadeColor(int32_t timer, int32_t first, int32_t second);
int32_t DrawPauseStrings(MenuScreen *menu);
extern int32_t FontShadowX;
extern int32_t FontShadowY;

int32_t Menu_LockStreamBuffer(void *data);

int32_t Menu_UnlockStreamBuffer(void *data);

void *Menu_AllocStreamBuffer(int32_t flags);
int32_t MessageBox_OnEnter(MessageBoxWidget *widget);

void Menu_InitStreamBuffers(int32_t mode);
int32_t ItemView_Draw(MenuScreen *screen);
int32_t MusicWidget_OnEnter(MusicWidget *widget);
int32_t MusicWidget_OnExit(MusicWidget *widget);

extern int32_t MenuStreamLoadState __attribute__((section(".data")));
extern int32_t MenuStreamLoadTimer;
int32_t Menu_StopStreamLoad(void);

int32_t ImageWidget_OnEnter(ImageWidget *widget);

void ResetMenuCamera(void);
void Map_OnPauseMenuOpen(void);

int32_t WeaponView_Draw(ItemViewWidget *widget);

struct MenuHeroVars { MenuHeroState *hero; };

// The weapon preview's state: the widget that spins it and the weapon it shows.
struct WeaponViewBinding {
    char unk_00[0x30];
    uint32_t flags; // bit 0 selects the alternate x offset
    char unk_34[4];
    float rotation;
};

struct WeaponViewVars {
    WeaponViewBinding *binding;
    char unk_04[8];
    int32_t item;
};

// Where each weapon sits in front of the camera.
struct WeaponViewOffset {
    float alternateX;
    float normalX;
    float y;
    float z;
    char unk_10[8];
    float sideOffset;
    float forwardOffset;
};

extern WeaponViewOffset WeaponViewOffsets[];
void WeaponView_MobyUpdate(MobyInstance *moby);

void MenuHero_MobyUpdateE(MobyInstance *moby);

int32_t ExitSelectPrompt_Draw(void);

int32_t HelpControls_Draw(ImageWidget *widget);

MobyInstance *Menu_DeleteMoby(MobyInstance *moby);
void *Menu_FreeStreamBuffer(void *buffer);

int32_t UpdateAfterEquipGadget(MenuHeroState *hero);

void MenuHero_SetupMobyList(void);
int32_t GameComplete_OnExit(GameCompleteWidget *widget);

void *Menu_AllocStreamBuffer(int32_t large);

extern int32_t FrameOverrun;
extern int32_t ElapsedTime __attribute__((section(".sdata")));
void Respawn_IncCounter(void);

int32_t HudTableHandleExit(MenuScreen *screen);

MobyInstance *Menu_CreateMoby(int32_t oClass);
struct GoldBoltPreviewVars { GoldBoltWidget *widget; };
int32_t GoldBoltWidget_SpawnMoby(GoldBoltWidget *widget);
int32_t Spawn_Moby1957_HelpdeskLady(HelpdeskLadyWidget *widget);
void HelpdeskLady_MobyUpdate(MobyInstance *moby);

extern int32_t MenuMapMarkerColor, MenuFadeFrames;
void DrawFlatOverlay(int32_t x, int32_t y, int32_t selected);

int32_t GetMenuFadeColor(int32_t timer, int32_t first, int32_t second);

struct MenuCycle30Widget {
    char unk00[0x14];
    MobyInstance *moby;
    char unk18[0x28];
    int32_t selected;
};
int32_t MenuCycle30_Update(MenuCycle30Widget *widget);

struct MenuCycle12Widget {
    char unk00[0x14];
    MobyInstance *moby;
    char unk18[0x3C];
    int32_t selected;
};
int32_t MenuCycle12_Update(MenuCycle12Widget *widget);

void SaveGame_Write(char *buffer, int32_t slot);

void *Menu_FreeStreamBuffer(void *buffer);

struct MenuAnimationResource {
    int32_t oClass;
    int32_t animation;
};

extern MenuAnimationResource MenuAnimationResources[];

extern WeaponMenuItem GoldWeaponItemsA[6];
extern WeaponMenuItem GoldWeaponItemsB[3];
extern WeaponMenuItem GoldWeaponItemsC[3];
extern WeaponMenuItem GoldWeaponItemsD[2];
extern WeaponMenuItem GoldWeaponMenuItems[];
extern int32_t GoldWeaponNameTexts[];
extern int32_t GoldWeaponDescriptionTexts[];
extern MenuScreen GoldWeaponsScreen;
int32_t GoldWeapons_OnEnter(void);


struct MissionsWidget {
    char unk_00[0x30];
    int32_t slots[19];
    int32_t count;
};
extern MenuScreen MissionDescriptionScreen;
extern MenuScreen MissionPictureScreen;
int32_t Missions_OnEnter(MissionsWidget *widget);

enum { MENU_UI_SOUND_FLAGS = 0x11 };

int32_t CameraSettings_Update(MenuScreen *menu);

int32_t PlanetInfo_Draw(MenuScreen *menu);

enum SavePromptVariant {
    SAVE_PROMPT_OVERWRITE = 0,
    SAVE_PROMPT_OVERWRITE_EXISTING = 1,
    SAVE_PROMPT_OVERWRITE_OTHER = 2,
    SAVE_PROMPT_SAVING = 3
};

extern char MenuErrorText[];
int32_t MessageBox_Draw(MenuScreen *menu);

struct MenuButtonGlyph {
    char text[2];
};

extern MenuButtonGlyph MenuCycleLeftGlyph[];
extern MenuButtonGlyph MenuCycleRightGlyph[];
int32_t MenuIconText_Draw(MenuScreen *menu);

extern char MenuAnimationStashTag[];
void LoadHudSeqs(void);

int32_t ConfirmDialog_Update(MenuScreen *menu);

int32_t MapMenu_DrawOptions(MenuScreen *menu);

enum { MENU_OPTIONS_SHOW_EMPTY = 1 };
int32_t ConfirmDialog_Draw(MenuScreen *menu);

extern char MenuAmmoCountFormat[];
extern char MenuAmmoThousandsFormat[];
extern char MenuAmmoCapacityFormat[];
extern char MenuAmmoCapacityThousandsFormat[];
int32_t ItemInfo_DrawCost(MenuClipWidget *widget);

extern int32_t FirstAttachmentPoseJoints[];
extern int32_t SecondAttachmentPoseJoints[];
extern MobySeqFrame FirstAttachmentPoseBuffer[];
extern MobySeqFrame SecondAttachmentPoseBuffer[];

extern int32_t MenuItemPoseJoints[];
extern MobySeqFrame MenuItemPoseBuffer[];

#endif
