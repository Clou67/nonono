#include "stdint.h"
#include "common.h"
#include "hero.h"
#include "vuchain.h"
#include "fastfunc.h"
#include "hud.h"
#include "hero.h"
#include "libc.h"
#include "font.h"
#include "npc.h"
#include "gameglobals.h"
#include "pad.h"
#include "draw.h"
#include "loaders.h"
#include "mobyutil.h"
#include "help.h"

// Words of hud.cpp's .sdata that only the functions not yet decompiled use: strings and tuning values.
int32_t HudSdata15F6F8[8] __attribute__((section(".sdata"))) = {
    0x00000002, 0x00000003, 0x00000004, 0x00000005, 0x7F800000, 0x00000000, 0x00000000, 0x00000000
};
// Size of the quick-select wheel's backdrop and where its centre sits in it.
int32_t QuickSelectWidth = 210;
int32_t QuickSelectHeight = 200;
int32_t QuickSelectCenterX = 105;
int32_t QuickSelectCenterY = 100;
int32_t HudMobyBank = 0;

int32_t HudSelectorMode = 0;

int32_t HudSdata15F730[2] __attribute__((section(".sdata"))) = {0, 0};
HudSelectorSlot *QuickSelectSlotTables[4] = {QuickSelectSlots, 0, QuickSelectAlternateSlots, 0};
char HudSourceName[8] = "hud.cpp";
float OxygenBubbleSizeLarge = 6.0f;
float OxygenBubbleSizeMedium = 4.5f;
float OxygenBubbleSizeSmall = 3.0f;
int32_t OxygenBubbleBands = 6;
int32_t OxygenMeterWidth = 42;
int32_t OxygenMeterHeight = 192;
float OxygenMeterScaleX = 0.5f;
float OxygenMeterScaleY = 0.9f;
int32_t HudSdata15F770[4] __attribute__((section(".sdata"))) = {
    0x00000020, 0x00000000, 0x203A7325, 0x00006425
};

int32_t HudSelectorFadeLimit = 8;
float HudSelectorAngleOffset = 0.0f;
float HudSelectorEdgeFraction = 0.2f;

float QuickSelectRadius = 74.0f;
// Quick-select wheel text colours, each faded from the first to the second as the wheel opens.
uint32_t QuickSelectTitleColorFrom = 0x00FF8080;
uint32_t QuickSelectTitleColorTo = 0x80FF8080;
uint32_t QuickSelectShadowColorFrom = 0x00000000;
uint32_t QuickSelectShadowColorTo = 0x80000000;
uint32_t QuickSelectNoAmmoColorFrom = 0x004040FF;
uint32_t QuickSelectNoAmmoColorTo = 0x804040FF;
uint32_t QuickSelectAmmoColorFrom = 0x0040E020;
uint32_t QuickSelectAmmoColorTo = 0x8040E020;
int32_t QuickSelectPulseFrames = 30;
// Offset of the item name from the wheel's centre: with an ammo count, split over two lines, or on one line.
int32_t QuickSelectTitleAmmoY = -25;
int32_t QuickSelectTitleSplitY = -15;
int32_t QuickSelectTitleY = 0;
float QuickSelectDimAlpha = 0.5f;
float QuickSelectStretchX = 1.05f;
extern int32_t AmmoHudClearDelay;

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", hud_InitBanks);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_LoadBankData);

void Hud_SetupBank(int32_t bank, void *data)
{
    if (!Hud.header->bankData[bank]) {
        data = (void *)(((int32_t)data + 15) & 0xFFFFFFF0);
        Hud.header->bankData[bank] = data;
        int32_t first = bank ? Hud.header->paletteEnds[bank - 1] : 0;
        int32_t last = Hud.header->paletteEnds[bank];
        for (int32_t page = first; page < last; page++) {
            Hud.palettePages[page].sourceAddress &= 0x7FFFFFFF;
            Hud.palettePages[page].sourceAddress += (int32_t)data;
        }
        first = bank ? Hud.header->imageEnds[bank - 1] : 0;
        last = Hud.header->imageEnds[bank];
        for (int32_t page = first; page < last; page++) {
            Hud.imagePages[page].sourceAddress &= 0x7FFFFFFF;
            Hud.imagePages[page].sourceAddress += (int32_t)data;
        }
    }
}

void Hud_ClearBank(int32_t bank)
{
    int32_t base = (int32_t)Hud.header->bankData[bank];
    if (!bank) {
        for (int32_t page = 0; page < Hud.header->imageEnds[0]; page++)
            Hud.imagePages[page].gsBlockOffset = 0;
    }
    int32_t first = bank ? Hud.header->paletteEnds[bank - 1] : 0;
    int32_t last = Hud.header->paletteEnds[bank];
    for (int32_t page = first; page < last; page++) {
        Hud.palettePages[page].sourceAddress -= base;
        Hud.palettePages[page].sourceAddress |= 0x80000000;
    }
    first = bank ? Hud.header->imageEnds[bank - 1] : 0;
    last = Hud.header->imageEnds[bank];
    for (int32_t page = first; page < last; page++) {
        Hud.imagePages[page].sourceAddress -= base;
        Hud.imagePages[page].sourceAddress |= 0x80000000;
    }
    Hud.header->bankData[bank] = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_UploadBankIcons);


void HudHeap_Reset(void)
{
    uint8_t *base = MemSlots.hudHeap;
    Hud.heapCursor = base;
    Hud.heapEnd = base + HUD_HEAP_SIZE;
}

void *HudHeap_Alloc(int32_t size)
{
    if (!Hud.heapCursor)
        HudHeap_Reset();

    uint8_t *end = Hud.heapEnd;
    uint8_t *allocation = Hud.heapCursor;
    if (end - allocation < size)
        return 0;

    size = (size + 15) & ~15u;
    Hud.heapCursor = allocation + size;
    return allocation;
}

void Hud_SwapMobyBank(int32_t bank)
{
    if (bank == HudMobyBank)
        return;

    int32_t previousBank = HudMobyBank ^ 1;
    MobyInstance *current = MobyInstances;
    MobyInstance *bankedInstances = HudBankedMobyInstances;
    HudBankedMobyInstances = current;
    current = MobyInstancePermEnd;
    MobyInstance *bankedPermEnd = HudBankedMobyPermEnd;
    HudBankedMobyPermEnd = current;
    current = MobyInstanceEnd;
    MobyInstance *bankedEnd = HudBankedMobyEnd;
    char *vars = mobyVars;
    char *bankedVars = HudBankedMobyVars;

    HudMobyBank = previousBank;
    MobyInstances = bankedInstances;
    MobyInstancePermEnd = bankedPermEnd;
    MobyInstanceEnd = bankedEnd;
    HudBankedMobyEnd = current;
    mobyVars = bankedVars;
    HudBankedMobyVars = vars;
}

int32_t RegisterHUDCallback(int32_t type, int32_t texture, HudFunction init, HudFunction update, HudFunction draw, void *value, int32_t maximum)
{
    int32_t slot = type & 0xF;
    int32_t flags = type & 0xFFF0;
    HudEntry *entry = &HudEntries[slot];

    if (gameMode == GAME_MODE_VENDOR && slot != 2 && slot != 0)
        return 0;

    if (entry->registeredValue != value || entry->registeredMaximum != maximum || entry->registeredIcon != texture || entry->registeredFlags != flags || entry->registeredInit != init || entry->registeredUpdate != update || entry->registeredDraw != draw) {
        entry->registeredValue = value;
        entry->id = Hud.nextEntryHandle++;
        entry->registeredMaximum = maximum;
        entry->registeredIcon = texture;
        entry->registeredInit = init;
        entry->registeredUpdate = update;
        entry->registeredDraw = draw;
        entry->locked = 1;
        entry->registeredFlags = flags;
        entry->timer = 0;
        entry->fadeState = 0;

        if (flags & entry->flags & 0x20)
            HudEntry_Restore(entry);
    }

    return entry->id;
}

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
    for (int32_t entryIndex = 0; entryIndex < HUD_ENTRY_COUNT; entryIndex++) {
        RegisterHUDCallback(entryIndex, 0xFFFF, 0, 0, 0, 0, 1);
        HudEntries[entryIndex].timer = 0;
        HudEntries[entryIndex].slide = -6;
        HudEntry_Restore(&HudEntries[entryIndex]);
    }
}

enum { HUD_NO_ICON = 0xFFFF };

int32_t Hud_SetEntryIconById(int32_t handle)
{
    int32_t slot = 0;
    while (slot < HUD_ENTRY_COUNT && HudEntries[slot].id != handle)
        ++slot;

    if (slot < HUD_ENTRY_COUNT) {
        RegisterHUDCallback(slot, HUD_NO_ICON, 0, 0, 0, 0, 0);
        return 1;
    }

    return 0;
}

int32_t Hero_FindHudEntry(int32_t id);

void HudEntry_SetIcon(HudEntry *entry, uint32_t id)
{
    int32_t index = Hero_FindHudEntry(id);
    uint16_t iconId = Hud.icons[index].id;

    entry->iconTableIndex = index;
    entry->iconId = iconId;
    entry->iconBaseIndex = Hud.icons[index].baseIndex;
    entry->iconVariantCount = Hud.icons[index].variantCount;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_0024B088);

