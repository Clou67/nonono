#include "stdint.h"
#include "common.h"
#include "libc.h"
#include "fastfunc.h"
#include "mathfunc_inline.h"
#include "path.h"

enum { PATH_FOLLOW_START = 0 };
extern MobyPath *Splines[];

void InitFollower(PathFollower *follower)
{
    follower->state = PATH_FOLLOW_START;
    follower->timer = 0.0f;
    follower->path = Splines[follower->splineIdx];

    for (int32_t index = 0; index < follower->path->pointCount; ++index) {
        int32_t next = (index + 1) % follower->path->pointCount;
        follower->path->points[index].w = FastVec3Dist(&follower->path->points[index], &follower->path->points[next]);
        follower->path->points[index].z += 0.5f;
        follower->path->points[index].z -= 0.5f;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", func_0028B508);

float FastAbsF(float value);

int32_t PathFindClosestPnt(float distance, Vec4 *position, MobyPath *path)
{
    int32_t closest = 0;
    float bestDistance = 100000000000.0f;
    for (int32_t index = 0; index < path->pointCount; ++index) {
        float pointDistance = FastVec3Dist(&path->points[index], position);
        if (FastAbsF(pointDistance - distance) < bestDistance) {
            bestDistance = pointDistance;
            closest = index;
        }
    }
    return closest;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", func_0028B5D8);

int32_t Path_PickNextNode(MobyInstance *referenceObject, MobyPath *path, Vec4 *pt, Vec4 *selectedPoint)
{
    int32_t nearestRefIndex = -1;
    int32_t nearestEligibleIndex = -1;
    float best0 = 10000.0f;
    float best1 = 10000.0f;
    float initialDistance = FastVec3Dist(&referenceObject->pos, pt);
    int32_t pointIndex;

    for (pointIndex = 0; pointIndex < path->pointCount; pointIndex++) {
        float pointDistance = FastVec3Dist(&path->points[pointIndex], pt);
        float referenceDistance = FastVec3Dist(&path->points[pointIndex], &referenceObject->pos);
        if (referenceDistance < best0) {
            best0 = referenceDistance;
            nearestRefIndex = pointIndex;
        }
        if (pointDistance < initialDistance) {
            if (pointDistance < best1) {
                best1 = pointDistance;
                nearestEligibleIndex = pointIndex;
            }
        }
    }
    if (nearestEligibleIndex != -1) {
        if (nearestRefIndex == nearestEligibleIndex) {
            CopyVec4Inline(selectedPoint, &path->points[nearestRefIndex]);
            return nearestRefIndex;
        }
        if (nearestRefIndex < nearestEligibleIndex) {
            CopyVec4Inline(selectedPoint, &path->points[nearestRefIndex + 1]);
            return nearestRefIndex + 1;
        }
        CopyVec4Inline(selectedPoint, &path->points[nearestRefIndex - 1]);
        return nearestRefIndex - 1;
    }
    CopyVec4Inline(selectedPoint, pt);
    return -1;
}

TEXT_PADDING(0, 0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", func_0028B780);

Vec4 *PathFollower_GetPntPtr(PathFollower *follower, int32_t index)
{
    int32_t last = follower->pathId < 0 ? 0 : follower->path->pointCount - 1;
    MobyPath *path = follower->path;
    if (index < 0)
        return &path->points[last + index + 1];
    if (index > last)
        return &path->points[index % (last + 1)];
    return &path->points[index];
}

int32_t PathFollower_WrapIdx(PathFollower *follower, int32_t index)
{
    int32_t last = follower->pathId >= 0 ? follower->path->pointCount - 1 : 0;

    if (index < 0)
        return last + index;
    if (index > last)
        return index % (last + 1);
    return index;
}

int32_t PathFollower_Advance(PathFollower *follower)
{
    int32_t last = 0;
    if (follower->pathId >= 0)
        last = follower->path->pointCount - 1;

    int32_t index = follower->index + 1;
    if (index > last)
        index %= last + 1;
    follower->index = index;
    return index;
}

void Spline_CalcTan(Vec4 *out, PathFollower *follower, int32_t offset, float tension, float bias)
{
    Vec4 *neighbors[3];
    Vec4 incoming;
    Vec4 outgoing;
    Vec4 blended;
    float incomingLength;
    float outgoingLength;
    float limit;
    float blendedLength;
    float outgoingWeight;
    float incomingWeight;

    memset(neighbors, 0, sizeof(neighbors));
    neighbors[0] = PathFollower_GetPntPtr(follower, follower->index + offset - 1);
    neighbors[1] = PathFollower_GetPntPtr(follower, follower->index + offset);
    neighbors[2] = PathFollower_GetPntPtr(follower, follower->index + offset + 1);
    incomingWeight = (1.0f - tension) * (bias + 1.0f) * 0.5f;
    outgoingWeight = (1.0f - tension) * (1.0f - bias) * 0.5f;
    incomingLength = FastVec3Dist(neighbors[0], neighbors[1]);
    outgoingLength = FastVec3Dist(neighbors[1], neighbors[2]);
    if (incomingLength < outgoingLength)
        limit = incomingLength;

    else
        limit = outgoingLength;

    FastSubVec3(&incoming, neighbors[1], neighbors[0]);
    FastVec3Scale(&incoming, &incoming, incomingWeight);
    FastSubVec3(&outgoing, neighbors[2], neighbors[1]);
    FastVec3Scale(&outgoing, &outgoing, outgoingWeight);
    FastVec3Add(&blended, &incoming, &outgoing);
    limit *= 1.1f;
    blendedLength = FastVec3Length2(&blended);
    if (limit < blendedLength)
        FastVec3Normalize(out, &blended, limit);

    else
        CopyVec4(out, &blended);
}


void Spline_Hermite(float fraction, Vec4 *out, Vec4 *start, Vec4 *end, Vec4 *startTangent, Vec4 *endTangent)
{
    Vec4 term;
    float squared = fraction * fraction;
    float cubed = squared * fraction;
    float tripleSquared = squared * 3.0f;
    float doubleCubed = cubed + cubed;
    float doubleSquared = squared + squared;
    FastVec3Scale(out, start, doubleCubed - tripleSquared + 1.0f);
    FastVec3Scale(&term, startTangent, cubed - doubleSquared + fraction);
    FastVec3Add(out, out, &term);
    FastVec3Scale(&term, endTangent, cubed - squared);
    FastVec3Add(out, out, &term);
    FastVec3Scale(&term, end, tripleSquared - doubleCubed);
    FastVec3Add(out, out, &term);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", Spline_CalcLen);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", func_0028BE30);
