#include "stdint.h"
#include "common.h"
#include "water.h"
#include "fastfunc.h"
#include "libc.h"

int32_t WaterBufCurrent __attribute__((section(".sdata"))) = 0;
int32_t WaterBufPrev = 1;
int32_t WaterBufShown = 2;
float WaterLerpT = 1.1f;

void WaterTile_InitAll(WaterTile *tiles, int32_t tileCount)
{
    int32_t tileIndex;

    for (tileIndex = 0; tileIndex < tileCount; tileIndex++) {
        int32_t bufferIndex;

        for (bufferIndex = 0; bufferIndex < 3; bufferIndex++) {
            memset(tiles[tileIndex].buf[bufferIndex].height, 0, 0x400);
            memset(tiles[tileIndex].buf[bufferIndex].heightTop, 0, 0x40);
            memset(tiles[tileIndex].buf[bufferIndex].heightLeft, 0, 0x40);
            memset(tiles[tileIndex].buf[bufferIndex].heightBottom, 0, 0x40);
            memset(tiles[tileIndex].buf[bufferIndex].heightBottom2, 0, 0x40);
            memset(tiles[tileIndex].buf[bufferIndex].heightRight, 0, 0x40);
            memset(tiles[tileIndex].buf[bufferIndex].heightRight2, 0, 0x40);
            memset(tiles[tileIndex].buf[bufferIndex].heightCorner, 0, 0x18);
        }

        tiles[tileIndex].rotAngle.x = 1.57079637f;
        tiles[tileIndex].rotAngle.y = -1.57079637f;
        tiles[tileIndex].rotRate.x = 0.02f;
        tiles[tileIndex].rotRate.y = -0.031f;
        tiles[tileIndex].wig_size = 0.03f;
        tiles[tileIndex].scroll.x = 0;
        tiles[tileIndex].scroll.y = 0;
        tiles[tileIndex].scrollRate.x = -0.0016f;
        tiles[tileIndex].scrollRate.y = -0.0016f;
        tiles[tileIndex].flags = 0;
    }
}


void WaterTile_CalcGridBsphere(Vec4 *position, WaterTileBox *bounds)
{
    bounds->min_x = FastFloatToInt((position->x + WaterGrid.TileOffset.x) * 1024.0f);
    bounds->min_y = FastFloatToInt((position->y + WaterGrid.TileOffset.y) * 1024.0f);
    bounds->min_z = FastFloatToInt((position->z - 1.0f) * 1024.0f);
    bounds->size_x = FastFloatToInt(WaterGrid.TileSize.x * 1024.0f);
    bounds->size_y = FastFloatToInt(WaterGrid.TileSize.x * 1024.0f);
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
        if (tiles[tileIndex].mask) {
            StageTileBuf((WaterTileBuf *)0x70000000, &tiles[tileIndex].buf[WaterBufCurrent]);
            WaterTile_StepWave((WaterTileBuf *)0x70000000, tileIndex, WaterBufPrev, tiles);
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
    if (WaterLerpT >= 1.0f - WaterGrid.waveInc) {
        WaterLerpT = WaterGrid.waveInc;
        WaterTile_StepSim(tiles, count);
        WaterBufShown = WaterBufPrev;
    } else {
        WaterBufShown = 2;
        if (count > 0) {
            WaterTile *tile = tiles;
            int32_t remaining = count;
            do {
                if (tile->mask)
                    WaterTileBufLerp(&tile->buf[WaterBufShown], &tile->buf[WaterBufPrev], &tile->buf[WaterBufCurrent], WaterLerpT);
                tile++;
            } while (--remaining);
        }
    }
    WaterLerpT += WaterGrid.waveInc;
}

void WaterTile_UpdateUVs(WaterTile *tile)
{
    float offset = tile->scroll.x + tile->scrollRate.x;
    tile->scroll.x = offset;
    if (1.0f < offset)
        tile->scroll.x = offset - 1.0f;

    if (tile->scroll.x < 0.0f)
        tile->scroll.x += 1.0f;

    offset = tile->scroll.y + tile->scrollRate.y;
    tile->scroll.y = offset;
    if (1.0f < offset)
        tile->scroll.y = offset - 1.0f;

    if (tile->scroll.y < 0.0f)
        tile->scroll.y += 1.0f;

    tile->rotAngle.x = FastAddRots(tile->rotAngle.x, tile->rotRate.x);
    tile->rotAngle.y = FastAddRots(tile->rotAngle.y, tile->rotRate.y);
    float firstU = tile->scroll.x + FastAngleSinF(tile->rotAngle.x) * tile->wig_size;
    float firstV = tile->scroll.y + FastAngleCosF(tile->rotAngle.x) * tile->wig_size;
    float secondU = tile->scroll.x + FastAngleSinF(tile->rotAngle.y) * tile->wig_size;
    float secondV = tile->scroll.y + FastAngleCosF(tile->rotAngle.y) * tile->wig_size;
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
    float y = position->y + WaterGrid.TileOffset.y;
    volatile float *out = (volatile float *)0x70002000;
    int32_t row = 0;
    do {
        int32_t nextRow = row + 1;
        float x = position->x + WaterGrid.TileOffset.x;
        float *height = (float *)0x70000010 + nextRow * 24;
        for (int32_t col = 16; col >= 0; col--) {
            *out++ = x;
            *out++ = y;
            *out++ = *height++ + position->z;
            x += WaterGrid.TileGridSize.x;
        }
        y += WaterGrid.TileGridSize.y;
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
