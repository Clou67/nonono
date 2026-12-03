#ifndef PAUSE_H
#define PAUSE_H

#include "moby.h"

struct MobyInstance;
struct FontWindow;

struct MenuScreen;
struct WadEntry;

struct MenuPage {
    int backdropAnimations[14];      // animation of each page backdrop moby
    MenuPage *back;
    int state;                       // 0x3C: pause state the page opens in
    MenuScreen *focus;
    MenuScreen *screens[14];         // 0x44: the screen drawn on each page backdrop
    char unk7C[4];
    MenuScreen *pendingFocus;        // 0x80: screen to move the focus to
    int confirmed;
};

struct MenuTextItem {
    short text;
    short action;
    union {
        int value;
        struct {
            unsigned short lo;
            short hi;
        } half;
    } param;
    short subtext;
    short fadeTimer;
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
    int flags;
    MenuTextItem *items;
    MenuScreen *up;
    MenuScreen *down;
    int selected;
    int scroll;
};

// A vertical list of icons; the list scrolls to keep the cursor in view.
struct MenuIconListData {
    char unk00[0xC];
    int cursor;
    int count;
    char unk14[0x18];
    int firstY;     // 0x2C: y of the first icon row
    int firstShown; // 0x30: first icon row that is visible
};

struct WeaponMenuItem {
    short icon;
    short frame;
    short kind;
    short item;
    short index; // position in the full list of gold weapon candidates
};

struct WeaponMenuListData {
    char unk00[0xC];
    int selected;
    int count;
    char unk14[4];
    WeaponMenuItem *items;
};

// A grid of cells; each cell can name the resource to stream while it is selected.
struct MenuGridCell {
    char unk00[6];
    short itemId;
    short resource;
};

struct MenuGridData {
    char unk00[0xC];
    int selectedCell;
    int rows;
    char unk14[4];
    MenuGridCell *cells;
};

struct MenuSaveSlotData {
    char unk00[0x10];
    int slot;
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
    int flags;
    char unk08[8];
    int *languageBase;
    int state;
    void *buffers[2];
    int loadedEntry[2];
    int fixedEntry;
    int elapsedFrames;
    int readOffset;
};

// MenuScreen::data.map.flags
enum { MENU_MAP_NO_INPUT = 0x40, MENU_MAP_NO_TEXTURE_UPLOAD = 0x80 };

struct MenuScreen {
    int (*update)(MenuScreen *);
    int (*draw)(MenuScreen *);
    void (*enter)(MenuScreen *, int);
    void (*leave)(MenuScreen *, int);
    int flags;
    MobyInstance *moby;
    int x;
    int y;
    int width;
    int height;
    char unk_28[8];
    union {
        MenuTextListData list;
        WeaponMenuListData weapons;
        MenuGridData grid;
        MenuSaveSlotData save;
        MenuStreamData stream;
        MenuIconListData icons;
        struct {
            char unk00[0x14];
            MobyInstance *moby;
            MobyInstance *secondMoby;
        } preview;
        struct {
            int unk00;
            int flags;
        } map;
    } data;
};

// Shared pause-menu state and stream-loading status.
// A queued request to play a preview animation, filled by MenuHero_FreeResources.
struct MenuPreviewRequest {
    int status;
    int animation;
    int triggerMode;
    int delayFrames;
    int itemIndex;
    int itemAnimation;
    int attachment0Class;
    int attachment0Animation;
    int attachment1Class;
    int attachment1Animation;
    int attachment2Class;
    int attachment2Animation;
    int firstResource;
    int resourceCount;
};

enum { MENU_PREVIEW_REQUEST_COUNT = 8 };

extern MenuPreviewRequest MenuPreviewRequests[];

