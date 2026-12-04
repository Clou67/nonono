#include "stdint.h"
#include "common.h"
#include "pad.h"
#include "font.h"
#include "loaders.h"
#include "gsregs.h"
#include "vuchain.h"
#include "fastfunc.h"
#include "moby.h"
#include "mobyclasses.h"
#include "pause.h"
#include "framebuf.h"
#include "camera.h"
#include "lights.h"
#include "viewcontext.h"
#include "mathfunc_inline.h"
#include "draw.h"
#include "help.h"
#include "helpstrings.h"
#include "hero.h"
#include "music.h"
#include "map.h"
#include "stash.h"
#include "mcstate.h"
#include "npc.h"
#include "mobyutil.h"
#include "gameglobals.h"
#include "memcard.h"
#include "sound.h"
#include "hud.h"
#include "initlevel.h"
#include "wad.h"
#include "libc.h"
#include "update.h"
#include "freeze.h"
#include "galaxymap.h"

enum { MAP_ALPHA_BLEND = 0x44, MAP_DRAW_RESULT = 8 };

void LoadHudSeqs(void)
{
    uint8_t *source = MemSlots.vu1_chain[1];

    for (int32_t animationIndex = 0; animationIndex < 20; animationIndex++) {
        int32_t qwords = bootAssets.miscAnimations[animationIndex].length << 7;
        if (qwords != 0) {
            music_LoadFileSync(source, bootAssets.miscAnimations[animationIndex].offset, bootAssets.miscAnimations[animationIndex].length);
            PauseMenu.animationStash[animationIndex] = Stash_SendData(source, qwords, qwords, MenuAnimationStashTag);
        }
    }
}


void ResetMenuCamera(void)
{
    GameCamera.posZ = 64.0f;
    GameCamera.posX = 256.0f;
    GameCamera.posY = 256.0f;
    ZeroVec4Inline(&GameCamera.orientMtx.forward);
    ZeroVec4Inline(&GameCamera.orientMtx.right);
    ZeroVec4Inline(&GameCamera.orientMtx.up);
    GameCamera.orientMtx.forward.x = 1.0f;
    GameCamera.orientMtx.right.y = 1.0f;
    GameCamera.orientMtx.up.z = 1.0f;
    GameCamera.orientMtx.up.w = 1.0f;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", BeginMenu);

int32_t MenuMapMarkerColor = 0x80100808;
int32_t MenuFadeFrames = 10;
int32_t FontShadowX = 2;
int32_t FontShadowY = 2;
Vec4 MenuLightDirection = { 0.7155f, 0.5367f, -0.4472f, 0.0f };
Vec4 MenuLightColor = { 0.9f, 0.9f, 0.6f, -0.25f };
int32_t *GalacticMapIds = GalacticMap;

// Pause menu states that open a page of their own.
enum {
    PAUSE_STATE_TURNING_PAGE = 1,
    PAUSE_STATE_OPEN = 2,
    PAUSE_STATE_OPEN_MAP = 10,
    PAUSE_STATE_MAP = 11,
    PAUSE_STATE_OPEN_TRAVEL_MAP = 14,
    PAUSE_STATE_TRAVEL_MAP = 15,
    PAUSE_STATE_SPECIAL_BANK = 18,
    PAUSE_STATE_CLOSING = 20,
    PAUSE_STATE_OPEN_LOCKED = 33,
    PAUSE_STATE_LOCKED = 34,
    PAUSE_STATE_OPEN_KEEP_STATE = 35,
    PAUSE_STATE_OPEN_ALTERNATE = 45
};

// What closing the pause menu leads to.
enum {
    PAUSE_CLOSE_RESUME = 1,
    PAUSE_CLOSE_TRAVEL = 2,
    PAUSE_CLOSE_INFOBOT_MOVIE = 3,
    PAUSE_CLOSE_SPECIAL_MOVIE = 4,
    PAUSE_CLOSE_SCENE = 5,
    PAUSE_CLOSE_HELP_MOVIE = 6,
    PAUSE_CLOSE_CREDITS = 7
};

enum { PAUSE_PAGE_MOBY_COUNT = 14, OCLASS_MENU_PAGE_BACKDROP = 0x472 };

extern MenuPage MenuPageMain;
extern MenuPage MenuPageMap;
extern MenuPage MenuPageTravelMap;
extern MenuPage MenuPageLocked;
extern MenuPage MenuPageKeepState;
extern MenuPage MenuPageAlternate;
extern MenuPage MenuPageState9;
extern MenuPage MenuPageState16;
extern MenuPage MenuPageState39;
extern MenuPage MenuPageState40;
extern MenuPage MenuPageState44;
extern char LevelTransitionMessage[];
extern int32_t MobyRefCurrent;
extern int32_t FramesSinceStateChange;
void StartLeaveLevelCutscene(int32_t level);
void mode_creditsInit(void);
void UpdateMobyChain(void);
void Menu_UnlockLevelWidget(void);
void FrontEnd_InitMenu(void);
extern int32_t decodeMode;
extern int32_t GSbase;
extern int32_t GSmemDraw;
extern int32_t EquippedItems[4];
// Sectors of the frame buffer stash; declared unsized so it is not small data, as it lives in the core.
extern int32_t FrameBufferSectors[];
void UpdateMoby_1138(MobyInstance *moby);

void FrontEnd_UpdateMenu(void)
{
    PauseMenuState *menu = &PauseMenu;
    MenuPage *page;
    int32_t smallBuffers = 0;
    int32_t state;
    int32_t index;
    int32_t slotIndex;
    int32_t itemIndex;

    CollOutput.collCount |= 0x80000000;
    state = menu->state;
    menu->closeLocked = 0;
    menu->previousPage = 0;

    if (state == PAUSE_STATE_OPEN_MAP) {
        PauseMenu.state = PAUSE_STATE_MAP;
        page = &MenuPageMap;
        menu->current = page;
        menu->next = page;
        smallBuffers = 1;
    }

    else if (state == PAUSE_STATE_OPEN_TRAVEL_MAP) {
        PauseMenu.state = PAUSE_STATE_TRAVEL_MAP;
        page = &MenuPageTravelMap;
        menu->current = page;
        menu->next = page;
        smallBuffers = 1;
    }

    else if (state == PAUSE_STATE_OPEN_LOCKED) {
        PauseMenu.state = PAUSE_STATE_LOCKED;
        page = &MenuPageLocked;
        menu->current = page;
        menu->next = page;
        menu->closeLocked = 1;
    }

    else if (state == PAUSE_STATE_OPEN_KEEP_STATE) {
        page = &MenuPageKeepState;
        menu->current = page;
        menu->next = page;
    }

    else if (state == PAUSE_STATE_OPEN_ALTERNATE) {
        page = &MenuPageAlternate;
        PauseMenu.state = PAUSE_STATE_OPEN;
        menu->current = page;
        menu->next = page;
    }

    else {
        page = &MenuPageMain;
        PauseMenu.state = PAUSE_STATE_OPEN;
        menu->current = page;
        menu->next = page;
    }


    if (PauseMenu.pendingPage != 0) {
        int32_t pendingState;

        decodeMode = PauseMenu.savedDecodeMode;
        PauseMenu.current = PauseMenu.pendingPage;
        PauseMenu.next = PauseMenu.pendingPage;
        pendingState = PauseMenu.pendingState;
        PauseMenu.state = pendingState;

        if (pendingState == PAUSE_STATE_MAP || pendingState == PAUSE_STATE_TRAVEL_MAP) {
            Map.level = PauseMenu.travelLevel;
            smallBuffers = 1;
        }

        PauseMenu.pendingPage = 0;
        PauseMenu.pendingState = 0;
    }

    {
        Vec4 *light = &DirectionalLights[14].direction1;

        FastVec3Scale(light, &MenuLightDirection, 1.0f);
        CopyVec4Inline(light - 1, &MenuLightColor);
        light += 2;
        ZeroVec4Inline(light);
    }

    ZeroVec4Inline(&DirectionalLights[14].color2);
    CopyVec4Inline(&PauseMenu.savedCameraPosition, &GameCamera.position);
    CopyVec4Inline(&PauseMenu.savedCameraAngles, &GameCamera.rot);
    {
        float fogFarDist = 524288.0f;
        float fogNearIntensity = 255.0f;
        float tanHalfFov = 0.63f;

        PauseMenu.savedTanHalfFov = VC.xratio;
        VC.xratio = tanHalfFov;
        VC.fogFarDist = fogFarDist;
        VC.fogNearIntensity = fogNearIntensity;
        VC.fogFarIntensity = 0;
        VC.fogNearDist = 0;
    }
    UpdateViewContext();
    ResetMenuCamera();
    ComposeCameraMatrix();
    VU1_syncChain(1);
    sceGsSyncV(0);
    gsFrame = gsFrame + 1;

    if (smallBuffers) {
        uint8_t *preview = MemSlots.vu1_chain[0] + 0x30000;
        uint8_t *graphics = MemSlots.vu1_chain[1] + 0x30000;
        uint8_t *helpText = preview + 0x3C000;
        uint8_t *streamBase = graphics + 0xE0000;

        PauseMenu.firstBufferEnd = helpText + 0x11800;
        vu1_bufSize = 0x30000;
        PauseMenu.previewWorkspace = preview;
        PauseMenu.graphicsWorkspace = graphics;
        PauseMenu.helpTextBuffer = helpText;
        PauseMenu.streamBufferBase = streamBase;
        PauseMenu.secondBufferEnd = streamBase;
        Menu_InitStreamBuffers(0);
    }

    else {
        uint8_t *preview = MemSlots.vu1_chain[0] + 0x60000;
        uint8_t *graphics = MemSlots.vu1_chain[1] + 0x60000;
        uint8_t *helpText = preview + 0x3C000;
        uint8_t *streamBase = graphics + 0xE0000;
        uint8_t *firstEnd = helpText + 0xC1000;
        uint8_t *secondEnd = streamBase + 0x11800;

        PauseMenu.firstBufferEnd = firstEnd;
        vu1_bufSize = 0x60000;
        PauseMenu.previewWorkspace = preview;
        PauseMenu.graphicsWorkspace = graphics;
        PauseMenu.helpTextBuffer = helpText;
        PauseMenu.streamBufferBase = streamBase;
        PauseMenu.secondBufferEnd = secondEnd;
        Menu_InitStreamBuffers(1);
    }

    EngScratchPadSize = 0x2000;
    VU1_initChain();

    if (PauseMenu.state == PAUSE_STATE_MAP || PauseMenu.state == PAUSE_STATE_TRAVEL_MAP)
        Map_OnPauseMenuOpen();

    Hud_ClearBank(0);

    if (PauseMenu.state == PAUSE_STATE_MAP || PauseMenu.state == PAUSE_STATE_TRAVEL_MAP || PauseMenu.state == PAUSE_STATE_SPECIAL_BANK)
        Hud_LoadBankData(1);

    else
        Hud_LoadBankData(0);

    StashGSMem(PauseMenu.graphicsWorkspace, GSmemDraw, FrameBufferSectors[0] << 11);
    PauseMenu.savedTextureStart = GSbase;

    if (PauseMenu.state == PAUSE_STATE_MAP || PauseMenu.state == PAUSE_STATE_TRAVEL_MAP) {
        int32_t clut = PauseMenu.savedTextureStart + 0x40000;

        Map.imageVram = PauseMenu.savedTextureStart;
        Map.clutVram = clut;
        GSbase = clut + 0x400;

        for (slotIndex = 0; slotIndex < 4; slotIndex++) {
            int32_t vram = GSbase;

            Map.textureVram[slotIndex] = vram;
            GSbase = vram + 0x4000;
        }
    }

    else {
        int32_t *slot;
        int32_t count;

        Map.imageVram = 0;
        Map.clutVram = 0;
        slot = &Map.textureVram[3];

        for (count = 0; count < 4; count++) {
            *slot = 0;
            slot--;
        }
    }

    Hud_SwapMobyBank(1);
    PauseMenu.streamedAnimationBase = MobyClasses[0]->sequenceCount;
    MobyClasses[0]->sequenceCount += 0x1C;

    for (itemIndex = 0; itemIndex < 4; itemIndex++)
        PauseMenu.equippedItems[itemIndex] = EquippedItems[itemIndex];

    if (PauseMenu.current != 0) {
        for (index = 0; index < PAUSE_PAGE_MOBY_COUNT; index++) {
            MobyInstance *moby = Menu_CreateMoby(OCLASS_MENU_PAGE_BACKDROP);

            PauseMenuPageMobys[index] = moby;

            if (moby != 0) {
                int32_t animation;

                moby->modeBits &= ~NO_UPDATE;
                PauseMenuPageMobys[index]->pUpdate = UpdateMoby_1138;
                PauseMenuPageMobys[index]->pos.x = GameCamera.position.x;
                PauseMenuPageMobys[index]->pos.y = GameCamera.position.y;
                PauseMenuPageMobys[index]->pos.z = GameCamera.position.z;
                PauseMenuPageMobys[index]->rotation.x = 0.0f;
                PauseMenuPageMobys[index]->rotation.y = 0.0f;
                PauseMenuPageMobys[index]->rotation.z = 0.0f;
                animation = PauseMenu.current->backdropAnimations[index];
                MB_SetAnimationNoBlend(PauseMenuPageMobys[index], animation, PauseMenuPageMobys[index]->pClass->animations[animation]->frameCount - 1);
            }
        }
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", FrontEnd_InitMenu);

// Runs the open pause menu: page transitions, the screens of the current page, and closing it.
void UpdatePause(void)
{
    MenuPage *page;
    MenuPage *nextPage;
    MenuScreen *screen;
    MenuScreen **screens;
    int32_t oldDecodeMode;
    int32_t reverse;
    int32_t animation;
    int32_t index;
    int32_t mobyIndex;
    int32_t screenIndex;
    int32_t state;

    PauseMenu.frameCount++;

    switch (PauseMenu.state) {
    case 2:
    case 0x1A:
    case 0x1E:
    case 0x1F:
        FrameOverrun = 1;
        break;
    }

    if (PauseMenu.state == PAUSE_STATE_CLOSING) {
        if (PauseMenu.transitionTimer != 0) {
            PauseMenu.transitionTimer--;
            if (PauseMenu.transitionTimer != 0)
                return;
        }

        if (CdReadActive[0] != 0)
            return;

        EngScratchPadSize = 0x1E000;
        VU1_setBufSizeByLevel();
        CopyVec4Inline(&GameCamera.position, &PauseMenu.savedCameraPosition);
        CopyVec4Inline(&GameCamera.rot, &PauseMenu.savedCameraAngles);
        VC.xratio = PauseMenu.savedTanHalfFov;
        Hud_SwapMobyBank(0);

        if (PauseMenu.modelClass != 0) {
            MobyRefCurrent = -1;
            LoadMobyModel(PauseMenu.modelClass, PauseMenu.lastModelRefBuffer);
        }

        UpdateFog();
        CutscenePlaying = 1;
        PauseMenu.helpTextBuffer = 0;
        PauseMenu.streamBufferBase = 0;
        PauseMenu.previewWorkspace = 0;
        PauseMenu.graphicsWorkspace = 0;

        if (PauseMenu.closeAction == PAUSE_CLOSE_TRAVEL) {
            printf_stub(LevelTransitionMessage, Map.level);
            StartLeaveLevelCutscene(Map.level);
        }

        else if (PauseMenu.closeAction == PAUSE_CLOSE_INFOBOT_MOVIE) {
            oldDecodeMode = decodeMode;
            decodeMode = 2;
            PauseMenu.savedDecodeMode = oldDecodeMode;
            FadeToBlack(FastScaleRoundInt(16));
            gameMode = 0;
            PlayInfobotMovie(PauseMenu.travelLevel);
        }

        else if (PauseMenu.closeAction == PAUSE_CLOSE_SPECIAL_MOVIE) {
            oldDecodeMode = decodeMode;
            decodeMode = 1;
            PauseMenu.savedDecodeMode = oldDecodeMode;
            FadeToBlack(FastScaleRoundInt(16));
            gameMode = 0;
            PlaySpecialMovie(PauseMenu.travelLevel);
        }

        else if (PauseMenu.closeAction == PAUSE_CLOSE_HELP_MOVIE) {
            oldDecodeMode = decodeMode;
            decodeMode = 1;
            PauseMenu.savedDecodeMode = oldDecodeMode;
            FadeToBlack(FastScaleRoundInt(16));
            gameMode = 0;
            PlayHelpMovie(PauseMenu.travelLevel);
        }

        else if (PauseMenu.closeAction == PAUSE_CLOSE_SCENE) {
            oldDecodeMode = decodeMode;
            decodeMode = 1;
            PauseMenu.savedDecodeMode = oldDecodeMode;
            FadeToBlack(FastScaleRoundInt(16));
            gameMode = 0;
            mode_movieUnInit(PauseMenu.travelLevel);
        }

        else if (PauseMenu.closeAction == PAUSE_CLOSE_CREDITS) {
            PauseMenu.savedDecodeMode = decodeMode;
            FadeToBlack(FastScaleRoundInt(16));
            gameMode = 0;
            mode_creditsInit();
        }

        else
            gameMode = 0;

        snd_ContinueAllSoundsInGroup(0x1D);

        if (PauseMenu.closeAction != PAUSE_CLOSE_TRAVEL)
            music_Unpause();

        snd_FlushSoundCommands();
        sound_Update();
        return;
    }

    state = PauseMenu.state;

    if (state == 0 || state == PAUSE_STATE_OPEN_MAP || state == PAUSE_STATE_OPEN_TRAVEL_MAP || state == 0x11 || state == PAUSE_STATE_OPEN_LOCKED || state == PAUSE_STATE_OPEN_ALTERNATE || state == PAUSE_STATE_OPEN_KEEP_STATE)
        FrontEnd_UpdateMenu();

    if ((mcstate_flags & 1) && FramesSinceStateChange >= 8) {
        mode_freezeInit(3, (int32_t)PauseMenu.current);
        return;
    }

    Menu_UnlockLevelWidget();

    if (PauseMenu.state == PAUSE_STATE_TURNING_PAGE) {
        PauseMenu.transitionTimer = PauseMenu.transitionTimer < 1 ? 0 : PauseMenu.transitionTimer - 1;

        if (PauseMenu.transitionTimer == 0) {
            nextPage = PauseMenu.next;
            PauseMenu.next = 0;
            PauseMenu.current = nextPage;
            PauseMenu.state = nextPage->state;

            for (index = 0; index < PAUSE_PAGE_MOBY_COUNT; index++) {
                screen = PauseMenu.current->screens[index];
                if (screen != 0 && screen->enter != 0)
                    screen->enter(screen, 0);
            }
        }
    }

    else if (PauseMenu.next != 0) {
        if (PauseMenu.current == PauseMenu.next)
            sound_PlayMobySound(3, 0x11, PauseMenuPageMobys[0]);
        else
            sound_PlayMobySound(4, 0x11, PauseMenuPageMobys[0]);

        for (index = 0; index < PAUSE_PAGE_MOBY_COUNT; index++) {
            screen = PauseMenu.current->screens[index];
            if (screen != 0 && screen->leave != 0)
                screen->leave(screen, 0);
        }

        page = PauseMenu.current;
        reverse = PauseMenu.next == page->back;

        if (page == PauseMenu.next && page != &MenuPageLocked && page != &MenuPageState39 && page != &MenuPageState40 && page != &MenuPageState16 && page != &MenuPageState44 && page != &MenuPageState9 && PauseMenu.state != PAUSE_STATE_OPEN_KEEP_STATE)
            reverse ^= 1;

        for (mobyIndex = 0; mobyIndex < PAUSE_PAGE_MOBY_COUNT; mobyIndex++) {
            if (PauseMenu.next->screens[mobyIndex] != 0)
                PauseMenu.next->screens[mobyIndex]->moby = PauseMenuPageMobys[mobyIndex];

            if (reverse) {
                animation = PauseMenu.current->backdropAnimations[mobyIndex];
                MB_SetAnimationNoBlend(PauseMenuPageMobys[mobyIndex], animation, PauseMenuPageMobys[mobyIndex]->pClass->animations[animation]->frameCount - 1);
                PauseMenuPageMobys[mobyIndex]->animIScale = -1.0f;
            }

            else {
                MB_SetAnimationNoBlend(PauseMenuPageMobys[mobyIndex], PauseMenu.next->backdropAnimations[mobyIndex], 0);
                PauseMenuPageMobys[mobyIndex]->animIScale = 1.0f;
            }
        }

        PauseMenu.state = PAUSE_STATE_TURNING_PAGE;
        PauseMenu.transitionTimer = 12;
        PauseMenu.previousPage = PauseMenu.current;
        PauseMenu.current = 0;
    }

    if (PauseMenu.current != 0) {
        screens = PauseMenu.current->screens;

        for (screenIndex = 0; screenIndex < PAUSE_PAGE_MOBY_COUNT; screenIndex++) {
            if (screens != 0 && screens[screenIndex] != 0 && screens[screenIndex]->update != 0 && screens[screenIndex]->update(screens[screenIndex]) != 0)
                PauseMenu.closeAction = (uint32_t)(PauseMenu.state - PAUSE_STATE_TRAVEL_MAP) < 2 ? PAUSE_CLOSE_TRAVEL : PAUSE_CLOSE_RESUME;
        }

        if (PauseMenu.current != 0 && PauseMenu.current->pendingFocus != 0) {
            screen = PauseMenu.current->focus;
            if (screen->leave != 0)
                screen->leave(screen, 1);

            PauseMenu.current->focus = PauseMenu.current->pendingFocus;
            PauseMenu.current->pendingFocus = 0;
            screen = PauseMenu.current->focus;
            if (screen->enter != 0)
                screen->enter(screen, 1);
        }
    }

    UpdateMobyChain();
    sound_Update();

    if (PauseMenu.closeAction != 0)
        FrontEnd_InitMenu();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", FrontEnd_DrawMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028D768);

int32_t HudTableHandleExit(MenuScreen *screen)
{
    if (PauseMenu.current->focus != screen)
        return 0;

    if ((padState.hudBitsOn & (PAD_START | PAD_SELECT | PAD_R3)) && !PauseMenu.closeLocked)
        return 1;

    if (padState.hudBitsOn & PAD_TRIANGLE) {
        MenuPage *previousPage = PauseMenu.current->back;
        if (previousPage)
            PauseMenu.next = previousPage;

        else if (!PauseMenu.closeLocked)
            return -1;
    }

    return 0;
}

int32_t IconList_Update(MenuScreen *screen)
{
    int32_t buttons;
    int32_t previousCursor;
    int32_t listHeight;
    int32_t visibleRows;
    int32_t lastRowOffset;

    if ((padState.hudBitsOn & (PAD_START | PAD_SELECT | PAD_R3)) && !PauseMenu.closeLocked)
        return 1;

    if (padState.hudBitsOn & PAD_TRIANGLE) {
        MenuPage *previousPage = PauseMenu.current->back;
        if (previousPage)
            PauseMenu.next = previousPage;

        else if (!PauseMenu.closeLocked)
            return -1;
    }

    buttons = padState.hudBitsOn;
    previousCursor = screen->data.icons.cursor;

    if ((buttons & PAD_UP) && previousCursor != 0)
        screen->data.icons.cursor--;

    if (buttons & PAD_DOWN) {
        if (screen->data.icons.cursor + 1 < screen->data.icons.count)
            screen->data.icons.cursor++;
    }

    if (screen->data.icons.cursor != previousCursor)
        sound_PlayMobySound(1, 0x11, screen->moby);

    listHeight = screen->height * 16;

    if (listHeight / 0x260 >= screen->data.icons.count) {
        screen->data.icons.firstY = 0x60;
    } else {
        visibleRows = (listHeight - 0x28) / 0x260;

        if (screen->data.icons.firstShown >= screen->data.icons.cursor) {
            screen->data.icons.firstShown = screen->data.icons.cursor - 1;
            if (screen->data.icons.firstShown < 0)
                screen->data.icons.firstShown = 0;
        }

        lastRowOffset = visibleRows - 2;
        if (screen->data.icons.firstShown < screen->data.icons.cursor - lastRowOffset)
            screen->data.icons.firstShown = screen->data.icons.cursor - lastRowOffset;

        screen->data.icons.firstY = 0x190 - screen->data.icons.firstShown * 0x260;
    }

    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", IconList_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DBB8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", BuildCheatsList);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD10);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD18);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD20);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawHudTables);

