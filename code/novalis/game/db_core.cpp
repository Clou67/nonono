#include "stdint.h"
#include "common.h"
#include "draw.h"
#include "debug.h"
#include "libc.h"
#include "hero.h"
#include "camera.h"
#include "fastfunc.h"
#include "mobyutil.h"
#include "mathfunc_inline.h"

char *pPBuf = PrintBuffer;
int32_t PrintIndex = 0;

void ResetDebugEnables(void)
{
    int32_t enabled = 1;
    for (int32_t flag = DRAW_CONFIG_ENABLE_COUNT - 1; flag >= 0; --flag)
        drawConfig.enables[flag] = enabled;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/db_core", func_00215278);

void DebugFontQueue(int32_t x, int32_t y, uint32_t color, char *text)
{
    DebugFontEntries[PrintIndex].x = x;
    DebugFontEntries[PrintIndex].y = y;
    DebugFontEntries[PrintIndex].color = color;
    DebugFontEntries[PrintIndex].text = pPBuf;
    PrintIndex++;

    pPBuf += sprintf(pPBuf, "%s", text) + 1;
}

void DebugFontFlush(void)
{
    for (int32_t entryIndex = 0; entryIndex < PrintIndex; entryIndex++) {
        DebugFontEntry *entry = &DebugFontEntries[entryIndex];
        DebugFontDrawString(entry->x, entry->y, entry->color, entry->text);
    }

    PrintIndex = 0;
    pPBuf = PrintBuffer;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/db_core", DebugFontDrawString);

int32_t DebugFontPrintCenter(int32_t x, int32_t y, uint32_t color, char *text)
{
    int32_t width = 0;
    uint8_t *cursor = (uint8_t *)text;
    while (*cursor) {
        uint8_t character = *cursor++ - 0x20;
        int32_t glyph = character;
        if (character >= 0x60)
            glyph = 0x20;

        width += DebugFontCharWidths[glyph];
    }

    x -= width >> 1;
    DebugFontQueue(x, y, color, text);
    return x;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/db_core", func_00215670);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/db_core", DebugCamera);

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
