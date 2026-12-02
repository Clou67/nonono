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
#include "camera.h"
#include "mathfunc_inline.h"
#include "draw.h"
#include "help.h"
#include "helpstrings.h"
#include "hero.h"
#include "music.h"
#include "mobyutil.h"
#include "gameglobals.h"
#include "memcard.h"
#include "sound.h"
#include "hud.h"

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", LoadHudSeqs);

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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", FrontEnd_UpdateMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", FrontEnd_InitMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", UpdatePause);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", FrontEnd_DrawMenu);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028D768);

int HudTableHandleExit(MenuScreen *screen)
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", IconList_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", IconList_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DBB8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", BuildCheatsList);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD10);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD18);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_0028DD20);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", DrawHudTables);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", UpdatePauseMenu);

int MenuMapMarkerColor = 0x80100808;
int MenuFadeFrames = 10;
int FontShadowX = 2;
int FontShadowY = 2;

int DrawPauseStrings(MenuScreen *menu) {
    int                  focused;
    unsigned char        *glyphs;
    int                  font_texture_index;
    int                  row_height;
    int                  half_width;
    int                  maximum_text_width;
    int                  selection_index;
    int                  font_height;
    int                  entry_count;
    MenuTextItem *entry_count_cursor;
    MenuTextItem *scan_entry;
    int                  entry_index;
    int                  selected_entry;
    int                  enabled;
    int                  color;
    char                *text_id;
    char                *secondary_text;
    int                  x;
    int                  y;
    int                  text_width;
    int                  flags;
    int                  menu_width;
    MenuTextItem *selected_item;
    int                  shadow_y;
    int                  shadow_x;
    font_height = 12;
    font_texture_index = 1;
    glyphs = FontNormalMetrics;
    focused = PauseMenu.current->focus == menu;
    if (menu->data.list.flags & 4) {
        font_height = 14;
        font_texture_index = 3;
        glyphs = FontLargeMetrics;
    }
    if (menu->data.list.flags & 8) {
        font_height = 10;
        font_texture_index = 2;
        glyphs = FontSmallMetrics;
    }
    VU1_addGSregister(0x42, 0x44);
    VU1_addGSregister(0x47, 0x2004B);
    FlipAndExploreTimersVU1(0);
    entry_count = 0;
    entry_count_cursor = menu->data.list.items;
    while (entry_count_cursor->text != 0) {
        entry_count_cursor++;
        entry_count++;
    }

    if (menu->data.list.flags & 0x10) {
        row_height = font_height + 3;
    } else {
        row_height = menu->height / (entry_count + 1);
    }
    half_width = menu->width >> 1;
    maximum_text_width = 0;
    y = (row_height - (font_height / 2)) - 1;
    if (menu->data.list.flags & 0x4000) {
        scan_entry = menu->data.list.items;
        if (scan_entry[0].text != 0) {
            entry_index = 0;
            selection_index = 0;
            do {
                text_width = FontLenWithTable(
                    msg_string(scan_entry[entry_index].text), -1, glyphs);
                entry_index++;
                selection_index++;
                maximum_text_width =
                    (maximum_text_width < text_width) ? (text_width) : (maximum_text_width);
                scan_entry = menu->data.list.items;
            } while (menu->data.list.items[selection_index].text != 0);
        }
    }
    flags = menu->data.list.flags;
    menu_width = menu->width;
    if (flags & 0x20000) {
        if (menu_width < (maximum_text_width + 6)) {
            if (!(flags & 8)) {
                menu->data.list.flags = flags | 8;
                return 1;
            }
        }
    }
    entry_index = (selection_index = 0);
    maximum_text_width = (menu_width < maximum_text_width) ? (menu_width) : (maximum_text_width);
    if (menu->data.list.items[0].text != 0) {
        do {
            selected_entry = 0;
            if (focused) {
                selected_entry = menu->data.list.selected == selection_index;
            }
            selected_item = (MenuTextItem *)((unsigned int)(entry_index * sizeof(MenuTextItem)) + (unsigned int)menu->data.list.items);
            enabled = selected_item->action != 0;
            if (menu->data.list.flags & 2) {
                color = 0x80FFA888;
            } else if (selected_entry) {
                if (enabled) {
                    goto fadeTimer;
                }
                color = 0x80006060;
            } else if (enabled) {
            fadeTimer:
                color = GetMenuFadeColor(selected_item->fadeTimer, -1, -1);

            } else {
                color = 0x80303030;
            }
            text_id = msg_string(menu->data.list.items[entry_index].text);
            if (menu->data.list.items[entry_index].action == 2) {
                text_id = msg_string(HELP_STR_0x4F54);
            }
            x = half_width - (FontLenWithTable(text_id, -1, glyphs) >> 1);
            if (menu->data.list.flags & 0x40) {
                x = 4;
            } else if (menu->data.list.flags & 0x4000) {
                x = half_width - (maximum_text_width >> 1);
            }
            DisableFontColors();
            FontPrint(x + FontShadowX,
                       y + FontShadowY,
                       0x80000000L,
                       text_id,
                       -1,
                       FontSet(font_texture_index),
                       glyphs);
            EnableFontColors();
            if (menu->data.list.flags & 0x80) {
                DisableFontColors();
            }
            FontPrint(x, y, color, text_id, -1, FontSet(font_texture_index), glyphs);
            y += row_height;
            if (menu->data.list.items[entry_index].subtext != 0) {
                DisableFontColors();
                shadow_x = x + FontShadowX;
                shadow_y = y + FontShadowY;
                secondary_text = msg_string(menu->data.list.items[entry_index].subtext);
                FontPrint(shadow_x,
                           shadow_y,
                           0x80000000L,
                           secondary_text,
                           -1,
                           FontSet(font_texture_index),
                           glyphs);
                if (!(menu->data.list.flags & 0x80)) {
                    EnableFontColors();
                }
                FontPrint(x,
                           y,
                           color,
                           msg_string(menu->data.list.items[entry_index].subtext),
                           -1,
                           FontSet(font_texture_index),
                           glyphs);
                y += row_height;
            }
            if (menu->data.list.flags & 0x80) {
                EnableFontColors();
            }
            entry_index++;
            selection_index++;
        } while (menu->data.list.items[entry_index].text != 0);
    }
    FinalizeVU1FramePacketChain();
    return 2;
}