void Hud_SetEntryValueById(int32_t id, int32_t value)
{
    int32_t index;
    for (index = 0; index < HUD_ENTRY_COUNT && HudEntries[index].id != id; index++)
        ;
    if (index < HUD_ENTRY_COUNT) {
        HudEntries[index].registeredFlags = value;
        if (!HudEntries[index].locked)
            HudEntries[index].flags = value;
    }
}

int32_t HudEntry_ApplyAlignment(HudEntry *entry, int32_t *x, int32_t *y)
{
    int32_t width = entry->width;
    int32_t height = entry->height;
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

void HudEntry_GetSlideOffset(HudEntry *entry, int32_t *x, int32_t *y, int32_t slide, int32_t step)
{
    enum { HUD_SLIDE_STEPS = 24 };
    int32_t yOffset = 0;
    int32_t xOffset = 0;

    if (entry->timer)
        slide -= step;

    else
        slide += step;

    if (slide < 0)
        slide = 0;

    if (slide >= HUD_SLIDE_STEPS)
        slide = HUD_SLIDE_STEPS - 1;

    float fraction;

    if (entry->timer)
        fraction = HudSlideInCurve[slide];

    else
        fraction = HudSlideOutCurve[slide];

    if (entry->alignFlags & HUD_ALIGN_TOP)
        yOffset = -FastFloatToInt(fraction * (FastIntToFloat(entry->height) + 52.0f) + 0.5f);

    else if (entry->alignFlags & HUD_ALIGN_BOTTOM)
        yOffset = FastFloatToInt(fraction * (FastIntToFloat(entry->height) + 52.0f) + 0.5f);

    else if (entry->alignFlags & HUD_ALIGN_LEFT)
        xOffset = -FastFloatToInt(fraction * (FastIntToFloat(entry->width) + 20.0f) + 0.5f);

    else if (entry->alignFlags & HUD_ALIGN_RIGHT)
        xOffset = FastFloatToInt(fraction * (FastIntToFloat(entry->width) + 20.0f) + 0.5f);

    *x += xOffset;
    *y += yOffset;
}

void HudEntry_CalcNumberSize(HudEntry *entry)
{
    int32_t *source = (int32_t *)entry->value;

    if (source && !((int32_t)source & 3)) {
        entry->selectorState = *source;
        if (entry->maximum < entry->selectorState)
            entry->selectorState = entry->maximum;

        entry->amount = entry->selectorState;
    }

    else {
        entry->selectorState = 99999;
        entry->amount = 99999;
    }

    int32_t quotient = entry->maximum;
    int32_t digits = 0;
    int32_t alignFlags = entry->alignFlags;
    int32_t height = entry->height;

    while (quotient >= 10) {
        quotient /= 10;
        digits++;
    }

    if (!(alignFlags & 3) && (alignFlags & 12)) {
        entry->height = height + (digits + 1) * 12;
        if (entry->width < 14)
            entry->width = 14;
    }

    else {
        if (height < 12)
            entry->height = 12;

        entry->width += (digits + 1) * 14;
    }
}

void HudEntry_CalcNumberSize(HudEntry *entry);

void HudEntry_InitCounter(HudEntry *entry)
{
    int32_t timer = FastScaleRoundInt(180) + 30;
    entry->offsetX = 0;
    entry->offsetY = 0;
    entry->timer = timer;
    HudEntry_CalcNumberSize(entry);
}

void HudEntry_InitCounter32(HudEntry *entry)
{
    int32_t timer = FastScaleRoundInt(180) + 30;
    entry->offsetX = 0;
    entry->offsetY = 0;
    entry->timer = timer;
    entry->width = 32;
    entry->height = 32;
    HudEntry_CalcNumberSize(entry);
}

TEXT_PADDING(0, 0);

int32_t Hud_SetEntryMinValueById(int32_t id, int32_t frames)
{
    int32_t index;
    for (index = 0; index < HUD_ENTRY_COUNT && HudEntries[index].id != id; index++)
        ;
    if (index < HUD_ENTRY_COUNT && !HudEntries[index].locked) {
        HudEntry *entry = &HudEntries[index];
        entry->timer = frames < entry->timer ? entry->timer : frames;
        return 0;
    }
    return 1;
}

void HudEntry_UpdateCounter(HudEntry *entry)
{
    HudEntryFade *counterState = &entry->fade;
    int32_t counterValue;
    int32_t cap;
    int32_t valueDistance;
    int32_t easingStep;
    int32_t difference;
    uint8_t easingAccumulator;

    if (entry->value != 0) {
        counterValue = *(int32_t *)entry->value;
        cap = entry->maximum;
        if (counterValue < 0)
            counterValue = 0;

        entry->targetValue = counterValue;
        if (cap < counterValue)
            entry->targetValue = cap;
    }

    if (entry->shownValue != entry->targetValue) {
        entry->timer = FastScaleRoundInt(0xB4);
        if (entry->slide >= 0x18) {
            difference = entry->shownValue - entry->targetValue;
            valueDistance = difference;
            valueDistance = valueDistance < 0 ? -valueDistance : valueDistance;
            if (valueDistance != 0) {
                easingStep = FastFloatToInt(FastFSqrt(FastIntToFloat(valueDistance) / 25.0f) * 5.0f);
                easingStep = easingStep < valueDistance * FastScaleRoundInt(2) / FastScaleRoundInt(10) ? valueDistance * FastScaleRoundInt(2) / FastScaleRoundInt(10) : easingStep;
                if (easingStep >= 0x7A)
                    easingStep = 0x79;

                else if (easingStep <= 0)
                    easingStep = 1;
                counterState->counterRemainder += easingStep;
                easingAccumulator = counterState->counterRemainder;
                if (FastScaleRoundInt(2) < easingAccumulator) {
                    easingStep = counterState->counterRemainder / FastScaleRoundInt(2);
                    if (entry->targetValue < entry->shownValue)
                        entry->shownValue = entry->shownValue - easingStep;

                    else
                        entry->shownValue = entry->shownValue + easingStep;
                    counterState->counterRemainder -= easingStep * FastScaleRoundInt(2);
                }
            }
        }
    }

    if (entry->timer >= FastScaleRoundInt(5)) {
        if (counterState->inFrames < FastScaleRoundInt(8))
            counterState->inFrames++;

        else if (counterState->outFrames < FastScaleRoundInt(8))
            counterState->outFrames++;
    }

    else {
        if (counterState->outFrames != 0 || counterState->inFrames != 0)
            entry->slide = 1;

        if (counterState->outFrames != 0)
            counterState->outFrames--;

        else if (counterState->inFrames != 0)
            counterState->inFrames--;
    }

    HudIcon_GetAnimFrame(&entry->icon);
}

void HudEntry_UpdateCounterSlide(HudEntry *entry)
{
    enum { HUD_COUNTER_KEEP_FRAMES = 180, HUD_COUNTER_SNAP_SLIDE = 24, HUD_COUNTER_HIDE_FRAMES = 5, HUD_COUNTER_FADE_FRAMES = 8 };
    HudEntryFade *fade = &entry->fade;

    if (entry->value) {
        int32_t amount = *(int32_t *)entry->value;

        if (amount < 0)
            amount = 0;

        entry->selectorState = amount;

        if (entry->maximum < amount)
            entry->selectorState = entry->maximum;
    }

    if (entry->amount != entry->selectorState) {
        entry->timer = FastScaleRoundInt(HUD_COUNTER_KEEP_FRAMES);

        if (entry->slide >= HUD_COUNTER_SNAP_SLIDE)
            entry->amount = entry->selectorState;
    }

    if (entry->timer >= FastScaleRoundInt(HUD_COUNTER_HIDE_FRAMES)) {
        if (fade->inFrames < FastScaleRoundInt(HUD_COUNTER_FADE_FRAMES))
            fade->inFrames++;

        else if (fade->outFrames < FastScaleRoundInt(HUD_COUNTER_FADE_FRAMES))
            fade->outFrames++;
    }

    else {
        if (fade->outFrames || fade->inFrames)
            entry->slide = 1;

        if (fade->outFrames)
            fade->outFrames--;

        else if (fade->inFrames)
            fade->inFrames--;
    }

    HudIcon_GetAnimFrame(&entry->icon);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_0024B8F8);

void OxygenHud_Update(HudEntry *entry)
{
    HudEntry_UpdateCounter(entry);

    OxygenBubble *bubble = &OxygenBubbles[gsFrame % 2];
    int32_t bubbleIndex = gsFrame % 2;

    for (; bubbleIndex < OXYGEN_BUBBLE_COUNT; bubbleIndex += 2, bubble += 2) {
        float size;
        if (bubbleIndex < 10)
            size = OxygenBubbleSizeLarge;

        else if (bubbleIndex < 30)
            size = OxygenBubbleSizeMedium;

        else
            size = OxygenBubbleSizeSmall;

        float limitX = size - 17.0f;
        float limitY = size - 116.0f;
        float negativeLimitX = -limitX;
        float negativeLimitY = -limitY;

        bubble->x += bubble->velocityX;
        bubble->y += bubble->velocityY;

        if (bubble->x < limitX) {
            bubble->x = limitX;
            bubble->velocityX = -bubble->velocityX;
        }

        if (negativeLimitX < bubble->x) {
            bubble->x = negativeLimitX;
            bubble->velocityX = -bubble->velocityX;
        }

        if (bubble->y < limitY) {
            bubble->y = limitY;
            bubble->velocityY = -bubble->velocityY;
        }

        if (negativeLimitY < bubble->y) {
            bubble->y = negativeLimitY;
            bubble->velocityY = -bubble->velocityY;
        }
    }
}



// The oxygen meter's bubbles; they drift inside the meter, and y is also the air level that shows them.
int32_t DrawOxygenMeter(HudEntry *entry)
{
    int32_t x;
    int32_t y;
    int32_t bubble;
    int32_t wasLit;
    int32_t lit;
    int32_t frames;
    int32_t frame;
    int32_t bubbleSize;
    Vec4 bubbleScale;
    Vec4 base;
    Vec4 largeStep;
    Vec4 mediumStep;
    Vec4 smallStep;
    Vec4 position;
    float flashTime;
    float sixteen;
    float level;
    float thirtyTwo;

    {
        int32_t width = OxygenMeterWidth;

        x = entry->baseX;
        y = entry->baseY;
        entry->width = width;
        entry->height = OxygenMeterHeight;
    }

    HudEntry_ApplyAlignment(entry, &x, &y);
    HudEntry_GetSlideOffset(entry, &x, &y, entry->slide, 0);

    {
        int32_t leftInset = OxygenMeterWidth * 208;
        int32_t topInset = OxygenMeterHeight * 160;
        int32_t barWidth = OxygenMeterWidth * 608;
        int32_t bottom = OxygenMeterHeight * 3744;
        int32_t left = (x + entry->offsetX) << 4;
        int32_t top = (y + entry->offsetY) << 4;
        int32_t right;

        left += leftInset / 64;
        top += topInset / 256;
        right = left + barWidth / 64;
        bottom = top + bottom / 256;
        Hud_DrawFlatRectFixed(left, top, right, bottom, 0x80684C2F, 1);
    }

    if (entry->amount * 3 <= OXYGEN_FULL) {
        frames = FastScaleRoundInt(1);
        flashTime = FastScaleBySpeed(0.75f);
        wasLit = (gsFrame - 1) % (int32_t)((float)frames * 60.0f) < (int32_t)(flashTime * 60.0f);
    }

    else
        wasLit = 0;

    if (entry->amount * 3 <= OXYGEN_FULL) {
        frames = FastScaleRoundInt(1);
        flashTime = FastScaleBySpeed(0.75f);
        lit = gsFrame % (int32_t)((float)frames * 60.0f) < (int32_t)(flashTime * 60.0f);
    }

    else
        lit = 0;

    if (!wasLit && lit == 1)
        Hero_PlaySound(0xB, 0);

    bubbleSize = 0;
    frame = HudTex_GetFrame(entry->iconId, lit);
    sixteen = 16.0f;
    thirtyTwo = 32.0f;
    Hud_DrawEffectTexQuad(frame, x + entry->offsetX, y + entry->offsetY, OxygenMeterWidth, OxygenMeterHeight, 0x80);

    {
        float centerX;
        float centerY;
        float halfWidth;
        float halfHeight;

        halfWidth = OxygenMeterWidth * OxygenMeterScaleX * 0.5f / 17.0f;
        halfHeight = -(OxygenMeterHeight * OxygenMeterScaleY * 0.5f) / 116.0f;
        bubbleScale.z = 1.0f;
        bubbleScale.w = 1.0f;
        centerX = OxygenMeterWidth * OxygenMeterScaleX * 0.5f + (x + entry->offsetX);
        centerY = OxygenMeterHeight * OxygenMeterScaleY * 0.5f + (y + entry->offsetY);
        base.x = (centerX + (1.0f - OxygenMeterScaleX) * 0.5f * OxygenMeterWidth) * sixteen;
        base.y = (centerY + (1.0f - OxygenMeterScaleY) * 0.5f * OxygenMeterHeight) * sixteen;
        base.z = 0.0f;
        base.w = 0.0f;
        bubbleScale.x = halfWidth * sixteen;
        bubbleScale.y = halfHeight * sixteen;
    }

    level = (float)(OXYGEN_FULL - entry->amount) / 10000.0f;
    level = 116.0f - (level + level) * 116.0f;
    frame = HudTex_GetFrame(entry->iconId, 2);

    FastVecZero(&largeStep);
    FastVecZero(&mediumStep);
    FastVecZero(&smallStep);

    {
        float large = OxygenBubbleSizeLarge;
        float medium = OxygenBubbleSizeMedium;
        float small = OxygenBubbleSizeSmall;
        float largeOffset = large * sixteen;

        large = medium - large;
        small = small - medium;
        largeStep.x = largeOffset;
        largeStep.y = largeOffset;
        large = large * sixteen;
        mediumStep.x = large;
        mediumStep.y = large;
        small = small * sixteen;
        smallStep.x = small;
        smallStep.y = small;
    }

    for (bubble = 0; bubble < OXYGEN_BUBBLE_COUNT; bubble++) {
        if (bubble == 0) {
            float size;

            FastSubVec3(&base, &base, &largeStep);
            size = OxygenBubbleSizeLarge;
            bubbleSize = (int32_t)(size * thirtyTwo);
            level = level + size;
        }

        else if (bubble == 10) {
            float size;
            float previousSize;
            float scaledSize;

            FastSubVec3(&base, &base, &mediumStep);
            size = OxygenBubbleSizeMedium;
            previousSize = OxygenBubbleSizeLarge;
            scaledSize = size * thirtyTwo;
            size = size - previousSize;
            bubbleSize = (int32_t)scaledSize;
            level = level + size;
        }

        else if (bubble == 30) {
            float size;
            float previousSize;
            float scaledSize;

            FastSubVec3(&base, &base, &smallStep);
            size = OxygenBubbleSizeSmall;
            previousSize = OxygenBubbleSizeMedium;
            scaledSize = size * thirtyTwo;
            size = size - previousSize;
            bubbleSize = (int32_t)scaledSize;
            level = level + size;
        }

        if (level < OxygenBubbles[bubble].y)
            continue;

        FastMulVec3(&position, (Vec4 *)&OxygenBubbles[bubble], &bubbleScale);
        FastVec3Add(&position, &position, &base);
        Hud_DrawTexQuadUV(frame, (int32_t)position.x, (int32_t)position.y, bubbleSize, bubbleSize, 0x80);
    }

    return entry->width;
}

void HudBubbles_Init(HudEntry *entry)
{
    int32_t bubbleIndex;
    float margin;
    float low;
    float band;
    float high;
    int32_t bands;

    HudEntry_InitCounter(entry);
    for (bubbleIndex = 0; bubbleIndex < OXYGEN_BUBBLE_COUNT; bubbleIndex++) {
        margin = OxygenBubbleSizeLarge;
        if (bubbleIndex >= 10) {
            margin = OxygenBubbleSizeMedium;
            if (bubbleIndex >= 20)
                margin = OxygenBubbleSizeSmall;
        }

        bands = OxygenBubbleBands;
        band = (232.0f - (margin + margin)) / (float)bands;
        low = (margin - 116.0f) + (float)(bubbleIndex % bands) * band;
        high = low + band;
        OxygenBubbles[bubbleIndex].x = MB_randRangeFloat(margin - 17.0f, 17.0f - margin);
        OxygenBubbles[bubbleIndex].y = MB_randRangeFloat(low, high);
        OxygenBubbles[bubbleIndex].velocityX = MB_randRangeFloat(-0.4f, 0.4f);
        OxygenBubbles[bubbleIndex].velocityY = MB_randRangeFloat(-0.6f, 0.6f);
        OxygenBubbles[bubbleIndex].velocityX += MB_randRangeFloat(-0.4f, 0.4f);
        OxygenBubbles[bubbleIndex].velocityY += MB_randRangeFloat(-0.6f, 0.6f);
        OxygenBubbles[bubbleIndex].velocityX += MB_randRangeFloat(-0.4f, 0.4f);
        OxygenBubbles[bubbleIndex].velocityY += MB_randRangeFloat(-0.6f, 0.6f);
    }
}


// Moves every other oxygen bubble each frame, bouncing it off the edges of the meter; the meter is
// narrower for the bubbles that are drawn smaller.
void Moby185Hud_Update(HudEntry *entry)
{
    HudEntry_UpdateCounterSlide(entry);

    OxygenBubble *bubble = &OxygenBubbles[gsFrame % 2];
    int32_t index = gsFrame % 2;

    for (; index < OXYGEN_BUBBLE_COUNT; index += 2, bubble += 2) {
        float size;
        if (index < 10)
            size = OxygenBubbleSizeLarge;

        else if (index < 30)
            size = OxygenBubbleSizeMedium;

        else
            size = OxygenBubbleSizeSmall;

        float limitX = size - 17.0f;
        float limitY = size - 116.0f;
        float negativeLimitX = -limitX;
        float negativeLimitY = -limitY;

        bubble->x += bubble->velocityX;
        bubble->y += bubble->velocityY;

        if (bubble->x < limitX) {
            bubble->x = limitX;
            bubble->velocityX = -bubble->velocityX;
        }

        if (negativeLimitX < bubble->x) {
            bubble->x = negativeLimitX;
            bubble->velocityX = -bubble->velocityX;
        }

        if (bubble->y < limitY) {
            bubble->y = limitY;
            bubble->velocityY = -bubble->velocityY;
        }

        if (negativeLimitY < bubble->y) {
            bubble->y = negativeLimitY;
            bubble->velocityY = -bubble->velocityY;
        }
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_Moby185Meter);

void HudEntry_InitCounterSlide(HudEntry *entry)
{
    int32_t timer = FastScaleRoundInt(10) + 30;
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
    if (Hero.items[0].itemId == GADGET_SUCK_CANNON && !Hero.type)
        entry->timer = FastScaleRoundInt(120) + 30;
    else if (entry->timer > 30)
        entry->timer = 30;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_Moby849Meter);

void QuickSelectHud_Init(HudEntry *entry)
{
    HudSelectorSlot *slot;
    int32_t *item;
    GadgetModelEntry *gadgets;

    HudSelectorSlotCount = 8;
    HudSelectorTables = QuickSelectSlotTables;
    entry->offsetX = 0;
    entry->offsetY = 0;
    entry->width = QuickSelectWidth;
    entry->height = QuickSelectHeight;
    entry->selectedSlot = HUD_SELECTOR_SLOT_UNINITIALIZED;
    entry->selectorState = FastScaleRoundInt(30);
    entry->fadeState = 0;
    HudSelectorMode = 0;
    slot = QuickSelectSlots;
    gadgets = Gadgets;
    item = QuickSelectItems;
    for (int32_t remaining = 7; remaining >= 0; remaining--) {
        slot->command = *item;
        slot->icon = gadgets[*item].icon;
        item++;
        slot++;
    }
}


void UpdateQuickSelect(HudEntry *entry)
{
    float stickX;
    float stickY;
    float stickMagnitude;
    float stickAngle;
    float wheelAngle;
    float slotPosition;
    float previousSlotAngle;
    int32_t previousSlot;
    int32_t slotStep;
    int32_t stickSlot;
    int32_t nextSlot;
    int32_t itemId;
    uint8_t *fadeFrames = &entry->fadeInFrames;

    entry->timer = FastScaleRoundInt(180);
    entry->slide = 24;

    if (FastDecTimer(HudSelectorDivertState.timer) != 0)
        padState.hudDivert = PAD_HUD_DIVERT_MENU_ONLY;

    stickX = padState.hudAnalog[2];
    stickY = padState.hudAnalog[3];
    stickMagnitude = FastFSqrt(stickX * stickX + stickY * stickY);

    if (stickMagnitude != 0.0f) {
        stickX /= stickMagnitude;
        stickY /= stickMagnitude;
    }

    stickAngle = FastArcTan(stickX, stickY);

    if ((entry->selectorState >> HUD_SELECTOR_PHASE_SHIFT) == HUD_SELECTOR_PHASE_IDLE) {
        if ((padState.hudBitsOn & PAD_DPAD) || stickMagnitude < 0.5f || --entry->selectorState == -1) {
            entry->selectedSlot = -1;
            entry->selectorState = HUD_SELECTOR_STATE_ACTIVE;
        }
    }

    slotStep = 0;
    previousSlot = entry->selectedSlot;

    if ((entry->selectorState >> HUD_SELECTOR_PHASE_SHIFT) == HUD_SELECTOR_PHASE_ACTIVE && (padState.hudBits & PAD_TRIANGLE)) {
        if (stickMagnitude > 0.9f) {
            wheelAngle = stickAngle + 3.1415927f + 3.1415927f + 1.5707964f + 3.1415927f / (float)HudSelectorSlotCount;
            slotPosition = wheelAngle * ((float)HudSelectorSlotCount / 6.2831855f);
            previousSlotAngle = (float)previousSlot * 6.2831855f / FastIntToFloat(HudSelectorSlotCount) - 3.1415927f;

            if (previousSlot == -1 || FastDiffRots(previousSlotAngle, FastSubRots(stickAngle, 1.5707964f)) > 0.58904862f) {
                stickSlot = (int32_t)slotPosition % HudSelectorSlotCount;

                if (((stickSlot ^ 1) & 1)) {
                    float fraction = slotPosition - (float)FastFloatToInt(slotPosition);

                    if (fraction > 1.0f - HudSelectorEdgeFraction)
                        stickSlot++;

                    else if (fraction < HudSelectorEdgeFraction)
                        stickSlot--;

                    stickSlot = (stickSlot + HudSelectorSlotCount) % HudSelectorSlotCount;
                }

                entry->selectedSlot = stickSlot;
                slotStep = -1;
                HudSelectorAngleOffset = FastWrapRot(wheelAngle - ((float)stickSlot * 0.7853982f + 0.39269909f));

                if (HudSelectorAngleOffset > 0.0f)
                    slotStep = 1;
            }
        }

        else if (padState.useAnalog == 0 && (padState.hudBitsOn & PAD_DPAD)) {
            int32_t padSlot = previousSlot;

            if (padState.hudBitsOn & PAD_UP) {
                int32_t linkedSlot;

                if (padSlot == -1)
                    linkedSlot = HudSelectorDefaultSlots.up;

                else
                    linkedSlot = HudSelectorTables[HudSelectorMode][padSlot].upSlot;

                padSlot = linkedSlot;
            }

            if (padState.hudBitsOn & PAD_DOWN) {
                int32_t linkedSlot;

                if (padSlot == -1)
                    linkedSlot = HudSelectorDefaultSlots.down;

                else
                    linkedSlot = HudSelectorTables[HudSelectorMode][padSlot].downSlot;

                padSlot = linkedSlot;
            }

            if (padState.hudBitsOn & PAD_LEFT) {
                int32_t linkedSlot;

                if (padSlot == -1)
                    linkedSlot = HudSelectorDefaultSlots.left;

                else
                    linkedSlot = HudSelectorTables[HudSelectorMode][padSlot].leftSlot;

                padSlot = linkedSlot;
            }

            if (padState.hudBitsOn & PAD_RIGHT) {
                int32_t linkedSlot;

                if (padSlot == -1)
                    linkedSlot = HudSelectorDefaultSlots.right;

                else
                    linkedSlot = HudSelectorTables[HudSelectorMode][padSlot].rightSlot;

                padSlot = linkedSlot;
            }

            entry->selectedSlot = padSlot;
        }

        {
            HudSelectorSlot *slots = HudSelectorTables[HudSelectorMode];
            int32_t selectedSlot = entry->selectedSlot;

            if (slots[selectedSlot].icon == 0 && slotStep != 0) {
                nextSlot = (selectedSlot + slotStep) % HudSelectorSlotCount;

                if (slots[nextSlot].icon != 0)
                    entry->selectedSlot = nextSlot;
            }
        }
    }

    if (entry->selectedSlot != previousSlot)
        fadeFrames[1] = 0;

    else if (fadeFrames[1] < HudSelectorFadeLimit)
        fadeFrames[1]++;

    if (!(padState.hudBits & PAD_TRIANGLE)) {
        int32_t slot = entry->selectedSlot;

        if (slot >= 0 && (itemId = HudSelectorTables[HudSelectorMode][slot].command) != 0) {
            VendorPrice *price;
            int32_t priceIndex = itemId;

            if (Hero.items[0].itemId != itemId) {
                if (ActionUsageStats[USAGE_QUICK_SELECT].count < 0xFFFF)
                    ActionUsageStats[USAGE_QUICK_SELECT].count++;
            }

            if (FastScaleRoundInt(TotalPlayTime) / 600 > ActionUsageStats[USAGE_QUICK_SELECT].latestTimeBucket)
                ActionUsageStats[USAGE_QUICK_SELECT].latestTimeBucket = FastScaleRoundInt(TotalPlayTime) / 600;

            ActionUsageStats[USAGE_QUICK_SELECT].levelMask = ActionUsageStats[USAGE_QUICK_SELECT].levelMask | (1 << Level) | USAGE_STAT_USED;

            if (itemId == GADGET_DEFENSE_DROIDS)
                Hero.launchDrones = 1;

            else
                Hero.pendingItem[0] = itemId;

            price = &VendorPrices[priceIndex];

            if (price->ammoPrice && price->maxAmmo < WeaponAmmo[itemId])
                WeaponAmmo[itemId] = price->maxAmmo;
        }

        if (fadeFrames[0])
            fadeFrames[0]--;
    }

    else if (fadeFrames[0] < HudSelectorFadeLimit)
        fadeFrames[0]++;

    if (fadeFrames[0] == 0) {
        {
            int32_t state = entry->selectorState;
            int32_t slotSnapshot = entry->selectedSlot;

            HudSelectorSavedSlot = slotSnapshot;
            HudSelectorSavedState = state;
        }

        Hud_SetEntryIconById(entry->id);
        entry->slide = -6;
        HudSelectorSavedFrame = gsFrame;
    }
}

void Hud_DrawTexQuadOffset(HudEntry *entry, int32_t frame, int32_t x, int32_t y, int32_t scale, int32_t alpha);

// Draws the quick-select wheel: its backdrop, the slot icons with a pulsing marker on the highlighted one, and the highlighted item's name and ammo.
int32_t Draw_QuickSelectHud(HudEntry *entry)
{
    VendorPrice *price;
    int32_t x;
    int32_t y;
    int32_t halfWidth;
    int32_t halfHeight;
    int32_t alpha;
    int32_t markerAlpha;
    int32_t slot;
    int32_t iconX;
    int32_t iconY;
    int32_t selected;
    int32_t shadowColor;
    int32_t textColor;
    int32_t textY;
    int32_t prefixLength;
    int32_t textLength;
    int32_t index;
    float open;
    float fade;
    float angle;
    const char *text;
    const char *suffix;
    uint8_t *fadeFrames = &entry->fadeInFrames;
    char formatted[80];

    open = FastIntToFloat(fadeFrames[0]) / FastIntToFloat(HudSelectorFadeLimit);

    if (1.0f < open)
        open = 1.0f;

    else if (open < 0.0f)
        open = 0.0f;

    fade = FastIntToFloat(fadeFrames[1]) / FastIntToFloat(HudSelectorFadeLimit);

    if (1.0f < fade)
        fade = 1.0f;

    else if (fade < 0.0f)
        fade = 0.0f;

    {
        float phase;
        float pulse;
        float level;

        phase = FastIntToFloat(worldUpdateTime % QuickSelectPulseFrames);
        phase /= FastIntToFloat(QuickSelectPulseFrames);
        phase *= 6.28318f;
        pulse = FastAngleCosF(phase - 3.14159f);
        level = open * 128.0f;
        alpha = FastFloatToInt(level);
        pulse *= 0.125f;
        pulse += 0.875f;
        markerAlpha = FastFloatToInt(level * pulse);
    }

    x = entry->baseX;
    y = entry->baseY;
    HudEntry_ApplyAlignment(entry, &x, &y);
    halfWidth = QuickSelectWidth / 2;
    halfHeight = QuickSelectHeight / 2;
    Hud_DrawTexQuad(HudTex_GetFrame(0xE934, 0), x, y, halfWidth, halfHeight, alpha);
    Hud_DrawTexQuad(HudTex_GetFrame(0xE934, 0), x + QuickSelectWidth, y + QuickSelectHeight, -halfWidth, -halfHeight, alpha);
    Hud_DrawTexQuad(HudTex_GetFrame(0xE934, 0), x + QuickSelectWidth, y, -halfWidth, halfHeight, alpha);
    Hud_DrawTexQuad(HudTex_GetFrame(0xE934, 0), x, y + QuickSelectHeight, halfWidth, -halfHeight, alpha);

    for (slot = 0; slot < HudSelectorSlotCount; slot++) {
        angle = FastAddRots(((float)slot + (float)slot) * 3.1415927f / (float)HudSelectorSlotCount - 3.1415927f, 1.5707964f);
        iconX = x + QuickSelectCenterX + (int32_t)(QuickSelectRadius * FastAngleSinF(angle) * QuickSelectStretchX);
        iconY = y + QuickSelectCenterY + (int32_t)(QuickSelectRadius * FastAngleCosF(angle));

        if (entry->selectedSlot == slot && HudSelectorTables[HudSelectorMode][slot].icon != 0)
            Hud_DrawTexQuad(HudTex_GetFrame(0xE99C, 0), iconX - 0x13, iconY - 0x13, 0x26, 0x26, markerAlpha);

        if (HudSelectorTables[HudSelectorMode][slot].icon != 0) {
            int32_t iconAlpha;

            if (slot != entry->selectedSlot)
                iconAlpha = FastFloatToInt((float)alpha * QuickSelectDimAlpha);
            else
                iconAlpha = alpha;

            Hud_DrawTexQuadOffset(entry, HudTex_GetFrame(HudSelectorTables[HudSelectorMode][slot].icon, GoldWeaponFlags[HudSelectorTables[HudSelectorMode][slot].command] ? 4 : 0), iconX, iconY, 1, iconAlpha);
        }
    }

    selected = entry->selectedSlot;

    if (selected >= 0 && HudSelectorTables[HudSelectorMode][selected].icon != 0) {
        shadowColor = FastTweenColor(QuickSelectShadowColorFrom, QuickSelectShadowColorTo, open * fade);

        {
            int32_t item = QuickSelectItems[selected];

            price = &VendorPrices[item];

            if (price->ammoPrice != 0) {
                int32_t ammoColor;
                int32_t ammo = WeaponAmmo[item];

                sprintf(formatted, "%d/%d", ammo, price->maxAmmo);

                if (ammo != 0)
                    ammoColor = FastTweenColor(QuickSelectAmmoColorFrom, QuickSelectAmmoColorTo, open * fade);
                else
                    ammoColor = FastTweenColor(QuickSelectNoAmmoColorFrom, QuickSelectNoAmmoColorTo, open * fade);

                FontPrintCenter(x + QuickSelectCenterX + 1, y + QuickSelectCenterY + 13, shadowColor, formatted, -1);
                FontPrintCenter(x + QuickSelectCenterX, y + QuickSelectCenterY + 12, ammoColor, formatted, -1);
            }
        }

        prefixLength = 0;
        textColor = FastTweenColor(QuickSelectTitleColorFrom, QuickSelectTitleColorTo, open * fade);

        {
            int32_t command = HudSelectorTables[HudSelectorMode][selected].command;
            int32_t textId;

            if (GoldWeaponFlags[command])
                textId = Gadgets[command].goldNameText;
            else
                textId = Gadgets[command].nameText;

            text = msg_string(textId);
        }

        if (text == 0)
            return entry->width;

        if (strlen((char *)text) == 0)
            return entry->width;

        // Split a two-word name after its hyphen, or failing that after its first space.
        textLength = strlen((char *)text);
        suffix = text;

        for (index = 0; index < textLength; index++) {
            suffix++;

            if (*(const uint8_t *)suffix == '-') {
                suffix++;
                // Fakematch: touching the frame counter here gives retail's register order for the text position.
                worldUpdateTime++;
                worldUpdateTime--;
                prefixLength = index + 2;
                break;
            }
        }

        if (prefixLength == 0) {
            suffix = text;

            for (index = 0; index < textLength; index++) {
                suffix++;

                if (*(const uint8_t *)suffix == ' ') {
                    suffix++;
                    prefixLength = index + 1;
                    break;
                }
            }
        }

        textY = y + QuickSelectCenterY;

        {
            int32_t item = QuickSelectItems[selected];
            VendorPrice *itemPrice = &VendorPrices[item];

            if (itemPrice->ammoPrice != 0)
                textY += QuickSelectTitleAmmoY;
            else if (prefixLength != 0)
                textY += QuickSelectTitleSplitY;
            else
                textY += QuickSelectTitleY;
        }

        if (prefixLength != 0) {
            FontPrintCenter(x + QuickSelectCenterX + 1, textY + 1, shadowColor, (char *)text, prefixLength);
            FontPrintCenter(x + QuickSelectCenterX, textY, textColor, (char *)text, prefixLength);
            textY += 16;
            FontPrintCenter(x + QuickSelectCenterX + 1, textY + 1, shadowColor, (char *)suffix, -1);
            FontPrintCenter(x + QuickSelectCenterX, textY, textColor, (char *)suffix, -1);
        }

        else {
            FontPrintCenter(x + QuickSelectCenterX + 1, textY + 1, shadowColor, (char *)text, -1);
            FontPrintCenter(x + QuickSelectCenterX, textY, textColor, (char *)text, -1);
        }
    }

    return entry->width;
}

// The rest of .sdata, after the wheel's ammo format string.
int32_t HudSdata15F7D0[8] __attribute__((section(".sdata"))) = {
    0x42A00000, 0x00E0C0A0, 0x80E0C0A0, 0xFFFFFFF8, 0x0000521C, 0x0000521D, 0x0000521F, 0x0000521E
};
int32_t HudNanotechFadeLimit = 8;
int32_t HudSdata15F7F4 = 0;
int32_t HudSdata15F7F8[11] __attribute__((section(".sdata"))) = {
    0x0000FFB0, 0x0000FFD0, 0x0000FFF0, 0x00000010, 0x0000000E, 0x00000010, 0xFFFFFFF0, 0x00000008, 0x00000008, 0x00000020, 0x00000014
};
// How many frames each stage of the bolt counter takes to open.
int32_t BoltHudFadeInLimit = 8;
int32_t BoltHudSlideInLimit = 8;
int32_t HudSdata15F82C = 0x00E08060;
int32_t HudSdata15F830[78] __attribute__((section(".sdata"))) = {
    0x80E08060, 0xFFFFFFE0, 0x00000008, 0xFFFFFFE2, 0x00000015, 0xFFFFFFE3, 0x0000000A, 0x0000000D,
    0x00006425, 0x00000000, 0x00000027, 0x00000000, 0x0000002E, 0x00000004, 0x00000002, 0x00000014,
    0x0000007F, 0x0000012C, 0x00000013, 0x00000064, 0x00000020, 0x00E08060, 0x00FFB080, 0x0020FF20,
    0x000000FF, 0x00000100, 0x000000B4, 0x80202080, 0x802020C0, 0x0000015E, 0x0000001B, 0x0000015E,
    0x0000002F, 0x000000FA, 0x0000007D, 0x00000000, 0x20642578, 0x65736F50, 0x00000073, 0x00000000,
    0x00007325, 0x00000000, 0x2B207325, 0x20642520, 0x70696C46, 0x00000073, 0x00000114, 0x00000172,
    0x3F333333, 0x3F333333, 0x00000050, 0x00000010, 0xFFFFFFE4, 0xFFFFFFD4, 0x00000006, 0x000000FF,
    0x800000FF, 0x0000002D, 0x00000021, 0x00000008, 0x00000008, 0x00000046, 0x0000005F, 0x00E08060,
    0x80E08060, 0x00202080, 0x80202080, 0x00000019, 0x00000008, 0x00000018, 0x000001E0, 0x0000017C,
    0x00E08080, 0x80E08080, 0x00000030, 0x00000046, 0x0000002C, 0x00000000
};

int32_t AmmoHudClearDelay = 0;
int32_t HudSdata15F96C = 0;

TEXT_PADDING(0x27BD0070, 0x00000000);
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

void HudEntry_DrawIcon(HudEntry *entry)
{
    uint8_t *fadeFrames = &entry->fadeInFrames;
    HudCounterAnimation *animation;
    int32_t target;

    if (entry->value != 0) {
        target = *(int32_t *)entry->value;
        entry->targetValue = target > -1 ? target : 0;
        animation = entry->animation;
        animation->frame = (animation->frame + 1) % 60;
        animation->phase += animation->velocity;
        animation->velocity += animation->acceleration;
        if (animation->velocity > 60)
            animation->velocity = 60;

        else if (animation->velocity < -60)
            animation->velocity = -60;

        if (animation->phase >= 0x800) {
            if (animation->velocity > 0)
                animation->acceleration = -1;
        }

        if (animation->phase >= 0x1000)
            animation->phase = 0xFFF;

        if (animation->phase < 0x7FF) {
            if (animation->velocity < 0)
                animation->acceleration = 1;
        }

        if (animation->phase < 0)
            animation->phase = 0;

        if (entry->targetValue > entry->maximum)
            entry->targetValue = entry->maximum;
    }

    if (entry->shownValue != entry->targetValue || entry->shownValue == 1) {
        entry->timer = FastScaleRoundInt(120);
        entry->shownValue = entry->targetValue;
    }

    if (entry->timer >= FastScaleRoundInt(5)) {
        if (HudNanotechFadeLimit > fadeFrames[0])
            fadeFrames[0]++;

        else if (fadeFrames[1] < HudNanotechFadeLimit)
            fadeFrames[1]++;
    }

    else {
        entry->slide = 1;
        if (fadeFrames[1] != 0)
            fadeFrames[1]--;

        else if (fadeFrames[0] != 0)
            fadeFrames[0]--;

        else
            entry->slide = -6;
    }

    HudIcon_GetAnimFrame(&entry->icon);
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_NanotechUI);

extern int16_t BoltHudCounter;

void Hud_DrawTexQuadUV_Fixed(HudEntry *entry)
{
    HudEntry_RoundFixed(entry);
    entry->counter = &BoltHudCounter;
    BoltHudCounter = 0;
}

void BoltHud_Update(HudEntry *entry)
{
    uint8_t *fadeFrames = &entry->fadeInFrames;
    int32_t bolts = HeroBolts;

    *entry->counter = (*entry->counter + 1) % 60;

    if (entry->amount != bolts) {
        entry->amount = bolts;
        entry->timer = FastScaleRoundInt(90);
    }

    if (FastScaleRoundInt(5) <= entry->timer) {
        if (fadeFrames[0] < BoltHudFadeInLimit)
            fadeFrames[0]++;

        else if (fadeFrames[1] < BoltHudSlideInLimit)
            fadeFrames[1]++;
    }

    else {
        entry->slide = 1;

        if (fadeFrames[1] != 0)
            fadeFrames[1]--;

        else if (fadeFrames[0] != 0)
            fadeFrames[0]--;

        else
            entry->slide = -6;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_BoltCountUI);

TEXT_PADDING(0x27BD0020, 0, 0x27BD0020, 0, 0x27BD0050, 0, 0x27BD00C0, 0);

void Hud_UpdateMetalDetector(HudEntry *entry)
{
    uint8_t *fadeFrames = &entry->fadeInFrames;

    if (Hero.metalDetectorSpotIsClose != 0) {
        entry->timer = FastScaleRoundInt(10);

        if (fadeFrames[0] < HudNanotechFadeLimit)
            fadeFrames[0]++;

        else if (fadeFrames[1] < HudNanotechFadeLimit)
            fadeFrames[1]++;
    }

    else {
        entry->timer = 0;
        entry->slide = 1;

        if (fadeFrames[1] != 0)
            fadeFrames[1]--;

        else if (fadeFrames[0] != 0)
            fadeFrames[0]--;

        else
            entry->slide = -6;
    }
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_MetalDetectorHud);

void Hud_DrawFlatOverlay(int32_t frame, int32_t x, int32_t y, int32_t width, int32_t height, int32_t alpha);

int32_t Hud_DrawTextBox(HudEntry *entry)
{
    int32_t x = entry->baseX;
    int32_t y = entry->baseY;

    entry->width = 0x100;
    entry->height = 0x40;

    HudEntry_ApplyAlignment(entry, &x, &y);
    HudEntry_GetSlideOffset(entry, &x, &y, entry->slide, 0);

    int32_t fillWidth = entry->amount * 0xDD / entry->maximum + 0x1B;

    Hud_DrawFlatOverlay(HudTex_GetFrame(0x7558, 1), x, y, fillWidth, 0x40, 0x80);
    Hud_DrawTexQuad(HudTex_GetFrame(0x7558, 0), x, y, 0x100, 0x40, 0x80);
    Hud_DrawTexQuad(HudTex_GetFrame(0x7558, 2), x, y, 0x20, 0x20, Hero.unk1636 ? 0x80 : 0);

    return entry->width;
}

void HudEntry_RoundFixed(HudEntry *entry)
{
    entry->timer = FastScaleRoundInt(120) + 30;
    entry->width = 32;
    entry->height = 32;
    HudEntry_CalcNumberSize(entry);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Draw_AmmoCounter);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_0024F6A0);

int32_t HudIcon_GetAnimFrame(HudIconState *icon)
{
    enum { HUD_ICON_NONE = 0xFFFF, HUD_ICON_STATIC = 0, HUD_ICON_LOOP = 1, HUD_ICON_PING_PONG = 2, HUD_ICON_RANDOM_PAUSE = 3 };
    HudIconTableEntry *entry = &Hud.icons[icon->tableIndex];
    int32_t frame = 0;

    if (entry->id != HUD_ICON_NONE) {
        switch (icon->animationMode) {
            case HUD_ICON_STATIC:
                frame = entry->variantCount;
                break;

            case HUD_ICON_LOOP:
                frame = entry->variantCount + ((worldUpdateTime - icon->timer) / entry->frameDelay) % entry->frameCount;
                break;

            case HUD_ICON_PING_PONG:
                frame = ((worldUpdateTime - icon->timer) / entry->frameDelay) % (entry->frameCount * 2 - 2);

                if (frame >= entry->frameCount) {
                    int32_t mirroredFrame = frame + 2;
                    frame = entry->frameCount * 2 - mirroredFrame;
                }

                frame += entry->variantCount;
                break;

            case HUD_ICON_RANDOM_PAUSE:
                if (icon->timer < worldUpdateTime) {
                    frame = (worldUpdateTime - icon->timer) / entry->frameDelay;

                    if (frame < entry->frameCount * 2 - 2) {
                        if (frame >= entry->frameCount) {
                            int32_t mirroredFrame = frame + 2;
                            frame = entry->frameCount * 2 - mirroredFrame;
                        }

                        frame += entry->variantCount;
                    }

                    else {
                        frame = entry->variantCount;
                        int32_t pause = FastScaleRoundInt(10);
                        int32_t randomPause = MB_randInt(FastScaleRoundInt(30));
                        icon->timer = entry->frameCount * 2 + pause + randomPause;
                    }
                }

                else
                    frame = icon->frame;

                break;
        }
    }

    icon->frame = frame;
    return frame;
}

void Hud_RegisterGameplayEntries(void);
int32_t Hud_ResetAllEntries(int32_t runUpdates)
{
    int32_t visible = 0;
    Hud_RegisterGameplayEntries();
    for (int32_t slot = 0; slot < HUD_ENTRY_COUNT; slot++) {
        HudEntry *entry = &HudEntries[slot];
        if ((entry->flags & 0x10) || Hud.forceVisible) {
            if (entry->timer < FastScaleRoundInt(10))
                entry->timer = FastScaleRoundInt(10);
        }
        if (entry->timer > 0 && --entry->timer > 0) {
            visible++;
            if (entry->slide < 30) entry->slide++;
        } else {
            if (entry->slide >= -5) entry->slide--;
        }
        if (entry->locked && entry->slide == -6)
            HudEntry_Restore(entry);
        if (runUpdates && entry->update)
            entry->update(entry);
    }
    return visible;
}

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

void Hud_DrawTexQuadOffset(HudEntry *entry, int32_t frame, int32_t x, int32_t y, int32_t flags, int32_t alpha)
{
    if (frame >= 0) {
        x += entry->offsetX;
        y += entry->offsetY;
        HudTexPage *page = &Hud.imagePages[Hud.frameRefs[frame].imageIndex];
        int32_t fullWidth = 1 << page->widthLog2;
        int32_t fullHeight = 1 << page->heightLog2;
        int32_t width = fullWidth;
        int32_t height = fullHeight;
        if (flags & 1) {
            x -= width >> 1;
            y -= height >> 1;
        }
        if (flags & 2) {
            x += width >> 2;
            y += height >> 2;
            width >>= 1;
            height >>= 1;
        }
        if (flags & 4) {
            x -= fullWidth >> 1;
            y -= fullHeight >> 1;
            width <<= 1;
            height <<= 1;
        }
        Hud_DrawTexQuad(frame, x, y, width, height, alpha);
    }
}

int32_t HudTex_GetFrame(int32_t texture, int32_t frame)
{
    int32_t icon = Hero_FindHudEntry(texture);

    if (Hud.icons[icon].id == 0xFFFF)
        return 0;

    if (frame >= Hud.icons[icon].frameCount)
        return 0;

    int32_t frameIndex = Hud.icons[icon].variantCount + frame;

    if (Hud.palettePages[Hud.frameRefs[frameIndex].paletteIndex].sourceAddress & 0x80000000)
        return 0;

    if (Hud.imagePages[Hud.frameRefs[frameIndex].imageIndex].sourceAddress & 0x80000000)
        return 0;

    return frameIndex;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", HudTex_Bind);

void Hud_DrawTexQuad(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t alpha)
{
    HudStateData *hud = &Hud;
    HudTexPage *image;
    int32_t textureWidth;
    int32_t textureHeight;
    uint64_t *packet;

    image = &hud->imagePages[hud->frameRefs[frame].imageIndex];
    textureWidth = 1 << image->widthLog2;
    textureHeight = 1 << image->heightLog2;

    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 5;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 5;

    packet = (uint64_t *)++vu1_bufPtr.tag;
    packet[0] = (uint64_t)0xE800 << 47 | 0x8001;
    packet[1] = 0x5353106;
    packet[2] = HudTex_Bind(frame);
    packet[3] = 0x156;
    packet[4] = (uint64_t)alpha << 24 | 0x7F7F7F;
    packet[5] = 0;
    packet[6] = ((xPos << 4) + Scrn.minX - 8) | ((uint64_t)((yPos << 4) + Scrn.minY - 8) << 16) | ((uint64_t)hud->depth << 32);
    packet[7] = (textureHeight << 20) + (textureWidth << 4);
    packet[8] = (((xPos + width) << 4) + Scrn.minX - 8) | ((uint64_t)(((yPos + height) << 4) + Scrn.minY - 8) << 16) | ((uint64_t)hud->depth << 32);
    packet[9] = 0;

    vu1_bufPtr.tag += 5;
}


void Hud_DrawFlatOverlay(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t alpha)
{
    uint64_t *packet;


    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 5;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 5;

    packet = (uint64_t *)++vu1_bufPtr.tag;
    packet[0] = (uint64_t)0xE800 << 47 | 0x8001;
    packet[1] = 0x5353106;
    packet[2] = HudTex_Bind(frame);
    packet[3] = 0x156;
    packet[4] = (uint64_t)alpha << 24 | 0x7F7F7F;
    packet[5] = 0;
    HudStateData *hud = &Hud;
    packet[6] = ((xPos << 4) + Scrn.minX - 8) | ((uint64_t)((yPos << 4) + Scrn.minY - 8) << 16) | ((uint64_t)hud->depth << 32);
    packet[7] = (height << 20) + (width << 4);
    packet[8] = (((xPos + width) << 4) + Scrn.minX - 8) | ((uint64_t)(((yPos + height) << 4) + Scrn.minY - 8) << 16) | ((uint64_t)hud->depth << 32);
    packet[9] = 0;

    vu1_bufPtr.tag += 5;
}


void Hud_DrawTexHeaderQuad(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t alpha)
{
    HudTexPage *image;
    int32_t textureWidth;
    int32_t textureHeight;
    uint64_t *packet;

    image = &Hud.imagePages[Hud.frameRefs[frame].imageIndex];
    textureWidth = 1 << image->widthLog2;
    textureHeight = 1 << image->heightLog2;

    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 7;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 7;

    packet = (uint64_t *)++vu1_bufPtr.tag;
    packet[0] = (uint64_t)0xB400 << 48 | 0x8001;
    packet[1] = (uint64_t)0x535 << 32 | 0x35353106;
    packet[2] = HudTex_Bind(frame);
    packet[3] = 0x154;
    packet[4] = (uint64_t)alpha << 24 | 0x7F7F7F;
    packet[5] = textureWidth << 4;
    packet[6] = ((xPos << 4) + Scrn.minX - 8) | ((uint64_t)(((yPos + height) << 4) + Scrn.minY - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[7] = (textureHeight << 20) + (textureWidth << 4);
    packet[8] = ((xPos << 4) + Scrn.minX - 8) | ((uint64_t)((yPos << 4) + Scrn.minY - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[9] = 0;
    packet[10] = (((xPos + width) << 4) + Scrn.minX - 8) | ((uint64_t)(((yPos + height) << 4) + Scrn.minY - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[11] = textureHeight << 20;
    packet[12] = (((xPos + width) << 4) + Scrn.minX - 8) | ((uint64_t)((yPos << 4) + Scrn.minY - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[13] = 0;

    vu1_bufPtr.tag += 7;
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", Hud_DrawEffectTexQuad);

void Hud_DrawTexQuadUV(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t alpha)
{
    HudStateData *hud = &Hud;
    HudTexPage *image;
    int32_t textureWidth;
    int32_t textureHeight;
    uint64_t *packet;

    image = &hud->imagePages[hud->frameRefs[frame].imageIndex];
    textureWidth = 1 << image->widthLog2;
    textureHeight = 1 << image->heightLog2;

    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 5;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 5;

    packet = (uint64_t *)++vu1_bufPtr.tag;
    packet[0] = (uint64_t)0xE800 << 47 | 0x8001;
    packet[1] = 0x5353106;
    packet[2] = HudTex_Bind(frame);
    packet[3] = 0x156;
    packet[4] = (uint64_t)alpha << 24 | 0x7F7F7F;
    packet[5] = 0;
    packet[6] = (xPos + Scrn.minX - 8) | ((uint64_t)(yPos + Scrn.minY - 8) << 16) | ((uint64_t)hud->depth << 32);
    packet[7] = (textureHeight << 20) + (textureWidth << 4);
    packet[8] = (xPos + width + Scrn.minX - 8) | ((uint64_t)(yPos + height + Scrn.minY - 8) << 16) | ((uint64_t)hud->depth << 32);
    packet[9] = 0;

    vu1_bufPtr.tag += 5;
}


void Hud_DrawTexQuadF(int32_t frame, int32_t xPos, int32_t yPos, int32_t width, int32_t height, int32_t minU, int32_t minV, int32_t alpha)
{
    HudStateData *hud = &Hud;
    HudTexPage *image;
    int32_t textureWidth;
    int32_t textureHeight;
    uint64_t *packet;

    image = &hud->imagePages[hud->frameRefs[frame].imageIndex];
    textureWidth = 1 << (image->widthLog2 + 4);
    textureHeight = 1 << (image->heightLog2 + 4);

    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 5;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 5;

    packet = (uint64_t *)++vu1_bufPtr.tag;
    packet[0] = (uint64_t)0xE800 << 47 | 0x8001;
    packet[1] = 0x5353106;
    packet[2] = HudTex_Bind(frame);
    packet[3] = 0x156;
    packet[4] = (uint64_t)alpha << 24 | 0x7F7F7F;
    packet[5] = minU | ((uint64_t)minV << 16);
    packet[6] = (xPos + Scrn.minX - 8) | ((uint64_t)(yPos + Scrn.minY - 8) << 16) | ((uint64_t)hud->depth << 32);
    packet[7] = (minU + textureWidth) | ((uint64_t)(minV + textureHeight) << 16);
    packet[8] = (xPos + width + Scrn.minX - 8) | ((uint64_t)(yPos + height + Scrn.minY - 8) << 16) | ((uint64_t)hud->depth << 32);
    packet[9] = 0;

    vu1_bufPtr.tag += 5;
}


void Hud_DrawTexQuad4Pt(uint64_t texture, int32_t xPos, int32_t yPos, int32_t widthLog2, int32_t heightLog2, int32_t width, int32_t height, int32_t minU, int32_t minV, int32_t alpha)
{
    uint64_t *packet;
    int64_t firstUV;


    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 5;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 5;
    firstUV = minU | ((int64_t)minV << 16);

    packet = (uint64_t *)++vu1_bufPtr.tag;
    packet[0] = (uint64_t)0xE800 << 47 | 0x8001;
    packet[1] = 0x5353106;
    packet[2] = texture;
    packet[4] = (int64_t)alpha << 24 | 0x7F7F7F;
    packet[3] = 0x156;
    packet[5] = firstUV;
    packet[6] = (xPos + Scrn.minX - 8) | ((int64_t)(yPos + Scrn.minY - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[7] = (minU + (1 << (widthLog2 + 4))) | ((int64_t)(minV + (1 << (heightLog2 + 4))) << 16);
    packet[8] = (xPos + width + Scrn.minX - 8) | ((int64_t)(yPos + height + Scrn.minY - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[9] = 0;

    vu1_bufPtr.tag += 5;
}


void Hud_DrawRotatedSprite16(float centerX, float centerY, float width, float height, float angle, int32_t textureWidth, int32_t textureHeight, uint64_t texture)
{
    Vec4 heightOffset;
    Vec4 widthOffset;
    Vec4 center;
    Vec4 rightTop;
    Vec4 rightBottom;
    Vec4 leftTop;
    Vec4 leftBottom;
    DmaTag *tag;
    uint64_t *packet;

    center.x = centerX;
    center.y = centerY;
    heightOffset.x = height * FastAngleCosF(angle);
    heightOffset.y = height * FastAngleSinF(angle);
    widthOffset.x = -width * FastAngleSinF(angle);
    widthOffset.y = width * FastAngleCosF(angle);
    FastVec3Add(&rightTop, &center, &heightOffset);
    FastSubVec3(&rightTop, &rightTop, &widthOffset);
    FastVec3Add(&rightBottom, &center, &heightOffset);
    FastVec3Add(&rightBottom, &rightBottom, &widthOffset);
    FastSubVec3(&leftTop, &center, &heightOffset);
    FastSubVec3(&leftTop, &leftTop, &widthOffset);
    FastSubVec3(&leftBottom, &center, &heightOffset);
    FastVec3Add(&leftBottom, &leftBottom, &widthOffset);

    vu1_bufPtr.tag->tag = (DMA_TAG_CNT | 7);
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = (VIF_DIRECT | 7);
    tag = vu1_bufPtr.tag;
    packet = (uint64_t *)(tag + 1);
    vu1_bufPtr.tag = tag + 1;
    packet[0] = 0xB400000000008001;
    packet[1] = 0x53535353106;
    packet[2] = texture;
    packet[3] = 0x154;
    packet[4] = 0x807F7F7F;
    packet[5] = textureWidth << 4;
    packet[6] = (((int32_t)rightTop.x + Scrn.minX) - 8) | ((uint64_t)(((int32_t)rightTop.y + Scrn.minY) - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[7] = (textureHeight << 20) + (textureWidth << 4);
    packet[8] = (((int32_t)rightBottom.x + Scrn.minX) - 8) | ((uint64_t)(((int32_t)rightBottom.y + Scrn.minY) - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[9] = 0;
    packet[10] = (((int32_t)leftTop.x + Scrn.minX) - 8) | ((uint64_t)(((int32_t)leftTop.y + Scrn.minY) - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[11] = textureHeight << 20;
    packet[12] = (((int32_t)leftBottom.x + Scrn.minX) - 8) | ((uint64_t)(((int32_t)leftBottom.y + Scrn.minY) - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[13] = 0;

    vu1_bufPtr.tag = (DmaTag *)((uint8_t *)vu1_bufPtr.tag + 0x70);
}


void Hud_DrawEffectTexQuadUV(int32_t frame, int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t minU, int32_t minV, int32_t maxU, int32_t maxV, int32_t alpha)
{
    uint64_t *packet;


    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 5;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 5;

    packet = (uint64_t *)++vu1_bufPtr.tag;
    packet[0] = (uint64_t)0xE800 << 47 | 0x8001;
    packet[1] = 0x5353106;
    packet[2] = HudTex_Bind(frame);
    packet[3] = 0x156;
    packet[4] = (uint64_t)alpha << 24 | 0x7F7F7F;
    packet[5] = minU | ((uint64_t)minV << 16);
    packet[6] = (left + Scrn.minX - 8) | ((uint64_t)(top + Scrn.minY - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[7] = maxU | ((uint64_t)maxV << 16);
    packet[8] = (right + Scrn.minX - 8) | ((uint64_t)(bottom + Scrn.minY - 8) << 16) | ((uint64_t)Hud.depth << 32);
    packet[9] = 0;

    vu1_bufPtr.tag += 5;
}


void HudTex_BuildUploadPacket(uint32_t source, int32_t destination, int32_t format, int32_t widthLog2, int32_t heightLog2, int32_t immediate)
{
    sceGsLoadImage local;
    sceGsLoadImage *image;
    int32_t quadWords = 1 << (widthLog2 + heightLog2 - 4);
    int32_t bufferWidth = (1 << widthLog2) >> 6;
    if (bufferWidth <= 0)
        bufferWidth = 1;

    if (immediate == 0) {
        vu1_bufPtr.tag->tag = DMA_TAG_CNT | 6;
        vu1_bufPtr.tag->addr = 0;
        vu1_bufPtr.tag->vif0 = 0;
        vu1_bufPtr.tag->vif1 = VIF_DIRECT | 6;
        DmaTag *tag = vu1_bufPtr.tag;
        image = (sceGsLoadImage *)(tag + 1);
        vu1_bufPtr.tag = tag + 7;
    } else {
        image = &local;
    }

    sceGsSetDefLoadImage(image, destination, bufferWidth, format, 0, 0, 1 << widthLog2, 1 << heightLog2);
    if (immediate == 0) {
        vu1_bufPtr.tag->tag = quadWords | DMA_TAG_REF;
        vu1_bufPtr.tag->addr = source;
        vu1_bufPtr.tag->vif0 = 0;
        vu1_bufPtr.tag->vif1 = quadWords | VIF_DIRECT;
        vu1_bufPtr.tag++;
    } else {
        FlushCache(0);
        sceGsExecLoadImage(image, (u_long128 *)source);
    }
}

void Hud_DrawFlatRect(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint64_t prim, int32_t pixels)
{
    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 3;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 3;
    uint64_t *packet = (uint64_t *)vu1_bufPtr.tag++;
    packet[2] = (uint64_t)0x8800 << 47 | 1;
    packet[3] = 0x4410;
    packet[4] = 0x41;
    packet[5] = prim;
    if (pixels != 0) {
        packet[6] = (x0 + Scrn.minX - 8) | ((uint64_t)(y0 + Scrn.minY - 8) << 16) | (uint64_t)0xFFFFF000 << 24;
        packet[7] = (x1 + Scrn.minX - 8) | ((uint64_t)(y1 + Scrn.minY - 8) << 16) | (uint64_t)0xFFFFF000 << 24;
    } else {
        packet[6] = ((x0 << 4) + Scrn.minX - 0x10) | ((uint64_t)((y0 << 4) + Scrn.minY - 0x10) << 16) | (uint64_t)0xFFFFF000 << 24;
        packet[7] = ((x1 << 4) + Scrn.minX - 0x10) | ((uint64_t)((y1 << 4) + Scrn.minY - 0x10) << 16) | (uint64_t)0xFFFFF000 << 24;
    }

    vu1_bufPtr.tag += 3;
}

void Hud_DrawFlatRectFixed(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint64_t prim, int32_t pixels)
{
    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 3;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 3;
    uint64_t *packet = (uint64_t *)vu1_bufPtr.tag++;
    packet[2] = (uint64_t)0x8800 << 47 | 1;
    packet[3] = 0x4410;
    packet[4] = 0x46;
    packet[5] = prim;
    if (pixels != 0) {
        packet[6] = (x0 + Scrn.minX - 8) | ((uint64_t)(y0 + Scrn.minY - 8) << 16) | (uint64_t)0xFFFFF000 << 24;
        packet[7] = (x1 + Scrn.minX - 8) | ((uint64_t)(y1 + Scrn.minY - 8) << 16) | (uint64_t)0xFFFFF000 << 24;
    } else {
        packet[6] = ((x0 << 4) + Scrn.minX - 0x10) | ((uint64_t)((y0 << 4) + Scrn.minY - 0x10) << 16) | (uint64_t)0xFFFFF000 << 24;
        packet[7] = ((x1 << 4) + Scrn.minX - 0x10) | ((uint64_t)((y1 << 4) + Scrn.minY - 0x10) << 16) | (uint64_t)0xFFFFF000 << 24;
    }

    vu1_bufPtr.tag += 3;
}

void Hud_DrawFlatRect4Col(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint64_t prim, uint32_t z, int32_t pixels)
{
    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 3;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 3;
    uint64_t *packet = (uint64_t *)vu1_bufPtr.tag++;
    packet[2] = (uint64_t)0x8800 << 47 | 1;
    packet[3] = 0x4410;
    packet[4] = 0x46;
    packet[5] = prim;
    if (pixels != 0) {
        packet[6] = (x0 + Scrn.minX - 8) | ((uint64_t)(y0 + Scrn.minY - 8) << 16) | (uint64_t)z << 32;
        packet[7] = (x1 + Scrn.minX - 8) | ((uint64_t)(y1 + Scrn.minY - 8) << 16) | (uint64_t)z << 32;
    } else {
        packet[6] = ((x0 << 4) + Scrn.minX - 0x10) | ((uint64_t)((y0 << 4) + Scrn.minY - 0x10) << 16) | (uint64_t)z << 32;
        packet[7] = ((x1 << 4) + Scrn.minX - 0x10) | ((uint64_t)((y1 << 4) + Scrn.minY - 0x10) << 16) | (uint64_t)z << 32;
    }

    vu1_bufPtr.tag += 3;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_002519B8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/hud", func_00251AA8);

void Hud_DrawTextBoxFrame(int32_t x, int32_t y, int32_t width, int32_t height, int32_t alpha)
{
    int32_t middle = HudTex_GetFrame(0x7580, 0);
    int32_t border = HudTex_GetFrame(0x7580, 1);
    Hud_DrawTexQuad(border, x, y, 32, height, alpha);
    Hud_DrawTexQuad(middle, x + 32, y, width - 64, height, alpha);
    x += width;
    Hud_DrawTexHeaderQuad(border, x - 32, y, 32, height, alpha);
}

void Hud_DrawTextBoxCentered(int32_t x, int32_t y, int32_t color, char *text)
{
    int32_t alpha = color >> 24;
    if (alpha > 80)
        alpha = 80;
    int32_t shadow = color & 0xff000000;
    int32_t left = FontPrintCenterLarge(x + 1, y + 1, (uint64_t)shadow, text, -1) - 32;
    Hud_DrawTextBoxFrame(left, y - 8, (x - left) * 2, 32, alpha);
    FontPrintCenterLarge(x, y, (uint64_t)color, text, -1);
}