struct PauseMenuState {
    int state;                      // 0x000
    MenuPage *current;               // 0x004
    MenuPage *next;
    int closeAction;                // 0x00C
    void *graphicsWorkspace;        // 0x010: where the GS memory is stashed while the menu is open
    int transitionTimer;            // 0x014: frames left of the page or closing transition
    int savedTextureStart;          // 0x018
    int previewGadget;              // 0x01C: item whose animation the preview hero plays
    char unk_020[0x10];
    int equippedItems[4];           // 0x030
    Vec4 savedCameraPosition;       // 0x040
    Vec4 savedCameraAngles;         // 0x050
    char unk_060[0x40];
    void *streamBuffers[2];         // 0x0A0
    int firstAnimationResource; // 0xA8
    int animationResourceCount; // 0xAC
    void *previewBuffers[3];        // 0x0B0
    int readOffset;                 // 0x0BC: where the archive sits inside the stream buffer
    char unk_0C0[8];
    unsigned char loadedAnimation[2]; // 0x0C8: animation held by each stream buffer
    unsigned char readBufferIndex;
    unsigned char pendingBuffer;
    int streamedAnimationBase;      // 0x0CC: first animation that comes from the streamed archive
    MenuPage *previousPage;         // 0x0D0
    char unk_0D4[4];
    int goodiesPageShown;           // 0x0D8: the goodies backdrop is drawn
    char unk_0DC[4];
    char *saveSlot;                 // 0x0E0: the game block restored from
    int travelLevel;                // 0x0E4
    float savedTanHalfFov;          // 0x0E8
    MobyInstance *targetMoby;       // 0x0EC: moby the closing action points the camera at
    MenuPage *pendingPage;          // 0x0F0: page to open instead of the state's default one
    int pendingState;               // 0x0F4
    char unk_0F8[4];
    void *firstBufferEnd;           // 0x0FC
    void *secondBufferEnd;          // 0x100
    void *previewWorkspace;         // 0x104
    void *helpTextBuffer;           // 0x108
    void *streamBufferBase;         // 0x10C
    int frameCount;                 // 0x110
    char unk_114[4];
    int modelRefBuffer;             // 0x118: reference buffer of the preview item's model
    int requestedItemClass;         // 0x11C
    int loadedItemClass;            // 0x120: class whose model has finished loading
    int closeLocked;
    char unk_128[8];
    int savedDecodeMode;            // 0x130
    char unk_134[8];
    int hideActivityIcon;           // 0x13C
    int modelClass;                 // 0x140
    int lastModelRefBuffer;         // 0x144
};

// The page backdrop mobys of the open pause menu.
extern MobyInstance *PauseMenuPageMobys[14];

extern PauseMenuState PauseMenu;

// Level highlighted on the galaxy map and level select.
extern int SelectedLevel[];

// Levels in galaxy map order, zero terminated.
extern int GalacticMap[];
extern int *GalacticMapIds;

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
    int oClass;
    int animation;
};

// A queued change of the menu hero's preview animation, its item and the item's attachments.
struct PreviewRequest {
    int status;
    int animation;
    int triggerMode;
    int delayFrames;
    int itemIndex;
    int itemAnimation;
    PreviewAttachment attachments[3];
    int firstResource;
    int resourceCount;
};

extern PreviewRequest MenuPreviewQueued;
extern PreviewRequest MenuPreviewActive;

int LoadMenuRatchetModel(MobyInstance *sourceMoby, MobyInstance *primaryItemMoby, MobyInstance *secondaryItemMoby, MobyInstance **attachment0, MobyInstance **attachment1, MobyInstance **attachment2);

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
    unsigned char timers[0x18];                  // 0xA4: frames each moby stays hidden
};

// The menu animations and attachments of one gadget.
struct MenuGadgetAnimation {
    int firstResource;
    int resourceCount;
    int animation;
    int secondAnimationDelay;
    int itemAnimation;
    int secondAnimation;
    PreviewAttachment attachments[3];
};

extern MenuGadgetAnimation MenuGadgetAnimations[];
extern Manipulator MenuItemManipulator;
extern Manipulator MenuPairManipulatorA;
extern Manipulator MenuPairManipulatorB;
extern float MenuDroneOffsets[8];
extern float MenuDroneVelocities[8];

int MenuHero_Update(MenuHeroState *hero);
int MenuHero_Draw(MenuHeroState *hero);
void MenuHero_MobyUpdateA(MobyInstance *moby);
void MenuHero_MobyUpdateB(MobyInstance *moby);
void MenuHero_MobyUpdateC(MobyInstance *moby);
void MenuHero_MobyUpdateD(MobyInstance *moby);
void MenuHero_MobyUpdateF(MobyInstance *moby);
int MenuHero_FreeResources(int animation, int triggerMode, int delayFrames, int itemIndex, int itemAnimation, int attachment0Class, int attachment0Animation, int attachment1Class, int attachment1Animation, int attachment2Class, int attachment2Animation, int firstResource, int resourceCount);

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
    int state;
    char unk_38[4];
    void *streamBuffer;
    char unk_40[4];
    MobyInstance *moby;
};

struct HelpdeskLadyPreviewVars {
    HelpdeskLadyWidget *widget;
    int unk_04;
    int unk_08;
};

