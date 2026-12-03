#include "common.h"
#include "draw.h"
#include "debug.h"
#include "libc.h"
#include "hero.h"
#include "camera.h"
#include "fastfunc.h"
#include "mobyutil.h"
#include "mathfunc_inline.h"

char *DebugFontTextCursor = DebugFontText;
int DebugFontEntryCount = 0;

void ResetDebugEnables(void)
{
    int enabled = 1;
    for (int flag = DRAW_CONFIG_ENABLE_COUNT - 1; flag >= 0; --flag)
        drawConfig.enables[flag] = enabled;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", func_00215278);

void DebugFontQueue(int x, int y, unsigned int color, char *text)
{
    DebugFontEntries[DebugFontEntryCount].x = x;
    DebugFontEntries[DebugFontEntryCount].y = y;
    DebugFontEntries[DebugFontEntryCount].color = color;
    DebugFontEntries[DebugFontEntryCount].text = DebugFontTextCursor;
    DebugFontEntryCount++;

    DebugFontTextCursor += sprintf(DebugFontTextCursor, "%s", text) + 1;
}

void DebugFontFlush(void)
{
    for (int entryIndex = 0; entryIndex < DebugFontEntryCount; entryIndex++) {
        DebugFontEntry *entry = &DebugFontEntries[entryIndex];
        DebugFontDrawString(entry->x, entry->y, entry->color, entry->text);
    }

    DebugFontEntryCount = 0;
    DebugFontTextCursor = DebugFontText;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", DebugFontDrawString);

int DebugFontPrintCenter(int x, int y, unsigned int color, char *text)
{
    int width = 0;
    unsigned char *cursor = (unsigned char *)text;
    while (*cursor) {
        unsigned char character = *cursor++ - 0x20;
        int glyph = character;
        if (character >= 0x60)
            glyph = 0x20;

        width += DebugFontCharWidths[glyph];
    }

    x -= width >> 1;
    DebugFontQueue(x, y, color, text);
    return x;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", func_00215670);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", DebugCamera);

void UpdateDebugCamera(void)
{
    float angle = FastAddRots(GameCamera.rot.z, Debug.heroAngleOffset);
    float sine = FastAngleSinF(angle);

    Hero.position.x = GameCamera.position.x + sine * Debug.heroDistance;
    Hero.position.y = GameCamera.position.y + FastAngleCosF(angle) * Debug.heroDistance;
    Hero.position.z = GameCamera.position.z + Debug.heroHeight;
    Hero.rotation.z = FastAddRots(GameCamera.rot.z, Debug.heroYawOffset);
    FastEulerToMtx1(&Hero.mtx, &Hero.rotation);

    MobyInstance *heroMoby = Hero.moby;
    CopyVec4Inline(&heroMoby->pos, &Hero.position);
    CopyVec4Inline(&heroMoby->rotation, &Hero.rotation);
    FastMemCopy32(&heroMoby->transform, &Hero.mtx, 0x30);
    PostUpdateMoby(Hero.moby);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", UpdateDebugSelections);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", func_002174D8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", DrawDebugMenu);

void STUB_002187f8(void)
{
}

void STUB_00218800(void)
{
}

void STUB_00218808(void)
{
}

void STUB_00218810(void)
{
}

void STUB_00218818(void)
{
}

void STUB_00218820(void)
{
}

void STUB_00218828(void)
{
}

void STUB_00218830(void)
{
}