int32_t UpdatePauseMenu(MenuScreen *menu)
{
    int32_t focused;
    int32_t index;
    int32_t count;
    int32_t previousSelection;
    int32_t flags;
    int32_t buttons;
    int16_t fadeTimer;
    int16_t targetIndex;

    focused = PauseMenu.current->focus == menu;

    for (index = 0; menu->data.list.items[index].text != 0; index++) {
        if (focused && menu->data.list.selected == index)
            menu->data.list.items[index].fadeTimer = menu->data.list.items[index].fadeTimer + 1;

        else {
            fadeTimer = menu->data.list.items[index].fadeTimer;

            if (FastScaleRoundInt(MenuFadeFrames) < fadeTimer)
                menu->data.list.items[index].fadeTimer = FastScaleRoundInt(MenuFadeFrames);

            menu->data.list.items[index].fadeTimer = menu->data.list.items[index].fadeTimer > 0 ? menu->data.list.items[index].fadeTimer - 1 : 0;
        }
    }

    if (!focused)
        return 0;

    if (padState.hudBitsOn & (PAD_SELECT | PAD_R3 | PAD_START)) {
        if (menu->data.list.flags & MENU_LIST_SET_LEVEL)
            SelectedLevel[0] = Level;

        return -1;
    }

    if (padState.hudBitsOn & PAD_TRIANGLE) {
        if (menu->data.list.flags & MENU_LIST_SET_LEVEL)
            SelectedLevel[0] = Level;

        if (PauseMenu.current->back != 0)
            PauseMenu.next = PauseMenu.current->back;

        else if (PauseMenu.closeLocked == 0)
            return -1;
    }

    if (padState.hudBitsOn & PAD_CROSS) {
        // Indexed through menu each time: locals for the items or the selection change which register keeps the selection copy.
        switch (menu->data.list.items[menu->data.list.selected].action) {
        case MENU_ITEM_NONE:
        case MENU_ITEM_LABEL:
            break;

        case MENU_ITEM_OPEN_PAGE:
            PauseMenu.next = (MenuPage *)menu->data.list.items[menu->data.list.selected].param.value;
            break;

        case MENU_ITEM_SAVE:
            sound_PlayMobySound(0, 0x11, menu->moby);

            if (mc_state == CS_GOOD_SAVE || mc_state == CS_NEWCARD)
                PauseMenu.next = (MenuPage *)menu->data.list.items[menu->data.list.selected].param.value;

            else {
                mcstate_flags |= MCSTATE_FLAG_SAVE;
                mode_freezeInit(3, menu->data.list.items[menu->data.list.selected].param.value);
            }

            break;

        case MENU_ITEM_LOAD:
            sound_PlayMobySound(0, 0x11, menu->moby);

            if (mc_state == CS_GOOD_SAVE || mc_state == CS_NEWCARD)
                PauseMenu.next = (MenuPage *)menu->data.list.items[menu->data.list.selected].param.value;

            else {
                mcstate_flags |= MCSTATE_FLAG_LOAD;
                mode_freezeInit(3, menu->data.list.items[menu->data.list.selected].param.value);
            }

            break;

        case MENU_ITEM_TRAVEL:
            targetIndex = menu->data.list.items[menu->data.list.selected].param.half.hi;

            if (targetIndex != 0)
                PauseMenu.targetMoby = LevelObjectMobys[targetIndex];

            PauseMenu.closeAction = 5;
            PauseMenu.pendingPage = PauseMenu.current;
            PauseMenu.pendingState = 0;
            PauseMenu.travelLevel = menu->data.list.items[menu->data.list.selected].param.half.lo;
            sound_PlayMobySound(0, 0x11, menu->moby);
            return 0;

        case MENU_ITEM_CLOSE_3:
            PauseMenu.pendingState = PAUSE_STATE_OPEN;
            PauseMenu.pendingPage = PauseMenu.current;
            PauseMenu.closeAction = 3;
            PauseMenu.travelLevel = menu->data.list.items[menu->data.list.selected].param.value;
            sound_PlayMobySound(0, 0x11, menu->moby);
            return 0;

        case MENU_ITEM_CLOSE_4:
            PauseMenu.pendingState = PAUSE_STATE_OPEN;
            PauseMenu.pendingPage = PauseMenu.current;
            PauseMenu.closeAction = 4;
            PauseMenu.travelLevel = menu->data.list.items[menu->data.list.selected].param.value;
            sound_PlayMobySound(0, 0x11, menu->moby);
            return 0;

        case MENU_ITEM_CLOSE_6:
            PauseMenu.pendingState = PAUSE_STATE_OPEN;
            PauseMenu.pendingPage = PauseMenu.current;
            PauseMenu.closeAction = 6;
            PauseMenu.travelLevel = menu->data.list.items[menu->data.list.selected].param.value;
            sound_PlayMobySound(0, 0x11, menu->moby);
            return 0;

        case MENU_ITEM_CLOSE_7:
            PauseMenu.pendingPage = PauseMenu.current;
            PauseMenu.pendingState = PAUSE_STATE_OPEN;
            PauseMenu.closeAction = 7;
            sound_PlayMobySound(0, 0x11, menu->moby);
            return 0;

        case MENU_ITEM_LANGUAGE:
            gameLanguage = menu->data.list.items[menu->data.list.selected].param.value;
            return 0;

        case MENU_ITEM_BACK_SOUND:
            sound_PlayMobySound(2, 0x11, menu->moby);
            break;
        }
    }

    // Count first, then read the selection and flags; the other order shifts every register of the tail.
    for (count = 0; menu->data.list.items[count].text != 0; count++) {
    }

    previousSelection = menu->data.list.selected;
    flags = menu->data.list.flags;

    if (flags & MENU_LIST_DIGITAL_PAD)
        buttons = padState.digitalBitsOn;

    else
        buttons = padState.hudBitsOn;

    if ((buttons & PAD_UP) || ((flags & MENU_LIST_SHOULDER_SCROLL) && (buttons & PAD_L1))) {
        if (menu->data.list.selected != 0)
            menu->data.list.selected--;

        else if (flags & MENU_LIST_WRAP)
            menu->data.list.selected = count - 1;

        else
            PauseMenu.current->pendingFocus = menu->data.list.up;
    }

    if ((buttons & PAD_DOWN) || ((menu->data.list.flags & MENU_LIST_SHOULDER_SCROLL) && (buttons & PAD_R1))) {
        if (menu->data.list.items[menu->data.list.selected + 1].text != 0 && menu->data.list.items[menu->data.list.selected + 1].action != 0)
            menu->data.list.selected++;

        else if (menu->data.list.flags & MENU_LIST_WRAP)
            menu->data.list.selected = 0;

        else
            PauseMenu.current->pendingFocus = menu->data.list.down;
    }

    if (menu->data.list.selected != previousSelection || PauseMenu.current->pendingFocus != 0) {
        sound_PlayMobySound(1, 0x11, menu->moby);

        if (menu->data.list.flags & MENU_LIST_SET_LEVEL)
            SelectedLevel[0] = GalacticMapIds[menu->data.list.selected];
    }

    return 0;
}