enum { HELPDESK_LADY_SETUP_FAILED = 3 };

enum { MENU_IMAGE_FORCE_LARGE_STREAM = 0x200 };

struct ImageWidget {
    char unk_00[0x34];
    int flags;
    int width;
    int height;
    char unk_40[4];
    int image;
    void *streamBuffers[2];
    int unk_50;
    int unk_54;
    char unk_58[4];
    int unk_5C;
};

enum { MENU_STREAM_BUFFER_COUNT = 5, MENU_STREAM_LARGE = 1, MENU_STREAM_BUSY = 2, MENU_STREAM_LOCKED = 4 };

// Skill point and gold weapon pages of the hud tables screen.
extern MenuTextItem HudTableItems[10];

struct HudTableTextData {
    int labels[5];
    int unlockTexts[4];
    int unk_24;
};

extern HudTableTextData HudTableTexts;

void BeginMenu_InitHudTables(void);

struct MenuStreamBuffer {
    void *data;
    int flags;
};

extern MenuStreamBuffer MenuStreamBuffers[MENU_STREAM_BUFFER_COUNT];

struct MenuClipWidget {
    char unk_00[0x18];
    int x;
    int y;
    int width;
    int height;
};

struct HelpMsg;
enum { MUSIC_WIDGET_HIDDEN = 4 };

struct MusicWidget {
    char unk00[0x10];
    int flags;
    char unk14[0x24];
    int previousHelpSize;
    char unk3C[0x14];
    int state;
    HelpMsg *previousHelpMessages;
};

struct MessageBoxWidget {
    char unk_00[0x54];
    void *streamBuffer;
};

struct SaveLoadWidget {
    char unk_00[0x48];
    void *streamBuffer;
    int unk_4C;
};

struct ItemViewWidget {
    char unk_00[0x44];
    MobyInstance *moby;
    MobyInstance *otherMoby;
};

extern int pauseActionListMode;

enum { MAP_CACHE_SLOT_COUNT = 5 };
struct MapIcon;
struct MapHighlightCell {
    int cell;              // grid cell (y * 16 + x), -1 = none
    char unk4[0xC];
};

// Offsets of the parts of a level map image, from the start of its header.
struct MapImageHeader {
    int maskOffset;
    int coverageOffset;
    int pixelsOffset;
    int paletteOffset;
    int textureOffsets[3];
};

struct MapPageState {
    char unk0[8];
    void *scratch;         // 0x08
    unsigned char *mask;   // 0x0C: reveal mask of the current level
    char unk10[4];
    int scanLength;        // 0x14: bytes of the reveal mask that FastCharScan covers
    int z;                 // 0x18: sprite Z for the map quads
    int markers;           // 0x1C: draw the mission markers over the map
    MapIcon *icons;
    int mapReady;
    int available;
    int highlight;         // 0x2C: draw the highlighted cells
    MapHighlightCell highlighted[8]; // 0x30
    char unkB0[4];
    float zoom[20];        // 0xB4
    int panX[20];
    int panY[20];
    char unk1A4[0x80];
    int level;
    int shownLevel;        // 0x228: level whose map is shown, -1 = none
    void *currentMapData;  // 0x22C: stash slot of the current level's map
    int currentMapShifted; // 0x230
    int currentMapSize;    // 0x234
    char unk238[4];
    MapImageHeader *header; // 0x23C
    int imageVram;         // 0x240: GS address of the map image
    int clutVram;          // 0x244
    int textureVram[4];    // 0x248
    unsigned long textures[3]; // 0x258
    char unk270[8];
    void *cacheBuffers[MAP_CACHE_SLOT_COUNT];
    int cacheIds[MAP_CACHE_SLOT_COUNT];
    int loadingSlot;       // 0x2A0: cache slot being streamed in, -1 = none
    int cacheSizes[MAP_CACHE_SLOT_COUNT];
};

enum { MAP_CACHE_KEEP_IN_SLOT = 0x1000 };

extern MapPageState Map;
extern int pauseActionList[];

int MenuText_OnEnterResetBuffers(void);

void ItemView_SpinMobyUpdate(MobyInstance *moby);

void GoldBolt_SpinMobyUpdate(MobyInstance *moby);

int MapPage_Draw(void);

int GameComplete_Draw(GameCompleteWidget *widget);

int GoldBoltWidget_DeleteMoby(GoldBoltWidget *widget);

int ImageWidget_OnExit(ImageWidget *widget);