int GetMenuFadeColor(int timer, int first, int second)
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

int MusicWidget_OnExit(MusicWidget *widget)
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

int WeaponView_Draw(ItemViewWidget *widget)
{
    MenuScreen *menu = PauseMenu.current->focus;
    int item = menu->data.weapons.items[menu->data.weapons.selected].item;
    if (!UnlockableItems[item])
        return 0;
    if (widget->moby)
        DrawMobyListProc(widget->moby, 1);
    if (widget->otherMoby)
        DrawMobyListProc(widget->otherMoby, 1);
    return 8;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", WeaponView_MobyUpdate);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002921D0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", PlanetInfo_Draw);

int GoldBoltWidget_SpawnMoby(GoldBoltWidget *widget)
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

int ExitSelectPrompt_Draw(void)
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

void DrawFlatOverlay(int x, int y, int selected)
{
    Hud_DrawFlatRectFixed(x - 5, y - 5, x + 5, y + 5, 0x80FFA888UL, 0);
    Hud_DrawFlatRectFixed(x - 4, y - 4, x + 4, y + 4, MenuMapMarkerColor, 0);
    if (selected)
        Hud_DrawTexQuad(HudTex_GetFrame(0xE99E, 1), x - 13, y - 18, 30, 30, 0x80);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ImageWidget_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", ImageWidget_Draw);

int ImageWidget_OnEnter(ImageWidget *widget)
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

unsigned long QueuePifLoad(PifHeader *pif);
int HelpControls_Draw(ImageWidget *widget)
{
    if (widget->image < 4)
        return 0;
    unsigned long color = 0x80808080UL;
    FlipAndExploreTimersVU1(0);
    unsigned long tex0 = QueuePifLoad((PifHeader *)widget->streamBuffers[0]);
    DrawSprite(0, 0, 256, 256, 0, 0, 256, 256, color, tex0);
    tex0 = QueuePifLoad((PifHeader *)widget->streamBuffers[1]);
    DrawSprite(256, 0, 256, 256, 0, 0, 256, 256, color, tex0);
    FinalizeVU1FramePacketChain();
    return 8;
}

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

int MessageBox_OnEnter(MessageBoxWidget *widget)
{
    PauseMenu.current->confirmed = 0;
    widget->streamBuffer = Menu_AllocStreamBuffer(0);
    return 0;
}

int MessageBox_OnExit(MessageBoxWidget *widget)
{
    widget->streamBuffer = Menu_FreeStreamBuffer(widget->streamBuffer);
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_002954C0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MessageBox_Draw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00295730);

int MenuCycle30_Update(MenuCycle30Widget *widget)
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
    int old = widget->selected;
    if (padState.bitsOn & PAD_CROSS)
        widget->selected = (old + 1) % 30;
    else if (padState.bitsOn & PAD_CIRCLE)
        widget->selected = (old + 29) % 30;
    if (widget->selected != old)
        sound_PlayMobySound(1, 0x11, widget->moby);
    return 0;
}

