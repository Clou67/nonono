#ifndef WATER_H
#define WATER_H

#include "stdint.h"
#include "moby.h"

struct WaterTileBuf {
    float height[16][16];
    float heightTop[16];
    float heightLeft[16];
    float heightBottom[16];
    float heightRight[16];
    float heightBottom2[16];
    float heightRight2[16];
    float heightCorner[6];
    float pad2[10];
};

struct WaterTile {
    Vec3 tilePos; // 0x00
    uint8_t tileLinkTop;
    uint8_t tileLinkLeft;
    uint8_t tileLinkBottom;
    uint8_t tileLinkRight;
    uint8_t tileLinkCorners[4];
    uint32_t baseTex; // 0x14
    uint32_t ovlTex;
    uint8_t baseAlpha;
    uint8_t ovlAlpha;
    uint16_t mask;
    Vec2 scroll; // 0x20
    Vec2 scrollRate;
    Vec2 rotAngle;
    Vec2 rotRate;
    float wig_size; // 0x40
    uint32_t flags;
    uint8_t unk48[8]; // Retail starts the height buffers at 0x50.
    WaterTileBuf buf[3]; // 0x50; tile stride 0x1190
};

struct WaterTileBox {
    int32_t min_x;
    int32_t min_y;
    int32_t min_z;
    uint16_t size_x;
    uint16_t size_y;
};

struct WaterTileConst {
    Vec2 TileSize;
    Vec2 TileOffset;
    Vec2 TileGridSize;
    float texScale;
    float minHeight;
    float waveInc;
    uint32_t pad0;
    uint32_t tex0;
    uint32_t tex1;
    Vec3 lightDir;
    uint8_t alpha0;
    uint8_t alpha1;
    char pad[2];
};

extern WaterTileConst WaterGrid;
extern int32_t WaterTileCnt;

// A flat disc of water outside the water tiles: active flag, centre (w is the radius).
extern int32_t CollWaterDiscActive;
extern Vec4 CollWaterDisc;

void WaterTile_InitAll(WaterTile *tiles, int32_t count);
void WaterTile_CalcGridBsphere(Vec4 *position, WaterTileBox *bounds);
void WaterTile_BuildVertexGrid(Vec4 *position);
int32_t WaterTile_GetHeight(float *height, float x, float y, float z);
void WaterTile_PutDrop(WaterTile *tile, int32_t tiles, float x, float y, float radius, float height, int32_t mode);
void WaterTile_PutDropThunk(WaterTile *tile, int32_t tiles, float x, float y, float radius, float height);
void WaterSheet_Prepare(void);
void WaterWave_ScaleTable(float height);

extern int32_t WaterBufCurrent, WaterBufPrev, WaterBufShown;
extern float WaterLerpT;
void StageTileBuf(WaterTileBuf *out, WaterTileBuf *source);
void WaterTile_StepWave(WaterTileBuf *scratch, int32_t index, int32_t buffer, WaterTile *tiles);
void WaterTile_StepSim(WaterTile *tiles, int32_t count);
void WaterTileBufLerp(WaterTileBuf *out, WaterTileBuf *previous, WaterTileBuf *current, float fraction);
void WaterTile_UpdateWaves(WaterTile *tiles, int32_t count);

enum { WATER_WAVE_REFERENCE_SAMPLE = 16, WATER_WAVE_SAMPLE_COUNT = 92 };
extern float WaterWaveTable[WATER_WAVE_SAMPLE_COUNT];
extern float WaterBaseUVs[];
extern int32_t WaterUVSelectors[];
void WaterTile_UpdateUVs(WaterTile *tile);

#endif
