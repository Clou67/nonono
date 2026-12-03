#ifndef WATER_H
#define WATER_H

struct Vec4;
struct WaterTile;

extern int WaterTileCnt;
// A flat disc of water outside the water tiles: active flag, centre (w is the radius).
extern int CollWaterDiscActive;
extern Vec4 CollWaterDisc;

int WaterTile_GetHeight(float *height, float x, float y, float z);

void WaterTile_PutDrop(WaterTile *tile, int tiles, float x, float y, float radius, float height, int mode);

void WaterSheet_Prepare(void);

void WaterTile_PutDropThunk(WaterTile *tile, int tiles, float x, float y, float radius, float height);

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
    int x, y, z;
    short radiusX, radiusY;
};
extern WaterGridState WaterGrid;

void WaterTile_CalcGridBsphere(Vec4 *position, WaterGridBounds *bounds);

void WaterTile_BuildVertexGrid(Vec4 *position);

struct WaterTileBuffer { float samples[368]; };
struct WaterTile {
    char unk00[0x1E];
    unsigned short active;
    float scrollU; // 0x20
    float scrollV;
    float scrollSpeedU;
    float scrollSpeedV;
    float uvAngle0;
    float uvAngle1;
    float uvAngularSpeed0;
    float uvAngularSpeed1;
    float uvAmplitude; // 0x40
    char unk44[0xC];
    WaterTileBuffer buffers[3];
};

extern int WaterBufCurrent, WaterBufPrev, WaterBufShown;
extern float WaterLerpT;
void StageTileBuf(WaterTileBuffer *out, WaterTileBuffer *source);
void WaterTile_StepWave(WaterTileBuffer *scratch, int index, int buffer, WaterTile *tiles);
void WaterTile_StepSim(WaterTile *tiles, int count);
void WaterTileBufLerp(WaterTileBuffer *out, WaterTileBuffer *previous, WaterTileBuffer *current, float fraction);


void WaterTile_UpdateWaves(WaterTile *tiles, int count);

enum { WATER_WAVE_REFERENCE_SAMPLE = 16, WATER_WAVE_SAMPLE_COUNT = 92 };
extern float WaterWaveTable[WATER_WAVE_SAMPLE_COUNT];
extern float WaterBaseUVs[];
extern int WaterUVSelectors[];
void WaterTile_UpdateUVs(WaterTile *tile);

#endif
