#ifndef WATER_H
#define WATER_H

struct WaterTile;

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

#endif
