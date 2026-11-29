#include "common.h"
#include "font.h"
#include "gsregs.h"
#include "vuchain.h"
#include "fastfunc.h"
#include "moby.h"
#include "pause.h"
#include "draw.h"
#include "help.h"
#include "mobyutil.h"
#include "gameglobals.h"

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", LoadHudSeqs);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ResetMenuCamera);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", BeginMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", FrontEnd_UpdateMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", FrontEnd_InitMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", UpdatePause);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", FrontEnd_DrawMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028D768);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", HudTableHandleExit);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", IconList_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", IconList_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DBB8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", BuildCheatsList);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD10);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD18);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD20);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawHudTables);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", UpdatePauseMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawPauseStrings);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", GetMenuFadeColor);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028F1B0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuButton_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028F7A0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MapPage_OnExit);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MapPage_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Missions_OnEnter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Missions_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SlotConfig_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002903D0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00290468);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002904A0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002904D0);

void Menu_InitStreamBuffers(int reset);

int MenuText_OnEnterResetBuffers(void)
{
    Menu_InitStreamBuffers(1);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00290508);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SoundOptions_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawSoundOptionsFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00290B70);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00290BF8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MusicWidget_OnEnter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MusicWidget_OnExit);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MusicWidget_Update);

int DrawSkillPointsFrame(MenuScreen *menu) {
    enum {
        MENU_LIST_FONT_TEXTURE_NORMAL = 1,
        MENU_LIST_FONT_TEXTURE_SMALL = 2,
        MENU_LIST_FONT_TEXTURE_LARGE = 3
    };
    int                  font_size;
    int                  font_kind;
    int                  focused;
    unsigned char        *font;
    int                  item_count;
    MenuTextItem *item_count_cursor;
    int                  row_height;
    unsigned long        glyph_texture;
    int                  rowIndex;
    int                  selected;
    int                  enabled;
    int                  color;
    char                *text;
    int                  row_bottom;
    int                  y;

    font_size = 12;
    font_kind = MENU_LIST_FONT_TEXTURE_NORMAL;
    font = FontNormalMetrics;
    focused = PauseMenu.current->focus == menu;
    if (menu->data.list.flags & 4) {
        font_size = 14;
        font_kind = MENU_LIST_FONT_TEXTURE_LARGE;
        font = FontLargeMetrics;
    }
    if (menu->data.list.flags & 8) {
        font_size = 10;
        font_kind = MENU_LIST_FONT_TEXTURE_SMALL;
        font = FontSmallMetrics;
    }
    VU1_addGSregister(0x42, 0x44);
    VU1_addGSregister(0x47, 0x2004B);
    FlipAndExploreTimersVU1(0);

    item_count = 0;
    item_count_cursor = menu->data.list.items;
    while (item_count_cursor->text != 0) {
        item_count_cursor++;
        item_count++;
    }
    if (menu->data.list.flags & 0x10) {
        row_height = font_size + 3;
    } else {
        row_height = menu->height / (item_count + 1);
    }
    y = row_height - font_size / 2;
    {
        FontWindow box = {4,
                                 menu->height - 4,
                                 0,
                                 menu->width - 2,
                                 0,
                                 y - menu->data.list.scroll,
                                 0,
                                 0,
                                 font_size + 2};

        glyph_texture = FontSet(font_kind);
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
            FontPrintWindow(&box, color, text, -1, glyph_texture, font);
            if (selected) {
                EnableFontColors();
            }
            if (menu->data.list.flags & 0x200) {
                DrawFlatOverlay(0xF, box.text_y + 9, SkillPointFlags[rowIndex] != 0);
            }
            if (menu->data.list.flags & 0x800) {
                DrawFlatOverlay(
                    0xF, box.text_y + 9, gameLanguage == menu->data.list.items[rowIndex].param.value);
            }
            box.text_y += box.max_height;
            if (menu->data.list.items[rowIndex].subtext != 0) {
                text = msg_string(menu->data.list.items[rowIndex].subtext);
                box.text_x = 0x14;
                FontPrintWindow(&box, color, text, -1, glyph_texture, font);
                box.text_y += row_height;
            }
            box.text_y += 8;
            if (!(menu->data.list.flags & 0x10000) && selected) {
                row_bottom = box.text_y + box.max_height;
                if (box.win_bot < row_bottom) {
                    if (menu->data.list.flags & 0x8000) {
                        menu->data.list.scroll += row_bottom - box.win_bot;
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00291930);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00291938);

MobyInstance *Menu_DeleteMoby(MobyInstance *moby);

int ItemView_OnExit(ItemViewWidget *widget)
{
    widget->moby = Menu_DeleteMoby(widget->moby);
    widget->otherMoby = Menu_DeleteMoby(widget->moby);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ItemView_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ItemView_Draw);

void ItemView_SpinMobyUpdate(MobyInstance *moby)
{
    moby->rotation.z = FastAddRots(moby->rotation.z, 0.01f);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", WeaponView_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", WeaponView_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", WeaponView_MobyUpdate);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002921D0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", PlanetInfo_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", GoldBoltWidget_SpawnMoby);

MobyInstance *Menu_DeleteMoby(MobyInstance *moby);

int GoldBoltWidget_DeleteMoby(GoldBoltWidget *widget)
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ItemInfo_DrawCost);

void DrawMapFrame(void);
enum { MAP_ALPHA_BLEND = 0x44, MAP_DRAW_RESULT = 8 };

int MapPage_Draw(void)
{
    VU1_addGSregister(GS_REG_ALPHA_1, MAP_ALPHA_BLEND);
    VU1_addGSregister(GS_REG_TEST_1, GS_TEST_ATE | GS_TEST_ATST_GEQUAL);

    DrawMapFrame();
    return MAP_DRAW_RESULT;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MapMenu_DrawOptions);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ExitSelectPrompt_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawMissionsFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawFlatOverlay);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ImageWidget_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ImageWidget_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ImageWidget_OnEnter);

void *Menu_FreeStreamBuffer(void *buffer);

int ImageWidget_OnExit(ImageWidget *widget)
{
    widget->streamBuffers[0] = Menu_FreeStreamBuffer(widget->streamBuffers[0]);
    widget->streamBuffers[1] = Menu_FreeStreamBuffer(widget->streamBuffers[1]);

    widget->unk_50 = -1;
    widget->unk_54 = -1;
    widget->image = -1;
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", UpdateOptionsMenus);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ImageWidget_DrawWithText);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", HelpControls_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", HelpControls_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MapPage_DrawOverlay);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SlotConfig_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ConfirmDialog_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ConfirmDialog_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", CameraSettings_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawCameraSettingsFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295000);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", GoldWeapons_OnEnter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295200);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295208);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295310);

void DrawGalaxyMap(int left, int right, int top, int bottom);
enum { MENU_WIDGET_DRAW_CLIPPED = 2 };

int Menu_SetClipRect(MenuClipWidget *widget)
{
    DrawGalaxyMap(widget->x, widget->x + widget->width, widget->y, widget->y + widget->height);
    return MENU_WIDGET_DRAW_CLIPPED;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", PlanetSelect_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MessageBox_OnEnter);

int MessageBox_OnExit(MessageBoxWidget *widget)
{
    widget->streamBuffer = Menu_FreeStreamBuffer(widget->streamBuffer);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002954C0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MessageBox_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295730);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuCycle30_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuCycle12_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuIconText_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", LevelFilter_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ShowScreenAfterDrekDefeat);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295DE0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SecretMenu_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SecretMenu_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawUnusedCompletedGameFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Draw_GameCompletedFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SaveSlotInfo_Draw);

void *Menu_AllocStreamBuffer(int flags);

int SaveLoad_OnEnter(SaveLoadWidget *widget)
{
    Menu_InitStreamBuffers(1);
    widget->streamBuffer = Menu_AllocStreamBuffer(0);
    widget->unk_4C = 0;

    return 0;
}

int SaveLoad_OnExit(SaveLoadWidget *widget)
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", UpdateAfterEquipGadget);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00298568);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00298570);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_MobyUpdateA);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_MobyUpdateB);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_MobyUpdateC);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_MobyUpdateD);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_MobyUpdateE);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_MobyUpdateF);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_CreateMoby);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_DeleteMoby);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_UnlockLevelWidget);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00299188);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Spawn_Moby1957_HelpdeskLady);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", GameComplete_OnExit);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", M1957_Update_GirlwadOnGameComplete);

void DrawMobyListProc(MobyInstance *moby, int count);
enum { MENU_WIDGET_DRAW_COMPLETE = 4 };

int GameComplete_Draw(GameCompleteWidget *widget)
{
    MobyInstance **moby = widget->mobys;

    for (int remaining = GAME_COMPLETE_MOBY_COUNT - 1; remaining >= 0; --remaining, ++moby) {
        if (*moby)
            DrawMobyListProc(*moby, 1);
    }

    return MENU_WIDGET_DRAW_COMPLETE;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002996C0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_InitStreamBuffers);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_AllocStreamBuffer);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_FreeStreamBuffer);

int Menu_GetStreamBufferSize(void *data)
{
    MenuStreamBuffer *buffer = MenuStreamBuffers;

    for (int slot = 0; slot < MENU_STREAM_BUFFER_COUNT; ++slot, ++buffer) {
        if (buffer->data == data) {
            return buffer->flags & MENU_STREAM_LARGE ? 0x4F000 : 0x11800;
        }
    }

    return -1;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_LockStreamBuffer);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_UnlockStreamBuffer);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", LoadMenuRatchetModel);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_FreeResources);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_LoadAnimSet);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_StopStreamLoad);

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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_SetupMobyList);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_StashImage);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SaveGame_SaveMapState);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SaveGame_Write);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", PrepareChallengeModeSave);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Respawn_IncCounter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", BeginMenu_InitHudTables);
