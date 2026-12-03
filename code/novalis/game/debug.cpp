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
#include "viewcontext.h"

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

void ScreenPosFromWorldSpace(ScreenPoint *screen, Vec4 *world)
{
    Mtx4 translation;
    Mtx4 view;
    Vec4 scaled;
    Vec4 projected;

    FastMtx4Identity(&translation.v0.x);

    translation.v3.x = -GameCamera.position.x * 1024.0f;
    translation.v3.y = -GameCamera.position.y * 1024.0f;
    translation.v3.z = -GameCamera.position.z * 1024.0f;

    FastMtxTransform(&view, &GameCamera.matrix, &translation);
    FastVec3Scale(&scaled, world, 1024.0f);
    scaled.w = 1.0f;
    FastTransformVec4(&projected, &scaled, &view);

    float scale = VC.fog0 / projected.w;
    screen->depth = projected.z * 0.0009765625f;

    float x = projected.x * scale + 2048.0f;
    float y = projected.y * scale + 2048.0f;
    projected.x = x;
    projected.y = y;

    screen->x = x * 16.0f;
    screen->y = y * 16.0f;
}

struct LevelDrawCounterState {
    char unk_00[0x1B0];
    int32_t unk_1B0;
    char unk_1B4[0x1B0];
    int32_t frameCount;
    int32_t previousFrameCount;
};

extern LevelDrawCounterState LevelDrawCounters;

void ResetLevelCounters(void)
{
    int32_t frameCount = LevelDrawCounters.frameCount;
    LevelDrawCounters.unk_1B0 = 0;
    LevelDrawCounters.previousFrameCount = frameCount;
    LevelDrawCounters.frameCount = 0;
}

void STUB_00218990(void)
{
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", printf_stub2);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/debug", printf_stub3);