int32_t DrawPauseStrings(MenuScreen *menu)
{
    int32_t focused;
    uint8_t *glyphs;
    int32_t fontTextureIndex;
    int32_t rowHeight;
    int32_t halfWidth;
    int32_t maximumTextWidth;
    int32_t selectionIndex;
    int32_t fontHeight;
    int32_t entryCount;
    MenuTextItem *entryCountCursor;
    MenuTextItem *scanEntry;
    int32_t entryIndex;
    int32_t selectedEntry;
    int32_t enabled;
    int32_t color;
    char *textId;
    char *secondaryText;
    int32_t x;
    int32_t y;
    int32_t textWidth;
    int32_t flags;
    int32_t menuWidth;
    MenuTextItem *selectedItem;
    int32_t shadowY;
    int32_t shadowX;
    fontHeight = 12;
    fontTextureIndex = 1;
    glyphs = FontNormalMetrics;
    focused = PauseMenu.current->focus == menu;
    if (menu->data.list.flags & 4) {
        fontHeight = 14;
        fontTextureIndex = 3;
        glyphs = FontLargeMetrics;
    }
    if (menu->data.list.flags & 8) {
        fontHeight = 10;
        fontTextureIndex = 2;
        glyphs = FontSmallMetrics;
    }
    VU1_addGSregister(0x42, 0x44);
    VU1_addGSregister(0x47, 0x2004B);
    FlipAndExploreTimersVU1(0);
    entryCount = 0;
    entryCountCursor = menu->data.list.items;
    while (entryCountCursor->text != 0) {
        entryCountCursor++;
        entryCount++;
    }

    if (menu->data.list.flags & 0x10) {
        rowHeight = fontHeight + 3;
    } else {
        rowHeight = menu->height / (entryCount + 1);
    }
    halfWidth = menu->width >> 1;
    maximumTextWidth = 0;
    y = (rowHeight - (fontHeight / 2)) - 1;
    if (menu->data.list.flags & 0x4000) {
        scanEntry = menu->data.list.items;
        if (scanEntry[0].text != 0) {
            entryIndex = 0;
            selectionIndex = 0;
            do {
                textWidth = FontLenWithTable( msg_string(scanEntry[entryIndex].text), -1, glyphs);
                entryIndex++;
                selectionIndex++;
                maximumTextWidth = (maximumTextWidth < textWidth) ? (textWidth) : (maximumTextWidth);
                scanEntry = menu->data.list.items;
            } while (menu->data.list.items[selectionIndex].text != 0);
        }
    }
    flags = menu->data.list.flags;
    menuWidth = menu->width;
    if (flags & 0x20000) {
        if (menuWidth < (maximumTextWidth + 6)) {
            if (!(flags & 8)) {
                menu->data.list.flags = flags | 8;
                return 1;
            }
        }
    }
    entryIndex = (selectionIndex = 0);
    maximumTextWidth = (menuWidth < maximumTextWidth) ? (menuWidth) : (maximumTextWidth);
    if (menu->data.list.items[0].text != 0) {
        do {
            selectedEntry = 0;
            if (focused) {
                selectedEntry = menu->data.list.selected == selectionIndex;
            }
            selectedItem = (MenuTextItem *)((uint32_t)(entryIndex * sizeof(MenuTextItem)) + (uint32_t)menu->data.list.items);
            enabled = selectedItem->action != 0;
            if (menu->data.list.flags & 2) {
                color = 0x80FFA888;
            } else if (selectedEntry) {
                if (enabled) {
                    goto fadeTimer;
                }
                color = 0x80006060;
            } else if (enabled) {
            fadeTimer:
                color = GetMenuFadeColor(selectedItem->fadeTimer, -1, -1);

            } else {
                color = 0x80303030;
            }
            textId = msg_string(menu->data.list.items[entryIndex].text);
            if (menu->data.list.items[entryIndex].action == 2) {
                textId = msg_string(HELP_STR_0x4F54);
            }
            x = halfWidth - (FontLenWithTable(textId, -1, glyphs) >> 1);
            if (menu->data.list.flags & 0x40) {
                x = 4;
            } else if (menu->data.list.flags & 0x4000) {
                x = halfWidth - (maximumTextWidth >> 1);
            }
            DisableFontColors();
            FontPrint(x + FontShadowX, y + FontShadowY, 0x80000000L, textId, -1, FontSet(fontTextureIndex), glyphs);
            EnableFontColors();
            if (menu->data.list.flags & 0x80) {
                DisableFontColors();
            }
            FontPrint(x, y, color, textId, -1, FontSet(fontTextureIndex), glyphs);
            y += rowHeight;
            if (menu->data.list.items[entryIndex].subtext != 0) {
                DisableFontColors();
                shadowX = x + FontShadowX;
                shadowY = y + FontShadowY;
                secondaryText = msg_string(menu->data.list.items[entryIndex].subtext);
                FontPrint(shadowX, shadowY, 0x80000000L, secondaryText, -1, FontSet(fontTextureIndex), glyphs);
                if (!(menu->data.list.flags & 0x80)) {
                    EnableFontColors();
                }
                FontPrint(x, y, color, msg_string(menu->data.list.items[entryIndex].subtext), -1, FontSet(fontTextureIndex), glyphs);
                y += rowHeight;
            }
            if (menu->data.list.flags & 0x80) {
                EnableFontColors();
            }
            entryIndex++;
            selectionIndex++;
        } while (menu->data.list.items[entryIndex].text != 0);
    }
    FinalizeVU1FramePacketChain();
    return 2;
}

int32_t GetMenuFadeColor(int32_t timer, int32_t first, int32_t second)
{
    if (timer < 0)
        timer = 0;
    if (first == -1)
        first = 0x80FFA888;
    if (second == -1)
        second = 0x8020FFFF;
    float amount;
    if (timer <= FastScaleRoundInt(MenuFadeFrames))
        amount = 1.0f - (float)(FastScaleRoundInt(MenuFadeFrames) - timer) / (float)FastScaleRoundInt(MenuFadeFrames);
    else
        amount = 1.0f;
    return FastTweenColor(first, second, amount);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028F1B0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuButton_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028F7A0);

int32_t MapPage_OnExit(void)
{
    if (musicGlobals.read_state == 0) {
        if (Map.loadingSlot != -1) {
            PauseMenu.pendingBuffer = 0;
            Map.cacheIds[Map.loadingSlot] ^= MAP_CACHE_KEEP_IN_SLOT;
            Map.loadingSlot = -1;
        }
    }

    if (musicGlobals.read_state != 0) {
        if (PauseMenu.pendingBuffer != 0) {
            music_StopLoad();
            PauseMenu.pendingBuffer = 0;
            Map.cacheIds[Map.loadingSlot] = -1;
            Map.loadingSlot = -1;
        }
    }

    return 0;
}

// Disc archives of the level maps, and of their shifted versions shown with the Map-o-matic.
extern WadEntry MapArchives[];
extern WadEntry MapArchivesShifted[];
extern MenuPage MenuPageMapDetails;

int32_t MapPage_Update(MenuScreen *screen)
{
    int32_t previousLevel;
    int32_t levelIndex;
    int32_t nextLevel;
    int32_t mapId;
    int32_t slot;
    int32_t evictedSlot;
    MapImageHeader *header;
    uint8_t *palette;
    uint8_t *pixels;
    uint8_t *maskBuffer;
    uint8_t *headerBase;
    uint8_t *maskData;
    uint8_t *textureBlock;
    uint8_t *textureBase;
    uint8_t *secondPixels;
    uint8_t *thirdPixels;
    int32_t freeSlot;
    int32_t nextMap;
    int32_t currentId;
    WadEntry *archive;

    Map_UpdateZoomPan();

    if (!(screen->data.map.flags & MENU_MAP_NO_INPUT)) {
        previousLevel = Map.level;

        if (padState.hudBitsOn & (PAD_SELECT | PAD_R3 | PAD_START)) {
            if (PauseMenu.closeLocked == 0)
                return 1;
        }

        if (padState.hudBitsOn & PAD_TRIANGLE) {
            if (PauseMenu.current->back != 0)
                PauseMenu.next = PauseMenu.current->back;

            else if (PauseMenu.closeLocked == 0)
                return -1;
        }

        if (padState.hudBitsOn & PAD_CROSS)
            PauseMenu.next = &MenuPageMapDetails;

        if ((padState.hudBitsOn & PAD_CIRCLE) && Map.level != 0) {
            PauseMenu.pendingPage = &MenuPageMap;
            PauseMenu.pendingState = PAUSE_STATE_MAP;
            PauseMenu.closeAction = 3;
            PauseMenu.travelLevel = Map.level;
            sound_PlayMobySound(0, 0x11, screen->moby);
            return 0;
        }

        levelIndex = Map_GetGalacticMapIndex(Map.level);

        if (levelIndex >= 0) {
            if (padState.hudBitsOn & PAD_R1) {
                if (levelIndex < 19) {
                    nextLevel = GalacticMapIds[levelIndex + 1];

                    if (nextLevel != 0)
                        Map.level = nextLevel;
                }
            }

            if ((padState.hudBitsOn & PAD_L1) && levelIndex != 0) {
                if (GalacticMapIds[levelIndex - 1] != 0)
                    Map.level = GalacticMapIds[levelIndex - 1];
            }
        }

        if (Map.level != previousLevel) {
            sound_PlayMobySound(1, 0x11, screen->moby);
            RefreshLevelMissionStatus();
        }
    }

    mapId = Map.level;

    if (UnlockableItems[GADGET_MAPOMATIC] != 0)
        mapId += 0x100;

    slot = Map_FindCacheSlotById(mapId);

    if (Map.level != Map.shownLevel && slot != -1) {
        evictedSlot = Map_ChooseCacheSlotToEvict();

        if (Map.cacheBuffers[0] != 0 && evictedSlot > 0) {
            Map_MoveCacheSlot(evictedSlot, 0);

            if (slot == 0)
                slot = evictedSlot;
        }

        WadDecompress(Map.cacheBuffers[slot], Map.header);
        header = Map.header;
        pixels = (uint8_t *)header + header->pixelsOffset;
        palette = (uint8_t *)header + header->paletteOffset;
        maskBuffer = (uint8_t *)Menu_AllocStreamBuffer(0);

        if (maskBuffer != 0) {
            headerBase = (uint8_t *)Map.header;
            maskData = headerBase + header->maskOffset + 8;

            if (Map.level == Level)
                Map_MergeByMask(palette, pixels, palette, Map.mask);

            else {
                if (LevelVisited[Map.level] != 0)
                    Map_DecompressMapImage(maskBuffer, (uint8_t *)MapRevealMasks + (Map.level << 11), (uint8_t *)(headerBase + header->coverageOffset));

                else
                    Map_DecodeLayer(maskBuffer, maskData, maskData, headerBase);

                Map_MergeByMask(palette, pixels, palette, maskBuffer);
            }
        }

        if (!(screen->data.map.flags & MENU_MAP_NO_TEXTURE_UPLOAD)) {
            textureBase = (uint8_t *)Map.header;
            textureBlock = textureBase + header->textureOffsets[0];
            secondPixels = textureBase + header->textureOffsets[1] + 0x420;
            thirdPixels = textureBase + header->textureOffsets[2] + 0x420;
            Map.textures[0] = QueuePifLoad(7, 7, (char *)(textureBlock + 0x20), (char *)(textureBlock + 0x420), Map.clutVram, Map.textureVram[0]);
            Map.textures[1] = QueuePifLoad(7, 7, (char *)(textureBlock + 0x20), (char *)secondPixels, Map.clutVram, Map.textureVram[1]);
            Map.textures[2] = QueuePifLoad(7, 7, (char *)(textureBlock + 0x20), (char *)thirdPixels, Map.clutVram, Map.textureVram[2]);

            if (maskBuffer != 0)
                QueuePifLoad(9, 9, (char *)palette, (char *)palette, 0x3FF000, Map.imageVram);

            BuildGifTextureDma();
        }

        if (maskBuffer != 0)
            Menu_FreeStreamBuffer(maskBuffer);

        Map.cacheBuffers[0] = pixels;
        Map.shownLevel = Map.level;
        UpdateMissionDisplay(Map.level, 0);
    }

    if (musicGlobals.read_state == 0) {
        if (Map.loadingSlot != -1) {
            PauseMenu.pendingBuffer = 0;
            Map.cacheIds[Map.loadingSlot] ^= 0x1000;
            Map.loadingSlot = -1;
        }
    }

    freeSlot = -1;

    if (musicGlobals.read_state == 0) {
        freeSlot = Map_GetFreeCacheSlotCompact();

        if (freeSlot != -1) {
            nextMap = Map_GetNextMapToPrefetch();

            if (nextMap != -1) {
                currentId = (Level + Map.currentMapShifted == 0) ? 0 : 0x100;

                if (currentId == nextMap) {
                    Stash_Copy(Map.cacheBuffers[freeSlot], Map.currentMapData, 0, Map.currentMapSize, 0);
                    Map.cacheSizes[freeSlot] = Map.currentMapSize;
                }

                else {
                    if (nextMap & 0x100)
                        archive = &MapArchivesShifted[nextMap ^ 0x100];

                    else
                        archive = &MapArchives[nextMap];

                    music_LoadFile(Map.cacheBuffers[freeSlot], archive->offset, archive->length);
                    PauseMenu.pendingBuffer = 1;
                    Map.cacheSizes[freeSlot] = (archive->length << 11) >> 4;
                }

                Map.cacheIds[freeSlot] = nextMap | 0x1000;
                Map.loadingSlot = freeSlot;
            }
        }
    }

    slot = Map_FindCacheSlotById(mapId);

    if (Map.level != Map.shownLevel) {
        if (musicGlobals.read_state == 0 && slot == -1 && freeSlot == slot)
            Map_ChooseCacheSlotToEvict();
    }

    return 0;
}

int32_t Missions_OnEnter(MissionsWidget *widget)
{
    int32_t *slot;

    RefreshLevelMissionStatus();
    widget->count = CheckMission((int32_t *)0x70000000, 0, (int32_t *)0x70000100, 1);
    slot = widget->slots;
    slot += SelectedLevel[0];
    if (*slot != -1) {
        MissionDescriptionScreen.data.label.textId = ((int32_t *)0x70000000)[*slot];
        MissionPictureScreen.data.stream.fixedEntry = ((int32_t *)0x70000100)[*slot];
    }

    return 0;
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Missions_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SlotConfig_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002903D0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00290468);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002904A0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002904D0);

void Menu_InitStreamBuffers(int32_t reset);

int32_t MenuText_OnEnterResetBuffers(void)
{
    Menu_InitStreamBuffers(1);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00290508);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SoundOptions_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawSoundOptionsFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00290B70);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00290BF8);

int32_t MusicWidget_OnEnter(MusicWidget *widget)
{
    Menu_InitStreamBuffers(1);
    widget->previousHelpMessages = 0;
    widget->previousHelpSize = 0;

    for (int32_t bufferIndex = 0; bufferIndex < MENU_STREAM_BUFFER_COUNT; bufferIndex++) {
        if (MenuStreamBuffers[bufferIndex].data && (uint32_t)MenuStreamBuffers[bufferIndex].data < (uint32_t)PauseMenu.streamBufferBase)
            MenuStreamBuffers[bufferIndex].flags |= MENU_STREAM_BUSY;
    }

    widget->state = 0;

    if (musicGlobals.read_state == 0) {
        if (music_LoadFile(PauseMenu.helpTextBuffer, bootAssets.allText.offset, bootAssets.allText.length))
            widget->state = 1;
        else
            widget->state = 3;
    }

    widget->flags |= MUSIC_WIDGET_HIDDEN;
    return 0;
}

int32_t MusicWidget_OnExit(MusicWidget *widget)
{
    if (CdReadActive[0] && widget->state == 1)
        music_StopLoad();
    Menu_InitStreamBuffers(1);
    if (widget->previousHelpMessages) {
        HelpMsgs = widget->previousHelpMessages;
        Help.num_message = widget->previousHelpSize;
    }
    return 0;
}

int32_t MusicWidget_Update(MusicWidget *widget)
{
    switch (widget->state) {
    case 0:
        if (musicGlobals.read_state == 0) {
            if (music_LoadFile(PauseMenu.helpTextBuffer, bootAssets.allText.offset, bootAssets.allText.length))
                widget->state = 1;
            else
                widget->state = 3;
        }
        break;

    case 1:
        if (musicGlobals.read_state == 0) {
            int32_t *archive = (int32_t *)PauseMenu.helpTextBuffer;
            int32_t *language = (int32_t *)((char *)archive + archive[gameLanguage]);
            int32_t messageCount = *language++;
            int32_t byteCount = *language++;

            FastMemCopy32(archive, language, ((byteCount + 3) & ~3) - 8);
            widget->previousHelpMessages = HelpMsgs;
            widget->previousHelpSize = Help.num_message;
            Help.num_message = messageCount;
            HelpMsgs = (HelpMsg *)PauseMenu.helpTextBuffer;
            for (int32_t index = 0; index < Help.num_message; index++) {
                int32_t delta = (int32_t)HelpMsgs - 8;

                HelpMsgs[index].text += delta;
            }

            widget->flags &= ~MUSIC_WIDGET_HIDDEN;
            widget->state = 2;
        }
        break;

    case 2:
    case 3:
        break;
    }

    return 0;
}

