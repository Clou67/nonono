#ifndef PAUSE_H
#define PAUSE_H

struct MobyInstance;
struct FontWindow;

struct MenuScreen;

struct MenuPage {
    char unk_00[0x38];
    MenuPage *back;
    char unk_3C[4];
    MenuScreen *focus;
    char unk44[0x40];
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

struct MenuTextListData {
    int flags;
    MenuTextItem *items;
    MenuScreen *up;
    MenuScreen *down;
    int selected;
    int scroll;
};

struct WeaponMenuItem {
    short unk00[3];
    short item;
    short unk08;
};

struct WeaponMenuListData {
    char unk00[0xC];
    int selected;
    char unk10[8];
    WeaponMenuItem *items;
};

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
    } data;
};

// Shared pause-menu state and stream-loading status.
struct PauseMenuState {
    int state;                      // 0x000
    MenuPage *current;               // 0x004
    MenuPage *next;
    char unk_00C[0xBF];
    unsigned char pendingBuffer;
    char unk_CC[0x58];
    int closeLocked;
    char unk_128[0x14];
    int hideActivityIcon;           // 0x13C
};

extern PauseMenuState PauseMenu;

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
struct MusicWidget {
    char unk00[0x38];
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

struct MapPageState {
    char unk0[8];
    void *scratch;         // 0x08
    char unkC[0xC];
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
    char unk22C[0x14];
    int imageVram;         // 0x240: GS address of the map image
    char unk244[0x34];
    void *cacheBuffers[MAP_CACHE_SLOT_COUNT];
    int cacheIds[MAP_CACHE_SLOT_COUNT];
    char unk2A0[4];
    int cacheSizes[MAP_CACHE_SLOT_COUNT];
};

extern MapPageState MapPage;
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
int MusicWidget_OnExit(MusicWidget *widget);

extern int MenuStreamLoadState __attribute__((section(".data")));
extern int MenuStreamLoadTimer;
int Menu_StopStreamLoad(void);

int ImageWidget_OnEnter(ImageWidget *widget);

void ResetMenuCamera(void);

int WeaponView_Draw(ItemViewWidget *widget);

struct MenuMobyOwner { char unk00[0x44]; MobyInstance *moby; };
struct MenuAttachmentVars { MenuMobyOwner *owner; };

void MenuHero_MobyUpdateE(MobyInstance *moby);

int ExitSelectPrompt_Draw(void);

int HelpControls_Draw(ImageWidget *widget);

MobyInstance *Menu_DeleteMoby(MobyInstance *moby);
void *Menu_FreeStreamBuffer(void *buffer);
int GameComplete_OnExit(GameCompleteWidget *widget);

void *Menu_AllocStreamBuffer(int large);

extern int FrameOverrun;
extern int ElapsedTime __attribute__((section(".sdata")));
void Respawn_IncCounter(void);

int HudTableHandleExit(MenuScreen *screen);

MobyInstance *Menu_CreateMoby(int oClass);
struct GoldBoltPreviewVars { GoldBoltWidget *widget; };
int GoldBoltWidget_SpawnMoby(GoldBoltWidget *widget);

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

#endif
