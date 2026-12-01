#include "common.h"
#include "hero.h"
#include "vuchain.h"
#include "fastfunc.h"
#include "hud.h"
#include "hero.h"
#include "libc.h"
#include "font.h"

int AmmoHudClearDelay = 0;

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", hud_InitBanks);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_LoadBankData);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_SetupBank);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_ClearBank);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_UploadBankIcons);


void HudHeap_Reset(void)
{
    unsigned char *base = MemSlots.hudHeap;
    HudState.heapCursor = base;
    HudState.heapEnd = base + HUD_HEAP_SIZE;
}

void *HudHeap_Alloc(int size)
{
    if (!HudState.heapCursor)
        HudHeap_Reset();

    unsigned char *end = HudState.heapEnd;
    unsigned char *allocation = HudState.heapCursor;
    if (end - allocation < size)
        return 0;

    size = (size + 15) & ~15u;
    HudState.heapCursor = allocation + size;
    return allocation;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_SwapMobyBank);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", RegisterHUDCallback);

void HudEntry_Restore(HudEntry *entry)
{
    HudEntry_SetIcon(entry, entry->registeredIcon);

    entry->flags = entry->registeredFlags;
    entry->update = entry->registeredUpdate;
    entry->draw = entry->registeredDraw;
    entry->value = entry->registeredValue;
    entry->maximum = entry->registeredMaximum;
    entry->init = entry->registeredInit;
    if (entry->init)
        entry->init(entry);

    entry->locked = 0;
}

void Hud_UnregisterById(void)
{
    for (int entryIndex = 0; entryIndex < HUD_ENTRY_COUNT; entryIndex++) {
        RegisterHUDCallback(entryIndex, 0xFFFF, 0, 0, 0, 0, 1);
        HudEntries[entryIndex].timer = 0;
        HudEntries[entryIndex].slide = -6;
        HudEntry_Restore(&HudEntries[entryIndex]);
    }
}

enum { HUD_NO_ICON = 0xFFFF };

int Hud_SetEntryIconById(int handle)
{
    int slot = 0;
    while (slot < HUD_ENTRY_COUNT && HudEntries[slot].id != handle)
        ++slot;

    if (slot < HUD_ENTRY_COUNT) {
        RegisterHUDCallback(slot, HUD_NO_ICON, 0, 0, 0, 0, 0);
        return 1;
    }

    return 0;
}

int Hero_FindHudEntry(int id);

void HudEntry_SetIcon(HudEntry *entry, unsigned int id)
{
    int index = Hero_FindHudEntry(id);
    unsigned short iconId = HudState.icons[index].id;

    entry->iconTableIndex = index;
    entry->iconId = iconId;
    entry->iconBaseIndex = HudState.icons[index].baseIndex;
    entry->iconVariantCount = HudState.icons[index].variantCount;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_0024B088);

void Hud_SetEntryValueById(int id, int value)
{
    int index;
    for (index = 0; index < HUD_ENTRY_COUNT && HudEntries[index].id != id; index++)
        ;
    if (index < HUD_ENTRY_COUNT) {
        HudEntries[index].registeredFlags = value;
        if (!HudEntries[index].locked)
            HudEntries[index].flags = value;
    }
}

int HudEntry_ApplyAlignment(HudEntry *entry, int *x, int *y)
{
    int width = entry->width;
    int height = entry->height;
    if (!(entry->alignFlags & HUD_ALIGN_TOP)) {
        if (!(entry->alignFlags & HUD_ALIGN_BOTTOM))
            *y -= height >> 1;
    }
    if (!(entry->alignFlags & HUD_ALIGN_LEFT)) {
        if (entry->alignFlags & HUD_ALIGN_RIGHT)
            *x -= width;
        else
            *x -= width >> 1;
    }
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudEntry_GetSlideOffset);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudEntry_CalcNumberSize);

void HudEntry_CalcNumberSize(HudEntry *entry);

void HudEntry_InitCounter(HudEntry *entry)
{
    int timer = FastScaleRoundInt(180) + 30;
    entry->offsetX = 0;
    entry->offsetY = 0;
    entry->timer = timer;
    HudEntry_CalcNumberSize(entry);
}

void HudEntry_InitCounter32(HudEntry *entry)
{
    int timer = FastScaleRoundInt(180) + 30;
    entry->offsetX = 0;
    entry->offsetY = 0;
    entry->timer = timer;
    entry->width = 32;
    entry->height = 32;
    HudEntry_CalcNumberSize(entry);
}

TEXT_PADDING(0, 0);

int Hud_SetEntryMinValueById(int id, int frames)
{
    int index;
    for (index = 0; index < HUD_ENTRY_COUNT && HudEntries[index].id != id; index++)
        ;
    if (index < HUD_ENTRY_COUNT && !HudEntries[index].locked) {
        HudEntry *entry = &HudEntries[index];
        entry->timer = frames < entry->timer ? entry->timer : frames;
        return 0;
    }
    return 1;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudEntry_UpdateCounter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudEntry_UpdateCounterSlide);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_0024B8F8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", OxygenHud_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", DrawOxygenMeter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudBubbles_Init);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Moby185Hud_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_Moby185Meter);

