#ifndef WATER_H
#define WATER_H

#include "stdint.h"

struct Vec4;
struct WaterTile;

extern int32_t WaterTileCnt;
// A flat disc of water outside the water tiles: active flag, centre (w is the radius).
extern int32_t CollWaterDiscActive;
extern Vec4 CollWaterDisc;

int32_t WaterTile_GetHeight(float *height, float x, float y, float z);

void WaterTile_PutDrop(WaterTile *tile, int32_t tiles, float x, float y, float radius, float height, int32_t mode);

void WaterSheet_Prepare(void);

void WaterTile_PutDropThunk(WaterTile *tile, int32_t tiles, float x, float y, float radius, float height);

void WaterWave_ScaleTable(float height);


#include "moby.h"
struct WaterGridState {
    float radius;
    float unk04;
    float offsetX;
    float offsetY;
    float stepX;
    float stepY;
    float unk18[2];
    float simStep;
};
struct WaterGridBounds {
    int32_t x, y, z;
    int16_t radiusX, radiusY;
};
extern WaterGridState WaterGrid;

void WaterTile_CalcGridBsphere(Vec4 *position, WaterGridBounds *bounds);

void WaterTile_BuildVertexGrid(Vec4 *position);

struct WaterTileBuffer {
    union {
        float samples[368];
        struct {
            float heights[256];
            float edges[6][16];
            float tail[6];
            float unk598[10];
        };
    };
};
struct WaterTile {
    char unk00[0x1E];
    uint16_t active;
    float scrollU; // 0x20
    float scrollV;
    float scrollSpeedU;
    float scrollSpeedV;
    float uvAngle0;
    float uvAngle1;
    float uvAngularSpeed0;
    float uvAngularSpeed1;
    float uvAmplitude; // 0x40
    int32_t simFlags; // 0x44
    char unk48[8];
    WaterTileBuffer buffers[3];
};

extern int32_t WaterBufCurrent, WaterBufPrev, WaterBufShown;
extern float WaterLerpT;
void StageTileBuf(WaterTileBuffer *out, WaterTileBuffer *source);
void WaterTile_StepWave(WaterTileBuffer *scratch, int32_t index, int32_t buffer, WaterTile *tiles);
void WaterTile_StepSim(WaterTile *tiles, int32_t count);
void WaterTileBufLerp(WaterTileBuffer *out, WaterTileBuffer *previous, WaterTileBuffer *current, float fraction);


void WaterTile_UpdateWaves(WaterTile *tiles, int32_t count);

enum { WATER_WAVE_REFERENCE_SAMPLE = 16, WATER_WAVE_SAMPLE_COUNT = 92 };
extern float WaterWaveTable[WATER_WAVE_SAMPLE_COUNT];
extern float WaterBaseUVs[];
extern int32_t WaterUVSelectors[];
void WaterTile_UpdateUVs(WaterTile *tile);

#endif

void WaterTile_InitAll(WaterTile *tiles, int32_t count);
