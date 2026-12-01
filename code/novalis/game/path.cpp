#include "common.h"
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

    for (int index = 0; index < follower->path->pointCount; ++index) {
        int next = (index + 1) % follower->path->pointCount;
        follower->path->points[index].w = FastVec3Dist(&follower->path->points[index], &follower->path->points[next]);
        follower->path->points[index].z += 0.5f;
        follower->path->points[index].z -= 0.5f;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", func_0028B508);

float FastAbsF(float value);

int PathFindClosestPnt(float distance, Vec4 *position, MobyPath *path)
{
    int closest = 0;
    float bestDistance = 100000000000.0f;
    for (int index = 0; index < path->pointCount; ++index) {
        float pointDistance = FastVec3Dist(&path->points[index], position);
        if (FastAbsF(pointDistance - distance) < bestDistance) {
            bestDistance = pointDistance;
            closest = index;
        }
    }
    return closest;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", func_0028B5D8);

int Path_PickNextNode(MobyInstance *referenceObject, MobyPath *path, Vec4 *pt, Vec4 *selectedPoint)
{
    int nearestReferenceEntryIndex = -1;
    int nearestEligibleEntryIndex = -1;
    float best0 = 10000.0f;
    float best1 = 10000.0f;
    float initialDistance = FastVec3Dist(&referenceObject->pos, pt);
    int i;

    for (i = 0; i < path->pointCount; i++) {
        float pointDistance = FastVec3Dist(&path->points[i], pt);
        float referenceDistance = FastVec3Dist(&path->points[i], &referenceObject->pos);
        if (referenceDistance < best0) {
            best0 = referenceDistance;
            nearestReferenceEntryIndex = i;
        }
        if (pointDistance < initialDistance) {
            if (pointDistance < best1) {
                best1 = pointDistance;
                nearestEligibleEntryIndex = i;
            }
        }
    }
    if (nearestEligibleEntryIndex != -1) {
        if (nearestReferenceEntryIndex == nearestEligibleEntryIndex) {
            CopyVec4Inline(selectedPoint, &path->points[nearestReferenceEntryIndex]);
            return nearestReferenceEntryIndex;
        }
        if (nearestReferenceEntryIndex < nearestEligibleEntryIndex) {
            CopyVec4Inline(selectedPoint, &path->points[nearestReferenceEntryIndex + 1]);
            return nearestReferenceEntryIndex + 1;
        }
        CopyVec4Inline(selectedPoint, &path->points[nearestReferenceEntryIndex - 1]);
        return nearestReferenceEntryIndex - 1;
    }
    CopyVec4Inline(selectedPoint, pt);
    return -1;
}

TEXT_PADDING(0, 0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", func_0028B780);

Vec4 *PathFollower_GetPntPtr(PathFollower *follower, int index)
{
    int last = follower->pathId < 0 ? 0 : follower->path->pointCount - 1;
    MobyPath *path = follower->path;
    if (index < 0)
        return &path->points[last + index + 1];
    if (index > last)
        return &path->points[index % (last + 1)];
    return &path->points[index];
}

int PathFollower_WrapIdx(PathFollower *follower, int index)
{
    int last = follower->pathId >= 0 ? follower->path->pointCount - 1 : 0;

    if (index < 0)
        return last + index;
    if (index > last)
        return index % (last + 1);
    return index;
}

int PathFollower_Advance(PathFollower *follower)
{
    int last = 0;
    if (follower->pathId >= 0)
        last = follower->path->pointCount - 1;

    int index = follower->index + 1;
    if (index > last)
        index %= last + 1;
    follower->index = index;
    return index;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/path", Spline_CalcTan);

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