void HudEntry_InitCounterSlide(HudEntry *entry)
{
    int timer = FastScaleRoundInt(10) + 30;
    entry->offsetX = 0;
    entry->offsetY = 0;
    entry->timer = timer;
    entry->width = 32;
    entry->height = 32;
    HudEntry_CalcNumberSize(entry);
}

void HudEntry_UpdateCounter(HudEntry *entry);

void HudEntry_UpdateCounterWrap(HudEntry *entry)
{
    HudEntry_UpdateCounter(entry);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_PromptMsg);

void GetHelpLen(char *text)
{
    if (strlen(text) < 80)
        strcpy(PromptMessageText, "(Message too long)");
    strcpy(PromptMessageText, text);
}

void HudEntry_InitCounter(HudEntry *entry);

void Hud_GetTexIndex(HudEntry *entry)
{
    HudEntry_InitCounter(entry);
}

void Moby849Hud_Update(HudEntry *entry)
{
    HudEntry_UpdateCounter(entry);
    if (GoldSuckCannon)
        entry->maximum = 10;
    else
        entry->maximum = 5;
    if (Hero.items[0].itemId == ITEM_SUCK_CANNON && !Hero.type)
        entry->timer = FastScaleRoundInt(120) + 30;
    else if (entry->timer > 30)
        entry->timer = 30;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_Moby849Meter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", QuickSelectHud_Init);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", UpdateQuickSelect);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_QuickSelectHud);

TEXT_PADDING(0x27BD0120, 0x00000000, 0x27BD0070, 0x00000000);
void HudEntry_InitNanotech(HudEntry *entry)
{
    entry->timer = FastScaleRoundInt(180) + 30;
    entry->width = 64;
    entry->height = 64;
    entry->offsetX = 32;
    entry->offsetY = 0;
    HudEntry_CalcNumberSize(entry);
    entry->counter = &NanotechHudCount;
    NanotechHudActive = 1;
    NanotechHudCount = 0;
    NanotechHudPrevious = 0;
    NanotechHudTimer = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudEntry_DrawIcon);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_NanotechUI);

extern short BoltHudCounter;

void Hud_DrawTexQuadUV_Fixed(HudEntry *entry)
{
    HudEntry_RoundFixed(entry);
    entry->counter = &BoltHudCounter;
    BoltHudCounter = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", BoltHud_Update);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_BoltCountUI);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_0024EE00);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_MetalDetectorHud);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawTextBox);

void HudEntry_RoundFixed(HudEntry *entry)
{
    entry->timer = FastScaleRoundInt(120) + 30;
    entry->width = 32;
    entry->height = 32;
    HudEntry_CalcNumberSize(entry);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_AmmoCounter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_0024F6A0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudIcon_GetAnimFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_ResetAllEntries);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_RegisterGameplayEntries);

void Hud_ClearAmmoEntry(void)
{
    Hud_UnregisterById();
    AmmoHudClearDelay = 1;
    AmmoHudHandle = -1;
    AmmoHudState = 0;
}

void HudStub(void)
{
    if (AmmoHudClearDelay)
        AmmoHudClearDelay--;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", DrawGameplayHud);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawTexQuadOffset);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudTex_GetFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudTex_Bind);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawTexQuad);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawFlatOverlay);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawTexHeaderQuad);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawEffectTexQuad);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawTexQuadUV);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawTexQuadF);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawTexQuad4Pt);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawRotatedSprite16);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawEffectTexQuadUV);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudTex_BuildUploadPacket);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawFlatRect);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawFlatRectFixed);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawFlatRect4Col);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_002519B8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_00251AA8);

void Hud_DrawTextBoxFrame(int x, int y, int width, int height, int alpha)
{
    int middle = HudTex_GetFrame(0x7580, 0);
    int border = HudTex_GetFrame(0x7580, 1);
    Hud_DrawTexQuad(border, x, y, 32, height, alpha);
    Hud_DrawTexQuad(middle, x + 32, y, width - 64, height, alpha);
    x += width;
    Hud_DrawTexHeaderQuad(border, x - 32, y, 32, height, alpha);
}

void Hud_DrawTextBoxCentered(int x, int y, int color, char *text)
{
    int alpha = color >> 24;
    if (alpha > 80)
        alpha = 80;
    int shadow = color & 0xff000000;
    int left = FontPrintCenterLarge(x + 1, y + 1, (unsigned long)shadow, text, -1) - 32;
    Hud_DrawTextBoxFrame(left, y - 8, (x - left) * 2, 32, alpha);
    FontPrintCenterLarge(x, y, (unsigned long)color, text, -1);
}