int Menu_GetStreamBufferSize(void *data);

int Menu_SetClipRect(MenuClipWidget *widget);

int MessageBox_OnExit(MessageBoxWidget *widget);

int SaveLoad_OnEnter(SaveLoadWidget *widget);

int SaveLoad_OnExit(SaveLoadWidget *widget);

int ItemView_OnExit(ItemViewWidget *widget);

void Menu_InitSpriteRect(FontWindow *window, MenuClipWidget *widget);

void Respawn_IncCounter(void);

int DrawSkillPointsFrame(MenuScreen *menu);
void DrawFlatOverlay(int x, int y, int enabled);

int GetMenuFadeColor(int timer, int first, int second);
int DrawPauseStrings(MenuScreen *menu);
extern int FontShadowX;
extern int FontShadowY;

int Menu_LockStreamBuffer(void *data);

int Menu_UnlockStreamBuffer(void *data);

void *Menu_AllocStreamBuffer(int flags);
int MessageBox_OnEnter(MessageBoxWidget *widget);

void Menu_InitStreamBuffers(int mode);
int ItemView_Draw(MenuScreen *screen);
int MusicWidget_OnEnter(MusicWidget *widget);
int MusicWidget_OnExit(MusicWidget *widget);

extern int MenuStreamLoadState __attribute__((section(".data")));
extern int MenuStreamLoadTimer;
int Menu_StopStreamLoad(void);

int ImageWidget_OnEnter(ImageWidget *widget);

void ResetMenuCamera(void);
void Map_OnPauseMenuOpen(void);

int WeaponView_Draw(ItemViewWidget *widget);

struct MenuHeroVars { MenuHeroState *hero; };

// The weapon preview's state: the widget that spins it and the weapon it shows.
struct WeaponViewBinding {
    char unk_00[0x30];
    unsigned int flags; // bit 0 selects the alternate x offset
    char unk_34[4];
    float rotation;
};

struct WeaponViewVars {
    WeaponViewBinding *binding;
    char unk_04[8];
    int item;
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

int ExitSelectPrompt_Draw(void);

int HelpControls_Draw(ImageWidget *widget);

MobyInstance *Menu_DeleteMoby(MobyInstance *moby);
void *Menu_FreeStreamBuffer(void *buffer);

int UpdateAfterEquipGadget(MenuHeroState *hero);

void MenuHero_SetupMobyList(void);
int GameComplete_OnExit(GameCompleteWidget *widget);

void *Menu_AllocStreamBuffer(int large);

extern int FrameOverrun;
extern int ElapsedTime __attribute__((section(".sdata")));
void Respawn_IncCounter(void);

int HudTableHandleExit(MenuScreen *screen);

MobyInstance *Menu_CreateMoby(int oClass);
struct GoldBoltPreviewVars { GoldBoltWidget *widget; };
int GoldBoltWidget_SpawnMoby(GoldBoltWidget *widget);
int Spawn_Moby1957_HelpdeskLady(HelpdeskLadyWidget *widget);
void HelpdeskLady_MobyUpdate(MobyInstance *moby);

extern int MenuMapMarkerColor, MenuFadeFrames;
void DrawFlatOverlay(int x, int y, int selected);

int GetMenuFadeColor(int timer, int first, int second);

struct MenuCycle30Widget {
    char unk00[0x14];
    MobyInstance *moby;
    char unk18[0x28];
    int selected;
};
int MenuCycle30_Update(MenuCycle30Widget *widget);

struct MenuCycle12Widget {
    char unk00[0x14];
    MobyInstance *moby;
    char unk18[0x3C];
    int selected;
};
int MenuCycle12_Update(MenuCycle12Widget *widget);

void SaveGame_Write(char *buffer, int slot);

void *Menu_FreeStreamBuffer(void *buffer);

struct MenuAnimationResource {
    int oClass;
    int animation;
};

extern MenuAnimationResource MenuAnimationResources[];

extern WeaponMenuItem GoldWeaponItemsA[6];
extern WeaponMenuItem GoldWeaponItemsB[3];
extern WeaponMenuItem GoldWeaponItemsC[3];
extern WeaponMenuItem GoldWeaponItemsD[2];
extern WeaponMenuItem GoldWeaponMenuItems[];
extern int GoldWeaponNameTexts[];
extern int GoldWeaponDescriptionTexts[];
extern MenuScreen GoldWeaponsScreen;
int GoldWeapons_OnEnter(void);

#endif