int32_t DrawSkillPointsFrame(MenuScreen *menu)
{
    enum {
        MENU_LIST_FONT_TEXTURE_NORMAL = 1, MENU_LIST_FONT_TEXTURE_SMALL = 2, MENU_LIST_FONT_TEXTURE_LARGE = 3 };
    int32_t fontSize;
    int32_t fontKind;
    int32_t focused;
    uint8_t *font;
    int32_t itemCount;
    MenuTextItem *itemCountCursor;
    int32_t rowHeight;
    uint64_t glyphTexture;
    int32_t rowIndex;
    int32_t selected;
    int32_t enabled;
    int32_t color;
    char *text;
    int32_t rowBottom;
    int32_t y;

    fontSize = 12;
    fontKind = MENU_LIST_FONT_TEXTURE_NORMAL;
    font = FontNormalMetrics;
    focused = PauseMenu.current->focus == menu;
    if (menu->data.list.flags & 4) {
        fontSize = 14;
        fontKind = MENU_LIST_FONT_TEXTURE_LARGE;
        font = FontLargeMetrics;
    }
    if (menu->data.list.flags & 8) {
        fontSize = 10;
        fontKind = MENU_LIST_FONT_TEXTURE_SMALL;
        font = FontSmallMetrics;
    }
    VU1_addGSregister(0x42, 0x44);
    VU1_addGSregister(0x47, 0x2004B);
    FlipAndExploreTimersVU1(0);

    itemCount = 0;
    itemCountCursor = menu->data.list.items;
    while (itemCountCursor->text != 0) {
        itemCountCursor++;
        itemCount++;
    }
    if (menu->data.list.flags & 0x10) {
        rowHeight = fontSize + 3;
    } else {
        rowHeight = menu->height / (itemCount + 1);
    }
    y = rowHeight - fontSize / 2;
    {
        FontWindow box = {4, menu->height - 4, 0, menu->width - 2, 0, y - menu->data.list.scroll, 0, 0, fontSize + 2};

        glyphTexture = FontSet(fontKind);
        for (rowIndex = 0; menu->data.list.items[rowIndex].text != 0; rowIndex++) {
            selected = 0;
            if (focused && menu->data.list.selected == rowIndex) {
                selected = 1;
            }
            enabled = menu->data.list.items[rowIndex].action != 0;
            if (menu->data.list.flags & 2) {
                color = 0x80FFA888;
            } else if (selected) {
                color = enabled ? 0x8020FFFF : 0x80006060;
            } else {
                color = enabled ? 0x80FFA888 : 0x80303030;
            }
            if (!(menu->data.list.flags & 0x10000) && selected && box.text_y < 4) {
                menu->data.list.scroll -= 4;
            }
            text = msg_string(menu->data.list.items[rowIndex].text);
            box.text_x = (menu->data.list.flags & 0xA00) ? 0x20 : 4;
            if (menu->data.list.flags & 0x400) {
                box.flags = 1;
                box.text_x = menu->width >> 1;
            }
            if (selected) {
                DisableFontColors();
            }
            FontPrintWindow(&box, color, text, -1, glyphTexture, font);
            if (selected) {
                EnableFontColors();
            }
            if (menu->data.list.flags & 0x200) {
                DrawFlatOverlay(0xF, box.text_y + 9, SkillPointFlags[rowIndex] != 0);
            }
            if (menu->data.list.flags & 0x800) {
                DrawFlatOverlay( 0xF, box.text_y + 9, gameLanguage == menu->data.list.items[rowIndex].param.value);
            }
            box.text_y += box.max_height;
            if (menu->data.list.items[rowIndex].subtext != 0) {
                text = msg_string(menu->data.list.items[rowIndex].subtext);
                box.text_x = 0x14;
                FontPrintWindow(&box, color, text, -1, glyphTexture, font);
                box.text_y += rowHeight;
            }
            box.text_y += 8;
            if (!(menu->data.list.flags & 0x10000) && selected) {
                rowBottom = box.text_y + box.max_height;
                if (box.win_bot < rowBottom) {
                    if (menu->data.list.flags & 0x8000) {
                        menu->data.list.scroll += rowBottom - box.win_bot;
                    } else {
                        menu->data.list.scroll += 4;
                    }
                }
            }
        }
    }
    FinalizeVU1FramePacketChain();
    if (menu->data.list.flags & 0x8000) {
        menu->data.list.flags ^= 0x8000;
        return 1;
    }
    return 2;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuButton_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002917D8);

// Which preview mobys MenuHero_Draw draws.
extern int32_t MenuHeroDrawEnabled[24];

int32_t MenuHero_Draw(MenuHeroState *hero)
{
    int32_t index;

    for (index = 0; index < 24; index++) {
        if (hero->mobys[index] == 0)
            continue;

        if (hero->timers[index] != 0)
            continue;

        if (MenuHeroDrawEnabled[index] == 0)
            continue;

        if (index == 7 && (int16_t)hero->mobys[7]->oClass == OCLASS_MINE_74) {
            MobyInstance *source = hero->mobys[0];

            if (source->updateId != source->animationId)
                continue;
        }

        switch (index) {
        case 1:
        case 2:
        case 3:
        case 5:
        case 6:
        case 10:
        case 11:
        case 12:
            // Read as one doubleword from the animation frames: the hero playing animation 0x99 between frames 0x4D and 0x91 hides these.
            if ((*(uint64_t *)&hero->mobys[0]->previousAnimationFrame & 0xFFFF0000UL) == 0x99990000UL && hero->mobys[0]->previousAnimationFrame >= 0x4D && hero->mobys[0]->previousAnimationFrame < 0x92)
                continue;

            break;
        }

        DrawMobyListProc(hero->mobys[index], 1);
    }

    return 4;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00291930);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00291938);

MobyInstance *Menu_DeleteMoby(MobyInstance *moby);

int32_t ItemView_OnExit(ItemViewWidget *widget)
{
    widget->moby = Menu_DeleteMoby(widget->moby);
    widget->otherMoby = Menu_DeleteMoby(widget->moby);
    return 0;
}

int32_t ItemView_Update(MenuScreen *screen)
{
    MenuScreen *grid = PauseMenu.current->focus;
    int32_t item = grid->data.grid.cells[grid->data.grid.selectedCell].itemId;
    int16_t currentClass;
    if (screen->data.preview.moby != 0)
        currentClass = screen->data.preview.moby->oClass;
    else
        currentClass = -1;

    int16_t wanted = Gadgets[item].previewOClass;
    if (wanted != -1 && currentClass == -1) {
        MobyInstance *moby = Menu_CreateMoby(wanted);
        if (moby != 0) {
            screen->data.preview.moby = moby;
            moby->modeBits = 0;
            moby->pos.x = GameCamera.posX + 6.0f;
            moby->pos.y = GameCamera.posY;
            moby->pos.z = GameCamera.posZ - 0.3f;
            moby->rotation.z = 3.1415927f;
            moby->pUpdate = ItemView_SpinMobyUpdate;
            *(MenuScreen **)moby->pVar = screen;
        }
    } else if (wanted == -1) {
        screen->data.preview.moby = Menu_DeleteMoby(screen->data.preview.moby);
    } else if (currentClass != wanted) {
        MobyInstance *moby = Menu_CreateMoby(wanted);
        if (moby != 0) {
            moby->modeBits = 0;
            MobyInstance *old = screen->data.preview.moby;
            CopyVec4Inline(&moby->pos, &old->pos);
            CopyVec4Inline(&moby->rotation, &old->rotation);
            moby->pUpdate = old->pUpdate;
            *(MenuScreen **)moby->pVar = screen;
        }

        Menu_DeleteMoby(screen->data.preview.moby);
        screen->data.preview.moby = moby;
    }

    return 0;
}

int32_t ItemView_Draw(MenuScreen *screen)
{
    MenuScreen *grid = PauseMenu.current->focus;
    if (UnlockableItems[grid->data.grid.cells[grid->data.grid.selectedCell].itemId] == 0)
        return 0;

    if (screen->data.preview.moby != 0) {
        DrawMobyListProc(screen->data.preview.moby, 1);

        if (screen->data.preview.secondMoby != 0)
            DrawMobyListProc(screen->data.preview.secondMoby, 1);

        return 8;
    }

    FontWindow window;
    FlipAndExploreTimersVU1(0);
    Menu_InitSpriteRect(&window, (MenuClipWidget *)screen);
    window.line_spacing = 16;
    window.flags = 3;
    FontPrintWindowMedium(&window, 0x80FFA888UL, msg_string(0x4F4D), -1);
    FinalizeVU1FramePacketChain();
    return 2;
}

