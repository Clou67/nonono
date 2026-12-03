#include "stdint.h"
#include "common.h"
#include "water.h"
#include "fastfunc.h"

int32_t WaterBufCurrent __attribute__((section(".sdata"))) = 0;
int32_t WaterBufPrev = 1;
int32_t WaterBufShown = 2;
float WaterLerpT = 1.1f;

#include "libc.h"
void WaterTile_InitAll(WaterTile *records, int32_t tile_count) {
    int32_t tileIndex;
    for (tileIndex = 0; tileIndex < tile_count; tileIndex++) {
        int32_t bufferIndex;
        for (bufferIndex = 0; bufferIndex < 3; bufferIndex++) {
            memset(records[tileIndex].buffers[bufferIndex].heights, 0, 0x400);
            memset(records[tileIndex].buffers[bufferIndex].edges[0], 0, 0x40);
            memset(records[tileIndex].buffers[bufferIndex].edges[1], 0, 0x40);
            memset(records[tileIndex].buffers[bufferIndex].edges[2], 0, 0x40);
            memset(records[tileIndex].buffers[bufferIndex].edges[4], 0, 0x40);
            memset(records[tileIndex].buffers[bufferIndex].edges[3], 0, 0x40);
            memset(records[tileIndex].buffers[bufferIndex].edges[5], 0, 0x40);
            memset(records[tileIndex].buffers[bufferIndex].tail, 0, 0x18);
        }
        records[tileIndex].uvAngle0 = 1.57079637f;
        records[tileIndex].uvAngle1 = -1.57079637f;
        records[tileIndex].uvAngularSpeed0 = 0.02f;
        records[tileIndex].uvAngularSpeed1 = -0.031f;
        records[tileIndex].uvAmplitude = 0.03f;
        records[tileIndex].scrollU = 0;
        records[tileIndex].scrollV = 0;
        records[tileIndex].scrollSpeedU = -0.0016f;
        records[tileIndex].scrollSpeedV = -0.0016f;
        records[tileIndex].simFlags = 0;
    }
}


void WaterTile_CalcGridBsphere(Vec4 *position, WaterGridBounds *bounds)
{
    bounds->x = FastFloatToInt((position->x + WaterGrid.offsetX) * 1024.0f);
    bounds->y = FastFloatToInt((position->y + WaterGrid.offsetY) * 1024.0f);
    bounds->z = FastFloatToInt((position->z - 1.0f) * 1024.0f);
    bounds->radiusX = FastFloatToInt(WaterGrid.radius * 1024.0f);
    bounds->radiusY = FastFloatToInt(WaterGrid.radius * 1024.0f);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/water", WaterTile_LookupTile);


void WaterWave_ScaleTable(float height)
{
    float scale = height / WaterWaveTable[WATER_WAVE_REFERENCE_SAMPLE];
    float *sample = WaterWaveTable;

    for (uint32_t index = 0; index < WATER_WAVE_SAMPLE_COUNT; index++)
        *sample++ *= scale;
}

void WaterTile_StepSim(WaterTile *tiles, int32_t count)
{
    int32_t tileIndex = 0;
    if (count > 0) {
    do {
        if (tiles[tileIndex].active) {
            StageTileBuf((WaterTileBuffer *)0x70000000, &tiles[tileIndex].buffers[WaterBufCurrent]);
            WaterTile_StepWave((WaterTileBuffer *)0x70000000, tileIndex, WaterBufPrev, tiles);
        }
        tileIndex++;
    } while (tileIndex < count);
    }
    int32_t oldCurrent = WaterBufCurrent;
    WaterBufCurrent = WaterBufPrev;
    WaterBufPrev = oldCurrent;
}

void WaterTile_UpdateWaves(WaterTile *tiles, int32_t count)
{
    if (WaterLerpT >= 1.0f - WaterGrid.simStep) {
        WaterLerpT = WaterGrid.simStep;
        WaterTile_StepSim(tiles, count);
        WaterBufShown = WaterBufPrev;
    } else {
        WaterBufShown = 2;
        if (count > 0) {
            WaterTile *tile = tiles;
            int32_t remaining = count;
            do {
                if (tile->active)
                    WaterTileBufLerp(&tile->buffers[WaterBufShown], &tile->buffers[WaterBufPrev], &tile->buffers[WaterBufCurrent], WaterLerpT);
                tile++;
            } while (--remaining);
        }
    }
    WaterLerpT += WaterGrid.simStep;
}

void WaterTile_UpdateUVs(WaterTile *tile)
{
    float offset = tile->scrollU + tile->scrollSpeedU;
    tile->scrollU = offset;
    if (1.0f < offset)
        tile->scrollU = offset - 1.0f;

    if (tile->scrollU < 0.0f)
        tile->scrollU += 1.0f;

    offset = tile->scrollV + tile->scrollSpeedV;
    tile->scrollV = offset;
    if (1.0f < offset)
        tile->scrollV = offset - 1.0f;

    if (tile->scrollV < 0.0f)
        tile->scrollV += 1.0f;

    tile->uvAngle0 = FastAddRots(tile->uvAngle0, tile->uvAngularSpeed0);
    tile->uvAngle1 = FastAddRots(tile->uvAngle1, tile->uvAngularSpeed1);
    float firstU = tile->scrollU + FastAngleSinF(tile->uvAngle0) * tile->uvAmplitude;
    float firstV = tile->scrollV + FastAngleCosF(tile->uvAngle0) * tile->uvAmplitude;
    float secondU = tile->scrollU + FastAngleSinF(tile->uvAngle1) * tile->uvAmplitude;
    float secondV = tile->scrollV + FastAngleCosF(tile->uvAngle1) * tile->uvAmplitude;
    for (int32_t index = 0; index < WATER_WAVE_SAMPLE_COUNT; index += 2) {
        if (WaterUVSelectors[index >> 1] == 0) {
            WaterWaveTable[index] = WaterBaseUVs[index] + firstU;
            WaterWaveTable[index + 1] = WaterBaseUVs[index + 1] + firstV;
        }

        else {
            WaterWaveTable[index] = WaterBaseUVs[index] + secondU;
            WaterWaveTable[index + 1] = WaterBaseUVs[index + 1] + secondV;
        }
    }
}


void WaterTile_PutDropThunk(WaterTile *tile, int32_t tiles, float x, float y, float radius, float height)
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
    int32_t row = 0;
    do {
        int32_t nextRow = row + 1;
        float x = position->x + WaterGrid.offsetX;
        float *height = (float *)0x70000010 + nextRow * 24;
        for (int32_t col = 16; col >= 0; col--) {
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