int MenuCycle12_Update(MenuCycle12Widget *widget)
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

void MenuHero_MobyUpdateE(MobyInstance *moby)
{
    MenuAttachmentVars *vars = (MenuAttachmentVars *)moby->pVar;
    MobyInstance *parent = vars->owner->moby;
    UpdateMobyAnimFrame(moby);
    PostUpdateMoby(moby);
    Mtx4 bone;
    MB_GetBoneTransformation(parent, (short)moby->oClass == OCLASS_PERSUADER_407 ? 30 : 29, &bone);
    CopyVec4Inline(&moby->pos, &bone.v3);
    FastMtx4Copy(&moby->transform, &bone);
    MB_NormalizeMtx3Columns(&moby->transform);
    PostUpdateMobyBsphere(moby);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_MobyUpdateF);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_CreateMoby);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_DeleteMoby);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_UnlockLevelWidget);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", func_00299188);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Spawn_Moby1957_HelpdeskLady);

int GameComplete_OnExit(GameCompleteWidget *widget)
{
    MobyInstance **moby = widget->mobys;
    for (int remaining = GAME_COMPLETE_MOBY_COUNT - 1; remaining >= 0; remaining--, moby++)
        *moby = Menu_DeleteMoby(*moby);
    widget->streamBuffer = Menu_FreeStreamBuffer(widget->streamBuffer);
    if ((unsigned int)((unsigned short)musicGlobals.speech.status - MUSIC_STATE_FINISHING) >= 2)
        musicGlobals.speech.status = MUSIC_STATE_STOPPING;
    return 0;
}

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

void *Menu_AllocStreamBuffer(int large)
{
    for (int bufferIndex = 0; bufferIndex < MENU_STREAM_BUFFER_COUNT; bufferIndex++) {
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
    for (int i = 0; i < MENU_STREAM_BUFFER_COUNT; i++) {
        if (MenuStreamBuffers[i].data == buffer && (MenuStreamBuffers[i].flags & MENU_STREAM_BUSY)) {
            if (MenuStreamBuffers[i].flags & MENU_STREAM_LOCKED) {
                MenuStreamBuffers[i].flags ^= MENU_STREAM_LOCKED;
                if (PauseMenu.pendingBuffer) {
                    music_StopLoad();
                    PauseMenu.pendingBuffer = 0;
                }
            }
            MenuStreamBuffers[i].flags &= ~MENU_STREAM_BUSY;
            return 0;
        }
    }
    return 0;
}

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

int Menu_LockStreamBuffer(void *data)
{
    for (int index = 0; index < MENU_STREAM_BUFFER_COUNT; index++) {
        if (MenuStreamBuffers[index].data == data) {
            MenuStreamBuffers[index].flags |= MENU_STREAM_LOCKED;
            return 0;
        }
    }
    return 1;
}

int Menu_UnlockStreamBuffer(void *data)
{
    for (int index = 0; index < MENU_STREAM_BUFFER_COUNT; index++) {
        if (MenuStreamBuffers[index].data == data) {
            MenuStreamBuffers[index].flags &= ~MENU_STREAM_LOCKED;
            return 0;
        }
    }
    return 1;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", LoadMenuRatchetModel);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_FreeResources);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_LoadAnimSet);

int Menu_StopStreamLoad(void)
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", MenuHero_SetupMobyList);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", Menu_StashImage);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", SaveGame_SaveMapState);

void SaveGame_Write(char *buffer, int slot)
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
    int previousTime = ElapsedTime;
    if (!FrameOverrun) {
        int period = 50;
        int nextTime = previousTime + 1;
        ElapsedTime = nextTime;
        if (nextTime % period == 0 && videoModePal)
            ElapsedTime = previousTime + 11;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/pause", BeginMenu_InitHudTables);