void ItemView_SpinMobyUpdate(MobyInstance *moby)
{
    moby->rotation.z = FastAddRots(moby->rotation.z, 0.01f);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", WeaponView_Update);

int32_t WeaponView_Draw(ItemViewWidget *widget)
{
    MenuScreen *menu = PauseMenu.current->focus;
    int32_t item = menu->data.weapons.items[menu->data.weapons.selected].item;
    if (!UnlockableItems[item])
        return 0;
    if (widget->moby)
        DrawMobyListProc(widget->moby, 1);
    if (widget->otherMoby)
        DrawMobyListProc(widget->otherMoby, 1);
    return 8;
}

void WeaponView_MobyUpdate(MobyInstance *moby)
{
    WeaponViewVars *vars = (WeaponViewVars *)moby->pVar;
    WeaponViewBinding *binding = vars->binding;
    int32_t item = vars->item;
    int32_t flags = binding->flags;

    moby->rotation.z = binding->rotation;

    moby->pos.x = GameCamera.posX + ((flags & 1) ? WeaponViewOffsets[item].alternateX : WeaponViewOffsets[item].normalX);

    GAMECAMERA *camera = &GameCamera;
    float offsetY = WeaponViewOffsets[item].y;
    moby->pos.y = camera->posY + offsetY;
    moby->pos.z = camera->posZ + WeaponViewOffsets[item].z;

    float forwardOffset = WeaponViewOffsets[item].forwardOffset;
    float sideOffset = WeaponViewOffsets[item].sideOffset;
    float sinAngle = FastAngleSinF(moby->rotation.z);
    float negatedForward = -forwardOffset;
    float cosAngle = FastAngleCosF(moby->rotation.z);

    moby->pos.x += negatedForward * cosAngle + sideOffset * sinAngle;
    moby->pos.y += forwardOffset * sinAngle + sideOffset * cosAngle;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002921D0);

int32_t PlanetInfo_Draw(MenuScreen *menu)
{
    FontWindow window;
    int32_t noWidth;
    int32_t menuHeight;
    int32_t textLeft;
    int32_t halfWidth;
    int32_t yesWidth;
    int32_t menuWidth;

    menuWidth = menu->width;
    menuHeight = menu->height;
    memset(&window, 0, sizeof(window));
    halfWidth = (int32_t)(menuWidth + ((uint32_t)menuWidth >> 31));
    halfWidth >>= 1;
    window.win_bot = menuHeight;
    window.win_left = 4;
    window.win_right = menuWidth - 4;
    window.text_x = halfWidth;
    window.text_y = 6;
    window.max_width = menuWidth;
    window.line_spacing = 16;
    window.flags = FONT_WINDOW_CENTER_X;
    window.max_height = menuHeight;

    FlipAndExploreTimersVU1(0);
    VU1_addGSregister(GS_REG_TEST_1, GS_TEST_ATE | GS_TEST_ATST_GEQUAL | GS_TEST_AREF(4) | GS_TEST_ZTST_ALWAYS);
    FontPrintWindowMedium(&window, 0x80FFA888UL, msg_string(HELP_STR_ARE_YOU_SURE_YOU_0x4F6D), -1);
    FontPrintCenter(halfWidth, menuHeight - 0x40, 0x80FFA888UL, msg_string(HELP_STR_QUIT_GAME_2), -1);

    noWidth = FontLen(msg_string(HELP_STR_NO), -1);
    yesWidth = FontLen(msg_string(HELP_STR_YES_3), -1);
    textLeft = (menu->width - ((yesWidth >= noWidth) ? yesWidth : noWidth)) >> 1;
    FontPrintMediumLeft(textLeft, menuHeight - 0x28, 0x80FFA888UL, msg_string(HELP_STR_NO), -1);
    FontPrintMediumLeft(textLeft, menuHeight - 0x14, 0x80FFA888UL, msg_string(HELP_STR_YES_3), -1);
    FinalizeVU1FramePacketChain();
    return 2;
}


int32_t GoldBoltWidget_SpawnMoby(GoldBoltWidget *widget)
{
    MobyInstance *moby = Menu_CreateMoby(OCLASS_GOLD_BOLT);
    if (moby) {
        widget->moby = moby;
        moby->modeBits = 0;
        moby->pos.x = GameCamera.posX + 8.0f;
        moby->pos.y = GameCamera.posY + 0.5f;
        moby->pos.z = GameCamera.posZ - 0.1f;
        moby->rotation.y = -1.9f;
        moby->pUpdate = GoldBolt_SpinMobyUpdate;
        ((GoldBoltPreviewVars *)moby->pVar)->widget = widget;
    }

    return 0;
}

MobyInstance *Menu_DeleteMoby(MobyInstance *moby);

int32_t GoldBoltWidget_DeleteMoby(GoldBoltWidget *widget)
{
    widget->moby = Menu_DeleteMoby(widget->moby);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", GoldBoltWidget_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Update_FoundGBsShipMenu);

void GoldBolt_SpinMobyUpdate(MobyInstance *moby)
{
    moby->rotation.x = FastAddRots(moby->rotation.x, 0.02f);
}

int32_t ItemInfo_DrawCost(MenuClipWidget *widget)
{
    char ammoText[0x50];
    FontWindow window;
    int16_t cellId;
    int32_t item;
    int32_t ammo;
    int32_t capacity;
    VendorPrice *price;
    MenuScreen *grid;
    char *textEnd;

    grid = PauseMenu.current->focus;
    cellId = grid->data.grid.cells[grid->data.grid.selectedCell].itemId;
    item = cellId;
    if (UnlockableItems[item] == 0)
        return 0;

    ammo = WeaponAmmo[item];
    price = &VendorPrices[item];
    capacity = price->maxAmmo;
    VU1_addGSregister(GS_REG_ALPHA_1, MAP_ALPHA_BLEND);
    VU1_addGSregister(GS_REG_TEST_1, GS_TEST_ATE | GS_TEST_ATST_GEQUAL);
    if (price->ammoPrice == 0)
        sprintf(ammoText, msg_string(HELP_STR_NO_AMMO));

    else {
        if (ammo < 1000)
            textEnd = ammoText + sprintf(ammoText, MenuAmmoCountFormat, ammo);

        else
            textEnd = ammoText + sprintf(ammoText, MenuAmmoThousandsFormat, ammo / 1000, ammo % 1000);

        if (capacity < 1000)
            sprintf(textEnd, MenuAmmoCapacityFormat, capacity);

        else
            sprintf(textEnd, MenuAmmoCapacityThousandsFormat, capacity / 1000, capacity % 1000);
    }

    FlipAndExploreTimersVU1(0);
    Menu_InitSpriteRect(&window, widget);
    window.line_spacing = 16;
    window.flags = FONT_WINDOW_CENTER_X | FONT_WINDOW_CENTER_Y;
    FontPrintWindowMedium(&window, 0x80FFA888UL, ammoText, -1);
    FinalizeVU1FramePacketChain();
    return 2;
}


void DrawMapFrame(void);

int32_t MapPage_Draw(void)
{
    VU1_addGSregister(GS_REG_ALPHA_1, MAP_ALPHA_BLEND);
    VU1_addGSregister(GS_REG_TEST_1, GS_TEST_ATE | GS_TEST_ATST_GEQUAL);

    DrawMapFrame();
    return MAP_DRAW_RESULT;
}

int32_t MapMenu_DrawOptions(MenuScreen *menu)
{
    int32_t maxWidth;
    int32_t textWidth;
    int32_t textX;
    int32_t textY;
    int32_t step;

    VU1_addGSregister(GS_REG_ALPHA_1, MAP_ALPHA_BLEND);
    VU1_addGSregister(GS_REG_TEST_1, GS_TEST_ATE | GS_TEST_ATST_GEQUAL);
    FlipAndExploreTimersVU1(0);
    maxWidth = FontLenSmall(msg_string(HELP_STR_VIEW_MISSIONS), -1);
    textWidth = FontLenSmall(msg_string(HELP_STR_PREVIOUS_MAP), -1);
    if (textWidth >= maxWidth)
        maxWidth = textWidth;
    if (Level != LEVEL_VELDIN) {
        textWidth = FontLenSmall(msg_string(HELP_STR_PLAY_INFOBOT), -1);
        if (textWidth >= maxWidth)
            maxWidth = textWidth;
    }
    textWidth = FontLenSmall(msg_string(HELP_STR_NEXT_MAP), -1);
    if (textWidth >= maxWidth)
        maxWidth = textWidth;
    textWidth = FontLenSmall(msg_string(HELP_STR_TRACK_ZOOM), -1);
    if (textWidth >= maxWidth)
        maxWidth = textWidth;
    textWidth = FontLenSmall(msg_string(HELP_STR_EXIT), -1);
    if (textWidth >= maxWidth)
        maxWidth = textWidth;

    textX = (menu->width - maxWidth) >> 1;
    if (textX < 2)
        textX = 2;
    step = menu->height / (Level != LEVEL_VELDIN ? 7 : 6);

    DisableFontColors();
    textY = step - 6;
    FontPrintSmallLeft(textX, textY, 0x80FFA888UL, msg_string(HELP_STR_VIEW_MISSIONS), -1);
    if (Level != LEVEL_VELDIN) {
        textY += step;
        FontPrintSmallLeft(textX, textY, 0x80FFA888UL, msg_string(HELP_STR_PLAY_INFOBOT), -1);
    }
    textY += step;
    FontPrintSmallLeft(textX, textY, 0x80FFA888UL, msg_string(HELP_STR_PREVIOUS_MAP), -1);
    textY += step;
    FontPrintSmallLeft(textX, textY, 0x80FFA888UL, msg_string(HELP_STR_NEXT_MAP), -1);
    textY += step;
    FontPrintSmallLeft(textX, textY, 0x80FFA888UL, msg_string(HELP_STR_TRACK_ZOOM), -1);
    textY += step;
    FontPrintSmallLeft(textX, textY, 0x80FFA888UL, msg_string(HELP_STR_EXIT), -1);
    EnableFontColors();

    FinalizeVU1FramePacketChain();
    return 2;
}


int32_t ExitSelectPrompt_Draw(void)
{
    VU1_addGSregister(0x42, 0x44);
    VU1_addGSregister(0x47, 0xb);
    FlipAndExploreTimersVU1(0);
    FontPrintMediumLeft(4, 7, 0x80ffa888UL, msg_string(HELP_STR_EXIT), -1);
    FontPrintMediumLeft(4, 23, 0x80ffa888UL, msg_string(HELP_STR_SELECT), -1);
    FinalizeVU1FramePacketChain();
    return 2;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawMissionsFrame);

void DrawFlatOverlay(int32_t x, int32_t y, int32_t selected)
{
    Hud_DrawFlatRectFixed(x - 5, y - 5, x + 5, y + 5, 0x80FFA888UL, 0);
    Hud_DrawFlatRectFixed(x - 4, y - 4, x + 4, y + 4, MenuMapMarkerColor, 0);
    if (selected)
        Hud_DrawTexQuad(HudTex_GetFrame(0xE99E, 1), x - 13, y - 18, 30, 30, 0x80);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ImageWidget_Update);

int32_t ImageWidget_Draw(ImageWidget *widget)
{
    if (widget->image < 2)
        return 0;

    DrawSprite(0, 0, aaBuff.auxW, aaBuff.auxH, 0, 0, widget->width, widget->height, 0x80808080, Map.textures[0]);

    return 0x10;
}

int32_t ImageWidget_OnEnter(ImageWidget *widget)
{
    widget->image = 0;
    widget->streamBuffers[0] = Menu_AllocStreamBuffer(widget->flags & MENU_IMAGE_FORCE_LARGE_STREAM);
    widget->streamBuffers[1] = Menu_AllocStreamBuffer(widget->flags & MENU_IMAGE_FORCE_LARGE_STREAM);
    if (!(widget->flags & MENU_IMAGE_FORCE_LARGE_STREAM)) {
        if (!widget->streamBuffers[0])
            widget->streamBuffers[0] = Menu_AllocStreamBuffer(MENU_STREAM_LARGE);
        if (!widget->streamBuffers[1])
            widget->streamBuffers[1] = Menu_AllocStreamBuffer(MENU_STREAM_LARGE);
    }
    widget->unk_5C = 0;
    widget->unk_50 = -1;
    widget->unk_54 = -1;
    return 0;
}

void *Menu_FreeStreamBuffer(void *buffer);

int32_t ImageWidget_OnExit(ImageWidget *widget)
{
    widget->streamBuffers[0] = Menu_FreeStreamBuffer(widget->streamBuffers[0]);
    widget->streamBuffers[1] = Menu_FreeStreamBuffer(widget->streamBuffers[1]);

    widget->unk_50 = -1;
    widget->unk_54 = -1;
    widget->image = -1;
    return 0;
}

// Start of each language's resources in a language-dependent menu stream.
struct MenuLanguageOffsets {
    int32_t offsets[6];
};

extern const MenuLanguageOffsets MenuStreamLanguageOffsets;
const MenuLanguageOffsets MenuStreamLanguageOffsets = { { 0, 0, 12, 36, 48, 24 } };

int32_t UpdateOptionsMenus(MenuScreen *widget)
{
    MenuLanguageOffsets languageOffsets;
    int32_t selectFlags;
    int32_t resource;

    selectFlags = widget->data.stream.flags;
    widget->data.stream.elapsedFrames = widget->data.stream.elapsedFrames + 1;

    if (selectFlags & MENU_STREAM_FIXED) {
        resource = widget->data.stream.fixedEntry;

        if (resource == -1)
            return 0;
    }

    else if (selectFlags & MENU_STREAM_SELECTED_LEVEL)
        resource = SelectedLevel[0];

    else if (selectFlags & MENU_STREAM_GRID_CELL)
        resource = PauseMenu.current->focus->data.grid.selectedCell;

    else if (selectFlags & MENU_STREAM_SAVE_SLOT) {
        resource = PauseMenu.current->focus->data.save.slot;

        if (resource < 0)
            resource = 0;

        if (resource >= 5)
            resource = 4;

        if (g_memcard.stage < 3 && g_memcard.nextstage < 0) {
            if (widget->data.stream.state == -1)
                widget->data.stream.state = 0;

            resource = g_memcard.memcards[0].info[resource].level;

            if (resource == -1)
                widget->data.stream.state = resource;

            if (g_memcard.memcards[0].type != 2)
                widget->data.stream.state = -1;
        }

        else
            widget->data.stream.state = -1;
    }

    else if (selectFlags & MENU_STREAM_GRID_GROUP) {
        MenuScreen *grid = PauseMenu.current->focus;

        resource = grid->data.grid.cells[grid->data.grid.selectedCell].resource;

        if (grid->data.grid.rows == 0)
            widget->data.stream.state = -1;
    }

    else if (selectFlags & MENU_STREAM_CYCLE)
        resource = widget->data.stream.elapsedFrames / FastScaleRoundInt(300) % 19;

    else if (selectFlags & MENU_STREAM_LANGUAGE) {
        languageOffsets = MenuStreamLanguageOffsets;
        resource = *widget->data.stream.languageBase + languageOffsets.offsets[gameLanguage];
    }

    else {
        MenuScreen *list = PauseMenu.current->focus;

        resource = list->data.list.selected;

        if (resource < 0)
            resource = 0;

        if (selectFlags & MENU_STREAM_LIST_ITEM) {
            MenuTextItem *item = list->data.list.items;

            item += resource;
            resource = (item->action == 2) ? 9 : resource;
        }
    }

    if (widget->data.stream.flags & MENU_STREAM_SKILL_POINT)
        resource = (SkillPointFlags[resource] == 0) ? 30 : resource;

    switch (widget->data.stream.state) {
    case MENU_STREAM_READ_FIRST: {
        void *buffer = widget->data.stream.buffers[0];

        if (buffer != 0 && CdReadActive[0] == 0) {
            if (widget->data.stream.entries[resource].length != 0) {
                char *readAddress = (char *)buffer;
                int32_t started;

                if (widget->data.stream.flags & MENU_STREAM_COMPRESSED) {
                    int32_t readOffset = Menu_GetStreamBufferSize(buffer) - (widget->data.stream.entries[resource].length << 11);

                    widget->data.stream.readOffset = readOffset;
                    readAddress += readOffset;
                }

                if (widget->data.stream.flags & MENU_STREAM_MUSIC_READ)
                    started = music_LoadFile(readAddress, widget->data.stream.entries[resource].offset, widget->data.stream.entries[resource].length);

                else
                    started = music_LoadFile(readAddress, widget->data.stream.entries[resource].offset, widget->data.stream.entries[resource].length);

                if (started != 0) {
                    Menu_LockStreamBuffer(widget->data.stream.buffers[0]);
                    widget->data.stream.loadedEntry[0] = resource;
                    widget->data.stream.state = widget->data.stream.state + 1;
                }

                else
                    widget->data.stream.state = -1;
            }
        }

        break;
    }

    case MENU_STREAM_WAIT_FIRST:
    case MENU_STREAM_WAIT_SECOND:
    case MENU_STREAM_WAIT_REPLACEMENT:
        if (CdReadActive[0] == 0) {
            if (widget->data.stream.flags & MENU_STREAM_COMPRESSED) {
                void **readBuffer = &widget->data.stream.buffers[0];
                int32_t secondBuffer = widget->data.stream.state == MENU_STREAM_WAIT_SECOND;
                char *data;

                readBuffer += secondBuffer;
                Menu_UnlockStreamBuffer(*readBuffer);
                data = (char *)*readBuffer;
                WadDecompress(data + widget->data.stream.readOffset, data);
                widget->data.stream.readOffset = 0;
            }

            widget->data.stream.state = widget->data.stream.state + 1;
        }

        break;

    case MENU_STREAM_REPLACEMENT_DONE:
        widget->data.stream.state = MENU_STREAM_FIRST_READY;

    case MENU_STREAM_FIRST_READY:
        if (resource != widget->data.stream.loadedEntry[0]) {
            if (resource == widget->data.stream.loadedEntry[1])
                widget->data.stream.state = MENU_STREAM_SECOND_READY;

            else {
                void *buffer = widget->data.stream.buffers[1];

                if (buffer == 0)
                    widget->data.stream.state = MENU_STREAM_READ_FIRST;

                else if (CdReadActive[0] == 0) {
                    if (widget->data.stream.entries[resource].length != 0) {
                        char *readAddress = (char *)buffer;
                        int32_t started;

                        if (widget->data.stream.flags & MENU_STREAM_COMPRESSED) {
                            int32_t readOffset = Menu_GetStreamBufferSize(buffer) - (widget->data.stream.entries[resource].length << 11);

                            widget->data.stream.readOffset = readOffset;
                            readAddress += readOffset;
                        }

                        if (widget->data.stream.flags & MENU_STREAM_MUSIC_READ)
                            started = music_LoadFile(readAddress, widget->data.stream.entries[resource].offset, widget->data.stream.entries[resource].length);

                        else
                            started = music_LoadFile(readAddress, widget->data.stream.entries[resource].offset, widget->data.stream.entries[resource].length);

                        if (started != 0) {
                            Menu_LockStreamBuffer(widget->data.stream.buffers[1]);
                            widget->data.stream.loadedEntry[1] = resource;
                            widget->data.stream.state = widget->data.stream.state + 1;
                        }

                        else
                            widget->data.stream.state = -1;
                    }
                }
            }
        }

        break;

    case MENU_STREAM_SECOND_READY:
        if (resource != widget->data.stream.loadedEntry[1]) {
            if (resource == widget->data.stream.loadedEntry[0])
                widget->data.stream.state = MENU_STREAM_FIRST_READY;

            else {
                void *buffer = widget->data.stream.buffers[0];

                if (buffer == 0)
                    widget->data.stream.state = -1;

                else if (CdReadActive[0] == 0) {
                    if (widget->data.stream.entries[resource].length != 0) {
                        char *readAddress = (char *)buffer;
                        int32_t started;

                        if (widget->data.stream.flags & MENU_STREAM_COMPRESSED) {
                            int32_t readOffset = Menu_GetStreamBufferSize(buffer) - (widget->data.stream.entries[resource].length << 11);

                            widget->data.stream.readOffset = readOffset;
                            readAddress += readOffset;
                        }

                        if (widget->data.stream.flags & MENU_STREAM_MUSIC_READ)
                            started = music_LoadFile(readAddress, widget->data.stream.entries[resource].offset, widget->data.stream.entries[resource].length);

                        else
                            started = music_LoadFile(readAddress, widget->data.stream.entries[resource].offset, widget->data.stream.entries[resource].length);

                        if (started != 0) {
                            Menu_LockStreamBuffer(widget->data.stream.buffers[0]);
                            widget->data.stream.loadedEntry[0] = resource;
                            widget->data.stream.state = widget->data.stream.state + 1;
                        }

                        else
                            widget->data.stream.state = -1;
                    }
                }
            }
        }

        break;
    }

    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ImageWidget_DrawWithText);

// Streams the two controls help images in one after the other; the state counts up to 4 when both are loaded.
int32_t HelpControls_Update(ImageWidget *widget)
{
    switch (widget->image) {
        case 0:
            if (widget->streamBuffers[0] == 0 || CdReadActive[0] != 0)
                break;

            if (bootAssets.controlsHelpLeft[gameLanguage].length == 0)
                break;

            if (music_LoadFile(widget->streamBuffers[0], bootAssets.controlsHelpLeft[gameLanguage].offset, bootAssets.controlsHelpLeft[gameLanguage].length) != 0)
                widget->image = widget->image + 1;

            else
                widget->image = -1;

            break;

        case 1:
            if (CdReadActive[0] == 0)
                widget->image = 2;

            break;

        case 2:
            if (widget->streamBuffers[1] == 0 || CdReadActive[0] != 0)
                break;

            if (bootAssets.controlsHelpRight[gameLanguage].length == 0)
                break;

            if (music_LoadFile(widget->streamBuffers[1], bootAssets.controlsHelpRight[gameLanguage].offset, bootAssets.controlsHelpRight[gameLanguage].length) != 0)
                widget->image = widget->image + 1;

            else
                widget->image = -1;

            break;

        case 3:
            if (CdReadActive[0] == 0)
                widget->image = 4;

            break;
    }

    return 0;
}

uint64_t QueuePifLoad(PifHeader *pif);
int32_t HelpControls_Draw(ImageWidget *widget)
{
    if (widget->image < 4)
        return 0;
    uint64_t color = 0x80808080UL;
    FlipAndExploreTimersVU1(0);
    uint64_t tex0 = QueuePifLoad((PifHeader *)widget->streamBuffers[0]);
    DrawSprite(0, 0, 256, 256, 0, 0, 256, 256, color, tex0);
    tex0 = QueuePifLoad((PifHeader *)widget->streamBuffers[1]);
    DrawSprite(256, 0, 256, 256, 0, 0, 256, 256, color, tex0);
    FinalizeVU1FramePacketChain();
    return 8;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MapPage_DrawOverlay);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SlotConfig_Draw);

int32_t ConfirmDialog_Update(MenuScreen *menu)
{
    int32_t active;
    int32_t previousSelection;
    int32_t remainingFrames;
    int32_t cappedFrames;

    active = PauseMenu.current->focus == menu;
    if (menu->data.options.fadeTimer != 0) {
        remainingFrames = menu->data.options.fadeTimer - 1;
        cappedFrames = remainingFrames < 5 ? remainingFrames : 4;
        menu->data.options.fadeTimer = remainingFrames;
        screenFade = (float)cappedFrames * 0.25f;
        return 0;
    }

    if (!active)
        return 0;
    if ((padState.hudBitsOn & (PAD_SELECT | PAD_R3 | PAD_START)) && PauseMenu.closeLocked == 0)
        return 1;
    if (padState.hudBitsOn & PAD_TRIANGLE) {
        if (PauseMenu.current->back != 0)
            PauseMenu.next = PauseMenu.current->back;

        else if (PauseMenu.closeLocked == 0)
            return -1;
    }

    previousSelection = menu->data.options.selection;
    if ((padState.hudBitsOn & PAD_UP) && previousSelection != 0)
        menu->data.options.selection = previousSelection - 1;
    if ((padState.hudBitsOn & PAD_DOWN) && menu->data.options.list[menu->data.options.selection + 1].label != 0)
        menu->data.options.selection = menu->data.options.selection + 1;
    if (padState.hudBitsOn & PAD_CROSS) {
        sound_PlayMobySound(0, MENU_UI_SOUND_FLAGS, menu->moby);
        if (menu->data.options.list[menu->data.options.selection].flags & MENU_OPTION_VIDEO_MODE) {
            if (PalModeRequest != 0)
                mode_freezeInit(FREEZE_DIALOG_60HZ_CONFIRM, (int32_t)PauseMenu.current);

            else {
                FadeToBlack(4);
                menu->data.options.fadeTimer = FastScaleRoundInt(0x10);
                PalModeRequest = PalModeRequest == 0;
            }
        }

        else if (menu->data.options.list[menu->data.options.selection].flag != 0)
            *menu->data.options.list[menu->data.options.selection].flag = *menu->data.options.list[menu->data.options.selection].flag == 0;
    }

    if (menu->data.options.selection != previousSelection)
        sound_PlayMobySound(1, MENU_UI_SOUND_FLAGS, menu->moby);
    return 0;
}


int32_t ConfirmDialog_Draw(MenuScreen *menu)
{
    FontWindow textWindow;
    FontWindow initialWindow;
    MenuOption *option;
    int32_t entryCount;
    int32_t entryIndex;
    int32_t textY;
    int32_t lineSpacing;
    int32_t color;
    int32_t enabled;

    VU1_addGSregister(GS_REG_TEST_1, GS_TEST_ATE | GS_TEST_ATST_GEQUAL | GS_TEST_AREF(4) | GS_TEST_ZTST_ALWAYS);
    FlipAndExploreTimersVU1(0);
    if ((menu->data.options.flags & MENU_OPTIONS_SHOW_EMPTY) && menu->data.options.list->label == 0) {
        memset(&initialWindow, 0, sizeof(initialWindow));
        initialWindow.win_bot = menu->height + 1;
        initialWindow.win_right = menu->width + 1;
        initialWindow.text_x = menu->width >> 1;
        initialWindow.win_top = 1;
        initialWindow.win_left = 1;
        initialWindow.text_y = menu->height / 3;
        initialWindow.line_spacing = 16;
        initialWindow.flags = FONT_WINDOW_CENTER_X;

        textWindow = initialWindow;
        FontPrintWindowMedium(&textWindow, 0x80FFA888UL, msg_string(HELP_STR_NO_CHEATS_ACTIVATED), -1);
    }

    entryCount = 0;
    while (menu->data.options.list[entryCount].label != 0)
        entryCount++;
    lineSpacing = menu->height / (entryCount + 1);
    textY = menu->height / (entryCount + 1) - 8;
    entryIndex = 0;
    if (menu->data.options.list[0].label != 0) {
        do {
            option = &menu->data.options.list[entryIndex];
            color = entryIndex == menu->data.options.selection ? 0x8020FFFF : 0x80FFA888UL;
            enabled = 0;
            if (option->flag != 0)
                enabled = *option->flag;
            FontPrintMediumLeft(0xC, textY, color, msg_string(option->label), -1);
            FontPrintMediumRight(menu->width - 0xC, textY, 0x80FFA888UL, msg_string(enabled ? option->enabledText : option->disabledText), -1);
            textY += lineSpacing;
            entryIndex++;
        } while (menu->data.options.list[entryIndex].label != 0);
    }

    FinalizeVU1FramePacketChain();
    return 2;
}


int32_t CameraSettings_Update(MenuScreen *menu)
{
    MenuChoice *selectedChoice;
    int32_t *selectedOptions;
    int32_t *option;
    int32_t previousChoice;
    int32_t selectedIndex;
    int32_t optionCount;

    if (PauseMenu.current->focus != menu)
        return 0;

    if ((padState.hudBitsOn & (PAD_SELECT | PAD_R3 | PAD_START)) && PauseMenu.closeLocked == 0)
        return 1;

    if (padState.hudBitsOn & PAD_TRIANGLE) {
        if (PauseMenu.current->back != 0)
            PauseMenu.next = PauseMenu.current->back;

        else if (PauseMenu.closeLocked == 0)
            return -1;
    }

    previousChoice = menu->data.choices.selected;
    if ((padState.hudBitsOn & PAD_UP) && previousChoice != 0)
        menu->data.choices.selected = previousChoice - 1;

    if (padState.hudBitsOn & PAD_DOWN) {
        selectedIndex = menu->data.choices.selected;
        if (menu->data.choices.list[selectedIndex + 1].label != 0)
            menu->data.choices.selected = selectedIndex + 1;
    }

    if (previousChoice != menu->data.choices.selected)
        sound_PlayMobySound(1, MENU_UI_SOUND_FLAGS, menu->moby);

    selectedChoice = &menu->data.choices.list[menu->data.choices.selected];
    selectedOptions = selectedChoice->options;
    optionCount = 0;
    if (selectedOptions[0] != 0) {
        option = &selectedChoice->options[0];
        do {
            optionCount++;
            option++;
            if (*option == 0)
                break;
        } while (optionCount < 4);
    }

    if (padState.hudBitsOn & PAD_CROSS) {
        if (selectedChoice->value != 0) {
            *selectedChoice->value = (*selectedChoice->value + 1) % optionCount;
            sound_PlayMobySound(0, MENU_UI_SOUND_FLAGS, menu->moby);
        }
    }

    return 0;
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawCameraSettingsFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295000);

int32_t GoldWeapons_OnEnter(void)
{
    int32_t count = 0;

    for (int32_t candidate = 0; candidate < 14; candidate++) {
        int32_t item;

        if (candidate < 6)
            item = GoldWeaponItemsA[candidate].item;

        else if (candidate < 9)
            item = GoldWeaponItemsB[candidate - 6].item;

        else if (candidate < 12)
            item = GoldWeaponItemsC[candidate - 9].item;

        else
            item = GoldWeaponItemsD[candidate - 12].item;

        if (UnlockableItems[item] != 0) {
            GadgetModelEntry *gadget = &Gadgets[item];

            GoldWeaponMenuItems[count].icon = gadget->icon;
            GoldWeaponMenuItems[count].frame = 0;
            GoldWeaponMenuItems[count].kind = 0;
            GoldWeaponMenuItems[count].item = item;
            GoldWeaponNameTexts[count] = gadget->weaponNameText;
            GoldWeaponDescriptionTexts[count] = gadget->weaponDescriptionText;
            GoldWeaponMenuItems[count].index = candidate;
            count++;
        }
    }

    GoldWeaponsScreen.data.weapons.count = count;

    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295200);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295208);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295310);

