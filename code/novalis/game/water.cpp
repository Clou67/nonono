#include "common.h"
#include "water.h"
#include "fastfunc.h"

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_InitAll);

void WaterTile_CalcGridBsphere(Vec4 *position, WaterGridBounds *bounds)
{
    bounds->x = FastFloatToInt((position->x + WaterGrid.offsetX) * 1024.0f);
    bounds->y = FastFloatToInt((position->y + WaterGrid.offsetY) * 1024.0f);
    bounds->z = FastFloatToInt((position->z - 1.0f) * 1024.0f);
    bounds->radiusX = FastFloatToInt(WaterGrid.radius * 1024.0f);
    bounds->radiusY = FastFloatToInt(WaterGrid.radius * 1024.0f);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_LookupTile);

enum { WATER_WAVE_REFERENCE_SAMPLE = 16, WATER_WAVE_SAMPLE_COUNT = 92 };
extern float WaterWaveTable[WATER_WAVE_SAMPLE_COUNT];

void WaterWave_ScaleTable(float height)
{
    float scale = height / WaterWaveTable[WATER_WAVE_REFERENCE_SAMPLE];
    float *sample = WaterWaveTable;

    for (unsigned int index = 0; index < WATER_WAVE_SAMPLE_COUNT; index++)
        *sample++ *= scale;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_StepSim);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_UpdateWaves);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_UpdateUVs);

void WaterTile_PutDropThunk(WaterTile *tile, int tiles, float x, float y, float radius, float height)
{
    WaterTile_PutDrop(tile, tiles, x, y, radius, height, 0);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_PutDrop);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_GetHeight);

void WaterTile_BuildVertexGrid(Vec4 *position)
{
    // The VU consumes these packed xyz vertices from PS2 scratchpad RAM.
    float y = position->y + WaterGrid.offsetY;
    volatile float *out = (volatile float *)0x70002000;
    int row = 0;
    do {
        int nextRow = row + 1;
        float x = position->x + WaterGrid.offsetX;
        float *height = (float *)0x70000010 + nextRow * 24;
        for (int col = 16; col >= 0; col--) {
            *out++ = x;
            *out++ = y;
            *out++ = *height++ + position->z;
            x += WaterGrid.stepX;
        }
        y += WaterGrid.stepY;
        row = nextRow;
    } while (row < 17);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_CullAndDrawCell);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_DrawCellOvl);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_DrawAll);

void SetupVU1WorldDraw(void);

void WaterSheet_Prepare(void)
{
    SetupVU1WorldDraw();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterSheet_DrawAll);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", func_002B9A30);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", UpdateWater);
