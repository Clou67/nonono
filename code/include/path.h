#ifndef PATH_H
#define PATH_H

#include "stdint.h"

#include "moby.h"

struct SplineNode {
    float x;
    float y;
    float z;
    uint32_t mask;
};

struct MobyPath {
    int32_t pointCount;
    char unk_04[0xC];
    union {
        Vec4 points[1];
        SplineNode nodes[1];
    };
};

struct PathFollower {
    int32_t index;
    int8_t pathId;
    uint8_t state;
    uint16_t flags;
    float timer;
    float distance;
    MobyPath *path;
    int32_t splineIdx;
};

int32_t PathFollower_Advance(PathFollower *follower);

int32_t PathFollower_WrapIdx(PathFollower *follower, int32_t index);

int32_t PathFindClosestPnt(float distance, Vec4 *position, MobyPath *path);

void InitFollower(PathFollower *follower);

Vec4 *PathFollower_GetPntPtr(PathFollower *follower, int32_t index);

void Spline_Hermite(float fraction, Vec4 *out, Vec4 *start, Vec4 *end, Vec4 *startTangent, Vec4 *endTangent);

void Spline_CalcTan(Vec4 *out, PathFollower *follower, int32_t offset, float tension, float bias);

#endif