void DrawGalaxyMap(int32_t left, int32_t right, int32_t top, int32_t bottom);
enum { MENU_WIDGET_DRAW_CLIPPED = 2 };

int32_t Menu_SetClipRect(MenuClipWidget *widget)
{
    DrawGalaxyMap(widget->x, widget->x + widget->width, widget->y, widget->y + widget->height);
    return MENU_WIDGET_DRAW_CLIPPED;
}

int32_t PlanetSelect_Update(MenuScreen *menu)
{
    if (padState.hudBitsOn & PAD_TRIANGLE) {
        if (PauseMenu.current->back != 0)
            PauseMenu.next = PauseMenu.current->back;

        else if (PauseMenu.closeLocked == 0)
            return -1;
    }

    else if (padState.hudBitsOn & PAD_START) {
        SelectedLevel[0] = Level;
        return 1;
    }

    else if (padState.hudBitsOn & PAD_CROSS) {
        sound_PlayMobySound(0, 0x11, menu->moby);
        return 1;
    }

    else if (padState.hudBitsOn & PAD_CIRCLE) {
        PauseMenu.travelLevel = SelectedLevel[0];
        PauseMenu.pendingPage = PauseMenu.current;
        PauseMenu.closeAction = 3;
        PauseMenu.pendingState = 0xF;
        sound_PlayMobySound(0, 0x11, menu->moby);
    }

    return 0;
}

int32_t MessageBox_OnEnter(MessageBoxWidget *widget)
{
    PauseMenu.current->confirmed = 0;
    widget->streamBuffer = Menu_AllocStreamBuffer(0);
    return 0;
}

int32_t MessageBox_OnExit(MessageBoxWidget *widget)
{
    widget->streamBuffer = Menu_FreeStreamBuffer(widget->streamBuffer);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002954C0);

int32_t MessageBox_Draw(MenuScreen *menu)
{
    char *text;
    int32_t promptVariant;

    VU1_addGSregister(GS_REG_ALPHA_1, MAP_ALPHA_BLEND);
    VU1_addGSregister(GS_REG_TEST_1, GS_TEST_ATE | GS_TEST_ATST_GEQUAL | GS_TEST_AREF(4) | GS_TEST_ZTST_ALWAYS);
    FlipAndExploreTimersVU1(0);
    text = MenuErrorText;
    promptVariant = PauseMenu.savePromptVariant;
    switch (promptVariant) {
    case SAVE_PROMPT_OVERWRITE:
    case SAVE_PROMPT_OVERWRITE_EXISTING:
    case SAVE_PROMPT_OVERWRITE_OTHER:
        text = msg_string(HELP_STR_A_RATCHET_AND_CLANK_0x4FB3);
        break;
    case SAVE_PROMPT_SAVING:
        text = msg_string(HELP_STR_SAVING_DATAPLEASE_DO_NOT_0x4FB5);
        break;
    }

    FontWindow window = {1, menu->height + 1, 1, menu->width + 1, menu->width >> 1, 5, 0, 0, 16, FONT_WINDOW_CENTER_X | FONT_WINDOW_MEASURE_ONLY};
    FontPrintWindowSmall(&window, 0x80000000UL, text, -1);
    window.text_y = (menu->height - window.max_height) >> 1;
    window.flags ^= FONT_WINDOW_MEASURE_ONLY;
    FontPrintWindowSmall(&window, 0x80000000UL, text, -1);
    window.win_top--;
    window.win_bot--;
    window.win_left--;
    window.win_right--;
    window.text_x--;
    window.text_y--;
    FontPrintWindowSmall(&window, 0x80FFA888UL, text, -1);
    FinalizeVU1FramePacketChain();
    return 2;
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295730);

int32_t MenuCycle30_Update(MenuCycle30Widget *widget)
{
    if ((padState.hudBitsOn & (PAD_START | PAD_SELECT | PAD_R3)) && !PauseMenu.closeLocked)
        return 1;
    if (padState.hudBitsOn & PAD_TRIANGLE) {
        MenuPage *previous = PauseMenu.current->back;
        if (previous)
            PauseMenu.next = previous;
        else if (!PauseMenu.closeLocked)
            return -1;
    }
    int32_t old = widget->selected;
    if (padState.bitsOn & PAD_CROSS)
        widget->selected = (old + 1) % 30;
    else if (padState.bitsOn & PAD_CIRCLE)
        widget->selected = (old + 29) % 30;
    if (widget->selected != old)
        sound_PlayMobySound(1, 0x11, widget->moby);
    return 0;
}

int32_t MenuCycle12_Update(MenuCycle12Widget *widget)
{
    if ((padState.hudBitsOn & (PAD_START | PAD_SELECT | PAD_R3)) && !PauseMenu.closeLocked)
        return 1;
    if (padState.hudBitsOn & PAD_TRIANGLE) {
        MenuPage *previous = PauseMenu.current->back;
        if (previous)
            PauseMenu.next = previous;
        else if (!PauseMenu.closeLocked)
            return -1;
    }
    if (padState.bitsOn & (PAD_RIGHT | PAD_CROSS)) {
        widget->selected = (widget->selected + 1) % 12;
        sound_PlayMobySound(1, 0x11, widget->moby);
    } else if (padState.bitsOn & (PAD_LEFT | PAD_CIRCLE)) {
        widget->selected = (widget->selected + 11) % 12;
        sound_PlayMobySound(1, 0x11, widget->moby);
    }
    return 0;
}

int32_t MenuIconText_Draw(MenuScreen *menu)
{
    MenuButtonGlyph indicator;

    FlipAndExploreTimersVU1(0);
    if (menu->data.cycle.side != 0) {
        indicator = MenuCycleLeftGlyph[0];
        FontPrintMediumLeft(4, menu->height / 2 - 8, 0x80FFA888UL, indicator.text, -1);
        Hud_DrawRotatedSprite16(640.0f, (float)(menu->height << 3), 128.0f, 256.0f, 0.0f, 0x20, 0x10, HudTex_Bind(HudTex_GetFrame(0xE99E, 6)));
    }

    else {
        indicator = MenuCycleRightGlyph[0];
        FontPrintMediumLeft(menu->width - 0x18, menu->height / 2 - 8, 0x80FFA888UL, indicator.text, -1);
        Hud_DrawRotatedSprite16(192.0f, (float)(menu->height << 3), 128.0f, 256.0f, 3.14159274f, 0x20, 0x10, HudTex_Bind(HudTex_GetFrame(0xE99E, 6)));
    }

    FinalizeVU1FramePacketChain();
    return 2;
}


int32_t LevelFilter_Draw(MenuScreen *screen)
{
    MenuScreen *list = PauseMenu.current->focus;
    int32_t level = list->data.list.items[list->data.list.selected].param.value;

    FlipAndExploreTimersVU1(0);

    if (level == -1)
        FontPrintCenter(screen->width / 2, screen->height / 2 - 8, 0x80FFA888UL, msg_string(0x5019), -1);

    else {
        FontPrintCenter(screen->width / 2, screen->height / 3 - 8, 0x80FFA888UL, msg_string(LevelSelectTexts[level].descriptionText), -1);
        FontPrintCenter(screen->width / 2, screen->height * 2 / 3 - 8, 0x80FFA888UL, msg_string(LevelSelectTexts[level].labelText), -1);
    }

    FinalizeVU1FramePacketChain();
    return 2;
}

extern char DrekDefeatSavePage[];
extern int32_t GoodiesMenuUnlocked;
void PrepareChallengeModeSave(int32_t level);
void ClearCheckpointData(void);

// The screen after the Drek defeat: circle leaves it (through the save prompt when the card is
// ready), cross reloads the save, keeping the Veldin 2 gold bolts and the skill point flag.
int32_t ShowScreenAfterDrekDefeat(void)
{
    if (padState.bitsOn & PAD_CIRCLE) {
        if (mc_state == CS_GOOD_SAVE || mc_state == CS_NEWCARD)
            pauseActionList[0] = (int32_t)DrekDefeatSavePage;

        else {
            PrepareChallengeModeSave(-1);
            ChangeLevel(0);
            LevelChangePending[0] = 1;
        }
    }

    else if (padState.bitsOn & PAD_CROSS) {
        uint8_t goldBolts[4];
        uint8_t skillPoint = SkillPointFlags[0x1D];

        for (int32_t index = 0; index < 4; index++)
            goldBolts[index] = GoldBoltFlags[18][index];

        memcard_RestoreGame(PauseMenu.saveSlot);
        SkillPointFlags[0x1D] = skillPoint;

        for (int32_t index = 0; index < 4; index++)
            GoldBoltFlags[18][index] = goldBolts[index];

        GoodiesMenuUnlocked = 1;
        memcard_Save(0, -1);
        ClearCheckpointData();
        FadeToBlack(FastScaleRoundInt(0x10));
        Hero.outOfBounds = 1;
        return -1;
    }

    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295DE0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SecretMenu_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SecretMenu_Draw);

// Unused: two lines of text, each with an icon, for a completed game.
int32_t DrawUnusedCompletedGameFrame(MenuScreen *menu)
{
    FontWindow window;
    FontWindow initialWindow;
    int16_t endY;

    memset(&initialWindow, 0, sizeof(initialWindow));
    int32_t firstY = 4;
    initialWindow.win_bot = menu->height;
    initialWindow.win_right = menu->width;
    initialWindow.line_spacing = 0x10;

    window = initialWindow;
    int16_t textX = 0x18;
    FlipAndExploreTimersVU1(0);
    Hud_DrawTexQuad(HudTex_GetFrame(0xE99A, 6), 4, 0xC, 0x10, 0x10, 0x80);

    window.text_y = firstY;
    window.text_x = textX;
    FontPrintWindowMedium(&window, 0x80FFA888UL, msg_string(0x5182), -1);

    endY = window.max_height;
    firstY = endY + 0x10;
    window.text_y = firstY;
    Hud_DrawTexQuad(HudTex_GetFrame(0xE99A, 6), 4, endY + 0x18, 0x10, 0x10, 0x80);
    FontPrintWindowMedium(&window, 0x80FFA888UL, msg_string(0x5183), -1);
    FinalizeVU1FramePacketChain();
    return 2;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Draw_GameCompletedFrame);

int32_t SaveSlotInfo_Draw(MenuScreen *screen)
{
    int32_t level = g_memcard.memcards[0].info[PauseMenu.current->focus->data.save.slot].level;
    FlipAndExploreTimersVU1(0);
    if (g_memcard.stage < MC_STAGE_FORMAT && g_memcard.nextstage < 0 && g_memcard.memcards[0].type == 2) {
        if (level == -1) {
            FontPrintCenter(screen->width / 2, screen->height / 2 - 8, 0x80FFA888UL, msg_string(0x5217), -1);
        } else {
            FontPrintCenter(screen->width / 2, 4, 0x80FFA888UL, msg_string(LevelSelectTexts[level].descriptionText), -1);
            FontPrintCenter(screen->width / 2, 20, 0x80FFA888UL, msg_string(LevelSelectTexts[level].labelText), -1);
        }
    }

    FinalizeVU1FramePacketChain();
    return 2;
}

void *Menu_AllocStreamBuffer(int32_t flags);

int32_t SaveLoad_OnEnter(SaveLoadWidget *widget)
{
    Menu_InitStreamBuffers(1);
    widget->streamBuffer = Menu_AllocStreamBuffer(0);
    widget->unk_4C = 0;

    return 0;
}

int32_t SaveLoad_OnExit(SaveLoadWidget *widget)
{
    widget->streamBuffer = Menu_FreeStreamBuffer(widget->streamBuffer);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SaveGame_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SaveLoad_Update2);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", LoadGame_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawSaveLoadFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawTVTextures);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SpawnHeroInMenu);

int32_t UpdateAfterEquipGadget(MenuHeroState *hero)
{
    for (int32_t slot = 0; slot < 24; slot++)
        hero->mobys[slot] = Menu_DeleteMoby(hero->mobys[slot]);

    PauseMenu.streamBuffers[0] = Menu_FreeStreamBuffer(PauseMenu.streamBuffers[0]);
    PauseMenu.streamBuffers[1] = Menu_FreeStreamBuffer(PauseMenu.streamBuffers[1]);
    PauseMenu.loadedAnimation[0] = 0xFF;
    PauseMenu.loadedAnimation[1] = 0xFF;
    PauseMenu.readBufferIndex = 0;
    MenuHero_SetupMobyList();

    for (int32_t slot = 0; slot < 3; slot++)
        PauseMenu.previewBuffers[slot] = Menu_FreeStreamBuffer(PauseMenu.previewBuffers[slot]);

    return 0;
}

int32_t MenuHero_Update(MenuHeroState *hero)
{
    MobyInstance *moby;
    int32_t previousPrimaryClass;
    int32_t previousSecondaryClass;
    int32_t previousPairedClass;
    int32_t previousExtraClass;
    int32_t previousPersuaderClass;
    int32_t previousMapperClass;
    int32_t previousClass;
    int32_t requestedClass;
    int32_t primaryClass;
    int32_t primaryItem;
    int32_t loadedItem;
    int32_t droneIndex;
    int32_t velocityOffset;
    float *droneOffset;
    int32_t primaryClassLoaded;
    MobyInstance **droneSlot;

    loadedItem = 0;
    moby = hero->primaryItemMoby;
    previousPrimaryClass = (moby != 0) ? (int16_t)moby->oClass : -1;
    primaryItem = PauseMenu.equippedItems[0];
    primaryClass = Gadgets[primaryItem].oClass;
    primaryClassLoaded = primaryClass == PauseMenu.loadedItemClass;

    if (previousPrimaryClass != primaryClass && primaryClassLoaded) {
        Menu_DeleteMoby(moby);

        if (MenuItemManipulator.state)
            DetachManipulator(hero->sourceMoby, &MenuItemManipulator);

        if (Hero.items[0].itemId != 0 && primaryItem != Hero.items[0].itemId)
            Hero_KillGadget(0, 0);

        MobyRefBuffer = PauseMenu.modelRefBuffer == 0;
        LoadMobyModel(primaryClass, -1);
        PauseMenu.requestedItemClass = primaryClass;
        PauseMenu.modelRefBuffer = MobyRefBuffer;
        PauseMenu.modelClass = primaryClass;
        PauseMenu.lastModelRefBuffer = MobyRefBuffer;
        MobyClasses[(uint8_t)MobyClassLookup[primaryClass]]->soundCount = 0;
        moby = Menu_CreateMoby(primaryClass);

        if (moby != 0) {
            loadedItem = primaryItem;

            if (GoldWeaponFlags[loadedItem])
                Hero_SetLightsFromMoby(moby, hero->sourceMoby);

            ((MenuHeroVars *)moby->pVar)->hero = hero;
            moby->pUpdate = MenuHero_MobyUpdateA;
            moby->modeBits = NO_POST_UPDATE;

            if (loadedItem == GADGET_WALLOPER) {
                AttachManipulator(hero->sourceMoby, 0, &MenuItemManipulator);
                MenuItemManipulator.scale.x = 0;
                MenuItemManipulator.scale.y = 0;
                MenuItemManipulator.scale.z = 0;
            }
        }

        hero->primaryItemMoby = moby;
    }

    moby = hero->secondaryItemMoby;
    previousSecondaryClass = (moby != 0) ? (int16_t)moby->oClass : -1;
    requestedClass = Gadgets[PauseMenu.equippedItems[2]].oClass;

    if (previousSecondaryClass != requestedClass) {
        moby = Menu_DeleteMoby(moby);

        if (requestedClass != -1) {
            moby = Menu_CreateMoby(requestedClass);

            if (moby != 0) {
                loadedItem = PauseMenu.equippedItems[2];
                ((MenuHeroVars *)moby->pVar)->hero = hero;
                moby->pUpdate = MenuHero_MobyUpdateB;
                moby->modeBits = NO_POST_UPDATE;
            }
        }

        hero->secondaryItemMoby = moby;
    }

    moby = hero->pairedItemMobys[0];
    previousPairedClass = (moby != 0) ? (int16_t)moby->oClass : -1;
    requestedClass = Gadgets[PauseMenu.equippedItems[1]].oClass;

    if (previousPairedClass != requestedClass) {
        moby = Menu_DeleteMoby(moby);

        if (MenuPairManipulatorA.state)
            DetachManipulator(hero->sourceMoby, &MenuPairManipulatorA);

        if (MenuPairManipulatorB.state)
            DetachManipulator(hero->sourceMoby, &MenuPairManipulatorB);

        if (requestedClass != -1) {
            moby = Menu_CreateMoby(requestedClass);

            if (moby != 0) {
                loadedItem = PauseMenu.equippedItems[1];
                ((MenuHeroVars *)moby->pVar)->hero = hero;
                moby->pUpdate = MenuHero_MobyUpdateC;
                moby->modeBits = NO_POST_UPDATE;
                AttachManipulator(hero->sourceMoby, 0x16, &MenuPairManipulatorA);
                AttachManipulator(hero->sourceMoby, 0x17, &MenuPairManipulatorB);
                MenuPairManipulatorB.scale.z = MenuPairManipulatorA.scale.z = MenuPairManipulatorB.scale.y = MenuPairManipulatorB.scale.x = MenuPairManipulatorA.scale.y = MenuPairManipulatorA.scale.x = 0.01f;
            }
        }

        hero->pairedItemMobys[0] = moby;
        moby = Menu_DeleteMoby(hero->pairedItemMobys[1]);

        if (requestedClass != -1) {
            moby = Menu_CreateMoby(requestedClass);

            if (moby != 0) {
                ((MenuHeroVars *)moby->pVar)->hero = hero;
                moby->pUpdate = MenuHero_MobyUpdateC;
                moby->modeBits = NO_POST_UPDATE;
            }
        }

        hero->pairedItemMobys[1] = moby;
    }

    moby = hero->extraItemMoby;
    previousExtraClass = (moby != 0) ? (int16_t)moby->oClass : -1;
    requestedClass = Gadgets[PauseMenu.equippedItems[3]].oClass;

    if (previousExtraClass != requestedClass) {
        moby = Menu_DeleteMoby(moby);

        if (requestedClass != -1) {
            moby = Menu_CreateMoby(requestedClass);

            if (moby != 0) {
                ((MenuHeroVars *)moby->pVar)->hero = hero;
                moby->pUpdate = MenuHero_MobyUpdateD;
                moby->modeBits = NO_POST_UPDATE;

                if ((int16_t)moby->oClass == OCLASS_HELIPACK_607) {
                    if (moby->animationId != 6)
                        MB_SetAnimation(moby, 6, 0, 10);

                    moby->state = 8;
                }
            }
        }

        hero->extraItemMoby = moby;
    }

    moby = hero->persuaderMoby;
    previousPersuaderClass = (moby != 0) ? (int16_t)moby->oClass : -1;
    requestedClass = UnlockableItems[GADGET_PERSUADER] ? OCLASS_PERSUADER_407 : -1;

    if (previousPersuaderClass != requestedClass) {
        moby = Menu_DeleteMoby(moby);

        if (requestedClass != -1) {
            moby = Menu_CreateMoby(requestedClass);

            if (moby != 0) {
                ((MenuHeroVars *)moby->pVar)->hero = hero;
                moby->pUpdate = MenuHero_MobyUpdateE;
                moby->modeBits = NO_POST_UPDATE;
            }
        }

        hero->persuaderMoby = moby;
    }

    moby = hero->mapperMoby;
    previousMapperClass = (moby != 0) ? (int16_t)moby->oClass : -1;
    requestedClass = UnlockableItems[GADGET_MAPOMATIC] ? OCLASS_MAPPER : -1;

    if (previousMapperClass != requestedClass) {
        moby = Menu_DeleteMoby(moby);

        if (requestedClass != -1) {
            moby = Menu_CreateMoby(requestedClass);

            if (moby != 0) {
                ((MenuHeroVars *)moby->pVar)->hero = hero;
                moby->pUpdate = MenuHero_MobyUpdateE;
                moby->modeBits = NO_POST_UPDATE;
            }
        }

        hero->mapperMoby = moby;
    }

    moby = hero->magnetizerMoby;
    previousClass = (moby != 0) ? (int16_t)moby->oClass : -1;
    requestedClass = UnlockableItems[GADGET_BOLT_GRABBER] ? OCLASS_ARMOR_MAGNETIZER : -1;

    if (previousClass != requestedClass) {
        moby = Menu_DeleteMoby(moby);

        if (requestedClass != -1) {
            moby = Menu_CreateMoby(requestedClass);

            if (moby != 0) {
                ((MenuHeroVars *)moby->pVar)->hero = hero;
                moby->pUpdate = MenuHero_MobyUpdateE;
                moby->modeBits = NO_POST_UPDATE;
            }
        }

        hero->magnetizerMoby = moby;
    }

    droneIndex = 0;
    droneOffset = MenuDroneOffsets;
    droneSlot = hero->droneMobys;

    do {
        moby = *droneSlot;
        previousClass = (moby != 0) ? (int16_t)moby->oClass : -1;
        requestedClass = (droneIndex < Hero.droneCount) ? OCLASS_DRONE : -1;

        if (previousClass != requestedClass) {
            moby = Menu_DeleteMoby(moby);

            if (requestedClass != -1) {
                moby = Menu_CreateMoby(requestedClass);
                velocityOffset = droneIndex * 4;
                *droneOffset = (droneIndex < Hero.dronesLaunched) ? 0.0f : 3.0f;
                *(int32_t *)((uint8_t *)MenuDroneVelocities + velocityOffset) = 0;

                if (moby != 0) {
                    ((MenuHeroVars *)moby->pVar)->hero = hero;
                    moby->pUpdate = MenuHero_MobyUpdateF;
                    moby->modeBits = NO_POST_UPDATE;
                    moby->command = droneIndex;
                }
            }

            *droneSlot = moby;
        }

        droneIndex++;
        droneSlot++;
        droneOffset++;
    } while (droneIndex < 8);

    if (loadedItem != PauseMenu.previewGadget && loadedItem > 0 && loadedItem < 0x24) {
        PauseMenu.previewGadget = loadedItem;
        Menu_StopStreamLoad();
        MenuHero_FreeResources(MenuGadgetAnimations[loadedItem].animation + PauseMenu.streamedAnimationBase, 0, MenuGadgetAnimations[loadedItem].secondAnimationDelay, loadedItem, MenuGadgetAnimations[loadedItem].itemAnimation, MenuGadgetAnimations[loadedItem].attachments[0].oClass, MenuGadgetAnimations[loadedItem].attachments[0].animation, MenuGadgetAnimations[loadedItem].attachments[1].oClass, MenuGadgetAnimations[loadedItem].attachments[1].animation, MenuGadgetAnimations[loadedItem].attachments[2].oClass, MenuGadgetAnimations[loadedItem].attachments[2].animation, MenuGadgetAnimations[loadedItem].firstResource, MenuGadgetAnimations[loadedItem].resourceCount);

        if (MenuGadgetAnimations[loadedItem].secondAnimationDelay != 0)
            MenuHero_FreeResources(MenuGadgetAnimations[loadedItem].secondAnimation + PauseMenu.streamedAnimationBase, 2, 0, loadedItem, 1, -1, 0, -1, 0, -1, 0, 0, 0);
    }

    for (droneIndex = 0; droneIndex < 0x18; droneIndex++) {
        if (hero->timers[droneIndex] != 0)
            hero->timers[droneIndex]--;
    }

    LoadMenuRatchetModel(hero->sourceMoby, hero->primaryItemMoby, hero->secondaryItemMoby, &hero->previewAttachments[0], &hero->previewAttachments[1], &hero->previewAttachments[2]);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00298568);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00298570);

void MenuHero_MobyUpdateA(MobyInstance *moby)
{
    Mtx4 bone;
    MobyInstance *sourceMoby = ((MenuHeroVars *)moby->pVar)->hero->sourceMoby;
    int32_t gadgetIndex;
    int32_t resetBindings;
    int32_t manipulatorActive;
    Manipulator *manipulator;

    if ((moby->animationFlags & MOBY_ANIMATION_ENDED) && moby->animationId != 1)
        MB_SetAnimation(moby, 1, 0, 0);

    for (gadgetIndex = 0; gadgetIndex < TOTAL_GADGETS; gadgetIndex++) {
        if (Gadgets[gadgetIndex].oClass == (int16_t)moby->oClass)
            break;
    }

    MB_GetBoneTransformation(sourceMoby, Gadgets[gadgetIndex].holdJoint, &bone);
    CopyVec4Inline(&moby->pos, &bone.v3);
    PostUpdateMoby(moby);
    resetBindings = Gadgets[gadgetIndex].animationCount == 0;
    FastMtx4Copy(&moby->transform, &bone);
    if (!resetBindings)
        MB_NormalizeMtx3Columns(&moby->transform);

    PostUpdateMobyBsphere(moby);
    manipulatorActive = 0;
    manipulator = &MenuItemManipulator;
    if (manipulator->state != 0) {
        manipulatorActive = 1;
        DetachManipulator(sourceMoby, manipulator);
    }

    if (resetBindings) {
        Hero_BuildPoseFromJoints(MenuItemPoseJoints, MenuItemPoseBuffer, moby->pClass, 0, sourceMoby);
        moby->pPreviousAnimationData = MenuItemPoseBuffer;
        moby->animationBlend = 0.0f;
        moby->pCurrentAnimationData = MenuItemPoseBuffer;
        moby->animIScale = 0.0f;
        moby->animationState = 0;
    }

    if (manipulatorActive) {
        AttachManipulator(sourceMoby, 0, manipulator);
        manipulator->scale.x = 0.0f;
        manipulator->scale.y = 0.0f;
        manipulator->scale.z = 0.0f;
    }
}


void MenuHero_MobyUpdateB(MobyInstance *moby)
{
    Mtx4 bone;
    MobyInstance *sourceMoby = ((MenuHeroVars *)moby->pVar)->hero->sourceMoby;

    UpdateMobyAnimFrame(moby);
    PostUpdateMoby(moby);
    MB_GetBoneTransformation(sourceMoby, 4, &bone);
    CopyVec4Inline(&moby->pos, &bone.v3);
    FastMtx4Copy(&moby->transform, &bone);
    MB_NormalizeMtx3Columns(&moby->transform);
    PostUpdateMobyBsphere(moby);

    if ((int16_t)moby->oClass == OCLASS_SONIC_SUMMONER)
        Hero_BuildPoseFromJoints(SummonerPoseJoints, AttachmentPoseBuffer, moby->pClass, 6, sourceMoby);

    else
        Hero_BuildPoseFromJoints(AttachmentPoseJoints, AttachmentPoseBuffer, moby->pClass, 0, sourceMoby);

    moby->animationState = 0;
    moby->pPreviousAnimationData = AttachmentPoseBuffer;
    moby->animationBlend = 0.0f;
    moby->pCurrentAnimationData = AttachmentPoseBuffer;
}


void MenuHero_MobyUpdateC(MobyInstance *moby)
{
    MenuHeroVars *vars = (MenuHeroVars *)moby->pVar;
    Mtx4 bone;
    MobyInstance *sourceMoby = vars->hero->sourceMoby;
    int32_t secondMoby;
    int32_t firstManipulatorActive;
    int32_t secondManipulatorActive;

    UpdateMobyAnimFrame(moby);
    PostUpdateMoby(moby);
    secondMoby = moby == vars->hero->pairedItemMobys[1];
    MB_GetBoneTransformation(sourceMoby, secondMoby ? 3 : 2, &bone);
    CopyVec4Inline(&moby->pos, &bone.v3);
    FastMtx4Copy(&moby->transform, &bone);
    MB_NormalizeMtx3Columns(&moby->transform);
    PostUpdateMobyBsphere(moby);

    firstManipulatorActive = 0;
    secondManipulatorActive = 0;
    if (MenuPairManipulatorB.state != 0) {
        firstManipulatorActive = 1;
        DetachManipulator(sourceMoby, &MenuPairManipulatorB);
    }

    if (MenuPairManipulatorA.state != 0) {
        secondManipulatorActive = 1;
        DetachManipulator(sourceMoby, &MenuPairManipulatorA);
    }

    if (!secondMoby) {
        Hero_BuildPoseFromJoints(FirstAttachmentPoseJoints, FirstAttachmentPoseBuffer, moby->pClass, 0, sourceMoby);
        moby->pPreviousAnimationData = FirstAttachmentPoseBuffer;
        moby->pCurrentAnimationData = FirstAttachmentPoseBuffer;
    }

    else {
        Hero_BuildPoseFromJoints(SecondAttachmentPoseJoints, SecondAttachmentPoseBuffer, moby->pClass, 0, sourceMoby);
        moby->pPreviousAnimationData = SecondAttachmentPoseBuffer;
        moby->pCurrentAnimationData = SecondAttachmentPoseBuffer;
    }

    if (firstManipulatorActive) {
        AttachManipulator(sourceMoby, 23, &MenuPairManipulatorB);
        MenuPairManipulatorB.scale.x = 0.0f;
        MenuPairManipulatorB.scale.y = 0.0f;
        MenuPairManipulatorB.scale.z = 0.0f;
    }

    if (secondManipulatorActive) {
        AttachManipulator(sourceMoby, 22, &MenuPairManipulatorA);
        MenuPairManipulatorA.scale.x = 0.0f;
        MenuPairManipulatorA.scale.y = 0.0f;
        MenuPairManipulatorA.scale.z = 0.0f;
    }

    moby->animationBlend = 0.0f;
    moby->animationState = 0;
}


void MenuHero_MobyUpdateD(MobyInstance *moby)
{
    MenuHeroVars *vars = (MenuHeroVars *)moby->pVar;
    MobyInstance *source = vars->hero->sourceMoby;
    Mtx4 bone;

    if (moby->animationFlags & MOBY_ANIMATION_ENDED) {
        if ((int16_t)moby->oClass == 0x25F) {
            if (moby->updateId == 6) {
                if (--moby->state == 0) {
                    if (moby->animationId != 1)
                        MB_SetAnimation(moby, 1, 0, 10);
                }

                else if (moby->animationId != 6)
                    MB_SetAnimation(moby, 6, 0, 0);
            }

            else if (moby->animationId != 1)
                MB_SetAnimation(moby, 1, 0, 0);
        }

        else if (moby->animationId != 1)
            MB_SetAnimation(moby, 1, 0, 0);
    }

    MB_GetBoneTransformation(source, 5, &bone);
    CopyVec4Inline(&moby->pos, &bone.v3);
    FastMtx4Copy(&moby->transform, &bone);
    MB_NormalizeMtx3Columns(&moby->transform);
    PostUpdateMobyBsphere(moby);
}

void MenuHero_MobyUpdateE(MobyInstance *moby)
{
    MenuHeroVars *vars = (MenuHeroVars *)moby->pVar;
    MobyInstance *parent = vars->hero->sourceMoby;
    UpdateMobyAnimFrame(moby);
    PostUpdateMoby(moby);
    Mtx4 bone;
    MB_GetBoneTransformation(parent, (int16_t)moby->oClass == OCLASS_PERSUADER_407 ? 30 : 29, &bone);
    CopyVec4Inline(&moby->pos, &bone.v3);
    FastMtx4Copy(&moby->transform, &bone);
    MB_NormalizeMtx3Columns(&moby->transform);
    PostUpdateMobyBsphere(moby);
}

void MenuHero_MobyUpdateF(MobyInstance *moby)
{
    Vec4 positionOffset;
    Mtx3 rotationBasis;
    Vec4 angles;
    MobyInstance *sourceMoby;
    Mtx4 *basis;
    int32_t phaseIndex;
    float phase;
    float orbitAngle;
    float phaseAngle;
    float bobAngle;
    float doublePhase;
    float zero;

    sourceMoby = ((MenuHeroVars *)moby->pVar)->hero->sourceMoby;
    UpdateMobyAnimFrame(moby);
    PostUpdateMoby(moby);
    CopyVec4Inline(&moby->pos, &sourceMoby->pos);
    basis = &moby->transform;
    FastMtx4Copy(basis, &sourceMoby->transform);
    MB_NormalizeMtx3Columns(basis);
    moby->scale = moby->pClass->scale;
    if (moby->command < 3U)
        phaseIndex = (moby->command * 2) % 6;

    else
        phaseIndex = (moby->command * 2 + 1) % 6;

    orbitAngle = (((float)(gsFrame % 200) / FastIntToFloat(200)) * 6.28318f) - 3.14159f;
    phase = (float)phaseIndex;
    phaseAngle = ((phase * 6.28318f) / FastIntToFloat(6)) - 3.14159f;
    bobAngle = (((float)(gsFrame % 170) / FastIntToFloat(170)) * 6.28318f) - 3.14159f;
    doublePhase = (phase * 12.56636f) / FastIntToFloat(6);
    FastWrapRot(doublePhase);
    zero = 0.0f;
    orbitAngle = FastAddRots(orbitAngle, phaseAngle);
    bobAngle = FastAddRots(bobAngle, doublePhase);
    if (MenuDroneOffsets[moby->command] != zero) {
        OrganicDelt(&MenuDroneOffsets[moby->command], &MenuDroneVelocities[moby->command], zero, 1.0f, frameTimeSq * 6.0f, frameTime * 6.0f);
    }

    positionOffset.x = FastAngleSinF(orbitAngle);
    positionOffset.y = FastAngleCosF(orbitAngle);
    positionOffset.z = zero;
    positionOffset.z = FastAngleCosF(bobAngle) * 0.25f + 0.5f + MenuDroneOffsets[moby->command];
    FastVecMtx3Mult(&positionOffset, &positionOffset, &sourceMoby->transform);
    FastVec3Add(&moby->pos, &moby->pos, &positionOffset);

    FastVecZero(&angles);
    angles.z = FastAddRots(orbitAngle, 1.5707964f);
    FastEulerToMtx(&rotationBasis, &angles);
    FastMtx3Mult(&moby->transform, &rotationBasis, &moby->transform);
    PostUpdateMobyBsphere(moby);
}


MobyInstance *Menu_CreateMoby(int32_t oClass)
{
    if ((uint8_t)MobyClassLookup[oClass] == 0xFF)
        return 0;

    MobyInstance *moby = CreateMoby(oClass);

    if (moby != 0) {
        moby->updateDistance = 0xFF;
        moby->drawDistance = 0xFF;
        moby->state = 0;
        moby->drawn = 1;
        PostUpdateMoby(moby);
        SetMobyLights(moby, 0x202020, 14, 14, 0);

        if (moby->pClass->metalCount != 0)
            moby->metal = 0x18;
    }

    return moby;
}

MobyInstance *Menu_DeleteMoby(MobyInstance *moby)
{
    if (moby == 0)
        return 0;

    DeleteMoby(moby);
    moby->lights = worldUpdateTime;
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_UnlockLevelWidget);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00299188);

int32_t Spawn_Moby1957_HelpdeskLady(HelpdeskLadyWidget *widget)
{
    MobyInstance *moby = Menu_CreateMoby(OCLASS_HELPDESK_LADY_CREDITS);
    widget->state = 0;

    if (moby) {
        widget->moby = moby;
        moby->modeBits = 0;
        moby->pos.x = GameCamera.posX + 2.2f;
        moby->pos.y = GameCamera.posY + 0.0f;
        moby->pos.z = GameCamera.posZ + -1.6f;
        moby->rotation.z = 3.1415927f;
        moby->pUpdate = HelpdeskLady_MobyUpdate;
        HelpdeskLadyPreviewVars *vars = (HelpdeskLadyPreviewVars *)moby->pVar;
        vars->widget = widget;
        vars->unk_04 = 0;
        vars->unk_08 = 0;
    }

    else
        widget->state = HELPDESK_LADY_SETUP_FAILED;

    widget->streamBuffer = Menu_AllocStreamBuffer(MENU_STREAM_LARGE);
    if (!widget->streamBuffer)
        widget->state = HELPDESK_LADY_SETUP_FAILED;

    return 0;
}

int32_t GameComplete_OnExit(GameCompleteWidget *widget)
{
    MobyInstance **moby = widget->mobys;
    for (int32_t remaining = GAME_COMPLETE_MOBY_COUNT - 1; remaining >= 0; remaining--, moby++)
        *moby = Menu_DeleteMoby(*moby);
    widget->streamBuffer = Menu_FreeStreamBuffer(widget->streamBuffer);
    if ((uint32_t)((uint16_t)musicGlobals.speech.status - MUSIC_STATE_FINISHING) >= 2)
        musicGlobals.speech.status = MUSIC_STATE_STOPPING;
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", M1957_Update_GirlwadOnGameComplete);

void DrawMobyListProc(MobyInstance *moby, int32_t count);
enum { MENU_WIDGET_DRAW_COMPLETE = 4 };

int32_t GameComplete_Draw(GameCompleteWidget *widget)
{
    MobyInstance **moby = widget->mobys;

    for (int32_t remaining = GAME_COMPLETE_MOBY_COUNT - 1; remaining >= 0; --remaining, ++moby) {
        if (*moby)
            DrawMobyListProc(*moby, 1);
    }

    return MENU_WIDGET_DRAW_COMPLETE;
}

void HelpdeskLady_MobyUpdate(MobyInstance *moby)
{
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_InitStreamBuffers);

void *Menu_AllocStreamBuffer(int32_t large)
{
    for (int32_t bufferIndex = 0; bufferIndex < MENU_STREAM_BUFFER_COUNT; bufferIndex++) {
        if ((large ? MenuStreamBuffers[bufferIndex].flags ^ MENU_STREAM_LARGE : MenuStreamBuffers[bufferIndex].flags) & MENU_STREAM_LARGE)
            continue;

        if (MenuStreamBuffers[bufferIndex].data && !(MenuStreamBuffers[bufferIndex].flags & MENU_STREAM_BUSY)) {
            MenuStreamBuffers[bufferIndex].flags |= MENU_STREAM_BUSY;
            FastMemSet(MenuStreamBuffers[bufferIndex].data, 0xDEADBEEF, Menu_GetStreamBufferSize(MenuStreamBuffers[bufferIndex].data));
            return MenuStreamBuffers[bufferIndex].data;
        }
    }

    return 0;
}

void *Menu_FreeStreamBuffer(void *buffer)
{
    for (int32_t bufferIndex = 0; bufferIndex < MENU_STREAM_BUFFER_COUNT; bufferIndex++) {
        if (MenuStreamBuffers[bufferIndex].data == buffer && (MenuStreamBuffers[bufferIndex].flags & MENU_STREAM_BUSY)) {
            if (MenuStreamBuffers[bufferIndex].flags & MENU_STREAM_LOCKED) {
                MenuStreamBuffers[bufferIndex].flags ^= MENU_STREAM_LOCKED;
                if (PauseMenu.pendingBuffer) {
                    music_StopLoad();
                    PauseMenu.pendingBuffer = 0;
                }
            }
            MenuStreamBuffers[bufferIndex].flags &= ~MENU_STREAM_BUSY;
            return 0;
        }
    }
    return 0;
}

int32_t Menu_GetStreamBufferSize(void *data)
{
    MenuStreamBuffer *buffer = MenuStreamBuffers;

    for (int32_t slot = 0; slot < MENU_STREAM_BUFFER_COUNT; ++slot, ++buffer) {
        if (buffer->data == data) {
            return buffer->flags & MENU_STREAM_LARGE ? 0x4F000 : 0x11800;
        }
    }

    return -1;
}

int32_t Menu_LockStreamBuffer(void *data)
{
    for (int32_t index = 0; index < MENU_STREAM_BUFFER_COUNT; index++) {
        if (MenuStreamBuffers[index].data == data) {
            MenuStreamBuffers[index].flags |= MENU_STREAM_LOCKED;
            return 0;
        }
    }
    return 1;
}

int32_t Menu_UnlockStreamBuffer(void *data)
{
    for (int32_t index = 0; index < MENU_STREAM_BUFFER_COUNT; index++) {
        if (MenuStreamBuffers[index].data == data) {
            MenuStreamBuffers[index].flags &= ~MENU_STREAM_LOCKED;
            return 0;
        }
    }
    return 1;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", LoadMenuRatchetModel);

int32_t MenuHero_FreeResources(int32_t animation, int32_t triggerMode, int32_t delayFrames, int32_t itemIndex, int32_t itemAnimation, int32_t attachment0Class, int32_t attachment0Animation, int32_t attachment1Class, int32_t attachment1Animation, int32_t attachment2Class, int32_t attachment2Animation, int32_t firstResource, int32_t resourceCount)
{
    int32_t slot = MenuStreamLoadTimer;

    if (slot >= MENU_PREVIEW_REQUEST_COUNT)
        return -1;

    MenuStreamLoadTimer = slot + 1;

    MenuPreviewRequest *request = &MenuPreviewRequests[slot];
    request->status = 0;
    request->animation = animation;
    request->triggerMode = triggerMode;
    request->delayFrames = delayFrames;
    request->itemIndex = itemIndex;
    request->itemAnimation = itemAnimation;
    request->attachment0Class = attachment0Class;
    request->attachment0Animation = attachment0Animation;
    request->attachment1Class = attachment1Class;
    request->attachment1Animation = attachment1Animation;
    request->attachment2Class = attachment2Class;
    request->attachment2Animation = attachment2Animation;
    request->firstResource = firstResource;
    request->resourceCount = resourceCount;

    return 0;
}

int32_t MenuHero_LoadAnimSet(void)
{
    // Pops the first request by shifting the queue down.
    int32_t slot = 1;

    do {
        MenuPreviewRequests[slot - 1] = MenuPreviewRequests[slot];
        slot++;
    } while (slot < MENU_PREVIEW_REQUEST_COUNT);

    MenuStreamLoadTimer--;

    return 0;
}

int32_t Menu_StopStreamLoad(void)
{
    if (CdReadActive[0] && PauseMenu.pendingBuffer) {
        music_StopLoad();
        PauseMenu.pendingBuffer = 0;
    }
    MenuStreamLoadState = 0;
    MenuStreamLoadTimer = 0;
    return 0;
}

enum { MENU_SPRITE_LINE_SPACING = 16 };

void Menu_InitSpriteRect(FontWindow *window, MenuClipWidget *widget)
{
    window->win_top = 0;
    window->win_bot = widget->height;
    window->win_left = 0;
    window->win_right = widget->width;
    window->text_x = widget->width >> 1;
    window->text_y = widget->height >> 1;
    window->line_spacing = MENU_SPRITE_LINE_SPACING;
    window->flags = 0;
}

void MenuHero_SetupMobyList(void)
{
    for (int32_t resource = PauseMenu.firstAnimationResource; resource < PauseMenu.firstAnimationResource + PauseMenu.animationResourceCount; resource++) {
        MenuAnimationResource *entry = &MenuAnimationResources[resource];
        int32_t classIndex = (uint8_t)MobyClassLookup[entry->oClass];
        MobyClass *mobyClass = MobyClasses[classIndex];
        mobyClass->animations[entry->animation] = 0;
    }

    PauseMenu.animationResourceCount = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_StashImage);

void SaveGame_SaveMapState(char *buffer, int32_t slot)
{
    memcard_globals *card = &g_memcard;
    int32_t saving = 1;

    sceCdReadClock(&LastSaveTime);
    sceScfGetLocalTimefromRTC(&LastSaveTime);
    map_SaveLevelObjectState();
    map_SaveRevealMask(&MapRevealMasks[Level * MAP_REVEAL_MASK_SIZE]);
    memcard_MakeWholeSave(buffer);
    card->autosave = saving;
    card->addr = buffer;
    card->memcards[0].saveslot = slot;
    card->useslot = 0;

    if (card->nextstage < 0) {
        card->nextslot = 0;
        card->nextstage = MC_STAGE_WRITE_WHOLE_SAVE;
    }
}

void SaveGame_Write(char *buffer, int32_t slot)
{
    memcard_ResetGame();
    sceCdReadClock(&LastSaveTime);
    sceScfGetLocalTimefromRTC(&LastSaveTime);
    memcard_MakeWholeSave(buffer);
    g_memcard.useslot = 0;
    g_memcard.memcards[0].saveslot = slot;
    g_memcard.memcards[0].info[slot].level = 0;
    g_memcard.autosave = 1;
    g_memcard.addr = buffer;
    if (g_memcard.nextstage < 0) {
        g_memcard.nextslot = 0;
        g_memcard.nextstage = MC_STAGE_WRITE_WHOLE_SAVE;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", PrepareChallengeModeSave);

void Respawn_IncCounter(void)
{
    int32_t previousTime = ElapsedTime;
    if (!FrameOverrun) {
        int32_t period = 50;
        int32_t nextTime = previousTime + 1;
        ElapsedTime = nextTime;
        if (nextTime % period == 0 && videoModePal)
            ElapsedTime = previousTime + 11;
    }
}

void BeginMenu_InitHudTables(void)
{
    int32_t hasSkillPoints15 = MB_CountSkillPoints() >= 15;
    int32_t hasSkillPoints30 = MB_CountSkillPoints() >= 30;
    int32_t hasGoldWeapons10 = MB_CountGoldWeapons() >= 10;

    HudTableItems[5].action = hasSkillPoints15 ? MENU_ITEM_OPEN_PAGE : MENU_ITEM_BACK_SOUND;
    HudTableItems[6].action = hasSkillPoints30 ? MENU_ITEM_OPEN_PAGE : MENU_ITEM_BACK_SOUND;
    HudTableItems[7].action = hasGoldWeapons10 ? MENU_ITEM_CLOSE_6 : MENU_ITEM_BACK_SOUND;
    HudTableItems[8].action = hasGoldWeapons10 ? MENU_ITEM_OPEN_PAGE : MENU_ITEM_BACK_SOUND;
    HudTableTexts.unlockTexts[0] = hasSkillPoints15 ? 0x4FD3 : 0x4FD9;
    HudTableTexts.unlockTexts[1] = hasSkillPoints30 ? 0x4FD4 : 0x4FDA;
    HudTableTexts.unlockTexts[2] = hasGoldWeapons10 ? 0x4FD7 : 0x4FDB;
    HudTableTexts.unlockTexts[3] = hasGoldWeapons10 ? 0x4FD8 : 0x4FDB;
}
