#include "stdint.h"
#include <stddef.h>

#include "common.h"
#include "mobyupdate.h"
#include "path.h"
#include "vuchain.h"
#include "mathfunc_inline.h"
#include "fastfunc.h"
#include "moby.h"
#include "hero.h"
#include "mobyutil.h"
#include "pad.h"
#include "galaxymap.h"
#include "help.h"
#include "hud.h"
#include "libc.h"
#include "gameglobals.h"
#include "draw.h"
#include "font.h"
#include "memcard.h"
#include "movie.h"
#include "loaders.h"
#include "water.h"
#include "camera.h"
#include "part.h"
#include "sound.h"
#include "lights.h"
#include "npc.h"
#include "vendor.h"
#include "initlevel.h"
#include "respawn.h"

int32_t MB_DropAmmo(MobyInstance *sourceMoby, int32_t *itemType)
{
    int32_t remaining, candidateIndex, itemId;
    int32_t notFull = 0, ownedCount = 0, ammoWeaponCount = 0;
    int32_t drops = 1;

    if (*itemType <= 0 || (sourceMoby != 0 && (LevelCheckpointBits[Level][(int16_t)sourceMoby->uid >> 5] >> (sourceMoby->uid & 0x1F)) & 1)) {
        for (remaining = 0; remaining < 12 && PurchasableVendorItems[remaining] != VENDOR_ITEM_NONE; remaining++) {
            itemId = PurchasableVendorItems[remaining] & VENDOR_ITEM_ID_MASK;
            if (UnlockableItems[itemId]) {
                if (VendorPrices[itemId].maxAmmo)
                    ammoWeaponCount++;
                ownedCount++;
                notFull += WeaponAmmo[itemId] < VendorPrices[itemId].maxAmmo;
            }
        }
        candidateIndex = -1;
        if (notFull) {
            remaining = MB_randInt(notFull);
            while (remaining >= 0) {
                candidateIndex++;
                itemId = PurchasableVendorItems[candidateIndex] & VENDOR_ITEM_ID_MASK;
                if (UnlockableItems[itemId])
                    remaining -= VendorPrices[itemId].maxAmmo > WeaponAmmo[itemId];
            }
            *itemType = PurchasableVendorItems[candidateIndex] & VENDOR_ITEM_ID_MASK;
        }

        else if (ownedCount) {
            remaining = MB_randInt(ammoWeaponCount);
            while (remaining >= 0) {
                candidateIndex++;
                itemId = PurchasableVendorItems[candidateIndex] & VENDOR_ITEM_ID_MASK;
                if (UnlockableItems[itemId] && VendorPrices[itemId].maxAmmo)
                    remaining--;
            }
            *itemType = PurchasableVendorItems[candidateIndex] & VENDOR_ITEM_ID_MASK;
        }

        else
            *itemType = GADGET_BOMB_GLOVE;
    }
    if (MB_randInt(5) == 0)
        drops = 2;
    return drops;
}


enum { BOLT_SOURCE_NO_DROP = 0xFE, CRATE_BOLT_INHERIT_VELOCITY = 0x100, CRATE_BOLT_MODE_200 = 0x200, CRATE_BOLT_MODE_400 = 0x400, CRATE_BOLT_THREE_COINS = 0x800 };
enum { BOLT_DROP_MODE_1 = 1, BOLT_DROP_MODE_2 = 2, BOLT_DROP_MODE_10 = 0x10 };
extern const char CrateBoltReportFormat[] = "Class: %4d UID: %4d Bolts: %3d (%3d)";
extern const char CrateBoltRememberedFormat[] = " Remembered: %3d";

void MB_SpawnBoltsFromCrate(MobyInstance *moby, int32_t flags, int32_t splineIndex)
{
    float amount;
    int32_t level;
    int32_t levelFlag;
    int32_t amountDelta;
    int32_t dropFlags;
    int32_t variation;
    int32_t availableMobys;

    amount = moby->bolts;
    printf_stub(CrateBoltReportFormat, (int16_t)moby->oClass, ((int16_t)moby->uid), moby->bolts, moby->baseBolts);
    if (moby->boltSourceSlot == BOLT_SOURCE_NO_DROP)
        return;
    if (((int16_t)moby->uid) < 0)
        return;
    level = Level;
    LevelCheckpointBits[level][((int16_t)moby->uid) >> 5] |= 1 << (moby->uid & 0x1F);
    CheckpointBits[((int16_t)moby->uid) >> 5] |= 1 << (moby->uid & 0x1F);
    LiveCheckpoint.objectState[((int16_t)moby->uid)] = moby->levelFlagIdx + 2;
    levelFlag = moby->levelFlagIdx;
    {
        uint32_t flagIndex = levelFlag & 0xFF;
        if (levelFlag == 0xFF || (CheckpointLevelFlags[flagIndex] != 0xFF && occlCharTable[level][flagIndex] == 0xFF))
            CheckpointSet.objectState[((int16_t)moby->uid)] = levelFlag + 2;
    }
    if ((int8_t)moby->boltSourceSlot >= 0) {
        int32_t baseBolts = moby->baseBolts;
        amountDelta = baseBolts - BoltSources[Level][moby->boltSourceSlot].bolts;
        {
            int32_t adjustedBolts = (baseBolts + 1) / 2 < amountDelta ? amountDelta : 0;
            if (adjustedBolts)
                amount = adjustedBolts;
        }
        if (amount < 1.0f)
            amount = 1.0f;
        printf_stub(CrateBoltRememberedFormat, FastFloatToInt(amount));
    }
    dropFlags = BOLT_DROP_MODE_1;
    if (flags & CRATE_BOLT_INHERIT_VELOCITY)
        dropFlags = BOLT_DROP_MODE_1 | BOLT_DROP_INHERIT_VELOCITY;
    if (Hero.onHoverboard || (flags & CRATE_BOLT_MODE_200))
        dropFlags |= BOLT_DROP_MODE_2;
    if (Hero.state == HERO_STATE_THRUSTER_PACK_FORWARD_JUMP && FastVec3Dist(&Hero.position, &moby->pos) < 4.0f) {
        dropFlags |= BOLT_DROP_MODE_2;
    }
    availableMobys = numSpawnableMobys;
    if (flags & CRATE_BOLT_MODE_400)
        dropFlags |= BOLT_DROP_MODE_10;
    if (availableMobys < 100 || (flags & CRATE_BOLT_THREE_COINS))
        dropFlags |= BOLT_DROP_THREE_COINS;
    if (numSpawnableMobys < 50)
        dropFlags |= BOLT_DROP_MODE_2;
    if (amount < 0.0f)
        amount = 0.0f;
    if (amount > 0.0f) {
        variation = 0;
        if (amount >= 8.0f)
            variation = FastFloatToInt(amount * 0.25f); else if (amount >= 2.0f)
            variation = 1;
        {
            int32_t minimum = FastFloatToInt(amount);
            int32_t maximum = minimum + variation;
            minimum -= variation;
            MB_DistributeBolts(moby, minimum, maximum, dropFlags, splineIndex);
        }
    }
}


void MB_SetAnimationNoBlend(MobyInstance *moby, int32_t animation, int32_t frame)
{
    MobyClass *mobyClass = moby->pClass;
    MobySeq **sequences = mobyClass->animations;
    MobySeq **sequence = sequences + animation;
    int32_t count = (*sequence)->frameCount;
    moby->updateId = animation;
    if (frame >= count)
        frame = count - 1;

    moby->previousAnimationFrame = frame;
    moby->animationFrame = frame + 1;
    if (moby->animationFrame > (*sequence)->frameCount - 1)
        moby->animationFrame = (*sequence)->frameCount - 1;

    moby->animationId = animation;
    if (moby->animationFrame >= moby->pClass->animations[animation]->frameCount)
        moby->animationFrame = 0;

    UpdateMobyFrameData(moby);
    moby->animSpeed = ((MobySeqFrame *)moby->pPreviousAnimationData)->length;
    moby->animationFlags &= ~2;
}

void MB_SetAnimation(MobyInstance *moby, int32_t animation, int32_t frame, int32_t blend)
{
    int32_t count = moby->pClass->animations[animation]->frameCount;
    if (frame >= count) frame = count - 1;
    if (moby->animationBlend > 0.025f || moby->pAnimationLayers || moby->pManipulators) {
        int32_t slot = AnimCache_Register(moby);
        if (slot >= 0) {
            InterpolateAnimation(moby, slot | 0x300);
            CopyVec4Inline(&AnimationCachePositions[slot], &moby->transform.v3);
            if (moby->updateId != 0xFF)
                moby->previousAnimationId = moby->updateId;
            moby->updateId = 0xFF;
            moby->previousAnimationFrame = slot;
        }
    }
    moby->animationFrame = frame;
    moby->animationId = animation;
    UpdateMobyFrameData(moby);
    moby->animIScale = 1.0f;
    moby->animSpeed = 1.0f / FastIntToFloat(blend);
    moby->animationBlend = 0.0f;
    moby->animationFlags &= ~MOBY_ANIMATION_ENDED;
    moby->soundDesired = moby->pClass->animations[animation]->sound;
}

void MB_SetAnimationFrame(MobyInstance *moby, int32_t animation, int32_t frame, int32_t blend, int32_t flags)
{
    if (moby->animationBlend > 0.025f || moby->pAnimationLayers || moby->pManipulators || (flags & 4)) {
        int32_t slot = AnimCache_Register(moby);
        if (slot >= 0) {
            int32_t interpolation = slot;
            if (flags & 1) interpolation |= 0x100;
            if (flags & 2) interpolation |= 0x200;
            InterpolateAnimation(moby, interpolation);
            CopyVec4Inline(&AnimationCachePositions[slot], &moby->transform.v3);
            if (moby->updateId != 0xFF)
                moby->previousAnimationId = moby->updateId;
            moby->updateId = 0xFF;
            moby->previousAnimationFrame = slot;
        }
    }
    moby->animationFrame = frame;
    moby->animationId = animation;
    UpdateMobyFrameData(moby);
    moby->animIScale = 1.0f;
    moby->animSpeed = 1.0f / FastIntToFloat(blend);
    moby->animationBlend = 0.0f;
    moby->animationFlags &= ~MOBY_ANIMATION_ENDED;
    moby->soundDesired = moby->pClass->animations[animation]->sound;
}

TEXT_PADDING(0x460C0001, 0x00000000, 0x00000000, 0x00000000, 0x46010001, 0x00000000, 0x460D0002, 0x00000000, 0x460D0002, 0x00000000, 0x460D0802, 0x00000000);

int32_t RandomNext(void);

int32_t MB_randInt(int32_t limit)
{
    return ((RandomNext() >> 16) & 0x7FFF) % limit;
}

int32_t MB_randRange(int32_t low, int32_t high)
{
    return ((RandomNext() >> 16) & 0x7FFF) % (high - low + 1) + low;
}

float MB_randRangeFloat(float low, float high)
{
    int32_t sample = (RandomNext() >> 16) & 0x7FFF;
    float range = high - low;

    return low + (float)sample * range * (1.0f / 32768.0f);
}

float MB_randRangeSigned(float low, float high)
{
    int32_t sample = RandomNext() >> 16;
    float range = high - low;
    float value = low + (float)(sample & 0xFFF) * range * (1.0f / 4096.0f);

    if (sample & 1)
        value = -value;

    return value;
}

float MB_randRot(void)
{
    int32_t sample = (RandomNext() >> 16) & 0xFFF;

    return (float)(sample - 2048) * 3.14159265358979323846f * (1.0f / 2048.0f);
}

float MB_randRot(void);
float MB_randRangeFloat(float low, float high);
void MB_SphericalToVector(Vec4 *out, float radius, float azimuth, float elevation);

void MB_randVector(Vec4 *v, float min, float max)
{
    float azimuth = MB_randRot();
    float elevation = MB_randRot();
    float radius = MB_randRangeFloat(min, max);

    MB_SphericalToVector(v, radius, azimuth, elevation);
}

void MB_randSphere(Vec4 *v, float minRad, float maxRad)
{
    float radius = MB_randRangeFloat(minRad, maxRad);
    float azimuth = MB_randRot();
    float elevation = MB_randRot();

    v->x = FastAngleSinF(azimuth) * FastAngleCosF(elevation) * radius;
    v->y = FastAngleCosF(azimuth) * FastAngleCosF(elevation) * radius;
    v->z = FastAngleSinF(elevation) * radius;
}

float MB_catmullRom(float first, float second, float third, float fourth, float fraction)
{
    float firstDelta = first - second;
    float cubic = (fourth - third) - firstDelta;
    float fractionSquared = fraction * fraction;
    float linear = third - first;
    float fractionCubed = fractionSquared * fraction;
    float quadratic = firstDelta - cubic;

    return cubic * fractionCubed + quadratic * fractionSquared + linear * fraction + second;
}

float MB_CosineInterpolate(float a, float b, float x)
{
    if (x == 0.0f)
        return a;
    if (x == 1.0f)
        return b;

    float blend = (1.0f - FastAngleSinF(x * 3.14159265358979323846f)) * 0.5f;
    return a + (b - a) * blend;
}

float FastSubRots(float first, float second);

float MB_lerpRotCosine(float start, float end, float weight)
{
    float delta = FastSubRots(end, start);
    float blend = (1.0f - FastAngleSinF(weight * 3.14159265358979323846f)) * 0.5f;

    return FastAddRots(start, delta * blend);
}

void FastSubVec3(Vec4 *out, Vec4 *first, Vec4 *second);
void FastVec3Add(Vec4 *out, Vec4 *first, Vec4 *second);

void MB_CosineInterpolateUnitVec(float fraction, Vec4 *out, Vec4 *from, Vec4 *to)
{
    if (fraction == 0.0f) {
        CopyVec4Inline(out, from);
        return;
    }
    if (fraction == 1.0f) {
        CopyVec4Inline(out, to);
        return;
    }

    float weight = (1.0f - FastAngleSinF(fraction * 3.141592653589793f)) * 0.5f;
    Vec4 delta;
    FastSubVec3(&delta, to, from);
    FastVec3Scale(&delta, &delta, weight);
    FastVec3Add(out, from, &delta);
}

void MB_CosineInterpolateAngVec(float fraction, Vec4 *out, Vec4 *from, Vec4 *to)
{
    float weight = (1.0f - FastAngleSinF(fraction * 3.141592653589793f)) * 0.5f;
    out->x = FastAddRots(from->x, FastSubRots(to->x, from->x) * weight);
    out->y = FastAddRots(from->y, FastSubRots(to->y, from->y) * weight);
    out->z = FastAddRots(from->z, FastSubRots(to->z, from->z) * weight);
}

float MB_DeltAngSpeed(float current, float target, float *speed, float acceleration, float drag, float maximumSpeed)
{
    float difference = FastSubRots(target, current);
    float steering = difference / 0.15707964f;

    if (steering > 1.0f)
        steering = 1.0f;

    else if (steering < -1.0f)
        steering = -1.0f;

    *speed += acceleration * steering - drag * *speed;

    if (maximumSpeed != 0.0f) {
        if (*speed > maximumSpeed)
            *speed = maximumSpeed;

        else if (*speed < -maximumSpeed)
            *speed = -maximumSpeed;
    }

    if (*speed > FastAbsF(difference))
        *speed = FastAbsF(difference);

    else if (*speed < -FastAbsF(difference))
        *speed = -FastAbsF(difference);

    return FastAddRots(current, *speed);
}

void OrganicDeltAngSpeed(MobyInstance *moby, float target, float *speed, float acceleration, float drag, float maximumSpeed)
{
    float difference = FastSubRots(target, moby->rotation.z);
    float steering = difference / 0.15707964f;

    if (steering > 1.0f)
        steering = 1.0f;

    else if (steering < -1.0f)
        steering = -1.0f;

    *speed += acceleration * steering - drag * *speed;

    if (maximumSpeed != 0.0f) {
        if (*speed > maximumSpeed)
            *speed = maximumSpeed;

        else if (*speed < -maximumSpeed)
            *speed = -maximumSpeed;
    }

    if (*speed > FastAbsF(difference))
        *speed = FastAbsF(difference);

    else if (*speed < -FastAbsF(difference))
        *speed = -FastAbsF(difference);

    moby->rotation.z = FastAddRots(moby->rotation.z, *speed);
}

TEXT_PADDING(0x27BD0020, 0x00000000, 0x27BD0020, 0x00000000);

int32_t GetGroundZ(Vec4 *position, MobyInstance *ignore, int32_t flags, float up, float down)
{
    Vec4 raised;
    Vec4 lowered;
    CopyVec4Inline(&raised, position);
    raised.z += up;
    CopyVec4Inline(&lowered, position);
    lowered.z -= down;
    if (lowered.z < 0.0f)
        lowered.z = 0.0f;

    int32_t result = CollLine(&raised, &lowered, 0x22, ignore, 0);
    if (CollOutput.poly < 0)
        result = 0;

    if (flags && CollOutput.pMoby)
        result = 0;

    return result;
}

#include "stddef.h"
#include "sce.h"

int32_t CollMovingSphere(MobyInstance *ignore, Vec4 *position, Vec4 *proposed, int32_t flags, float height, float radius, float maxHeightDifference, float slopeLimit)
{
    enum { COLL_MOVE_ALLOW_DROP = 1, COLL_MOVE_SKIP_SPHERES = 2, COLL_MOVE_QUERY_MASK = 0x24 };
    Vec4 displacement;
    Vec4 probeDelta;
    Vec4 probeStart;
    Vec4 probeEnd;
    Vec4 up;
    Vec4 sphereCenter;
    int32_t clear;
    int32_t attempt;
    int32_t lineFlags;
    float groundHeight;
    float sphereHeight;
    float contactAngle;
    COLLOUTPUT *hit;
    Vec4 *normal;
    Vec4 *spherePoint;
    COLLOUTPUT *sphereHit;

    clear = 1;
    lineFlags = flags & COLL_MOVE_SKIP_SPHERES;
    proposed->z += height;
    groundHeight = MB_CollLineWrapper(proposed);
    proposed->z -= height;
    if (maxHeightDifference < FastAbsF(groundHeight - position->z)) {
        if ((((flags ^ COLL_MOVE_ALLOW_DROP) & COLL_MOVE_ALLOW_DROP) && groundHeight < position->z) || position->z < groundHeight) {
            CopyVec4Inline(proposed, position);
            clear = 0;
        }
    }
    FastSubVec3(&displacement, proposed, position);
    FastVec3Normalize(&probeDelta, &displacement, radius * 1.2f);
    ClearVec4(&up);
    up.z = height;
    FastVec3Add(&probeStart, position, &up);
    FastVec3Add(&probeEnd, &probeStart, &probeDelta);
    if (clear && CollLine(&probeStart, &probeEnd, lineFlags | COLL_MOVE_QUERY_MASK, ignore, 0)) {
        hit = &CollOutput;
        if (hit->poly > 0) {
            normal = &hit->normal;
            if (slopeLimit <= FastArcTan(hit->normal.z, FastVec3Length(&normal->x))) {
                hit->normal.z = 0.0f;
                sceVu0Normalize(&normal->x, &normal->x);
                {
                    float pushDistance = -displacement.x * hit->normal.x - displacement.y * hit->normal.y;
                    if (0.0f < pushDistance) {
                        FastVec3Scale(normal, normal, pushDistance);
                        clear = 0;
                        FastVec3Add(&displacement, &displacement, normal);
                    }
                }
            }
            FastVec3Add(proposed, position, &displacement);
        }
    }
    if (!(flags & COLL_MOVE_SKIP_SPHERES)) {
        sphereHeight = height + radius;
        spherePoint = &CollOutput.ip;
        sphereHit = (COLLOUTPUT *)((char *)spherePoint - offsetof(COLLOUTPUT, ip));
        attempt = 0;
        do {
            CopyVec4Inline(&sphereCenter, proposed);
            sphereCenter.z += sphereHeight;
            if (!CollSphere(&sphereCenter, radius, COLL_MOVE_QUERY_MASK, ignore))
                break;
            contactAngle = FastArcTan(FastVec3DistLen(proposed, spherePoint), sphereHit->ip.z - proposed->z);
            if (sphereHit->pMoby != 0 || slopeLimit < contactAngle) {
                CopyVec4Inline(proposed, &CollOutput.push);
                clear = 0;
                proposed->z -= sphereHeight;
            }
            attempt++;
        } while (attempt < 6);
    }
    proposed->z += height;
    groundHeight = MB_CollLineWrapper(proposed);
    proposed->z -= height;
    if (maxHeightDifference < FastAbsF(groundHeight - position->z)) {
        if ((((flags ^ COLL_MOVE_ALLOW_DROP) & COLL_MOVE_ALLOW_DROP) && groundHeight < position->z) || position->z < groundHeight) {
            CopyVec4Inline(proposed, position);
            clear = 0;
        }
    }
    position->x = proposed->x;
    position->y = proposed->y;
    return clear;
}


TEXT_PADDING(0x27BD0050, 0x00000000);

int32_t MB_PushOutOfWalls(MobyInstance *moby, Vec4 *velocity, int32_t flags, float stepHeight, float radius, float height)
{
    enum { PUSH_HIT_WALL = 1, PUSH_HIT_GROUND = 2, PUSH_HIT_STEEP_GROUND = 4 };
    enum { PUSH_QUERY_FILTER = 0x20, PUSH_QUERY_WALLS = 4, PUSH_QUERY_GROUND = 2 };
    Vec4 originalPosition;
    Vec4 raisedPosition;
    Vec4 probeEnd;
    Vec4 scaledDisplacement;
    int32_t result = 0;
    int32_t collisionFlags = (flags * 2) & PUSH_QUERY_FILTER;
    Vec4 *position = &moby->pos;
    int32_t attempt;
    Vec4 *collisionPosition;

    CopyVec4Inline(&originalPosition, position);
    FastVec3Add(position, position, velocity);
    if (radius < FastVec3Length2(velocity)) {
        CopyVec4Inline(&raisedPosition, &originalPosition);
        raisedPosition.z += stepHeight;
        FastVec3Normalize(&scaledDisplacement, velocity, radius);
        FastVec3Add(&probeEnd, &scaledDisplacement, position);
        probeEnd.z += stepHeight;
        if (CollLine(&raisedPosition, &probeEnd, collisionFlags, moby, 0)) {
            FastSubVec3(position, &CollOutput.ip, &scaledDisplacement);
            result = PUSH_HIT_WALL;
            moby->pos.z -= stepHeight;
        }
    }

    for (attempt = 0, collisionPosition = &moby->pos; attempt < 6; attempt++) {
        CopyVec4Inline(&raisedPosition, collisionPosition);
        raisedPosition.z += stepHeight;
        if (CollSphere(&raisedPosition, radius, collisionFlags | PUSH_QUERY_WALLS, moby)) {
            CopyVec4Inline(collisionPosition, &CollOutput.push);
            result |= PUSH_HIT_WALL;
            moby->pos.z -= stepHeight;
        }

        else
            break;
    }

    radius = moby->pos.z - height;
    CopyVec4Inline(&raisedPosition, collisionPosition);
    CopyVec4Inline(&probeEnd, collisionPosition);
    raisedPosition.z += stepHeight;
    probeEnd.z = radius - 0.05f;
    if (CollLine(&raisedPosition, &probeEnd, collisionFlags | PUSH_QUERY_GROUND, moby, 0)) {
        if (CollOutput.poly > 0) {
            float slope;
            result |= PUSH_HIT_GROUND;
            slope = FastArcTan(CollOutput.normal.z, FastVec3Length(&CollOutput.normal.x));
            if (slope > 0.5f)
                result |= PUSH_HIT_STEEP_GROUND;

            slope = CollOutput.ip.z;
            if (radius < slope)
                moby->pos.z += (slope - radius) * 0.3f;
        }
    }

    FastSubVec3(velocity, collisionPosition, &originalPosition);
    return result;
}


int32_t MB_PushOutOfWalls(MobyInstance *moby, Vec4 *move, float height, float radius, float stepHeight, int32_t flags);

int32_t MB_PushMobyOutOfWalls(MobyInstance *moby, Vec4 *move, float height, int32_t radiusFixed, float stepHeight, int32_t flags)
{
    float radius = FastIntToFloat(radiusFixed) * (1.0f / 1024.0f);
    return MB_PushOutOfWalls(moby, move, height, radius, stepHeight, flags);
}

void MB_InitMoveVars(MoveVars *vars)
{
    vars->collRadius = 0x280;
    vars->kneeHeight = 1.0f;
    vars->maxStepDown = 0.5f;
    vars->maxStepUp = 0.5f;
    vars->turnSpeed = 0.0f;
    vars->realSpeed = 0.0f;
    vars->vertVel = 0.0f;
    vars->maxSpeed = 2.7f;
    vars->deccel = 0.3f;
    vars->accel = 0.3f;
    vars->heading = 1.57f;
    vars->distThresh = 0.1f;
}

int32_t MB_MoveAndCollide(MobyInstance *moby, MoveVars *vars, Vec4 *target, Vec4 *movement, float speedScale)
{
    Vec4 startPosition;
    Vec4 displacement;
    Vec4 direction;
    Vec4 lookaheadPosition;
    COLLOUTPUT *groundHit;
    int32_t resultFlags = 0;
    int32_t collisionFlags;
    float targetDistance;
    float accelerationStep;
    float speedLimit;
    float probeHeight;
    float speedIncrement;
    float stepGroundHeight;
    float lookaheadGroundHeight;
    float groundHeight;
    float slopeAngle;
    float stepDistance;

    accelerationStep = vars->accel * speedScale;
    speedLimit = vars->maxSpeed * speedScale;
    FastSubVec3(&displacement, target, &moby->pos);
    targetDistance = FastVec3Length(&displacement.x);
    CopyVec4(&startPosition, &moby->pos);
    speedIncrement = accelerationStep * targetDistance;
    if (accelerationStep < speedIncrement)
        speedIncrement = accelerationStep;
    vars->realSpeed = vars->realSpeed + speedIncrement;
    if (targetDistance < vars->realSpeed * 10.0f)
        vars->realSpeed = vars->realSpeed - vars->deccel * vars->realSpeed;
    if (speedLimit < vars->realSpeed)
        vars->realSpeed = speedLimit;

    else if (vars->realSpeed < -speedLimit)
        vars->realSpeed = -speedLimit;

    if (vars->flags & MOVE_USE_HEADING) {
        displacement.x = FastAngleSinF(vars->moveHeading) * vars->realSpeed;
        displacement.y = FastAngleCosF(vars->moveHeading) * vars->realSpeed;
    }

    else {
        displacement.x = FastAngleSinF(moby->rotation.z) * vars->realSpeed;
        displacement.y = FastAngleCosF(moby->rotation.z) * vars->realSpeed;
    }
    if (vars->flags & MOVE_NO_GRAVITY) {
        displacement.z = 0.0f;
    }

    else {
        displacement.z = vars->vertVel;
        vars->vertVel = vars->vertVel - frameTimeSq * 9.0f;
    }

    probeHeight = moby->pos.z + 0.04f;
    FastVec3Add(&direction, &moby->pos, &displacement);
    direction.z = moby->pos.z - vars->zDepth;
    if (GetGroundZ(&direction, moby, vars->flags & MOVE_GROUND_QUERY, vars->maxStepDown, vars->maxStepUp)) {
        groundHit = &CollOutput;
        slopeAngle = FastArcTan(groundHit->normal.z, FastVec3Length(&groundHit->normal.x));
        stepGroundHeight = groundHit->ip.z;
        if (0.5f < slopeAngle && 0.1f < FastVec3Length(&displacement.x)) {
            {
                FastVec3Normalize(&lookaheadPosition, &displacement, 0.57f);
                FastVec3Add(&lookaheadPosition, &lookaheadPosition, &moby->pos);
                lookaheadPosition.z = moby->pos.z - vars->zDepth;
                if (GetGroundZ(&lookaheadPosition, moby, vars->flags & MOVE_GROUND_QUERY, vars->maxStepDown, vars->maxStepUp)) {
                    lookaheadGroundHeight = groundHit->ip.z;
                    if (0.5f <= FastArcTan(groundHit->normal.z, FastVec3Length(&groundHit->normal.x))) {
                        resultFlags = MOVE_BLOCKED | MOVE_UNSAFE_GROUND;
                        if ((vars->flags & MOVE_ALLOW_FALLING) && lookaheadGroundHeight < probeHeight && stepGroundHeight < probeHeight)
                            resultFlags = MOVE_FALLING;
                    }
                }

                else {
                    resultFlags = MOVE_BLOCKED | MOVE_UNSAFE_GROUND;
                    if ((vars->flags & MOVE_ALLOW_FALLING) && stepGroundHeight < probeHeight)
                        resultFlags = MOVE_FALLING;
                }
            }
        }
    }

    else {
        resultFlags = (vars->flags & MOVE_ALLOW_FALLING) ? MOVE_FALLING : MOVE_BLOCKED | MOVE_UNSAFE_GROUND;
    }

    if (!(resultFlags & MOVE_BLOCKED)) {
        stepDistance = FastVec3Length(&displacement.x);
        FastVec3Scale(&direction, &displacement, 1.0f / stepDistance);
        collisionFlags = MB_PushMobyOutOfWalls(moby, &displacement, vars->kneeHeight, vars->collRadius, vars->zDepth, vars->flags);
        if (collisionFlags & 2)
            vars->vertVel = transStepScale * -0.01f;
        if (collisionFlags & 1) {
            resultFlags |= MOVE_WALL;
            if (displacement.x * direction.x + displacement.y * direction.y < stepDistance * 0.2f)
                resultFlags |= MOVE_BLOCKED;
            groundHeight = MB_CollLineDown(&moby->pos, 0.5f, 0);
            if (vars->maxStepDown < startPosition.z - groundHeight || vars->maxStepUp < groundHeight - startPosition.z) {
                resultFlags |= MOVE_BLOCKED | MOVE_UNSAFE_GROUND;
                CopyVec4(&moby->pos, &startPosition);
            }
        }
        CopyVec4Inline(movement, &displacement);
    }

    else {
        if (!(vars->flags & MOVE_NO_GRAVITY))
            vars->vertVel = transStepScale * -0.01f;
    }

    if (targetDistance < vars->distThresh)
        resultFlags |= MOVE_ARRIVED;
    return resultFlags;
}

TEXT_PADDING(0x27BD0060, 0x00000000);

int32_t MB_MoveAndCollide2(MobyInstance *moby, MoveVars *vars, Vec4 *target, Vec4 *movement)
{
    int32_t resultFlags = 0;
    FastVecZero(movement);
    if (FastVec3Dist(&moby->pos, target) < vars->distThresh)
        resultFlags = 4;

    float targetHeading = FastArcTan(target->x - moby->pos.x, target->y - moby->pos.y);
    OrganicDeltAngSpeed(moby, targetHeading, &vars->turnSpeed, vars->turnAccel, vars->turnDeccel, vars->turnLimit);
    float headingError = FastDiffRots(targetHeading, moby->rotation.z);
    if (vars->heading <= headingError)
        resultFlags |= 0x10;

    FastDecTimer(vars->moveTimer);
    if (headingError < vars->heading && vars->moveTimer < FastScaleRoundInt(4))
        vars->moveTimer = FastScaleRoundInt(4);

    if (vars->moveTimer != 0) {
        resultFlags |= MB_MoveAndCollide(moby, vars, target, movement, (vars->heading - headingError) / vars->heading);
        if (0.1f < headingError)
            resultFlags &= ~2;
    }

    return resultFlags;
}

TEXT_PADDING(0x27BD0070, 0x00000000, 0x27BD00C0, 0x00000000);

int32_t MB_CountActiveMobysByGroup(int32_t group, int32_t excludedState)
{
    int32_t count = 0;
    if (!MobyGroupEntries[group])
        return 0;

    int16_t *entry = MobyGroupEntries[group];
    do {
        MobyInstance *moby = (MobyInstance *)(((*entry & 0x7FFF) << 8) + (int32_t)MobyInstances);
        if ((int8_t)moby->state >= 0 && (excludedState == -1 || moby->state != excludedState))
            count++;
    } while (*entry++ >= 0);

    return count;
}

extern int16_t *MobyGroupEntries[];
extern MobyInstance *MobyInstances;
void MB_SetGroupField(int32_t group, int32_t value)
{
    if (MobyGroupEntries[group]) {
        int16_t *entry = MobyGroupEntries[group];
        do {
            int32_t mobyIndex = *entry & MOBY_GROUP_INDEX_MASK;
            MobyInstances[mobyIndex].command = value;
        } while (*entry++ >= 0);
    }
}

void MB_SetStateByGroup(int32_t group, int32_t value)
{
    if (MobyGroupEntries[group]) {
        int16_t *entry = MobyGroupEntries[group];
        do {
            int32_t mobyIndex = *entry & MOBY_GROUP_INDEX_MASK;
            if ((int8_t)MobyInstances[mobyIndex].state >= 0)
                MobyInstances[mobyIndex].state = value;
        } while (*entry++ >= 0);
    }
}

TEXT_PADDING(0, 0, 0, 0, 0, 0);

int32_t MB_GetFirstMobyInGroup(MobyInstance **first, int32_t group, int32_t includeNegative, int32_t requireNegative)
{
    uint16_t *entry;
    MobyInstance *moby;
    int32_t index;
    int32_t isNegative;

    if (group < 0 || MobyGroupCnt < group) {
        *first = NULL;
        return -1;
    }

    *first = NULL;
    MobyGroupCurMoby = NULL;
    entry = (uint16_t *)MobyGroupEntries[group];
    MobyGroupCurEntry_r = (int16_t *)entry;
    if (entry == NULL)
        return -1;

    index = *entry & MOBY_GROUP_INDEX_MASK;
    MobyGroupCurIndex = index;
    moby = MobyInstances + index;
    MobyGroupCurMoby = moby;
    *first = moby;

    isNegative = (uint32_t)(int8_t)MobyGroupCurMoby->state >> 31;
    if (!includeNegative) {
        if (requireNegative || isNegative)
            return MB_GetNextMobyInGroup(first, MobyGroupCurMoby_r);
    }

    else if (requireNegative && !isNegative)
        return MB_GetNextMobyInGroup(first, MobyGroupCurMoby_r);

    return 0;
}

int32_t MB_GetNextMobyInGroup(MobyInstance **next, MobyInstance *target, int32_t includeNegative, int32_t requireNegative)
{
    *next = 0;
    if (target != MobyGroupCurMoby) {
        if (MobyGroupCnt < target->group)
            goto fail;

        MobyGroupCurMoby = 0;
        MobyGroupCurEntry = MobyGroupEntries[target->group];
        if (MobyGroupCurEntry == 0) {
        fail:
            return -1;
        }

        MobyGroupCurEntry--;
        do {
            MobyGroupCurEntry++;
            MobyGroupCurIndex = (uint16_t)*MobyGroupCurEntry & 0x7FFF;
            MobyGroupCurMoby = MobyInstances + MobyGroupCurIndex;
            if (*MobyGroupCurEntry < 0)
                return -1;
        } while (target != MobyGroupCurMoby);
    } else if (*MobyGroupCurEntry < 0) {
        goto fail;
    }

    do {
        MobyGroupCurEntry++;
        MobyGroupCurIndex = (uint16_t)*MobyGroupCurEntry & 0x7FFF;
        MobyGroupCurMoby = MobyInstances + MobyGroupCurIndex;
        *next = MobyGroupCurMoby;
        int32_t negative = (int8_t)MobyGroupCurMoby->state < 0;
        if ((includeNegative == 0 && requireNegative == 0 && negative == 0) ||
            (includeNegative != 0 && (requireNegative == 0 || negative != 0)))
            return 0;
    } while (*MobyGroupCurEntry >= 0);

    *next = 0;
    return -1;
}

TEXT_PADDING(0x27BD0040, 0x00000000, 0x27BD0030, 0x00000000);

int32_t DecAlpha(int32_t *rgba, int32_t decrement)
{
    int32_t color = *rgba;
    int32_t alpha = (color >> 24) - decrement;

    if (alpha < 0)
        alpha = 0;

    *rgba = (color & 0x00FFFFFF) | (alpha << 24);
    return alpha == 0;
}

float MB_BallisticTicksToHeight(Vec4 *start, Vec4 *velocity, float gravity, int32_t *ticksOut)
{
    int32_t ticks = FastFloatToInt(velocity->z / gravity);
    float duration = FastIntToFloat(ticks);
    float gravityDuration = FastIntToFloat((ticks * ticks + ticks) >> 1);
    float height = start->z + velocity->z * duration - gravityDuration * gravity;

    if (ticksOut)
        *ticksOut = ticks;

    return height;
}

void FastVec3Add(Vec4 *out, Vec4 *first, Vec4 *second);

void MB_BallisticPosAtTicks(Vec4 *out, Vec4 *start, Vec4 *velocity, float gravity, int32_t ticks)
{
    Vec4 displacement;

    FastVec3Scale(&displacement, velocity, FastIntToFloat(ticks));
    displacement.z -= FastIntToFloat((ticks * ticks + ticks) >> 1) * gravity;
    FastVec3Add(out, start, &displacement);
}

float FastAbsF(float value);
float FastFSqrt(float value);

int32_t MB_SolveQuad(float first, float second, float third, float *largerRoot, float *smallerRoot)
{
    float discriminant = second * second - first * 4.0f * third;
    if (discriminant == 0.0f) {
        *largerRoot = -second / (first + first);
        return 1;
    }

    float root = FastFSqrt(FastAbsF(discriminant));
    float denominator = first + first;
    *largerRoot = (-second + root) / denominator;
    *smallerRoot = (-second - root) / denominator;

    if (*largerRoot < *smallerRoot) {
        float value = *largerRoot;
        float other = *smallerRoot;
        *smallerRoot = value;
        *largerRoot = other;
    }
    return discriminant > 0.0f ? 2 : 0;
}

enum { COLL_LINE_GROUND_QUERY = 2 };


float MB_CollLineDown(Vec4 *position, float height, int32_t flags)
{
    Vec4 ground;
    Vec4 start;
    CopyVec4Inline(&ground, position);
    ground.z = 0.01f;
    CopyVec4Inline(&start, position);
    start.z += height;

    if (CollLine(&start, &ground, flags | COLL_LINE_GROUND_QUERY, 0, 0))
        return MemSlots.collisionPoint.z;
    return 0.0f;
}

enum { COLLISION_PROBE_FLAGS = 0x20 };

float MB_CollLineWrapper(Vec4 *position)
{
    return MB_CollLineDown(position, 0.5f, COLLISION_PROBE_FLAGS);
}

TEXT_PADDING(0x27BD0030, 0x00000000);

int32_t PointInsideComplexPoly(Vec4 *point, Vec4 *vertices, int32_t vertexCount)
{
    int32_t inside = 0;
    int32_t next = 0;

    for (int32_t index = 0; index < vertexCount; index++) {
        float currentY = vertices[index].y;

        next++;
        if (next == vertexCount)
            next = 0;

        if ((currentY < point->y && point->y <= vertices[next].y) || (vertices[next].y < point->y && point->y <= currentY)) {
            if (vertices[index].x + (point->y - vertices[index].y) / (vertices[next].y - vertices[index].y) * (vertices[next].x - vertices[index].x) < point->x)
                inside = !inside;
        }
    }

    return inside;
}

TEXT_PADDING(0x27BD0080, 0x00000000, 0x27BD00C0, 0x00000000, 0x27BD0030, 0x00000000, 0x27BD0040, 0x00000000);

int32_t MB_HasCollPrims(MobyInstance *moby)
{
    MobyCollPrims *prims = moby->pCollPrims;
    if (prims && prims->count)
        return 1;

    return 0;
}

void FastVecZero(Vec4 *vector);

void SetCollDamIn(COLL_DAM_IN &damage, MobyInstance *damager, int32_t damageFlags, float damageHp)
{
    damage.pMoby = damager;
    damage.damageFlags = damageFlags;
    damage.damageHp = damageHp;
    damage.flags = 0;

    FastVecZero(&damage.momentum);
}

enum { COLL_DAMAGE_HAS_MOMENTUM = 1 };

void SetCollDamIn_2(COLL_DAM_IN &damage, MobyInstance *damager, int32_t damageFlags, float damageHp, Vec4 *momentum)
{
    damage.pMoby = damager;
    damage.damageFlags = damageFlags;
    damage.damageHp = damageHp;
    damage.flags = COLL_DAMAGE_HAS_MOMENTUM;

    CopyVec4Inline(&damage.momentum, momentum);
}

int32_t DamageSphereAtPos(MobyInstance *moby, Vec4 *position, int32_t damageFlags, float radius, float damageHp, float momentumScale, int32_t damageClass, int32_t damageStrength, int32_t collisionFlags)
{
    Vec4 momentum;
    COLL_DAM_IN damage;

    if (moby->modeBits & LOCK_ROTATION)
        CopyVec4Inline(&momentum, &moby->transform.v0);

    else {
        momentum.x = FastAngleSinF(moby->rotation.z);
        momentum.y = FastAngleCosF(moby->rotation.z);
        momentum.z = 0.0f;
    }

    FastVec3Scale(&momentum, &momentum, momentumScale);
    momentum.z = 1.0f;
    momentum.w = 5627.9248046875f;
    SetCollDamIn_2(damage, moby, damageFlags, damageHp, &momentum);
    damage.damageClass = damageClass;
    damage.damageStrength = damageStrength;
    damage.damageIndex = moby->oClass;
    return CollMobySphere(position, radius, collisionFlags, moby, &damage);
}


extern COLL_DAM_OUT CollDamageList[];

void CollDamageMobyDirect(MobyInstance *target, COLL_DAM_IN descriptor)
{
    int32_t slot = CollOutput.damageNext;
    COLL_DAM_OUT *hit;

    if (target->hitSlot != MOBY_LIST_END) {
        COLL_DAM_OUT *existing = &CollDamageList[target->hitSlot];
        if (existing->pMoby == target && descriptor.damageHp < existing->damageHp)
            return;
    }

    hit = &CollDamageList[slot];
    FastVecZero(&hit->ip);
    CopyVec4Inline(&CollDamageList[slot].momentum, &descriptor.momentum);
    hit->pDamager = descriptor.pMoby;
    hit->damageFlags = descriptor.damageFlags;
    hit->damageClass = descriptor.damageClass;
    hit->damageStrength = descriptor.damageStrength;
    hit->damageIndex = descriptor.damageIndex;
    hit->damageHp = descriptor.damageHp;
    hit->flags = descriptor.flags;
    hit->pMoby = target;
    hit->shotUID = 0;

    target->hitSlot = slot;
    CollOutput.damageNext = (slot + 1) & 0x3F;
}


void CollDamageMobyDirect_2(MobyInstance *target, MobyInstance *damager, int32_t damageFlags, Vec4 *position, Vec4 *momentum, float damageHp)
{
    int32_t slot = CollOutput.damageNext;

    if (target->hitSlot != 0xFF) {
        COLL_DAM_OUT *existing = &CollDamageList[target->hitSlot];

        if (existing->pMoby == target && damageHp < existing->damageHp)
            return;
    }

    COLL_DAM_OUT *damage = &CollDamageList[slot];

    damage->pDamager = damager;
    damage->damageFlags = damageFlags;
    damage->damageHp = damageHp;
    damage->pMoby = target;
    damage->shotUID = 0;

    if (FastVec3Length2(momentum) > 0.0001f)
        damage->flags = 1;

    else
        damage->flags = 0;

    CopyVec4Inline(&CollDamageList[slot].ip, position);
    CopyVec4Inline(&CollDamageList[slot].momentum, momentum);

    target->hitSlot = slot;
    CollOutput.damageNext = (slot + 1) & 0x3F;
}

TEXT_PADDING(0x27BD0010, 0x00000000);

// Sweeps a line segment from its start to its end in the given number of steps, testing each
// step against the collision world; returns 1 on the first hit.
int32_t MB_CollLineMulti(Vec4 *endA, Vec4 *endB, Vec4 *startA, Vec4 *startB, MobyInstance *ignore, COLL_DAM_IN *damage, int32_t steps)
{
    Vec4 deltaA;
    Vec4 deltaB;
    Vec4 lineA;
    Vec4 lineB;
    int32_t index = 0;

    float step = 1.0f / FastIntToFloat(steps);
    FastSubVec3(&deltaA, endA, startA);
    FastSubVec3(&deltaB, endB, startB);

    float fraction = step;
    for (; index < steps; index++) {
        FastVec3Scale(&lineA, &deltaA, fraction);
        FastVec3Scale(&lineB, &deltaB, fraction);
        FastVec3Add(&lineA, &lineA, startA);
        FastVec3Add(&lineB, &lineB, startB);

        if (CollLine(&lineA, &lineB, 0, ignore, damage))
            return 1;

        fraction += step;
    }

    return 0;
}

float CollWaterHeight(Vec4 *point, Vec4 *normal)
{
    if (WaterTileCnt != 0) {
        float height = point->z;
        if (WaterTile_GetHeight(&height, point->x, point->y, height))
            return height;
    }

    if (CollWaterDiscActive != 0 && FastAbsF(point->z - CollWaterDisc.z) < 0.5f && FastVec3DistLen(point, &CollWaterDisc) < CollWaterDisc.w) {
        if (normal)
            FastVecUnitW(normal);

        return CollWaterDisc.z;
    }

    if (normal)
        FastVecUnitW(normal);

    return point->z;
}

void FastQuatToEuler(Vec4 *out, float angle, int32_t axis);
void FastQuaternionMult(Vec4 *out, Vec4 *left, Vec4 *right);

void MB_QuatToEuler(Vec4 *out, Vec4 *angles)
{
    Vec4 zRotation, yRotation, xRotation;

    FastQuatToEuler(&xRotation, angles->x, 0);
    FastQuatToEuler(&yRotation, angles->y, 1);
    FastQuatToEuler(&zRotation, angles->z, 2);
    FastQuaternionMult(out, &xRotation, &yRotation);
    FastQuaternionMult(out, out, &zRotation);
}

void MB_RegisterLameShadow(MobyInstance *moby, float radius)
{
    if (!moby->drawn || LameShadowCount >= 32)
        return;

    CopyVec4Inline(&LameShadows[LameShadowCount].position, &moby->pos);
    float height = MB_CollLineDown(&moby->pos, 0.5f, 0);
    if (!CollHotspot())
        return;

    LameShadows[LameShadowCount].position.z = height + 0.025f;
    CopyVec4Inline(&LameShadows[LameShadowCount].normal, &MemSlots.collisionNormal);
    float fade = (8.0f - FastAbsF(moby->pos.z - height)) * 0.125f;
    if (fade < 0.25f)
        fade = 0.25f;

    LameShadow *shadow = &LameShadows[LameShadowCount];
    LameShadowCount++;
    shadow->position.w = radius * fade;
}

TEXT_PADDING(0xE4800084, 0x00000000);

void MB_SetZBoundsFromPos(MobyInstance *moby, float z)
{
    const float padding = 0.2f;
    moby->shadowPlane = z - padding;
    moby->shadowRange = z + padding;
}

void MB_SetZBoundsFromGround(MobyInstance *moby)
{
    Vec4 ground;
    Vec4 start;
    const float clearance = 0.5f;
    const float depth = 16.0f;
    const float padding = 0.2f;

    CopyVec4Inline(&ground, &moby->pos);
    ground.z -= depth;
    if (ground.z < clearance)
        ground.z = clearance;

    CopyVec4Inline(&start, &moby->pos);
    start.z += clearance;

    if (CollLine(&start, &ground, COLLISION_PROBE_FLAGS | COLL_LINE_GROUND_QUERY, 0, 0)) {
        moby->shadowPlane = CollOutput.ip.z - padding;
        moby->shadowRange = CollOutput.ip.z + padding;
    }

    else {
        moby->shadowPlane = 0.0f;
        moby->shadowRange = 0.0f;
    }
}

void MB_SetZBoundsFromFloorCeil(MobyInstance *pMoby)
{
    Vec4 probeDirection;
    Vec4 scaledPosition;
    Vec4 segmentStart;
    Vec4 segmentEnd;
    float secondHeight;
    float firstHeight;
    float upperHeight;
    COLLOUTPUT *hit;

    CopyVec4Inline(&probeDirection, &LightDirection);
    FastVec3RSqrtScale(&probeDirection, &probeDirection, 1.0f);
    FastVec3Scale(&scaledPosition, (Vec4 *)&pMoby->bSphere, 0.0009765625f);
    CopyVec4Inline(&segmentStart, &scaledPosition);
    segmentStart.x -= probeDirection.x * pMoby->bSphere.rad * 0.000732421875f;
    segmentStart.y -= probeDirection.y * pMoby->bSphere.rad * 0.000732421875f;
    CopyVec4Inline(&segmentEnd, &segmentStart);
    segmentEnd.z -= 8.0f;

    if (CollLine(&segmentStart, &segmentEnd, COLL_LINE_SHADOW, 0, 0) != 0) {
        CopyVec4Inline(&segmentStart, &scaledPosition);
        hit = &CollOutput;
        firstHeight = hit->ip.z;
        segmentStart.z = segmentStart.z + pMoby->bSphere.rad * 0.00048828125f;
        segmentStart.x = segmentStart.x + probeDirection.x * pMoby->bSphere.rad * 0.000732421875f;
        segmentStart.y = segmentStart.y + probeDirection.y * pMoby->bSphere.rad * 0.000732421875f;
        FastVec3Normalize(&probeDirection, &probeDirection, (segmentStart.z - firstHeight) / -probeDirection.z);
        FastVec3Add(&segmentEnd, &segmentStart, &probeDirection);
        secondHeight = firstHeight;
        if (CollLine(&segmentStart, &segmentEnd, COLL_LINE_SHADOW, 0, 0) != 0)
            secondHeight = hit->ip.z;

        pMoby->shadowPlane = FastMinF(firstHeight, secondHeight) - 0.25f;
        upperHeight = FastMaxF(firstHeight, secondHeight) + 0.25f;
        pMoby->shadowRange = upperHeight;

        if (pMoby->shadowPlane + 4.0f < upperHeight)
            pMoby->shadowRange = pMoby->shadowPlane + 4.0f;
    }

    else {
        pMoby->shadowPlane = 0.0f;
        pMoby->shadowRange = 0.0f;
    }
}


int32_t TweenColor(int32_t col0, int32_t col1, float step)
{
    return FastTweenColor(col0, col1, step);
}

static inline uint8_t ReadMobyHitSlot(uint8_t *slot)
{
    return *slot;
}

extern COLL_DAM_OUT CollDamageList[];

COLL_DAM_OUT *MB_FindSlotByMask(MobyInstance *moby, int32_t mask, int32_t flag)
{
    uint8_t slot = ReadMobyHitSlot(&moby->hitSlot);
    if (ReadMobyHitSlot(&moby->hitSlot) == MOBY_LIST_END)
        return NULL;

    COLL_DAM_OUT *damage = &CollDamageList[slot];
    if (damage->pMoby != moby)
        return NULL;

    if (damage->damageFlags & mask)
        return damage;

    if (flag == 0)
        damage->pMoby->hitSlot = MOBY_LIST_END;

    return NULL;
}


float HitDamageOverrides[4] = {1.0f, 0.667f, 0.5f, 0.5f};

int32_t MB_HandleDamage(MobyInstance *moby, COLL_DAM_OUT *hit, TargetVars *target, uint32_t overrideFlags, int32_t *status, float *damageHp, int32_t *sourceClass, int32_t scaleRow)
 {
    enum { OCLASS_DAMAGE_OVERRIDE_305 = 305, OCLASS_DAMAGE_OVERRIDE_168 = 168 };
    enum { HIT_OVERRIDE_AUX_RESPONSE = 1, HIT_OVERRIDE_AUX_STATUS = 2, HIT_OVERRIDE_DURATION_RESPONSE = 4, HIT_OVERRIDE_DURATION_STATUS = 8, HIT_OVERRIDE_DEFAULT_RESPONSE = 0x10, HIT_OVERRIDE_DEFAULT_STATUS = 0x20 };
    enum {
        KIND_GATED_HIT_RESPONSE = 0x0, DEFAULT_HIT_RESPONSE = 0x1, AUXILIARY_FLAG_SETTING_HIT_RESPONSE = 0x4, CONDITIONAL_DURATION_HIT_RESPONSE = 0x7, DAMAGE_PRESERVING_COOLDOWN_RESPONSE = 0xB
    };
    enum {
        KIND_GATED_HIT_STATE = 0, SUBSTATE_GATED_DAMAGE_PRESERVING_HIT_STATE = 1, SUBSTATE_GATED_HIT_STATE = 2, COOLDOWN_RESETTING_HIT_STATE = 3, FIXED_RESPONSE_HIT_STATE = 4, SUBSTATE_GATED_AUXILIARY_FLAG_HIT_STATE = 5, SUBSTATE_GATED_COOLDOWN_DAMAGE_CLEARING_HIT_STATE = 7
    };
    enum {
        FALLBACK_ATTACK_TYPE = 8
    };
    enum {
        FALLBACK_HIT_KIND = 0x47
    };
    Vec4 blendMomentum;
    Vec4 combinedMomentum;
    int32_t responseIndex;
    int32_t sourceKind;
    int32_t response;
    ReactVars *react;

    *status = 0;
    if (sourceClass)
        *sourceClass = -1;
    if (hit && hit->pDamager && ((int16_t)hit->pDamager->oClass == OCLASS_DAMAGE_OVERRIDE_305 || (int16_t)hit->pDamager->oClass == OCLASS_DAMAGE_OVERRIDE_168) && target) {
        hit->damageHp = HitDamageOverrides[target->damageClass];
    }
    if (!moby) {
        if (target) {
            target->hitCooldown = 0;
            target->lastDamageType = -1;
        }
        target->lastHitId = -1;
        *status = 0;
        return 0;
    }
    if (!target) {
        target = MB_GetTargetVars(moby);
        if (!target) {
            *status = 0;
            return 0;
        }
    }
    if (scaleRow == 4)
        scaleRow = target->damageClass;
    if (!hit) {
        if (target) {
            FastDecTimer(target->hitCooldown);
            target->lastHitId = -1;
        }
        *status = 1;
        if (damageHp)
            *damageHp = 0;
        return 0xB;
    }
    if (hit->momentum.w == 5627.9248f) {
        Vec4 *momentum = &hit->momentum;
        FastVec3Scale(momentum, momentum, HitMomentumScales[scaleRow][hit->damageClass]);
        sourceKind = hit->damageIndex;
        hit->momentum.w = 5627.9248f;
        if (sourceKind == FALLBACK_HIT_KIND) {
            blendMomentum.x = FastAngleSinF(FastArcTan(moby->pos.x - Hero.position.x, moby->pos.y - Hero.position.y));
            blendMomentum.y = FastAngleCosF(FastArcTan(moby->pos.x - Hero.position.x, moby->pos.y - Hero.position.y));
            blendMomentum.z = 1.0f;
            FastVec3Normalize(
                &blendMomentum, &blendMomentum, FastVec3Length2(momentum) * 0.7f);
            FastVec3Scale(momentum, momentum, 0.3f);
            FastVec3Add(&combinedMomentum, momentum, &blendMomentum);
            CopyVec4(momentum, &combinedMomentum);
            FastVec3RSqrtScale(momentum, momentum, 1.0f);
        }
    }

    else {
        if (!hit->pDamager) {
            hit->damageClass = FALLBACK_ATTACK_TYPE;
            sourceKind = FALLBACK_HIT_KIND;
        }

    else {
            sourceKind = (int16_t)hit->pDamager->oClass;
            hit->damageClass = FALLBACK_ATTACK_TYPE;
        }
    }
    switch (hit->damageClass) {
    case KIND_GATED_HIT_STATE:
        if (hit->damageIndex == 1 || hit->damageIndex == 2) {
            *status = 2;
            responseIndex = 0;
            break;
        }
        goto dflt;
    case SUBSTATE_GATED_DAMAGE_PRESERVING_HIT_STATE:
        if (hit->damageStrength < 2) {
            *status = 2;
            responseIndex = 0xB;
            break;
        }
        if (hit->damageStrength == 2) {
            *status = 2;
            responseIndex = 5;
            break;
        }
        *status = 2;
        responseIndex = 9;
        break;
    case SUBSTATE_GATED_HIT_STATE:
        if (hit->damageStrength < 2) {
            *status = 2;
            responseIndex = 8;
            break;
        }
        *status = 2;
        responseIndex = 0xD;
        break;
    case COOLDOWN_RESETTING_HIT_STATE:
        if (hit->damageStrength < 2) {
            *status = 2;
            responseIndex = 0xA;
            break;
        }
        if (hit->damageStrength < 3) {
            *status = 2;
            responseIndex = 0xF;
            break;
        }
        *status = 2;
        responseIndex = 0x10;
        target->lastDamageType = -1;
        target->hitCooldown = 0;
        break;
    case FIXED_RESPONSE_HIT_STATE:
        *status = 2;
        responseIndex = 0xE;
        break;
    case SUBSTATE_GATED_AUXILIARY_FLAG_HIT_STATE:
        if (hit->damageStrength < 2) {
            *status = 3;
            responseIndex = 4;
            break;
        }
        *status = 4;
        responseIndex = 7;
        break;
    case SUBSTATE_GATED_COOLDOWN_DAMAGE_CLEARING_HIT_STATE:
        if (hit->damageStrength < 2) {
            *status = 2;
            responseIndex = 0xC;
            break;
        }
        *status = 2;
        responseIndex = 0x11;
        break;
    default:
    dflt:
        *status = 2;
        responseIndex = 1;
        break;
    }
    if (sourceClass)
        *sourceClass = sourceKind;
    response = HitResponseCodes[responseIndex][target->damageClass];
    if (target->lastDamageType != sourceKind)
        target->hitCooldown = 0;
    if (FastDecTimer(target->hitCooldown)) {
        switch (responseIndex) {
        case KIND_GATED_HIT_RESPONSE:
            target->hitCooldown = FastScaleRoundInt(0x25);
            break;
        case DEFAULT_HIT_RESPONSE:
            target->hitCooldown = FastScaleRoundInt(0xF);
            break;
        case AUXILIARY_FLAG_SETTING_HIT_RESPONSE:
            target->hitCooldown = FastScaleRoundInt(0x3C);
            break;
        case CONDITIONAL_DURATION_HIT_RESPONSE:
            if (ShortHitCooldowns[0])
                target->hitCooldown = FastScaleRoundInt(0x2D);
            else
                target->hitCooldown = FastScaleRoundInt(0x3C);
            break;
        case DAMAGE_PRESERVING_COOLDOWN_RESPONSE:
            target->hitCooldown = FastScaleRoundInt(0x3C);
            break;
        default:
            target->hitCooldown = FastScaleRoundInt(0x1E);
            break;
        }
    }

    else {
        switch (responseIndex) {
        case KIND_GATED_HIT_RESPONSE:
        case DEFAULT_HIT_RESPONSE:
            if ((overrideFlags & HIT_OVERRIDE_DEFAULT_RESPONSE) == 0)
                response = 0xB;
            if ((overrideFlags & HIT_OVERRIDE_DEFAULT_STATUS) == 0)
                *status = 1;
            goto z;
        case AUXILIARY_FLAG_SETTING_HIT_RESPONSE:
            if ((overrideFlags & HIT_OVERRIDE_AUX_RESPONSE) == 0)
                response = 0xB;
            if ((overrideFlags & HIT_OVERRIDE_AUX_STATUS) == 0)
                *status = 1;
            goto z;
        case CONDITIONAL_DURATION_HIT_RESPONSE:
            if ((overrideFlags & HIT_OVERRIDE_DURATION_RESPONSE) == 0)
                response = 0xB;
            if ((overrideFlags & HIT_OVERRIDE_DURATION_STATUS) == 0)
                *status = 1;
        z:
            hit->damageHp = 0;
            break;
        case DAMAGE_PRESERVING_COOLDOWN_RESPONSE:
            response = 0xC;
            break;
        default:
            hit->damageHp = 0;
            response = 0xD;
            break;
        }
    }
    target->lastDamageType = sourceKind;
    target->lastHitId = sourceKind;
    if (damageHp)
        *damageHp = hit->damageHp;
    if (responseIndex == 4) {
        react = MB_GetReactVars(moby);
        if (react)
            react->modeFlag = 1;
    }

    else {
        ReactVars *clearReact = MB_GetReactVars(moby);
        if (clearReact)
            clearReact->modeFlag = 0;
    }
    return response;
}

extern const char MobyNoCollisionDataMessage[] = "MB_CheckCollPill: No collision data for this moby... aborting\n";
extern const char MobyStrangeCollisionMessage[] = "MB_CheckCollPill - Strange collision type %d\n";
const ExplosionColorPalette ExplosionStartColors = {{0x4F008FFF, 0x4F008FFF, 0x4F007FFF, 0x4F006FFF, 0x2FFFFFFF, 0x2FFFFFFF}};
const ExplosionColorPalette ExplosionEndColors = {{0x2F005F7F, 0x2F004F7F, 0x2F003F7F, 0x2F00004F, 0x2F000000, 0x3F000000}};




// Damages every moby of the list except skip, pushing each one away from the center.
void MB_DamageMobyList(MobyInstance *pMoby, Vec4 *pCenter, MobyInstance **mobyList, int32_t mobyCount, MobyInstance *pSkipMoby, uint32_t flags, int32_t damageClass, int32_t damageStrength, float damageHp, float pushSpeed, float pushHeight)
{
    Vec4 origin = *pCenter;
    COLL_DAM_IN damage;
    float *originPtr = (float *)&origin;

    for (int32_t index = 0; index < mobyCount; index++) {
        MobyInstance *pTargetMoby = mobyList[index];
        if (pTargetMoby == pSkipMoby)
            continue;

        damage.pMoby = pMoby;
        damage.damageIndex = pMoby->oClass;
        damage.damageFlags = flags;
        damage.damageHp = damageHp;
        damage.flags = flags;
        damage.damageClass = damageClass;
        damage.damageStrength = damageStrength;

        float angle = FastArcTan(pTargetMoby->pos.x - originPtr[0], pTargetMoby->pos.y - originPtr[1]);

        damage.momentum.x = FastAngleSinF(angle) * pushSpeed;
        damage.momentum.y = FastAngleCosF(angle) * pushSpeed;
        damage.momentum.z = pushHeight;
        damage.momentum.w = 5627.925f;

        CollDamageMobyDirect(mobyList[index], damage);
    }
}


static const float DAMAGE_PUSH_TAG = 5627.9248046875f;

void MB_ReadDamagePush(Vec4 impact, float *angle, float *speed, float *height)
{
    if (impact.w != DAMAGE_PUSH_TAG)
        *angle = FastArcTan(impact.x, impact.y);

    else {
        *angle = FastArcTan(impact.x, impact.y);
        float length = FastVec3Length(&impact.x);
        impact.w = 0.0f;
        *speed *= length;
        *height *= impact.z;
    }
}

void FastSubVec3(Vec4 *out, Vec4 *first, Vec4 *second);

float MB_computeLobVelocity(Vec4 *from, Vec4 *to, float speed, float gravity, float *timeOut)
{
    Vec4 offset;
    FastSubVec3(&offset, to, from);
    float time = FastVec3Length(&offset.x) / speed;
    if (timeOut)
        *timeOut = time;
    if (time == 0.0f)
        return 0.0f;

    return -(from->z - to->z + gravity * (time * time) * 0.5f) / time;
}

int32_t MB_randPrimPoints(MobyInstance *pMoby, float pointDensity, int32_t maxPoints, Vec4 *pPoints, int32_t primMask)
{
    enum HitShape {
        SHAPE_INLINE_CENTER_SPHERE = 0x0, SHAPE_INLINE_CENTER_SPHERE_ALT = 1, SHAPE_INDEXED_CENTER_SPHERE = 0x2, SHAPE_XY_DISK_WITH_Z_EXTENT = 0x3, SHAPE_ENDPOINT_SEGMENT_WITH_BALL_OFFSET = 0x4 };

    float pVols[20];
    CollPrim *pCollPtrs[20];
    Vec4 shapeCenter, sampleOffset, segmentDelta, segmentPoint, capsuleOffset;
    CollPrimShape *shape;
    CollPrim *primitive;
    int32_t eligibleCount, primitiveIndex, selectedIndex, pointIndex, pointCount;
    uint32_t primitiveFlags;
    uint32_t lastPrimitive;
    float totalVolume, sampleWeight, radius, sampleExtent, sampleDistance;
    int32_t primitiveType;

    {
        CollPrim *primitive;
        MobyCollPrims *collision = pMoby->pClass->collision;
        primitive = (CollPrim *)collision;
        if (!primitive)
            return 0;
        if (collision->primSetB)
            MobyComputeJointMtxs(pMoby, collision->primSetB, 0);
        if (collision->unk04 <= 0)
            return 0;
        eligibleCount = 0;
        primitiveIndex = 0;
        totalVolume = 0.0f;
        primitive = collision->primitives;
        {
            CollPrimShape *shape;
            shape = &primitive->shape;
            do {
                float radius, sampleExtent;
                int32_t primitiveType;
                uint32_t enabled;
                primitiveFlags = primitive->flags;
                lastPrimitive = (primitiveFlags & COLLPRIM_LAST) != 0;
                primitiveType = primitiveFlags & 0xff;
                bool excludedByMask = ((primMask >> primitiveIndex) & 1) == 0;
                enabled = primitiveFlags & COLLPRIM_RANDOM_POINTS;
                if (!excludedByMask && enabled) {
                    pCollPtrs[eligibleCount] = primitive;
                    switch (primitiveType) {
                    case SHAPE_INLINE_CENTER_SPHERE:
                    case SHAPE_INLINE_CENTER_SPHERE_ALT:
                    case SHAPE_INDEXED_CENTER_SPHERE: {
                        if (primitiveType < SHAPE_INDEXED_CENTER_SPHERE) {
                            CopyVec4Inline(&shapeCenter, &primitive->offset);
                            FastScaleVec4(&shapeCenter, &shapeCenter, pMoby->scale * 0.0009765625f);
                            radius = shapeCenter.w;
                        }

                        else {
                            CopyVec4Inline(&shapeCenter, &SPAD_JOINTS[shape->joint]);
                            CopyVec4Inline(&sampleOffset, &primitive->offset);
                            FastVec3Add(&shapeCenter, &shapeCenter, &sampleOffset);
                            FastVec3Scale(&shapeCenter, &shapeCenter, pMoby->scale * 0.0009765625f);
                            radius = pMoby->scale;
                            radius = primitive->radius * radius * 0.0009765625f;
                        }
                        pVols[eligibleCount] = radius * 4.1887903f * radius * radius;
                        break;
                    }
                    case SHAPE_XY_DISK_WITH_Z_EXTENT: {
                        float radius, sampleExtent;
                        CopyVec4Inline(&shapeCenter, &primitive->offset);
                        FastVec3Scale(&shapeCenter, &shapeCenter, pMoby->scale);
                        radius = shapeCenter.w * pMoby->scale;
                        radius *= 0.0009765625f;
                        sampleExtent = shape->length * (pMoby->scale * 0.0009765625f);
                        pVols[eligibleCount] = radius * 4.187743f * radius * radius + radius * 1.5707964f * radius * sampleExtent;
                        break;
                    }
                    case SHAPE_ENDPOINT_SEGMENT_WITH_BALL_OFFSET: {
                        ScaleJointPosition(&shapeCenter, &SPAD_JOINTS[shape->ends.a], pMoby->scale * 0.0009765625f);
                        ScaleJointPosition(&sampleOffset, &SPAD_JOINTS[shape->ends.b], pMoby->scale * 0.0009765625f);
                        FastSubVec3(&segmentDelta, &shapeCenter, &sampleOffset);
                        radius = FastVec3Length2(&segmentDelta);
                        sampleExtent = primitive->radius * pMoby->scale * 0.0009765625f;
                        pVols[eligibleCount] = sampleExtent * 1.5707964f * sampleExtent * radius;
                        break;
                    }
                    }
                    totalVolume += pVols[eligibleCount];
                    eligibleCount++;
                }
                primitiveIndex++;
                shape = (CollPrimShape *)((uint8_t *)shape + sizeof(CollPrim));
                primitive++;
            } while (!lastPrimitive);
        }
    }

    pointCount = (int32_t)(pointDensity * totalVolume + 0.5f);
    if (maxPoints < pointCount)
        pointCount = maxPoints;

    for (pointIndex = 0; pointIndex < pointCount; pointIndex++) {
        sampleDistance = MB_randRangeFloat(0.0f, totalVolume);
        for (selectedIndex = 0; selectedIndex < eligibleCount; selectedIndex++) {
            if (sampleDistance < pVols[selectedIndex])
                break;
            sampleDistance -= pVols[selectedIndex];
        }
        primitive = pCollPtrs[selectedIndex];
        switch (primitiveType = primitive->collType) {
        case SHAPE_INLINE_CENTER_SPHERE:
        case SHAPE_INLINE_CENTER_SPHERE_ALT:
        case SHAPE_INDEXED_CENTER_SPHERE: {
            float radius, sampleExtent;
            if (primitiveType < SHAPE_INDEXED_CENTER_SPHERE) {
                CopyVec4Inline(&shapeCenter, &primitive->offset);
                FastVec3Scale(&shapeCenter, &shapeCenter, pMoby->scale);
                sampleExtent = shapeCenter.w * pMoby->scale;
            }

            else {
                CopyVec4Inline(&shapeCenter, &SPAD_JOINTS[primitive->joint]);
                CopyVec4Inline(&sampleOffset, &primitive->offset);
                FastVec3Add(&shapeCenter, &shapeCenter, &sampleOffset);
                FastVec3Scale(&shapeCenter, &shapeCenter, pMoby->scale);
                sampleExtent = primitive->radius * pMoby->scale;
            }
            sampleExtent *= 0.0009765625f;
            FastVecDivScalar(&shapeCenter, &shapeCenter, 1024.0f);
            for (;;) {
                sampleOffset.x = MB_randRangeFloat(-sampleExtent, sampleExtent);
                sampleOffset.y = MB_randRangeFloat(-sampleExtent, sampleExtent);
                sampleOffset.z = MB_randRangeFloat(-sampleExtent, sampleExtent);
                if (FastVec3Length2(&sampleOffset) <= sampleExtent) {
                    FastVec3Add(&sampleOffset, &sampleOffset, &shapeCenter);
                    FastVecMtx3Mult(&sampleOffset, &sampleOffset, &pMoby->transform);
                    FastVec3Add(&pPoints[pointIndex], &sampleOffset, &pMoby->pos);
                    break;
                }
            }
            break;
        }
        case SHAPE_XY_DISK_WITH_Z_EXTENT: {
            float radius, sampleExtent, sampleWeight, sampleDistance, angle;
            CopyVec4Inline(&shapeCenter, &primitive->offset);
            FastVec3Scale(&shapeCenter, &shapeCenter, pMoby->scale);
            radius = shapeCenter.w * pMoby->scale;
            sampleExtent = primitive->length * pMoby->scale;
            FastVecDivScalar(&shapeCenter, &shapeCenter, 1024.0f);
            radius *= 0.0009765625f;
            sampleExtent *= 0.0009765625f;
            sampleWeight = MB_randRangeFloat(0.0f, radius * radius);
            sampleWeight = FastFSqrt(sampleWeight);
            sampleDistance = MB_randRangeFloat(0.0f, sampleExtent);
            angle = MB_randRot();
            sampleOffset.x = FastAngleSinF(angle) * sampleWeight;
            sampleOffset.y = FastAngleCosF(angle) * sampleWeight;
            sampleOffset.z = sampleDistance;
            FastVec3Add(&sampleOffset, &sampleOffset, &pMoby->pos);
            FastVec3Add(&pPoints[pointIndex], &shapeCenter, &sampleOffset);
            break;
        }
        case SHAPE_ENDPOINT_SEGMENT_WITH_BALL_OFFSET: {
            float sampleExtent, sampleWeight;
            shape = &primitive->shape;
            ScaleJointPosition(&shapeCenter, &SPAD_JOINTS[shape->ends.a], pMoby->scale);
            ScaleJointPosition(&sampleOffset, &SPAD_JOINTS[shape->ends.b], pMoby->scale);
            FastSubVec3(&segmentDelta, &sampleOffset, &shapeCenter);
            sampleWeight = MB_randRangeFloat(0.0f, 1.0f);
            FastVec3Scale(&segmentDelta, &segmentDelta, sampleWeight);
            FastVec3Add(&segmentPoint, &segmentDelta, &shapeCenter);
            FastVecDivScalar(&segmentPoint, &segmentPoint, 1024.0f);
            sampleExtent = primitive->radius * pMoby->scale;
            sampleExtent = sampleExtent * 0.0009765625f;
            do {
                capsuleOffset.x = MB_randRangeFloat(-sampleExtent, sampleExtent);
                capsuleOffset.y = MB_randRangeFloat(-sampleExtent, sampleExtent);
                capsuleOffset.z = MB_randRangeFloat(-sampleExtent, sampleExtent);
            } while (!(FastVec3Length2(&capsuleOffset) <= sampleExtent));
            FastVec3Add(&capsuleOffset, &capsuleOffset, &segmentPoint);
            FastVecMtx3Mult(&capsuleOffset, &capsuleOffset, &pMoby->transform);
            FastVec3Add(&pPoints[pointIndex], &capsuleOffset, &pMoby->pos);
            break;
        }
        }
    }
    return pointCount;
}

TEXT_PADDING(0x27BD0040, 0x00000000, 0x27BD01E0, 0x00000000);

int32_t MB_updateJump(MobyInstance *moby, MobyJumpMotion *motion)
{
    enum {
        CHECK_ARC_ENTRY_GATES = 0, INTEGRATE_ARC_MOTION = 1, DESCEND_TO_GROUND = 2, WAIT_AFTER_GROUND_CLAMP = 3
    };
    enum {
        ARC_MOTION_FINISHED = 4
    };
    Vec4 displacement;
    float predictionTime;
    float groundHeight;

    switch (motion->state) {
    case CHECK_ARC_ENTRY_GATES:
        if (moby->updateId != motion->startAnimation)
            break;

        if (MB_BlendAnimFrame(moby) <= motion->startFrame)
            break;
        if (moby->animationFlags & MOBY_ANIMATION_ENDED) {
            MB_SetAnimation(moby, motion->jumpAnimation, 0, 10);
            motion->state = INTEGRATE_ARC_MOTION;
        }
    case INTEGRATE_ARC_MOTION:
        OrganicDeltAngSpeed(moby, &motion->turnSpeed, motion->heading, motion->turnGain, motion->turnDamping, motion->turnLimit);
        displacement.x = FastAngleSinF(motion->heading) * motion->horizontalSpeed;
        displacement.y = FastAngleCosF(motion->heading) * motion->horizontalSpeed;
        displacement.z = motion->verticalSpeed;
        FastVec3Add(&moby->pos, &moby->pos, &displacement);
        motion->verticalSpeed -= motion->gravity;
        if (motion->verticalSpeed < 0.0f) {
            predictionTime = FastScaleBySpeed(motion->landingFrames + motion->landingFrames + 10.0f);
            if (moby->pos.z <= motion->landingHeight - (motion->verticalSpeed * predictionTime - motion->gravity * 0.5f * predictionTime * predictionTime)) {
                MB_SetAnimation(moby, motion->landAnimation, 0, 10);
                motion->state = DESCEND_TO_GROUND;
            }
        }
        break;
    case DESCEND_TO_GROUND:
        moby->pos.z += motion->verticalSpeed;
        motion->verticalSpeed -= motion->gravity;
        groundHeight = MB_CollLineDown(&moby->pos, 0.5f, 0);
        if (moby->pos.z <= groundHeight) {
            moby->pos.z = groundHeight;
            motion->state = WAIT_AFTER_GROUND_CLAMP;
        }

        else {
            displacement.x = FastAngleSinF(motion->heading) * motion->horizontalSpeed;
            displacement.y = FastAngleCosF(motion->heading) * motion->horizontalSpeed;
            displacement.z = 0.0f;
            FastVec3Add(&moby->pos, &moby->pos, &displacement);
        }
    case WAIT_AFTER_GROUND_CLAMP:
        if (moby->animationFlags & MOBY_ANIMATION_ENDED)
            motion->state = ARC_MOTION_FINISHED;
        break;
    }
    return motion->state;
}


TEXT_PADDING(0x27BD0020, 0x00000000);

float Lerp(float val0, float val1, float alpha)
{
    return val0 + (val1 - val0) * alpha;
}

void Lerp_vec4(Vec4 *out, Vec4 start, Vec4 end, float fraction)
{
    out->x = Lerp(start.x, end.x, fraction);
    out->y = Lerp(start.y, end.y, fraction);
    out->z = Lerp(start.z, end.z, fraction);
    out->w = Lerp(start.w, end.w, fraction);
}


TEXT_PADDING(0x27BD0020, 0x00000000);

void GainDampLimit(float delta, float &speed, float gain, float damping, float limit)
{
    speed += gain * delta - damping * speed;
    if (limit > 0.0f) {
        if (speed > limit)
            speed = limit;
        else if (speed < -limit)
            speed = -limit;
    }

    if (speed > FastAbsF(delta))
        speed = FastAbsF(delta);
    else if (speed < -FastAbsF(delta))
        speed = -FastAbsF(delta);
}

float FastAbsF(float value);

float Delt(float &val, float target, float speed)
{
    float delta = target - val;

    if (delta > speed)
        delta = speed;
    else if (delta < -speed)
        delta = -speed;

    val += delta;
    return FastAbsF(target - val);
}

void GainDampLimit(float delta, float &speed, float gain, float damping, float limit);

float AccelDelt(float &val, float target, float &speed, float gain, float damp, float limit)
{
    GainDampLimit(target - val, speed, gain, damp, limit);
    val += speed;
    float remaining = target - val;
    if (FastAbsF(remaining) < limit * 0.01f) {
        val = target;
        speed = 0.0f;
        return speed;
    }
    return remaining;
}

float OrganicDelt(float *value, float *velocity, float target, float acceleration, float braking, float maximumSpeed)
{
    float distance = target - *value;
    float stoppingDistance;
    float desiredSpeed;
    float remainingDistance;

    if (*velocity * distance >= 0.0f && distance != 0.0f) {
        stoppingDistance = *velocity * *velocity / braking * 0.5f;
        if (FastAbsF(distance) < stoppingDistance) {
            if (stoppingDistance < FastAbsF(distance) + FastAbsF(*velocity))
                Delt(*velocity, 0.0f, braking);

            else
                Delt(*velocity, 0.0f, braking * 1.1f);
        }

        else {
            desiredSpeed = FastFSqrt(2.0f * braking * distance);
            if (maximumSpeed < desiredSpeed)
                desiredSpeed = maximumSpeed;

            if (distance < 0.0f)
                Delt(*velocity, -desiredSpeed, acceleration);

            else
                Delt(*velocity, desiredSpeed, acceleration);
        }
        remainingDistance = FastAbsF(distance);
        if (FastAbsF(*velocity) < remainingDistance) {
            *value += *velocity;
            return *velocity;
        }
        *value = target;
        return distance;
    }

    Delt(*velocity, 0.0f, braking);
    *value += *velocity;
    return *velocity;
}


static const float SAME_ANGLE = 0.001745329238474369f;
static const float FULL_ROTATION = 6.283185307179586f;

float SubRots(float rot1, float rot2, int32_t turnDir)
{
    float delta = FastSubRots(rot1, rot2);
    if (!turnDir || delta * turnDir > 0.0f)
        return delta;
    if (FastAbsF(delta) <= SAME_ANGLE)
        return 0.0f;
    if (delta > 0.0f)
        return delta - FULL_ROTATION;
    return delta + FULL_ROTATION;
}

float SubRots(float target, float angle, int32_t direction);

float DeltAng(float &val, float target, float speed, int32_t turnDir)
{
    float delta = SubRots(target, val, turnDir);
    if (delta > speed)
        delta = speed;
    else if (delta < -speed)
        delta = -speed;
    val = FastAddRots(val, delta);
    return SubRots(target, val, turnDir);
}

enum { TURN_DIRECTION_AUTO = 2 };

float AccelDeltAng(float &val, float target, float &speed, float gain, float damp, float limit, int32_t turnDir)
{
    if (turnDir == TURN_DIRECTION_AUTO) {
        if ((target > 0.0f && val < 0.0f) || (target < 0.0f && val > 0.0f))
            turnDir = target < 0.0f ? -1 : 1;
        else
            turnDir = 0;
    }

    GainDampLimit(SubRots(target, val, turnDir), speed, gain, damp, limit);
    val = FastAddRots(val, speed);
    float remaining = SubRots(target, val, turnDir);
    if (FastAbsF(remaining) < limit * 0.01f) {
        val = target;
        speed = 0.0f;
        return speed;
    }
    return remaining;
}

float OrganicDeltAng(float *value, float target, float *velocity, float acceleration, float braking, float maximumSpeed)
{
    float distance = FastSubRots(target, *value);
    float stoppingDistance;
    float desiredSpeed;
    float remainingDistance;

    if (*velocity * distance >= 0.0f && distance != 0.0f) {
        stoppingDistance = *velocity * *velocity / braking * 0.5f;
        if (FastAbsF(distance) < stoppingDistance) {
            if (stoppingDistance < FastAbsF(distance) + FastAbsF(*velocity))
                Delt(*velocity, 0.0f, braking);

            else
                Delt(*velocity, 0.0f, braking * 1.1f);
        }

        else {
            desiredSpeed = FastFSqrt(2.0f * braking * distance);
            if (maximumSpeed < desiredSpeed)
                desiredSpeed = maximumSpeed;

            if (distance < 0.0f)
                DeltAng(*velocity, -desiredSpeed, acceleration, 0);

            else
                DeltAng(*velocity, desiredSpeed, acceleration, 0);
        }
        remainingDistance = FastAbsF(distance);
        if (FastAbsF(*velocity) < remainingDistance) {
            *value = FastAddRots(*velocity, *value);
            return *velocity;
        }
        *value = target;
        return distance;
    }

    DeltAng(*velocity, 0.0f, braking, 0);
    *value = FastAddRots(*velocity, *value);
    return *velocity;
}


// Retail alignment words after OrganicDeltAng.
TEXT_PADDING(0x00000000, 0x00000000);

uint32_t Float_To_RGBA(float r, float g, float b, float alpha)
{
    int32_t redByte = FastFloatToInt(r * 255.0f) & 0xFF;
    int32_t greenByte = FastFloatToInt(g * 255.0f) & 0xFF;
    int32_t blueByte = FastFloatToInt(b * 255.0f) & 0xFF;
    uint32_t alphaByte = FastFloatToInt(alpha * 255.0f);

    return redByte | (greenByte << 8) | (blueByte << 16) | (alphaByte << 24);
}

enum { SWAP_RED_GREEN = 1, SWAP_GREEN_BLUE = 2, SWAP_BLUE_RED = 4 };

void ReorderRGB_Swap(int32_t *red, int32_t *green, int32_t *blue, int32_t mask)
{
    if (mask & SWAP_RED_GREEN) {
        int32_t saved = *red;
        *red = *green;
        *green = saved;
    }

    if (mask & SWAP_GREEN_BLUE) {
        int32_t saved = *green;
        *green = *blue;
        *blue = saved;
    }

    if (mask & SWAP_BLUE_RED) {
        int32_t saved = *blue;
        *blue = *red;
        *red = saved;
    }
}

uint32_t ReorderRGB(uint32_t rgba, int32_t mask)
{
    if (!mask)
        return rgba;

    int32_t red = rgba & 0xFF;
    int32_t green = (int32_t)(rgba & 0xFF00) >> 8;
    int32_t blue = (rgba >> 16) & 0xFF;
    uint32_t alpha = rgba >> 24;

    ReorderRGB_Swap(&red, &green, &blue, mask);
    return (alpha << 24) | (blue << 16) | (green << 8) | red;
}

void MB_NormalizeMtx3Columns(Mtx4 *matrix)
{
    float (*rows)[4] = (float (*)[4])matrix;
    for (int32_t column = 0; column < 3; column++) {
        Vec4 normal;
        normal.w = 0;
        for (int32_t row = 0; row < 3; row++)
            ((float *)&normal)[row] = rows[row][column];
        FastVec3Normalize(&normal, &normal, 1.0f);
        for (int32_t row = 0; row < 3; row++)
            rows[row][column] = ((float *)&normal)[row];
    }
}

float MB_GetNormalizedMtxElem(Vec4 *origin, Mtx4 *rotation, Vec4 *position, int32_t component)
{
    float delta[4];
    float localDelta[4];
    float inverseRotation[16];
    float *components = localDelta;

    FastSubVec3((Vec4 *)delta, position, origin);
    FastMtx3Transpose((Mtx4 *)inverseRotation, rotation);
    FastTransformVec4((Vec4 *)components, (Vec4 *)delta, (Mtx4 *)inverseRotation);
    return components[component];
}

void FastVec3Normalize(Vec4 *out, Vec4 *vector, float magnitude);
float FastVec3Dot(Vec4 *first, Vec4 *second);
void FastSubVec3(Vec4 *out, Vec4 *first, Vec4 *second);

void MB_RemoveVecComponent(Vec4 *out, Vec4 *vector, Vec4 *axis, float weight)
{
    Vec4 component;
    Vec4 unitAxis;

    FastVec3Normalize(&unitAxis, axis, 1.0f);
    float scale = FastVec3Dot(&unitAxis, vector) * weight;
    FastVec3Scale(&component, &unitAxis, scale);
    FastSubVec3(out, vector, &component);
}

TargetVars *MB_GetTargetVars(MobyInstance *moby)
{
    if (!moby)
        return 0;

    if (moby->modeBits & HAS_SPECIAL_VARS)
        return ((SubVars *)moby->pVar)->tVars;

    return 0;
}

ReactVars *MB_GetReactVars(MobyInstance *moby)
{
    if (!moby)
        return 0;

    if (moby->modeBits & HAS_SPECIAL_VARS)
        return ((SubVars *)moby->pVar)->rVars;

    return 0;
}

void MB_MistDeathEffect(MobyInstance *pMoby, Vec4 *pVelocity, int32_t primitiveMask)
{
    Vec4 points[20];
    Vec4 velocity;
    int32_t pointCount, pointIndex;

    pointCount = MB_randPrimPoints(pMoby, 14.0f, 20, points, primitiveMask);
    if (pointCount == 0)
        return;

    for (pointIndex = 0; pointIndex < pointCount; pointIndex++) {
        float azimuth = MB_randRot();
        float elevation = MB_randRot();
        uint8_t *goldWeaponFlags = GoldWeaponFlags;
        int32_t lifeFrames, maxScale;

        MB_SphericalToVector(&velocity, frameTime * 1.8f, azimuth, elevation);
        FastVec3Add(&velocity, &velocity, pVelocity);
        velocity.z += frameTime * 0.9f;

        if (goldWeaponFlags[GADGET_PYROCITOR]) {
            lifeFrames = FastScaleRoundInt(MB_randRange(20, 35));
            maxScale = MB_randRange(40, 60);
            SpawnPart_004(&points[pointIndex], &velocity, 0x7000FFA0, 0xFF00, lifeFrames, 30, maxScale, 1);
        }

        else {
            lifeFrames = FastScaleRoundInt(MB_randRange(20, 35));
            maxScale = MB_randRange(40, 60);
            SpawnPart_004(&points[pointIndex], &velocity, 0x7000A0FF, 0xFF, lifeFrames, 30, maxScale, 1);
        }
    }
}


void MB_StartKick(MobyInstance *moby, KickVars *kick, int32_t animation, int32_t flags, int32_t frame, float direction)
{
    enum { KICK_NO_COLLISION = 0x20, KICK_ANIMATION_AT_FRAME = 2, KICK_TIMEOUT = 300 };
    kick->kickVel.x = FastAngleSinF(direction) * kick->xySpeed;
    kick->kickVel.y = FastAngleCosF(direction) * kick->xySpeed;
    kick->kickVel.z = kick->zSpeed;
    kick->kickVel.w = 1.0f;
    kick->faceAng = FastAddRots(direction, 3.1415927f);
    kick->faceSpeed = 0.0f;
    kick->timeout = FastScaleRoundInt(KICK_TIMEOUT);
    kick->stage = 0;
    kick->kickActive = 1;

    TargetVars *target = MB_GetTargetVars(moby);

    if (target && target->hitPoints == 0.0f) {
        kick->flag |= KICK_NO_COLLISION;
        moby->pCollPrims = 0;
    }

    if (kick->flag & KICK_ANIMATION_AT_FRAME)
        MB_SetAnimationFrame(moby, animation, frame, flags, 1);

    else
        MB_SetAnimation(moby, animation, frame, flags);
}

int32_t MB_UpdateKick(MobyInstance *moby, KickVars *motion)
{
    enum { MOTION_RISING = 0, MOTION_FALLING = 1, MOTION_GROUNDED = 2 };
    Vec4 sweepStart;
    Vec4 heightProbe;
    Vec4 collisionProbe;
    Vec4 predictedPosition;
    Vec4 surfaceNormal;
    Vec4 normalResponse;
    float horizontalSpeed, largerRoot, smallerRoot, remainingSpeed;

    Vec4 *collisionPosition;
    COLLOUTPUT *collisionResult;
    int32_t resultFlags = 0;

    float coordinateScale, groundHeight, landingTicks, targetValue, animationStep, unitLength;
    int32_t hitCount, hitIndex;

    motion->kickVel.z = motion->kickVel.z - motion->grav;
    if (motion->effectType == 1) {
        if (motion->effectPrimMask != 0)
            MB_MistDeathEffect(moby, &motion->kickVel, motion->effectPrimMask);
    }

    horizontalSpeed = FastVec3Length(&motion->kickVel.x);
    targetValue = (motion->stage == MOTION_GROUNDED) ? 0.0f : motion->minXySpeed;
    Delt(horizontalSpeed, targetValue, motion->drag);
    FastVec3RSqrtScale(&motion->kickVel, &motion->kickVel, horizontalSpeed);
    if (motion->zSpeed < motion->kickVel.z)
        motion->kickVel.z = motion->zSpeed;

    CopyVec4Inline(&heightProbe, &moby->pos);
    heightProbe.z = heightProbe.z + motion->zOfs;
    groundHeight = MB_CollLineDown(&heightProbe, 0.5f, 0);
    if (CollHotspot() == 0) {
        if (motion->hitWater == 0.0f && groundHeight <= heightProbe.z && heightProbe.z + motion->kickVel.z < groundHeight) {
            motion->hitWater = 1.0f;
            heightProbe.z = groundHeight;
            M775_SpawnSplash(&heightProbe, 3.0f);
        }
        groundHeight = MB_CollLineWrapper(&moby->pos);
    }

    else if ((motion->flag & KICK_STOP_AT_LEDGE) || motion->stage == MOTION_GROUNDED) {
        FastVec3Add(&collisionProbe, &moby->pos, &motion->kickVel);
        if (MB_CollLineWrapper(&collisionProbe) < groundHeight - 0.25f)
            FastVec3RSqrtScale(&motion->kickVel, &motion->kickVel, 0.0f);
    }

    if (motion->hitWater != 0.0f) {
        if (motion->hitWater < 4.0f)
            FastVec3Scale(&motion->kickVel, &motion->kickVel, 0.7f);
        if (motion->hitWater < 7.0f) {
            motion->hitWater = motion->hitWater + 1.0f;
            motion->grav = motion->grav * 0.75f;
        }
    }

    if (moby->pos.x < 2.0f || 1021.0f < moby->pos.x || moby->pos.y < 2.0f || 1021.0f < moby->pos.y || moby->pos.z < 2.0f || 1021.0f < moby->pos.z)
        resultFlags = KICK_OUT_OF_BOUNDS;

    if (motion->landFrame != -1.0f && motion->peakFrame != -1.0f) {
        switch (motion->stage) {
        case MOTION_RISING: {
            float ratio;
            ratio = FastAbsF(motion->kickVel.z / motion->grav);
            if (2.0f < ratio) {
                targetValue = MB_BlendAnimFrame(moby);
                animationStep = (motion->peakFrame - targetValue) / ratio;
                if (0.0f < animationStep)
                    Delt(moby->animIScale, animationStep, transStepScale * 0.1f);
            }
            break;
        }
        case MOTION_FALLING:
            targetValue = MB_BlendAnimFrame(moby);

            if (motion->landFrame <= targetValue) {
                moby->animIScale = 0.0f;
            }

            else {
                float negativeHalfGravity = motion->grav * -0.5f;
                landingTicks = 60.0f;
                hitCount = MB_SolveQuad(negativeHalfGravity, motion->kickVel.z - negativeHalfGravity, moby->pos.z - groundHeight, &largerRoot, &smallerRoot);
                if (hitCount > 0 && 0.0f < largerRoot && largerRoot < landingTicks)
                    landingTicks = largerRoot;
                if (landingTicks < 0.0001f)
                    landingTicks = 0.0001f;
                targetValue = MB_BlendAnimFrame(moby);
                animationStep = (motion->landFrame - targetValue) / landingTicks;
                if (2.0f < animationStep)
                    animationStep = 2.0f;

                else if (animationStep < 0.0f)
                    animationStep = 0.0f;
                Delt(moby->animIScale, animationStep, transStepScale * 0.1f);
            }
            break;
        case MOTION_GROUNDED:
            moby->animIScale = 1.0f;
            break;
        }
    }

    if (moby->animationFlags & MOBY_ANIMATION_ENDED)
        resultFlags |= KICK_ANIMATION_ENDED;
    if (!(motion->flag & KICK_NO_TURN))
        OrganicDeltAngSpeed(moby, &motion->faceSpeed, motion->faceAng, 0.02f, 0.3f, motion->faceLimit);

    hitIndex = 0;
    CopyVec4Inline(&sweepStart, &moby->pos);
    sweepStart.z = sweepStart.z + motion->zOfs;
    FastVec3Add(&moby->pos, &moby->pos, &motion->kickVel);
    CopyVec4Inline(&collisionProbe, &moby->pos);
    collisionProbe.z = collisionProbe.z + motion->zOfs;
    FastVec3Add(&predictedPosition, &collisionProbe, &motion->kickVel);
    hitCount = CollMobySphere(FastIntToFloat(motion->radius) * 0.0010742187732830644f, &predictedPosition, 16, moby, 0);
    if (hitIndex < hitCount) {
        MobyInstance **hitMoby = HeroSphereQueryResults;
        int32_t remainingHits = hitCount;
        do {
            if (MB_isCrate(*hitMoby) == 0) {
                if (motion->flag & KICK_STOP_AFTER_COLLISION) {
                    if (motion->stage == MOTION_GROUNDED)
                        resultFlags |= KICK_OUT_OF_BOUNDS;
                }
            }

            else {
                CollDamageMobyDirect_2(*hitMoby, moby, 0x10000, &moby->pos, &motion->kickVel, 1.0f);
            }
            hitMoby++;
        } while (--remainingHits != 0);
    }

    coordinateScale = 0.0009765625f;
    targetValue = FastVec3Length2(&motion->kickVel);
    if ((float)motion->radius * coordinateScale < targetValue) {
        CollLine(&sweepStart, &collisionProbe, 36, moby, 0);
        CopyVec4Inline(&collisionProbe, &CollOutput.ip);
    }
    if (CollSphere(&collisionProbe, FastIntToFloat(motion->radius) * coordinateScale, 36, moby) != 0) {
        resultFlags |= KICK_COLLISION;
        collisionPosition = &CollOutput.push;
        CopyVec4Inline(&moby->pos, collisionPosition);
        unitLength = 1.0f;
        moby->pos.z = moby->pos.z - motion->zOfs;
        FastVec3Normalize(&surfaceNormal, collisionPosition + 1, unitLength);
        if (0.7070000171661377f <= surfaceNormal.z) {
            float normalSpeed = FastVec3Dot(&motion->kickVel, &surfaceNormal);
            if (normalSpeed < 0.0f) {
                collisionResult = (COLLOUTPUT *)((char *)collisionPosition - offsetof(COLLOUTPUT, push));
                if (collisionResult->pMoby == 0 || collisionResult->poly > 0) {
                    resultFlags |= KICK_GROUNDED;
                    motion->stage = MOTION_GROUNDED;
                }
                FastVec3Normalize(&normalResponse, &surfaceNormal, normalSpeed);
                FastSubVec3(&motion->kickVel, &motion->kickVel, &normalResponse);
                if (motion->stage == MOTION_GROUNDED) {
                    remainingSpeed = FastVec3Length2(&motion->kickVel);
                    Delt(remainingSpeed, 0.0f, motion->grav);
                    FastVec3Normalize(&motion->kickVel, &motion->kickVel, remainingSpeed);
                }
            }
        }

        else {
            float responseScale = FastVec3Dot(&motion->kickVel, &surfaceNormal);
            if (responseScale < 0.0f) {
                responseScale = responseScale * -(motion->xyBounceDamp + unitLength);
                FastVec3Normalize(&normalResponse, &surfaceNormal, responseScale);
                FastVec3Add(&motion->kickVel, &motion->kickVel, &normalResponse);
            }
        }
    }

    if (motion->stage == MOTION_RISING) {
        if (motion->kickVel.z < 0.0f)
            motion->stage = MOTION_FALLING;
    }
    return resultFlags;
}

void MB_MtxToQuat(Vec4 *quaternion, Mtx4 *matrix)
{
    int32_t nextAxes[3];
    float *components = (float *)quaternion;
    float (*matrixRows)[4] = (float (*)[4])matrix;
    float rotation3x3[3][3];
    float trace;
    float quaternionScale;
    int32_t firstAxis, secondAxis, thirdAxis;

    __builtin_memcpy(nextAxes, QuaternionNextAxes, sizeof(nextAxes));
    trace = matrixRows[0][0] + matrixRows[1][1] + matrixRows[2][2];
    if (trace > 0.0f) {
        quaternionScale = FastFSqrt(trace + 1.0f);
        components[3] = quaternionScale * 0.5f;
        quaternionScale = 0.5f / quaternionScale;
        components[0] = (matrixRows[2][1] - matrixRows[1][2]) * quaternionScale;
        components[1] = (matrixRows[0][2] - matrixRows[2][0]) * quaternionScale;
        components[2] = (matrixRows[1][0] - matrixRows[0][1]) * quaternionScale;
    }

    else {
        rotation3x3[0][0] = matrixRows[0][0];
        rotation3x3[0][1] = matrixRows[0][1];
        rotation3x3[0][2] = matrixRows[0][2];
        rotation3x3[1][0] = matrixRows[1][0];
        rotation3x3[1][1] = matrixRows[1][1];
        rotation3x3[1][2] = matrixRows[1][2];
        rotation3x3[2][0] = matrixRows[2][0];
        rotation3x3[2][1] = matrixRows[2][1];
        rotation3x3[2][2] = matrixRows[2][2];

        firstAxis = 0;
        if (rotation3x3[1][1] > rotation3x3[0][0])
            firstAxis = 1;

        if (rotation3x3[2][2] > rotation3x3[firstAxis][firstAxis])
            firstAxis = 2;

        secondAxis = nextAxes[firstAxis];
        thirdAxis = nextAxes[secondAxis];
        quaternionScale = FastFSqrt(rotation3x3[firstAxis][firstAxis] - (rotation3x3[secondAxis][secondAxis] + rotation3x3[thirdAxis][thirdAxis]) + 1.0f);
        components[firstAxis] = quaternionScale * 0.5f;
        if (quaternionScale != 0.0f)
            quaternionScale = 0.5f / quaternionScale;

        components[3] = (rotation3x3[thirdAxis][secondAxis] - rotation3x3[secondAxis][thirdAxis]) * quaternionScale;
        components[secondAxis] = (rotation3x3[secondAxis][firstAxis] + rotation3x3[firstAxis][secondAxis]) * quaternionScale;
        components[thirdAxis] = (rotation3x3[thirdAxis][firstAxis] + rotation3x3[firstAxis][thirdAxis]) * quaternionScale;
    }
}


void FastMtx3x4Copy(Mtx4 *destination, Mtx4 *source);
void FastMtx4Copy(Mtx4 *destination, Mtx4 *source);

void MB_TransformToQuat(Vec4 *quaternion, Mtx4 *transform)
{
    Mtx4 matrix;

    FastMtx3x4Copy(&matrix, transform);
    MB_MtxToQuat(quaternion, &matrix);
    FastMtx4Copy(transform, &matrix);
}

void MB_CopyHeroLights(MobyInstance *moby)
{
    moby->lights = Hero.moby->lights;
}

void MB_AxisAngleToQuat(Vec4 *quaternion, Vec4 *axis, float angle)
{
    float halfAngle = angle * 0.5f;

    FastVec3Scale(quaternion, axis, FastAngleCosF(halfAngle));
    quaternion->w = FastAngleSinF(halfAngle);
}

void MB_ClampVecToPlanes(Vec4 &start, Vec4 *vector)
{
    Vec4 sourceCopy, scaledDelta;
    float *outputComponent, *sourceComponent, *deltaComponent;
    Vec4 *source = &sourceCopy, *delta = &scaledDelta;
    int32_t remaining;

    CopyVec4(&sourceCopy, &start);
    sourceComponent = &sourceCopy.x;
    outputComponent = &vector->x;
    deltaComponent = &scaledDelta.x;

    for (remaining = 2; remaining >= 0; remaining--) {
        if (*outputComponent < 0.0f) {
            FastSubVec3(delta, vector, source);
            FastVec3Scale(delta, delta, FastAbsF((*sourceComponent - 0.1f) / *deltaComponent));
            FastVec3Add(vector, source, delta);
        }

        outputComponent++;
        deltaComponent++;
        sourceComponent++;
    }
}


void FastEulerToMtx2(Mtx4 *matrix, Vec4 *rotation);

void MB_GetOrientationMtx(Mtx4 *matrix, Vec4 *rotation)
{
    Mtx4 undo;
    Mtx4 local;
    Vec4 angles;

    CopyVec4(&local.v0, &matrix->v0);
    CopyVec4(&local.v1, &matrix->v1);
    CopyVec4(&local.v2, &matrix->v2);
    CopyVec4(&local.v3, &matrix->v3);

    FastVecZero(&local.v3);
    local.v3.w = 1.0f;

    float yaw = FastArcTan(local.v0.x, local.v0.y);
    angles.x = 0.0f;
    angles.y = 0.0f;
    angles.z = -yaw;
    FastEulerToMtx1(&undo, &angles);
    FastMtxTransform(&local, &undo, &local);

    float pitch = FastArcTan(local.v0.x, -local.v0.z);
    angles.x = 0.0f;
    angles.z = 0.0f;
    angles.y = -pitch;
    FastEulerToMtx2(&undo, &angles);
    FastMtxTransform(&local, &undo, &local);

    float roll = FastArcTan(local.v1.y, local.v1.z);
    angles.y = 0.0f;
    angles.x = -roll;
    angles.z = 0.0f;

    rotation->z = yaw;
    rotation->y = pitch;
    rotation->x = roll;
}

void MB_UpdateLightsTransition(MobyInstance *moby, MobyColorTransition *transition)
{
    int32_t previous = transition->timer;
    if (!previous || transition->phase) {
        transition->timer = FastScaleRoundInt(transition->duration);
        transition->phase = 0;
        if (previous) {
            int32_t duration = FastScaleRoundInt(transition->duration);
            float oldDuration = FastIntToFloat(FastScaleRoundInt(transition->previousDuration));
            transition->timer = FastFloatToInt((float)duration * ((float)previous / oldDuration));
            if (transition->timer <= 0)
                transition->timer = 1;
        } else {
            int32_t red, green, blue;
            GetColorOfMoby(moby, &red, &green, &blue);
            transition->red = red;
            transition->green = green;
            transition->blue = blue;
        }
    }
}

void MB_ColorDyingMoby(MobyInstance *pMoby, MobyColorTransition *transition)
{
    enum {
        MOBY_COLOR_PHASE_TO_SECONDARY_COLOR = 0,
        MOBY_COLOR_PHASE_TO_ORIGINAL_COLOR = 1
    };
    float phaseFrames, fraction;
    int32_t red, green, blue;

    if (transition->timer == 0)
        return;

    if (FastDecTimer(transition->timer)) {
        if (transition->phase != MOBY_COLOR_PHASE_TO_SECONDARY_COLOR) {
            SetColorOfMoby_Part(pMoby, transition->red, transition->green, transition->blue);
            return;
        }

        transition->phase = MOBY_COLOR_PHASE_TO_ORIGINAL_COLOR;
        transition->timer = FastScaleRoundInt(transition->previousDuration);
    }

    if (transition->phase == MOBY_COLOR_PHASE_TO_SECONDARY_COLOR) {
        phaseFrames = FastIntToFloat(FastScaleRoundInt(transition->duration));
        fraction = (phaseFrames - transition->timer) / phaseFrames;
        if (transition->flashRed != 0)
            red = FastFloatToInt(transition->red + (transition->flashRed - transition->red) * fraction);

        else
            red = transition->red;

        if (transition->flashGreen != 0)
            green = FastFloatToInt(transition->green + (transition->flashGreen - transition->green) * fraction);

        else
            green = transition->green;

        if (transition->flashBlue != 0)
            blue = FastFloatToInt(transition->blue + (transition->flashBlue - transition->blue) * fraction);

        else
            blue = transition->blue;
    }

    else {
        phaseFrames = FastIntToFloat(FastScaleRoundInt(transition->previousDuration));
        fraction = (phaseFrames - transition->timer) / phaseFrames;
        if (transition->flashRed != 0)
            red = FastFloatToInt(transition->flashRed + (transition->red - transition->flashRed) * fraction);

        else
            red = transition->red;

        if (transition->flashGreen != 0)
            green = FastFloatToInt(transition->flashGreen + (transition->green - transition->flashGreen) * fraction);

        else
            green = transition->green;

        if (transition->flashBlue != 0)
            blue = FastFloatToInt(transition->flashBlue + (transition->blue - transition->flashBlue) * fraction);

        else
            blue = transition->blue;
    }

    SetColorOfMoby_Part(pMoby, red, green, blue);
}


int32_t MB_PathStepIndex(MobyPath *path, int32_t index, int32_t step, int32_t wrap)
{
    if (wrap)
        index = (index + step + path->pointCount) % path->pointCount;
    else {
        index += step;
        if (step < 0)
            index = index > -1 ? index : 0;
        else
            index = index > path->pointCount - 1 ? path->pointCount - 1 : index;
    }
    return index;
}

int32_t MB_PathMoveDist(MobyPath *path, Vec4 *position, int32_t *segment, float *offset, float distance, int32_t loop)
{
    Vec4 delta;
    int32_t crossedBoundary = 0;
    int32_t direction = 1;
    int32_t index;
    int32_t nextIndex;

    if (distance < 0.0f) {
        distance = -distance;
        direction = -1;
    }
    while (distance != 0.0f && (*segment != path->pointCount - 1 || loop)) {
        int32_t advance;

        index = *segment;
        if (direction == 1) {
            advance = path->points[index].w < *offset + distance;
        }

        else {
            advance = *offset < distance;
        }
        if (advance) {
            index += direction;
            if (index >= path->pointCount || index < 0) {
                index = (index + path->pointCount) % path->pointCount;
            }
            if (direction == 1) {
                distance -= path->points[*segment].w - *offset;
                *offset = 0.0f;
                if (distance < 0.0f) {
                    distance = 0.0f;
                }
            }

            else {
                distance -= *offset;
                *offset = path->points[index].w;
            }
            if ((direction == 1 && *segment == path->pointCount - 1) || (direction == -1 && *segment == 0)) {
                crossedBoundary = 1;
            }
            *segment = index;
        }

        else {
            if (direction == 1) {
                *offset = *offset + distance;
            }

            else {
                *offset = *offset - distance;
            }
            distance = 0.0f;
        }
    }
    index = *segment;
    CopyVec4InlineNoClobber(position, &path->points[index]);
    if (index == path->pointCount - 1 && !loop) {
        if (direction == -1) {
            *segment = 0;
            CopyVec4InlineNoClobber(position, &path->points[0]);
            *offset = 0.0f;
        }
        return 1;
    }
    nextIndex = index + 1;
    if (nextIndex >= path->pointCount) {
        nextIndex %= path->pointCount;
    }
    FastSubVec3(&delta, &path->points[nextIndex], &path->points[index]);
    FastVec3Normalize(&delta, &delta, *offset);
    FastVec3Add(position, position, &delta);
    return crossedBoundary;
}


float MB_DistIgnoreSmallZ(Vec4 *start, Vec4 *end, float heightTolerance)
{
    Vec4 startPosition;
    Vec4 endPosition;

    CopyVec4(&startPosition, start);
    CopyVec4(&endPosition, end);
    start = &startPosition;
    end = &endPosition;
    if (heightTolerance > 0.0f && FastAbsF(startPosition.z - end->z) < heightTolerance)
        return FastVec3DistLen(start, end);

    return FastVec3Dist(start, end);
}


float MB_SegmentPushDist2D(Vec4 *out, Vec4 *point, Vec4 *start, Vec4 *end)
{
    Vec4 delta;
    Vec4 normal;
    Vec4 planarStart;

    FastSubVec3(&delta, start, end);
    normal.x = -delta.y;
    normal.y = delta.x;
    normal.z = 0.0f;
    CopyVec4Inline(&planarStart, start);
    planarStart.z = 0.0f;
    FastVec3RSqrtScale(&normal, &normal, 1.0f);
    float distance = -FastVec3Dot(&normal, &planarStart) + (normal.x * point->x + normal.y * point->y);
    out->x = point->x - distance * normal.x;
    out->y = point->y - distance * normal.y;
    out->z = 0.0f;

    float *projected = &out->x;
    float *startAxis = &start->x;
    float *endAxis = &end->x;
    int32_t axis;
    for (axis = 0; axis < 2; axis++) {
        if ((projected[axis] > startAxis[axis] && projected[axis] > endAxis[axis]) || (projected[axis] < startAxis[axis] && projected[axis] < endAxis[axis]))
            break;
    }

    if (axis < 2) {
        if (FastVec3DistLen(out, start) < FastVec3DistLen(out, end)) {
            CopyVec4Inline(out, start);
            out->z = 0.0f;
        }

        else {
            CopyVec4Inline(out, end);
            out->z = 0.0f;
        }
    }
    return FastVec3DistLen(point, out);
}


float MB_SegmentPush(Vec4 *out, Vec4 *point, Vec4 *start, Vec4 *end, float tolerance)
{
    float *projected;
    float *startAxis;
    float *endAxis;
    float planarDistance;
    float queryDot;
    float startDot;
    int32_t axis;

    if (tolerance > 0.0f && FastAbsF(point->z - start->z) < tolerance && FastAbsF(point->z - end->z) < tolerance) {
        planarDistance = MB_SegmentPushDist2D(out, point, start, end);
        tolerance = FastVec3DistLen(start, out);
        startDot = FastVec3DistLen(start, end);
        Lerp_vec4(out, *start, *end, tolerance / startDot);
        return planarDistance;
    }

    Vec4 workspace[2];
    Vec4 direction;
    Vec4 pointCopy;
    Vec4 outCopy;
    FastSubVec3(&workspace[0], end, start);
    CopyVec4(&workspace[1], start);
    FastVec3Normalize(&workspace[0], &workspace[0], 1.0f);
    CopyVec4Inline(&direction, &workspace[0]);
    queryDot = -FastVec3Dot(point, &workspace[0]);
    startDot = FastVec3Dot(&workspace[1], &direction);
    FastVec3Scale(out, &workspace[0], -(queryDot + startDot) / FastVec3Dot(&workspace[0], &direction));
    FastVec3Add(out, out, &workspace[1]);
    axis = 0;
    endAxis = &end->x;
    startAxis = &start->x;
    projected = &out->x;
    do {
        if (*projected > *startAxis && *endAxis < *projected)
            break;

        if (*projected < *startAxis && *projected < *endAxis)
            break;

        axis++;
        endAxis++;
        startAxis++;
        projected++;
    } while (axis < 3);

    if (axis < 3) {
        if (FastVec3Dist(out, start) < FastVec3Dist(out, end))
            CopyVec4Inline(out, start);

        else
            CopyVec4Inline(out, end);
    }
    CopyVec4(&pointCopy, point);
    CopyVec4(&outCopy, out);
    return MB_DistIgnoreSmallZ(&pointCopy, &outCopy, 0.0f);
}


float MB_DistIgnoreSmallZ(Vec4 *first, Vec4 *second, float tolerance);
int32_t MB_PathMoveDist(MobyPath *path, Vec4 *position, int32_t *segment, float *fraction, float distance, int32_t wrap);
int32_t MB_PathStepIndex(MobyPath *path, int32_t index, int32_t step, int32_t wrap);
float MB_SegmentPush(Vec4 *nearest, Vec4 *point, Vec4 *start, Vec4 *end, float tolerance);

int32_t MB_PathFollowToPos(MobyPath *path, Vec4 *point, Vec4 *nearest, int32_t *segment, float *fraction, int32_t wrap, float limit, float step, float tolerance)
{
    Vec4 points[4];
    int32_t current = 0;
    int32_t pointCount;
    int32_t crossed;
    float currentFraction = 0.0f;
    float nextDist;
    float bestFraction;
    float dist;
    int32_t bestSegment;
    float expandedLimit;
    int32_t start;
    int32_t end;
    float prevDist;

    CopyVec4Inline(&points[0], &path->points[0]);
    CopyVec4(&points[1], point);

    bestFraction = 0.0f;
    dist = MB_DistIgnoreSmallZ(&points[0], &points[1], tolerance);
    bestSegment = 0;

    if (path->pointCount == 0) {
        FastVecZero(nearest);
        return 0;
    }

    expandedLimit = step + limit;

    do {
        crossed = MB_PathMoveDist(path, &points[0], &current, &currentFraction, step, wrap);
        CopyVec4(&points[1], point);
        nextDist = MB_DistIgnoreSmallZ(&points[0], &points[1], tolerance);

        if (nextDist < dist) {
            dist = nextDist;
            bestSegment = current;
            bestFraction = currentFraction;
        }
    } while (!crossed);

    if (expandedLimit < dist)
        return 0;

    start = bestSegment;
    currentFraction = bestFraction;
    MB_PathMoveDist(path, &points[0], &start, &currentFraction, -step, wrap);

    currentFraction = bestFraction;
    end = bestSegment;
    MB_PathMoveDist(path, &points[0], &end, &currentFraction, step, wrap);

    end = MB_PathStepIndex(path, end, 1, wrap);
    current = start;
    dist = 1000000000.0f;

    do {
        CopyVec4(&points[1], &path->points[current]);
        CopyVec4(&points[2], point);
        nextDist = MB_DistIgnoreSmallZ(&points[1], &points[2], tolerance);

        if (nextDist < dist) {
            dist = nextDist;
            bestSegment = current;
        }

        if (current == end)
            break;

        current = (current + 1) % path->pointCount;
    } while (1);

    prevDist = 1000000000.0f;

    if (bestSegment > 0 || wrap) {
        float segmentDist;
        int32_t previous;

        pointCount = path->pointCount;
        previous = pointCount - 1;
        previous = (bestSegment + previous) % pointCount;
        segmentDist = MB_SegmentPush(nearest, point, &path->points[previous], &path->points[bestSegment], tolerance);

        *segment = previous;
        CopyVec4(&points[1], &path->points[previous]);
        CopyVec4(&points[2], nearest);

        *fraction = MB_DistIgnoreSmallZ(&points[1], &points[2], 0.0f);
        prevDist = segmentDist;
    }

    pointCount = path->pointCount;

    if (bestSegment < pointCount - 1 || wrap) {
        nextDist = MB_SegmentPush(&points[1], point, &path->points[bestSegment], &path->points[(bestSegment + 1) % pointCount], tolerance);

        if (nextDist < prevDist) {
            CopyVec4Inline(nearest, &points[1]);
            *segment = bestSegment;

            CopyVec4(&points[2], &path->points[bestSegment]);
            CopyVec4(&points[3], nearest);

            *fraction = MB_DistIgnoreSmallZ(&points[2], &points[3], 0.0f);
        }
    }

    return 1;
}

// Retail leaves two words after the compiled tail of MB_PathFollowToPos.
TEXT_PADDING(0x27BD0080, 0);

float MB_WrapRot(float ang)
{
    float whole;
    float wrapped = ang + 3.14159274f;

    wrapped /= 6.2831855f;
    wrapped = FastFrac(&whole, wrapped);
    wrapped *= 6.2831855f;

    return wrapped - 3.14159274f;
}

int32_t MB_isCrate(MobyInstance *moby);
enum { MOBY_CLASS_502 = 502 };

int32_t MB_IsInvalidOrClass502(MobyInstance *moby)
{
    if (!moby)
        return 0;
    if (MB_isCrate(moby)) {
        int16_t oClass = moby->oClass;
        return oClass == MOBY_CLASS_502;
    }

    return 1;
}

extern MobyInstance *MobyInstanceEnd;

enum { OCLASS_CRATE_FIRST = 500, OCLASS_CRATE_LAST = 540 };

int32_t MB_isCrate(MobyInstance *pMoby)
{
    if (!pMoby)
        return 0;

    if (pMoby < MobyInstances || pMoby > MobyInstanceEnd)
        return 0;

    return (uint32_t)(pMoby->oClass - OCLASS_CRATE_FIRST) <= OCLASS_CRATE_LAST - OCLASS_CRATE_FIRST;
}

enum {
    OCLASS_DEVASTATOR_AMMO = 204,
    OCLASS_TESLA_CLAW_AMMO = 213,
    OCLASS_PYROCITOR_AMMO = 214,
    OCLASS_VISIBOMB_AMMO = 222,
    OCLASS_GLOVE_OF_DOOM_AMMO = 223,
    OCLASS_MINE_GLOVE_AMMO = 225,
    OCLASS_BOMB_GLOVE_AMMO = 226,
    OCLASS_BLASTER_AMMO = 1006
};

bool MB_isAmmo(MobyInstance *moby)
{
    int16_t oClass = moby->oClass;

    if (oClass == OCLASS_BOMB_GLOVE_AMMO || oClass == OCLASS_DEVASTATOR_AMMO || oClass == OCLASS_VISIBOMB_AMMO || oClass == OCLASS_BLASTER_AMMO || oClass == OCLASS_PYROCITOR_AMMO || oClass == OCLASS_MINE_GLOVE_AMMO || oClass == OCLASS_TESLA_CLAW_AMMO || oClass == OCLASS_GLOVE_OF_DOOM_AMMO)
        return true;

    return false;
}

void MB_genericExplosion(MobyInstance *pMoby, void *unused, Vec4 *pos, float damageRadius, float damageHp, int32_t burstCount, int32_t particlePairCount, int32_t smokeCount, float glowScale, float whiteGlowScale, float minGlowDistance, float scale, int32_t sound, float pointlightRadius, int32_t shakeCamera, int32_t debrisCount, int32_t reductionLevel, uint8_t colorSwap)
{
    Vec4 baseVelocity;
    Vec4 cameraDelta;
    float cameraDistance;
    float frameLoad;
    float speedReduction;
    int32_t nearbyPairCount;
    int32_t particleIndex;

    ClearVec4(&cameraDelta);
    cameraDelta.z = frameTime * 8.0f * scale;
    frameLoad = PerfLoad + FrameLoad;
    CopyVec4(&baseVelocity, &cameraDelta);
    if (reductionLevel == -1) {
        reductionLevel = 0;
        if (1.7f < frameLoad)
            reductionLevel = 1;
    }

    if (pos == 0) {
        if (pMoby == 0)
            return;
        pos = &pMoby->pos;
    }
    {
        if (damageRadius > 0.0f) {
            COLL_DAM_IN damage;
            SetCollDamIn(damage, pMoby, EXPLOSION_DAMAGE_FLAGS, damageHp);
            damage.damageClass = EXPLOSION_DAMAGE_CLASS;
            damage.damageStrength = EXPLOSION_DAMAGE_STRENGTH;
            damage.damageIndex = ((uint16_t)pMoby->oClass);
            CollMobySphere(damageRadius, pos, 0x10, pMoby, &damage);
        }
    }

    for (particleIndex = 0; particleIndex < burstCount; particleIndex++) {
        {
            Vec4 burstVelocity;
            float elevation;
            float azimuth;
            elevation = MB_randRangeFloat(0.2617994f, 1.3962634f);
            azimuth = MB_randRot();
            MB_SphericalToVector(&burstVelocity, scale * (MB_randRangeFloat(7.0f, 10.5f) * frameTime), azimuth, elevation);
            burstVelocity.z += frameTime * 3.0f;
            cameraDistance = scale * 40000.0f;
            SpawnPart_015(pos, &burstVelocity, ReorderRGB(0x4F007FFF, colorSwap), ReorderRGB(0x1F00007F, colorSwap), cameraDistance, MB_randRange(FastScaleRoundInt(0x3C), FastScaleRoundInt(0x78)) - reductionLevel * 10, 1, -1, -1);
        }
    }

    FastSubVec3(&cameraDelta, &GameCamera.position, pos);
    cameraDistance = FastVec3Length2(&cameraDelta);
    {
        if (debrisCount != 0) {
            Vec4 nearbyVelocity;
            Vec4 randomVelocity;
            int32_t particleIndex;
            ClearVec4(&randomVelocity);
            randomVelocity.x = MB_randRangeFloat(-1.0f, 1.0f);
            randomVelocity.y = MB_randRangeFloat(-1.0f, 1.0f);
            randomVelocity.z = MB_randRangeFloat(-1.0f, 1.0f);
            CopyVec4(&nearbyVelocity, &randomVelocity);
            if (cameraDistance < 14.0f) {
                cameraDelta.z += cameraDistance * 0.5f;
                FastVec3Normalize(&nearbyVelocity, &nearbyVelocity, cameraDistance / 5.0f * frameTime);
                FastVec3Normalize(&cameraDelta, &cameraDelta, (cameraDistance + cameraDistance) * frameTime);
                FastVec3Add(&nearbyVelocity, &nearbyVelocity, &cameraDelta);
                FastVec4ScaleLength(&nearbyVelocity, &nearbyVelocity, frameTime * 10.0f);
                Spawn_Moby122(pos, &nearbyVelocity, MB_randRange(FastScaleRoundInt(0x3C), FastScaleRoundInt(0x5A)), 0, 0);
            }
            debrisCount = debrisCount - 1;
            for (particleIndex = 0; particleIndex < debrisCount; particleIndex++) {
                float elevation;
                float azimuth;
                int32_t variant;
                elevation = MB_randRangeFloat(0.2617994f, 1.3089969f);
                azimuth = MB_randRot();
                MB_SphericalToVector(&randomVelocity, scale * (MB_randRangeFloat(7.0f, 10.5f) * frameTime), azimuth, elevation);
                randomVelocity.z += frameTime + frameTime;
                variant = 0;
                if (particleIndex % 3 == 0)
                    variant = 1;
                Spawn_Moby122(pos, &randomVelocity, MB_randRange(FastScaleRoundInt(0x3C), FastScaleRoundInt(0x5A)), variant, 0);
            }
        }
    }

    if (cameraDistance < FastIntToFloat(particlePairCount) * 2.0f)
        nearbyPairCount = FastFloatToInt(cameraDistance) / 2;

    else
        nearbyPairCount = particlePairCount;

    speedReduction = 0.0f;
    if (cameraDistance < 7.0f)
        speedReduction = 7.0f - cameraDistance;
    {
        int32_t particleIndex;
        for (particleIndex = 0; particleIndex < nearbyPairCount; particleIndex++) {
            ExplosionColorPalette beginColor;
            ExplosionColorPalette endColor;
            float speed;
            speed = MB_randRangeFloat(8.0f, 10.0f) * frameTime;
            beginColor = ExplosionStartColors;
            endColor = ExplosionEndColors;
            speed = speed - speedReduction * frameTime;
            speed = speed * scale;
            SpawnPart_011(pos, &baseVelocity, ReorderRGB(beginColor.colors[MB_randInt(6)], colorSwap), ReorderRGB(endColor.colors[MB_randInt(6)], colorSwap), scale * 400000.0f, MB_randRange(FastScaleRoundInt(0xF), FastScaleRoundInt(0x14)) - reductionLevel * 3, MB_randRange(FastScaleRoundInt(0x1E), FastScaleRoundInt(0x2D)) - reductionLevel * 5, 0, 0, speed);
            SpawnPart_011(pos, &baseVelocity, 0x7FFFFFFF, 0xFFFFFF, scale * 400000.0f, MB_randRange(FastScaleRoundInt(5), FastScaleRoundInt(0xA)) - reductionLevel * 2, MB_randRange(FastScaleRoundInt(0xF), FastScaleRoundInt(0x14)) - reductionLevel * 3, 0, 0, speed * 0.5f);
        }
    }
    {
        int32_t particleIndex;
        for (particleIndex = 0; particleIndex < smokeCount; particleIndex++) {
            ExplosionColorPalette beginColor = ExplosionStartColors;
            ExplosionColorPalette endColor = ExplosionEndColors;
            Vec4 smokeVelocity;
            Vec4 randomVelocity;
            int32_t beginRGBA;
            int32_t endRGBA;
            ClearVec4(&randomVelocity);
            randomVelocity.x = MB_randRangeFloat(-1.0f, 1.0f);
            randomVelocity.y = MB_randRangeFloat(-1.0f, 1.0f);
            randomVelocity.z = MB_randRangeFloat(-1.0f, 1.0f);
            CopyVec4(&smokeVelocity, &randomVelocity);
            FastVec3Normalize(&smokeVelocity, &smokeVelocity, scale * (MB_randRangeFloat(0.0f, 3.0f) * frameTime));
            beginRGBA = ReorderRGB(beginColor.colors[MB_randInt(6)], colorSwap);
            endRGBA = ReorderRGB(endColor.colors[MB_randInt(6)], colorSwap);
            SpawnPart_008(pos, &smokeVelocity, beginRGBA, endRGBA, MB_randRange(FastScaleRoundInt(0x1E), FastScaleRoundInt(0x2D)) - reductionLevel * 5, 200000.0f);
        }
    }

    if (pMoby != 0 && glowScale > 0.0f) {
        int32_t firstGlowRed = 150;
        int32_t firstGlowBlue = 150;
        int32_t laterGlowRed = 127;
        int32_t laterGlowByte;
        if (colorSwap) {
            firstGlowRed = 70;
            firstGlowBlue = 70;
            laterGlowRed = 60;
        }
        laterGlowByte = laterGlowRed & 0xFF;
        if (FrameLoad < 0.95f && minGlowDistance < cameraDistance) {
            Spawn_Moby112(pMoby, pos, &baseVelocity, glowScale, FastScaleRoundInt(0x10), firstGlowRed, 0x96, firstGlowBlue, 0x20);
            Spawn_Moby112(pMoby, pos, &baseVelocity, glowScale, FastScaleRoundInt(0x16), laterGlowByte, 0x7F, 0x50, 0x20);
        }
        Spawn_Moby112(pMoby, pos, &baseVelocity, glowScale, FastScaleRoundInt(0x1E), laterGlowByte, 0x7F, 0, 0x30);
    }

    if (pMoby != 0 && whiteGlowScale > 0.0f)
        Spawn_Moby112(pMoby, pos, &baseVelocity, whiteGlowScale, FastScaleRoundInt(0x1B), 0xFF, 0xFF, 0xFF, 0x20);
    {
        if (shakeCamera) {
            Vec4 sphere;
            CopyVec4(&sphere, pos);
            sphere.w = 2.0f;
            if (FastBsphereCheck(&sphere, 10.0f) != -1) {
                GameCamera.shake.strength = (cameraDistance < 20.0f) ? 0.4f - cameraDistance * 0.0175f : 0.050000012f;
                GameCamera.shake.time = FastScaleRoundInt(0x19);
            }
        }
    }

    if (pMoby != 0 && sound != -1)
        sound_PlayMobySound(sound, 0, pMoby);

    if (pointlightRadius != 0.0f) {
        if (reductionLevel == 0) {
            Vec4 sphere;
            CopyVec4Inline(&sphere, pos);
            sphere.w = pointlightRadius;
            if (FastBsphereCheck(&sphere, 100.0f) != -1) {
                if (0.0f < pointlightRadius) {
                    DefaultExplosionFlash.radius_peak = pointlightRadius;
                    DefaultExplosionFlash.radius_min = pointlightRadius;
                    DefaultExplosionFlash.radius_start = pointlightRadius;
                }

                else {
                    DefaultExplosionFlash.radius_peak = 15.0f;
                    DefaultExplosionFlash.radius_min = 15.0f;
                    DefaultExplosionFlash.radius_start = 15.0f;
                }
                if (colorSwap)
                    SpawnMoby_639(&AlternateExplosionFlash, pos, 0, 0);

                else
                    SpawnMoby_639(&DefaultExplosionFlash, pos, 0, 0);
            }
        }
    }
}

void MB_SpawnExplosionSparks(MobyInstance *moby, Vec4 *position, int32_t sound, float scale, float flash)
{
    Vec4 velocity;
    int32_t particleIndex;
    float speed, maxScale;

    FastVecZero(&velocity);

    for (particleIndex = 2; particleIndex >= 0; particleIndex--) {
        ExplosionColorPalette startColors;
        ExplosionColorPalette endColors;
        speed = MB_randRangeFloat(8.0f, 10.0f) * frameTime;
        maxScale = scale * 400000.0f;
        startColors = ExplosionStartColors;
        endColors = ExplosionEndColors;
        SpawnPart_011(position, &velocity, startColors.colors[MB_randInt(6)], endColors.colors[MB_randInt(6)], maxScale, MB_randRange(FastScaleRoundInt(0xF), FastScaleRoundInt(0x14)), MB_randRange(FastScaleRoundInt(0x19), FastScaleRoundInt(0x1E)), 0, 0, speed * scale);
    }

    if (moby != 0) {
        Spawn_Moby112(moby, position, &velocity, scale * 4.0f, FastScaleRoundInt(0x14), 0x7F, 0x40, 0, 0x30);
        Spawn_Moby112(moby, position, &velocity, scale * 3.0f, FastScaleRoundInt(0x1D), 0x60, 0x20, 0, 0x20);
    }
    {
        Vec4 at;
        CopyVec4(&at, position);
        at.w = 2.0f;
        if (FastBsphereCheck(&at, 10.0f) != -1) {
            GameCamera.shake.strength = scale * 0.1f;
            GameCamera.shake.time = FastScaleRoundInt(0x14);
        }
    }
    if (moby != 0 && moby->state != MOBY_STATE_DELETED_DYNAMIC && moby->state != MOBY_STATE_DELETED_PERMANENT && sound != -1)
        sound_PlayMobySound(sound, 0, moby);

    if (flash != 0.0f) {
        if (flash > 0.0f) {
            SparkExplosionFlash.radius_peak = flash;
            SparkExplosionFlash.radius_min = flash;
            SparkExplosionFlash.radius_start = flash;
        }

        else {
            SparkExplosionFlash.radius_peak = 13.0f;
            SparkExplosionFlash.radius_min = 13.0f;
            SparkExplosionFlash.radius_start = 13.0f;
        }
        SpawnMoby_639(&SparkExplosionFlash, position, 0, 0);
    }
}


void MB_SpawnExplosionSparks2(MobyInstance *moby, Vec4 *position, float scale, float flash)
{
    Vec4 velocity;
    ExplosionColorPalette    startColors;
    ExplosionColorPalette    endColors;
    int32_t rgb[3];
    int32_t particleIndex;
    float baseScale, speed, maxScale, firstGlowScale, secondGlowScale;

    FastVecZero(&velocity);
    baseScale = 500000.0f;

    for (particleIndex = 2; particleIndex >= 0; particleIndex--) {
        speed = MB_randRangeFloat(8.0f, 10.0f) * frameTime;
        maxScale = scale * baseScale;
        startColors = ExplosionStartColors;
        endColors = ExplosionEndColors;
        SpawnPart_011(position, &velocity, ReorderRGB(startColors.colors[MB_randInt(6)], 1), ReorderRGB(endColors.colors[MB_randInt(6)], 1), maxScale, MB_randRange(FastScaleRoundInt(0xF), FastScaleRoundInt(0x14)), MB_randRange(FastScaleRoundInt(0x19), FastScaleRoundInt(0x1E)), 0, 0, speed * scale);
    }

    if (moby != 0) {
        rgb[0] = 0x7F;
        rgb[1] = 0x40;
        rgb[2] = 0;
        ReorderRGB_Swap(&rgb[0], &rgb[1], &rgb[2], 1);
        firstGlowScale = scale * 4.0f;
        Spawn_Moby112(moby, position, &velocity, firstGlowScale, FastScaleRoundInt(0x14), *(uint8_t *)&rgb[0], *(uint8_t *)&rgb[1], *(uint8_t *)&rgb[2], 0x30);
        rgb[0] = 0x60;
        rgb[1] = 0x20;
        rgb[2] = 0;
        ReorderRGB_Swap(&rgb[0], &rgb[1], &rgb[2], 1);
        secondGlowScale = scale * 3.0f;
        Spawn_Moby112(moby, position, &velocity, secondGlowScale, FastScaleRoundInt(0x1D), *(uint8_t *)&rgb[0], *(uint8_t *)&rgb[1], *(uint8_t *)&rgb[2], 0x20);
    }

    if (flash != 0.0f) {
        if (flash > 0.0f) {
            SparkExplosionFlash.radius_peak = flash;
            SparkExplosionFlash.radius_min = flash;
            SparkExplosionFlash.radius_start = flash;
        }

        else {
            SparkExplosionFlash.radius_peak = 13.0f;
            SparkExplosionFlash.radius_min = 13.0f;
            SparkExplosionFlash.radius_start = 13.0f;
        }
        SpawnMoby_639(&SparkExplosionFlash, position, 0, 0);
    }
}


float FastVec3Length2(Vec4 *vector);
void FastVec3Normalize(Vec4 *out, Vec4 *vector, float magnitude);

void ClampVec3Magnitude(Vec4 *vector, float maximum)
{
    if (FastVec3Length2(vector) > maximum)
        FastVec3Normalize(vector, vector, maximum);
}

void MB_AddMobyToDynamicGroup(MobyInstance *moby, int16_t *group, int16_t capacity)
{
    int16_t index = moby - MobyInstances;
    for (int32_t slot = 1; slot <= group[0]; slot++)
        if (group[slot] == index)
            return;
    if (group[0] < capacity) {
        group[0]++;
        group[group[0]] = index;
    }
}

void MB_DeleteMobyFromDynamicGroup(MobyInstance *moby, int16_t *group)
{
    int32_t entry;

    for (entry = 1; entry <= group[0]; entry++) {
        if (&MobyInstances[group[entry]] == moby) {
            group[entry] = group[group[0]];
            group[0]--;
            return;
        }
    }
}

MobyInstance *MB_FindMobyByVarId(int32_t id)
{
    for (int32_t entry = 1; entry <= MobyIdListA[0]; entry++) {
        MobyInstance *moby = (MobyInstance *)(MobyIdListA[entry] * sizeof(MobyInstance) + (int32_t)MobyInstances);
        if (((MobyVarId *)moby->pVar)->id == id)
            return moby;
    }

    return 0;
}

TEXT_PADDING(0x27BD0070, 0x00000000);

void MB_randOffset(Vec4 *vector, float range)
{
    vector->x += MB_randRangeFloat(-range, range);
    vector->y += MB_randRangeFloat(-range, range);
    vector->z += MB_randRangeFloat(-range, range);
}

void FastVecMtx3Mult(Vec4 *out, Vec4 *vector, Mtx4 *matrix);

int32_t MB_IsPntInCuboid(Vec4 *point, int32_t index)
{
    if (index == -1)
        return 0;

    Cuboid *volume = &CuboidVolumes[index];
    Vec4 offset;
    Vec4 local;

    FastSubVec3(&offset, point, &volume->pos);
    offset.w = 0.0f;
    FastVecMtx3Mult(&local, &offset, &volume->imatrix);

    if (local.x >= -1.0f && local.x <= 1.0f && local.y >= -1.0f && local.y <= 1.0f && local.z >= -1.0f && local.z <= 1.0f)
        return 1;

    return 0;
}


int32_t MB_IsPntInCylinder(Vec4 *point, int32_t index)
{
    if (index < 0)
        return 0;

    Cylinder *volume = &CylinderVolumes[index];
    Vec4 offset;
    Vec4 local;

    FastSubVec3(&offset, point, &volume->pos);
    offset.w = 0.0f;
    FastVecMtx3Mult(&local, &offset, &volume->imatrix);

    if (FastVec3Length(&local.x) < 1.0f && local.z >= -1.0f && local.z <= 1.0f)
        return 1;

    return 0;
}

void FastVecMtx3Mult(Vec4 *out, Vec4 *vector, Mtx4 *matrix);

int32_t MB_IsPntInSphere(Vec4 *point, int32_t index)
{
    if (index < 0)
        return 0;

    Sphere *volume = &SphereVolumes[index];
    Vec4 offset;
    Vec4 local;

    FastSubVec3(&offset, point, &volume->pos);
    offset.w = 0.0f;
    FastVecMtx3Mult(&local, &offset, &volume->imatrix);

    if (FastVec3Length2(&local) < 1.0f)
        return 1;

    return 0;
}

void FastQuaternionMult(Vec4 *out, Vec4 *left, Vec4 *right);

void MB_QuatMultiply(Vec4 *out, Vec4 *vector, Vec4 *rotation)
{
    Vec4 inverse, point, rotated;

    FastVec3Scale(&inverse, rotation, -1.0f);
    inverse.w = rotation->w;
    CopyVec4Inline(&point, vector);
    point.w = 0.0f;

    FastQuaternionMult(&rotated, rotation, &point);
    FastQuaternionMult(out, &rotated, &inverse);
}

void MB_QuatMultiply(Vec4 *out, Vec4 *vector, Vec4 *rotation);

void MB_RotateQuatAxisAngle(Vec4 *out, Vec4 *vector, Vec4 *axis, float angle)
{
    Vec4 rotation;

    if (FastAbsF(angle) < 0.00001f) {
        CopyVec4Inline(out, vector);
        return;
    }

    FastVec3Normalize(&rotation, axis, 1.0f);
    MB_AxisAngleToQuat(&rotation, &rotation, angle);
    MB_QuatMultiply(out, vector, &rotation);
}

TEXT_PADDING(0x27BD0080, 0x00000000);

enum { DECOY_STATE_ACTIVE = 3, OCLASS_DECOY = 203, OCLASS_GOLD_DECOY = 1900, OCLASS_MORPH_O_RAY_CHICKEN = 270 };

int32_t MB_getTarget(MobyInstance *sourceMoby, MobyTargetInfo *target, float best)
{
    enum {
        POINT_AHEAD_HERO_FALLBACK = 0,
        POINT_AHEAD_CANDIDATE_SELECTED = 1,
        POINT_AHEAD_NO_TARGET = 2
    };
    HeroState *hero = &Hero;
    MobyInstance *selectedMoby;
    MobyInstance *candidateMoby;
    int32_t selectionStatus;
    int32_t mobyIndex;
    int32_t chickenIndex;
    float candidateDistance;

    selectedMoby = hero->moby;
    selectionStatus = POINT_AHEAD_HERO_FALLBACK;
    if (hero->stateType == HERO_STATE_TYPE_NPC || hero->state == HERO_STATE_CUT_SCENE) {
        selectedMoby = 0;
        selectionStatus = POINT_AHEAD_NO_TARGET;
    }
    for (mobyIndex = 1; mobyIndex <= MobyIdListC[0]; mobyIndex++) {
        candidateMoby = &MobyInstances[MobyIdListC[mobyIndex]];
        if (candidateMoby == 0)
            continue;
        if ((int16_t)candidateMoby->oClass != OCLASS_DECOY && (int16_t)candidateMoby->oClass != OCLASS_GOLD_DECOY)
            continue;
        if (candidateMoby->state == MOBY_STATE_DELETED_DYNAMIC)
            continue;
        if (candidateMoby->state == MOBY_STATE_DELETED_PERMANENT)
            continue;
        if (candidateMoby->state != DECOY_STATE_ACTIVE)
            continue;
        candidateDistance = FastVec3DistLen(&sourceMoby->pos, &candidateMoby->pos);
        if (candidateDistance < best) {
            selectedMoby = candidateMoby;
            best = candidateDistance;
            selectionStatus = POINT_AHEAD_CANDIDATE_SELECTED;
        }
    }
    for (chickenIndex = 0; chickenIndex < 20; chickenIndex++) {
        candidateMoby = MorphedChickenMobys[chickenIndex];
        if (candidateMoby == 0)
            continue;
        if ((int16_t)candidateMoby->oClass != OCLASS_MORPH_O_RAY_CHICKEN)
            continue;
        if (candidateMoby->state == MOBY_STATE_DELETED_DYNAMIC)
            continue;
        if (candidateMoby->state == MOBY_STATE_DELETED_PERMANENT)
            continue;
        if (candidateMoby->command == 0)
            continue;
        candidateDistance = FastVec3DistLen(&sourceMoby->pos, &candidateMoby->pos);
        if (candidateDistance < best) {
            selectedMoby = candidateMoby;
            best = candidateDistance;
            selectionStatus = POINT_AHEAD_CANDIDATE_SELECTED;
        }
    }
    if (selectedMoby != 0) {
        target->moby = selectedMoby;
        CopyVec4Inline(&target->position, &selectedMoby->pos);
        CopyVec4Inline(&target->rotation, &selectedMoby->rotation);
        hero = &Hero;
        if (selectedMoby == hero->moby) {
            CopyVec4Inline(&target->groundPoint, &hero->aimPos);
            CopyVec4Inline(&target->center, &hero->cgPos);
        }

        else {
            CopyVec4Inline(&target->center, &target->position);
            target->center.z += 0.6f;
            CopyVec4Inline(&target->groundPoint, &target->center);
        }
    }

    else {
        target->moby = 0;
        ZeroVec4Inline(&target->position);
        ZeroVec4Inline(&target->rotation);
        ZeroVec4Inline(&target->center);
        ZeroVec4Inline(&target->groundPoint);
    }
    target->status = selectionStatus;
    return selectionStatus;
}


int32_t MB_getTargetInArea(MobyInstance *sourceMoby, MobyTargetInfo *target, float best, int32_t *exclusions, int32_t exclusionCount, Vec4 *vertices, int32_t vertexCount)
{
    enum {
        FOLLOW_TARGET_STATUS_DEFAULT_HERO = 0,
        FOLLOW_TARGET_STATUS_ALTERNATE_MOBY = 1,
        FOLLOW_TARGET_STATUS_HERO_EXCLUDED = 2
    };
    HeroState *hero = &Hero;
    MobyInstance *selectedMoby;
    MobyInstance *indexedMoby;
    MobyInstance *listedMoby;
    int32_t selectionStatus;
    int32_t mobyIndex;
    int32_t chickenIndex;
    int32_t exclusionIndex;
    int32_t valid;
    float candidateDistance;

    selectedMoby = hero->moby;
    selectionStatus = FOLLOW_TARGET_STATUS_DEFAULT_HERO;
    if (hero->stateType == HERO_STATE_TYPE_NPC || hero->state == HERO_STATE_CUT_SCENE) {
        selectedMoby = 0;
        selectionStatus = FOLLOW_TARGET_STATUS_HERO_EXCLUDED;
    }

    else if (exclusionCount > 0) {
        for (exclusionIndex = 0; exclusionIndex < exclusionCount - 1; exclusionIndex++) {
            if (MB_IsPntInCuboid(&Hero.position, exclusions[exclusionIndex]) != 0) {
                selectedMoby = 0;
                selectionStatus = FOLLOW_TARGET_STATUS_HERO_EXCLUDED;
                break;
            }
        }
    }

    else if (vertices != 0 && vertexCount > 0) {
        if (PointInsideComplexPoly(&Hero.position, vertices, vertexCount) == 0) {
            selectedMoby = 0;
            selectionStatus = FOLLOW_TARGET_STATUS_HERO_EXCLUDED;
        }
    }
    for (mobyIndex = 1; mobyIndex <= MobyIdListC[0]; mobyIndex++) {
        indexedMoby = &MobyInstances[MobyIdListC[mobyIndex]];
        if (indexedMoby == 0)
            continue;
        if ((int16_t)indexedMoby->oClass != OCLASS_DECOY && (int16_t)indexedMoby->oClass != OCLASS_GOLD_DECOY)
            continue;
        if (indexedMoby->state == MOBY_STATE_DELETED_DYNAMIC)
            continue;
        if (indexedMoby->state == MOBY_STATE_DELETED_PERMANENT)
            continue;
        if (indexedMoby->state != DECOY_STATE_ACTIVE)
            continue;
        valid = 1;
        candidateDistance = FastVec3DistLen(&sourceMoby->pos, &indexedMoby->pos);
        if (best <= candidateDistance)
            valid = 0;

        else if (exclusionCount > 0) {
            for (exclusionIndex = 0; exclusionIndex < exclusionCount - 1; exclusionIndex++) {
                if (MB_IsPntInCuboid(&indexedMoby->pos, exclusions[exclusionIndex]) != 0) {
                    valid = 0;
                    break;
                }
            }
        }

        else if (vertices != 0 && vertexCount > 0) {
            if (PointInsideComplexPoly(&indexedMoby->pos, vertices, vertexCount) == 0)
                valid = 0;
        }
        if (valid) {
            selectedMoby = indexedMoby;
            selectionStatus = FOLLOW_TARGET_STATUS_ALTERNATE_MOBY;
            best = candidateDistance;
        }
    }
    for (chickenIndex = 0; chickenIndex < 20; chickenIndex++) {
        listedMoby = MorphedChickenMobys[chickenIndex];
        if (listedMoby == 0)
            continue;
        if ((int16_t)listedMoby->oClass != OCLASS_MORPH_O_RAY_CHICKEN)
            continue;
        if (listedMoby->state == MOBY_STATE_DELETED_DYNAMIC)
            continue;
        if (listedMoby->state == MOBY_STATE_DELETED_PERMANENT)
            continue;
        if (listedMoby->command == 0)
            continue;
        valid = 1;
        candidateDistance = FastVec3DistLen(&sourceMoby->pos, &listedMoby->pos);
        if (best <= candidateDistance)
            valid = 0;

        else if (exclusionCount > 0) {
            for (exclusionIndex = 0; exclusionIndex < exclusionCount - 1; exclusionIndex++) {
                if (MB_IsPntInCuboid(&listedMoby->pos, exclusions[exclusionIndex]) != 0) {
                    valid = 0;
                    break;
                }
            }
        }

        else if (vertices != 0 && vertexCount > 0) {
            if (PointInsideComplexPoly(&listedMoby->pos, vertices, vertexCount) == 0)
                valid = 0;
        }
        if (valid) {
            selectedMoby = listedMoby;
            selectionStatus = FOLLOW_TARGET_STATUS_ALTERNATE_MOBY;
            best = candidateDistance;
        }
    }
    if (selectedMoby != 0) {
        target->moby = selectedMoby;
        CopyVec4Inline(&target->position, &selectedMoby->pos);
        CopyVec4Inline(&target->rotation, &selectedMoby->rotation);
        hero = &Hero;
        if (selectedMoby == hero->moby) {
            CopyVec4Inline(&target->groundPoint, &hero->aimPos);
            CopyVec4Inline(&target->center, &hero->cgPos);
        }

        else {
            CopyVec4Inline(&target->center, &target->position);
            target->center.z += 0.6f;
            CopyVec4Inline(&target->groundPoint, &target->center);
        }
    }

    else {
        target->moby = 0;
        ZeroVec4Inline(&target->position);
        ZeroVec4Inline(&target->rotation);
        ZeroVec4Inline(&target->center);
        ZeroVec4Inline(&target->groundPoint);
    }
    target->status = selectionStatus;
    return selectionStatus;
}



TEXT_PADDING(0x27BD0070, 0);

TrackVars *MB_GetTrackVars(MobyInstance *moby)
{
    if (!moby)
        return 0;

    if (!(moby->modeBits & HAS_SPECIAL_VARS))
        return 0;

    return ((SubVars *)moby->pVar)->trVars;
}

int32_t MB_TransformBetweenFrames(MobyInstance *moby, MobyInstance *platform, Vec4 *position, Vec4 *rotation, Vec4 *outPosition, Vec4 *outRotation)
{
    TrackVars *track = MB_GetTrackVars(platform);
    if (!track)
        return 0;

    Mtx4 platformMatrix;
    Mtx4 objectMatrix;
    FastEulerToMtx1(&platformMatrix, &track->rot);
    FastVec3Add(outPosition, position, &track->disp);
    FastSubVec3(outPosition, outPosition, &platform->pos);
    FastVecMtx3Mult(outPosition, outPosition, &platformMatrix);
    FastVec3Add(outPosition, outPosition, &platform->pos);
    FastEulerToMtx1(&objectMatrix, rotation);
    FastMtxTransform(&objectMatrix, &platformMatrix, &objectMatrix);
    MB_GetOrientationMtx(&objectMatrix, outRotation);
    return 1;
}

int32_t MB_PlatformLocalToWorld(MobyInstance *moby, MobyInstance *platform, Vec4 *position, Vec4 *rotation, Vec4 *outPosition, Vec4 *outRotation)
{
    Mtx4 platformMatrix;
    Mtx4 objectMatrix;
    Vec4 adjustment;
    TrackVars *track = MB_GetTrackVars(platform);
    if (!track)
        return 0;

    FastVecMtx3Mult(outPosition, position, &platform->transform);
    FastVec3Add(outPosition, outPosition, &platform->pos);
    FastEulerToMtx1(&objectMatrix, rotation);
    FastMtx3x4Copy(&platformMatrix, &platform->transform);
    FastMtxTransform(&objectMatrix, &platformMatrix, &objectMatrix);
    MB_GetOrientationMtx(&objectMatrix, outRotation);
    if (track->flags & 4) {
        FastVec3Add(outPosition, outPosition, &track->disp);
        MB_PlatformWorldToLocal(moby, platform, outPosition, outRotation, position, rotation);
        return 1;
    }

    if (moby->mClass != 0 && moby->mClass < platform->mClass) {
        CopyVec4Inline(&adjustment, &track->disp);
        ClampVec3Magnitude(&adjustment, 1.0f);
        FastVec3Add(outPosition, outPosition, &adjustment);
    }

    return 1;
}

int32_t MB_PlatformWorldToLocal(MobyInstance *moby, MobyInstance *platform, Vec4 *position, Vec4 *rotation, Vec4 *outPosition, Vec4 *outRotation)
{
    if (!MB_GetTrackVars(platform))
        return 0;

    Mtx4 inverse;
    Vec4 relative;
    Mtx4 objectMatrix;
    FastSubVec3(&relative, position, &platform->pos);
    FastMtx3Transpose(&inverse, &platform->transform);
    FastTransformVec4(outPosition, &relative, &inverse);
    FastEulerToMtx1(&objectMatrix, rotation);
    FastMtxTransform(&objectMatrix, &inverse, &objectMatrix);
    MB_GetOrientationMtx(&objectMatrix, outRotation);
    return 1;
}

void MB_GetOrientation(Vec4 *rotation, Vec4 *position, Vec4 *firstRotation, Vec4 *secondRotation)
{
    Mtx4 inverse;
    Mtx4 target;
    Mtx4 relative;
    FastEulerToMtx1(&inverse, firstRotation);
    FastMtx3Transpose(&inverse, &inverse);
    FastEulerToMtx1(&target, secondRotation);
    FastMtxTransform(&relative, &inverse, &target);
    MB_GetOrientationMtx(&relative, rotation);
    CopyVec4Inline(rotation + 1, position);
}

int32_t FastBsphereCheck(Vec4 *sphere, float radius);

int32_t MB_ScaledVecWrapper(Vec4 *vector, float radius)
{
    Vec4 scaled;

    FastScaleVec4(&scaled, vector, 1.0f / 1024.0f);
    return FastBsphereCheck(&scaled, radius);
}

void MB_UnlockLevel(int32_t level)
{
    int32_t unlockedCount = 0;
    int32_t slot;

    if (g_SeenPlanets[level] == 0) {
        for (slot = 0; slot < 20; slot++) {
            if (g_SeenPlanets[slot] != 0)
                unlockedCount++;
        }

        g_SeenPlanets[level] = 1;
        GalacticMap[unlockedCount] = level;

        if (level != Level)
            MB_ToastMessageByIndex(level);
    }
}

void MB_UnlockItem(int32_t itemId, int32_t equip)
{
    uint8_t *unlocked = &UnlockableItems[itemId];
    uint8_t *obtained = &ObtainedItems[itemId];
    int32_t messageIndex = itemId + TOTAL_GADGETS;
    int32_t *messageId;
    int32_t entryIndex;

    if (*unlocked == 0)
        messageIndex = itemId;

    messageId = &ItemUnlockMessages[messageIndex];
    *obtained = 1;
    if (*messageId != -1)
        MB_ToastMessage(*messageId, FastScaleRoundInt(0x12C));

    if (*unlocked == 0) {
        VendorPrice *price;
        *unlocked = 1;
        price = &VendorPrices[itemId];
        *obtained = 1;
        if (price->ammoPrice != 0) {
            int32_t *ammo = &WeaponAmmo[itemId];
            int32_t newAmmo = price->pickupAmmo;
            if (newAmmo < *ammo)
                newAmmo = *ammo;

            *ammo = newAmmo;
        }

        for (entryIndex = 0; entryIndex < 20; entryIndex++) {
            if (itemId != 0 && LevelVendorItems[entryIndex] == itemId) {
                int32_t vendorIndex;
                for (vendorIndex = 0;; vendorIndex++) {
                    uint8_t vendorItem = PurchasableVendorItems[vendorIndex];
                    if ((vendorItem & VENDOR_ITEM_ID_MASK) == itemId || vendorItem == VENDOR_ITEM_NONE) {
                        PurchasableVendorItems[vendorIndex] = itemId | VENDOR_ITEM_AMMO;
                        break;
                    }
                }
                break;
            }
        }

        if (equip != 0) {
            int32_t itemSlot = Gadgets[itemId].slot;
            if (itemSlot == 0)
                Hero.pendingItem[0] = itemId;

            else if (itemSlot == 3)
                Hero.pendingItem[3] = itemId;

            else if (itemSlot == 2)
                Hero.pendingItem[2] = itemId;
        }

        if (Gadgets[itemId].slot == 0) {
            for (entryIndex = 0; entryIndex < 8 && QuickSelectItems[entryIndex] != 0; entryIndex++) {
            }
            if (entryIndex < QUICK_SELECT_SLOT_COUNT)
                QuickSelectItems[entryIndex] = itemId;
        }
    }
}


void MB_DistributeBolts(MobyInstance *moby, int32_t minimum, int32_t maximum, uint32_t dropFlags, int32_t splineIndex)
{
    Vec4 baseVelocity, position, velocity, spread, landing, pathPoint, quarter;
    float firstRoot, secondRoot;
    int32_t counted;
    int32_t total, remaining, sum, rate, roots, ones;
    int32_t upperTotal, upperFives, lowerTotal, upperTwenties, lowerTwenties, lowerFives, upperOnes, lowerFifties;
    int32_t lowerOnes, upperFifties, twenties, fives, fifties;
    TargetVars *sourceVars;
    float time;
    float gravity, rise, height, angle;

    fives = 0;
    twenties = 0;
    fifties = 0;
    FastVecZero(&baseVelocity);
    if (!(dropFlags & BOLT_DROP_UNCOUNTED)) {
        if (moby->levelFlagIdx != 0xFF && (uint32_t)((uint16_t)moby->oClass - 0x1F4) >= 0x29)
            CountAdaptiveBolts = CheckpointLevelFlags[moby->levelFlagIdx] == 0xFF;
    }

    counted = 0;
    if (CountAdaptiveBolts) {
        if (!(dropFlags & BOLT_DROP_UNCOUNTED))
            counted = 1;
    }

    if (dropFlags == 0)
        return;
    if (minimum == 0 && maximum == 0)
        return;
    if (dropFlags & BOLT_DROP_INHERIT_VELOCITY) {
        sourceVars = MB_GetTargetVars(moby);
        if (sourceVars)
            CopyVec4Inline(&baseVelocity, &sourceVars->velocity);
    }
    if (minimum <= 0)
        minimum = 1;

    total = MB_randInt(maximum - minimum + 1) + minimum;
    if (GoodiesMenuUnlocked || ChallengeMode)
        total <<= 1;
    if (total < 0x1F4) {
        if (counted && AdaptiveBoltFrames) {
            rate = (int32_t)((float)FastScaleRoundInt(0x3C) * 60.0f) * AdaptiveBoltCount / AdaptiveBoltFrames;
            if (GoodiesMenuUnlocked || ChallengeMode)
                rate /= 2;
            if (rate < 0x96) {
                if (rate < 0x5B) {
                    printf_stub(BoltScaleFiveMessage);
                    total *= 5;
                }

                else {
                    printf_stub(BoltIntegerScaleFormat, (0xBE - rate) / 20);
                    total *= (0xBE - rate) / 20;
                }
                if (GoodiesMenuUnlocked) {
                    if (total > 0x3E8)
                        total = 0x3E8;
                }

                else {
                    if (total > 0x1F4)
                        total = 0x1F4;
                }
            }

            else if (rate >= 0x12D) {
                if (rate >= 0x160) {
                    printf_stub(BoltFloatScaleFormat, (double)0.1f);
                    total /= 10;
                }

                else {
                    printf_stub(BoltFloatScaleFormat, FastIntToFloat(0x168 - rate) / 20.0f);
                    total *= (0x168 - rate) / 80;
                }
                if (total <= 0)
                    total = 1;
            }
        }
    }

    remaining = total;
    if (total >= 0x12C) {
        do {
            remaining -= 50;
            fifties++;
        } while (remaining >= 0x12C);
    }
    while (remaining >= 0xC8) {
        remaining -= 20;
        twenties++;
    }
    if (remaining >= 0x1E) {
        do {
            remaining -= 25;
            twenties++;
            fives++;
        } while (remaining >= 0x1E);
    }
    if (remaining >= 7) {
        do {
            remaining -= 5;
            fives++;
        } while (remaining >= 7);
    }

    ones = remaining;
    sum = fifties + twenties + fives + ones;
    if (sum >= 4 && (dropFlags & BOLT_DROP_THREE_COINS)) {
        lowerOnes = 0;
        lowerFives = 0;
        lowerTwenties = 0;
        lowerFifties = 3;
        upperOnes = 3;
        upperFives = 0;
        upperTwenties = 0;
        upperFifties = 0;
        lowerTotal = 0x96;
        upperTotal = 3;
        if (ones + fives + twenties + fifties >= 4) {
            if (total < lowerTotal) {
                do {
                    if (lowerFifties) {
                        lowerFifties--;
                        lowerTwenties++;
                    }

                    else if (lowerTwenties) {
                        lowerTwenties--;
                        lowerFives++;
                    }

                    else if (lowerFives) {
                        lowerFives--;
                        lowerOnes++;
                    }
                    lowerTotal = lowerFifties * 50 + lowerTwenties * 20 + lowerFives * 5 + lowerOnes;
                } while (total < lowerTotal && lowerTotal >= 4);
            }
            upperTotal = 3;
            if (upperTotal < total) {
                do {
                    if (upperOnes) {
                        upperOnes--;
                        upperFives++;
                    }

                    else if (upperFives) {
                        upperFives--;
                        upperTwenties++;
                    }

                    else if (upperTwenties) {
                        upperTwenties--;
                        upperFifties++;
                    }
                    upperTotal = upperFifties * 50 + upperTwenties * 20 + upperFives * 5 + upperOnes;
                } while (upperTotal < total && upperTotal < 0x96);
            }
        }
        if ((lowerTotal - total) < (total - upperTotal)) {
            ones = lowerOnes;
            fives = lowerFives;
            twenties = lowerTwenties;
            fifties = lowerFifties;
        }

        else {
            ones = upperOnes;
            fives = upperFives;
            twenties = upperTwenties;
            fifties = upperFifties;
        }
    }

    while (ones || fives || twenties || fifties) {
        CopyVec4Inline(&position, &moby->pos);
        position.z = position.z + 0.5f;
        angle = MB_randRot();
        velocity.x = FastAngleSinF(angle) * (MB_randRangeFloat(0.0f, 3.0f) * frameTime);
        velocity.y = FastAngleCosF(angle) * (MB_randRangeFloat(0.0f, 3.0f) * frameTime);
        velocity.z = 0.0f;
        velocity.z = MB_randRangeFloat(3.7f, 6.0f) * frameTime;
        spread.x = velocity.x;
        spread.y = velocity.y;
        spread.z = 0.0f;
        FastVec3Normalize(&spread, &spread, 0.5f);
        FastVec3Add(&position, &position, &spread);

        if (splineIndex >= 0) {
            gravity = frameTimeSq * 10.8f * -0.5f;
            rise = velocity.z - gravity;
            height = position.z - Splines[splineIndex]->points[0].z;
            time = 120.0f;
            roots = MB_SolveQuad(gravity, rise, height, &firstRoot, &secondRoot);
            if (1.0f <= (float)roots) {
                if (0.0f < firstRoot) {
                    if (firstRoot < time)
                        time = firstRoot;
                }
            }
            FastVec3Scale(&landing, &velocity, time);
            FastVec3Add(&landing, &landing, &moby->pos);
            roots = MB_SplineIntersect(splineIndex, &moby->pos, &landing, &pathPoint);
            FastSubVec3(&landing, &pathPoint, &position);
            landing.z = 0.0f;
            FastVec3Normalize(&quarter, &landing, 0.25f);
            FastSubVec3(&landing, &landing, &quarter);
            FastVec3Scale(&landing, &landing, 1.0f / time);
            velocity.x = landing.x;
            velocity.y = landing.y;
        }

        FastVec3Add(&velocity, &velocity, &baseVelocity);
        if (fifties) {
            SpawnBoltByValue(moby, &position, &velocity, dropFlags, 50, counted);
            fifties--;
        }

        else if (twenties) {
            SpawnBoltByValue(moby, &position, &velocity, dropFlags, 20, counted);
            twenties--;
        }

        else if (fives) {
            SpawnBoltByValue(moby, &position, &velocity, dropFlags, 5, counted);
            fives--;
        }

        else {
            SpawnBoltByValue(moby, &position, &velocity, dropFlags, 1, counted);
            ones--;
        }
    }
}

void SetNtscPalTiming(int32_t pal)
{
    if (pal == 0) {
        videoModePal = 0;
        transStepScale = 1.0f;
        transStepScaleSq = 1.0f;
        animationSpeed = 1.0f;
        frameTime = 0.016666668f;
        frameTimeSq = 0.00027777778f;
        frameTimeCube = 0.0000046296295f;
        BlinkFrames = 5;
        frameSeconds = 0.016666668f;

        return;
    }

    videoModePal = 1;
    transStepScale = 1.2f;
    transStepScaleSq = 1.44f;
    animationSpeed = 0.8333333f;
    frameTime = 0.020000001f;
    frameTimeSq = 0.00040000002f;
    frameTimeCube = 0.000008f;
    BlinkFrames = 6;
    frameSeconds = 0.02f;
}

TEXT_PADDING(0x27BD01C0, 0x00000000);

void MB_compressVector(Vec4 *vector, uint32_t *packed)
{
    float largest = FastAbsF(vector->x);
    float second = FastAbsF(vector->y);
    float third = FastAbsF(vector->z);
    if (second < largest)
        second = largest;

    float maximum;
    if (third < second)
        maximum = second;

    else
        maximum = third;

    int32_t scale = FastFloatToInt(maximum * 10000.0f / 63.0f);
    if (scale >= 256)
        scale = 255;

    if (scale <= 0)
        scale = 1;

    Vec4 result;
    float inverse = 1.0f / (scale * 0.0001f);
    result.w = scale;
    result.x = vector->x * inverse + 127.0f;
    result.y = vector->y * inverse + 127.0f;
    result.z = vector->z * inverse + 127.0f;
    *packed = FastVectorToPackedChars(&result);
}

void MB_decompressVector(Vec4 *vector, uint32_t *packed)
{
    struct PackedVectorWork {
        Vec4 vector;
        Vec4 bias;
    } work;
    ClearVec4(&work.bias);
    work.bias.x = 127.0f;
    work.bias.y = 127.0f;
    work.bias.z = 127.0f;

    FastVectorFromPackedChars(&work.vector, *packed);
    float scale = work.vector.w * 0.0001f;
    FastSubVec3(&work.vector, &work.vector, &work.bias);
    FastVec3Scale(vector, &work.vector, scale);
}

float MB_RoundToDecimals(float value, int32_t digits)
{
    int32_t scale = 1;
    if (digits > 0) {
        do {
            scale *= 10;
        } while (--digits);
    }

    float factor = scale;
    value += 1.0f / (factor + factor);
    value *= factor;
    value = FastFloatToInt(value);
    return value / factor;
}

float MB_BlendAnimFrame(MobyInstance *moby);
float MB_RoundToDecimals(float value, int32_t digits);

int32_t MB_MayaFrameTrigger(MobyInstance *pMoby, float frameTrig)
{
    float current = MB_BlendAnimFrame(pMoby);
    float offset = MB_RoundToDecimals(current - frameTrig, 4);
    float step = MB_RoundToDecimals(pMoby->animIScale * pMoby->animSpeed, 4);

    if (frameTrig <= current) {
        if (offset < step)
            return 1;
    }

    return 0;
}

int32_t MB_LineCrossesSpline(int32_t pathIndex, Vec4 *start, Vec4 *end)
{
    Mtx3 basis;
    Vec4 previousPoint;
    Vec4 currentPoint;
    Vec4 *previous;
    Vec4 *current;
    MobyPath **pathSlot;
    int32_t index = 1;
    float crossing;
    float zero;

    FastSubVec3(&basis.v0, end, start);
    basis.v0.z = 0.0f;
    FastVec3Normalize(&basis.v0, &basis.v0, 1.0f / FastVec3Length2(&basis.v0));
    FastVecZero(&basis.v1);
    basis.v1.x = basis.v0.y;
    basis.v1.y = -basis.v0.x;
    FastVecZero(&basis.v2);
    pathSlot = &Splines[pathIndex];
    basis.v2.z = 1.0f;
    FastSubVec3(&previousPoint, &(*pathSlot)->points[0], start);
    FastVecMtx3Mult(&previousPoint, &previousPoint, &basis);
    previous = &previousPoint;
    current = &currentPoint;
    if (index < (*pathSlot)->pointCount) {
        zero = 0.0f;
        do {
            FastSubVec3(current, &(*pathSlot)->points[index], start);
            FastVecMtx3Mult(current, current, &basis);
            if (previousPoint.w != zero || currentPoint.w != zero) {
                if (currentPoint.y * previousPoint.y < 0.0f) {
                    crossing = (previousPoint.x - currentPoint.x) / (previousPoint.y - currentPoint.y) * -currentPoint.y + currentPoint.x;
                    if (crossing > 0.0f && crossing < 1.0f)
                        return 1;
                }
            }
            CopyVec4Inline(previous, current);
            index++;
        } while (index < (*pathSlot)->pointCount);
    }
    return 0;
}


int32_t MB_SplineIntersect(int32_t pathIndex, Vec4 *start, Vec4 *end, Vec4 *out)
{
    Mtx3 basis;
    Vec4 previousPoint;
    Vec4 currentPoint;
    Vec4 *previous;
    Vec4 *current;
    MobyPath **pathSlot;
    int32_t found = 0;
    int32_t index = 1;
    float zero;
    float best;

    FastSubVec3(&basis.v0, end, start);
    basis.v0.z = 0.0f;
    FastVec3Normalize(&basis.v0, &basis.v0, 1.0f / FastVec3Length2(&basis.v0));
    FastVecZero(&basis.v1);
    basis.v1.x = basis.v0.y;
    basis.v1.y = -basis.v0.x;
    FastVecZero(&basis.v2);
    pathSlot = &Splines[pathIndex];
    basis.v2.z = 1.0f;
    best = 1.0f;
    FastSubVec3(&previousPoint, &(*pathSlot)->points[0], start);
    FastVecMtx3Mult(&previousPoint, &previousPoint, &basis);
    current = &currentPoint;
    previous = &previousPoint;
    if (index < (*pathSlot)->pointCount) {
        zero = 0.0f;
        do {
            FastSubVec3(current, &(*pathSlot)->points[index], start);
            FastVecMtx3Mult(current, current, &basis);
            if (previousPoint.w != zero || currentPoint.w != zero) {
                if (currentPoint.y * previousPoint.y < 0.0f) {
                    float crossing = (previousPoint.x - currentPoint.x) / (previousPoint.y - currentPoint.y) * -currentPoint.y + currentPoint.x;
                    if (crossing > 0.0f && crossing < best) {
                        best = crossing;
                        found = 1;
                        CopyVec4Inline(previous, current);
                        goto nextPoint;
                    }
                }
            }
            CopyVec4Inline(previous, current);
        nextPoint:
            index++;
        } while (index < (*pathSlot)->pointCount);
    }
    FastVecLerp(out, start, end, best);
    return found;
}


uint32_t MB_SplineCrossCheck(int32_t *ids, int32_t idCount, float radius, int32_t pathIndex, Vec4 *origin)
{
    MobyPath *path = Splines[pathIndex];
    Vec4 side;
    Vec4 left;
    Vec4 right;
    Vec4 upAxis;
    uint32_t mask = 0;
    int32_t nodeIndex;
    int32_t idIndex;
    int32_t hit;

    for (nodeIndex = 0; nodeIndex < path->pointCount; nodeIndex++) {
        hit = 0;
        for (idIndex = 0; idIndex < idCount; idIndex++) {
            if (radius != 0.0f) {
                ClearVec4(&upAxis);
                upAxis.z = 1.0f;
                FastSubVec3(&side, origin, &path->points[nodeIndex]);
                FastVec3Cross(&side, &side, &upAxis);
                FastVec3Normalize(&side, &side, radius);
                FastSubVec3(&left, origin, &side);
                FastVec3Add(&right, origin, &side);
                if (MB_LineCrossesSpline(ids[idIndex], &left, &path->points[nodeIndex]))
                    hit = 1;

                else if (MB_LineCrossesSpline(ids[idIndex], &right, &path->points[nodeIndex]))
                    hit = 1;
            }

            else if (MB_LineCrossesSpline(ids[idIndex], origin, &path->points[nodeIndex]))
                hit = 1;
            if (hit)
                break;
        }
        if (!hit)
            mask |= 1U << nodeIndex;
    }

    return mask;
}


enum { SPLINE_MASK_BITS = 32 };
extern MobyPath *Splines[];

uint32_t MB_SplineSegmentsReachable(int32_t spline, uint32_t targets, uint32_t from)
{
    MobyPath *path = Splines[spline];
    int32_t reached = from;
    for (int32_t step = 0; step < SPLINE_MASK_BITS; ++step) {
        if (targets & reached)
            return targets & reached;

        int32_t expanded = reached;
        for (int32_t node = 0; node < SPLINE_MASK_BITS; ++node) {
            if ((reached >> node) & 1)
                expanded |= path->nodes[node].mask;
        }
        reached = expanded;
    }
    return 0;
}

TEXT_PADDING(0x27BD0140, 0x00000000);

int32_t MB_CollideSplineWall(int32_t pathIndex, float radius, Vec4 *position, Vec4 *out)
{
    Vec4 offset;
    Vec4 scaledOffset;
    Vec4 working;
    Vec4 segment;
    Vec4 scaledSegment;
    Vec4 cross;
    Vec4 projected;
    Vec4 *up;
    Vec4 *current;
    MobyPath *path;
    Vec4 *saved;
    int32_t next;
    int32_t byteOffset;
    int32_t index;
    int32_t found = 0;
    float originalHeight;
    float length;
    float along;

    saved = out;
    CopyVec4Inline(&working, position);
    path = Splines[pathIndex];
    byteOffset = (int32_t)&Hero.gravityDir;
    originalHeight = FastVec3Dot(&working, (Vec4 *)byteOffset);
    index = 0;
    if (path->pointCount - 1 > found) {
        up = (Vec4 *)byteOffset;
        do {
            byteOffset = index << 4;
            next = index + 1;
            if (path->points[index].w != 0.0f || path->points[next].w != 0.0f) {
                current = (Vec4 *)((char *)path->points + byteOffset);
                FastSubVec3(&offset, &working, current);
                FastSubVec3(&segment, (Vec4 *)((char *)path->points + (byteOffset + 16)), current);
                along = FastVec3Dot(&offset, up);
                FastVec3Normalize(&projected, up, along);
                FastSubVec3(&offset, &offset, &projected);
                along = FastVec3Dot(&segment, up);
                FastVec3Normalize(&projected, up, along);
                FastSubVec3(&segment, &segment, &projected);
                FastVec3Normalize(&scaledSegment, &segment, 1.0f);
                FastVec3Cross(&cross, &offset, &scaledSegment);
                length = FastAbsF(FastVec3Dot(&cross, up));
                if (radius < length)
                    goto nextSegment;
                length = FastVec3Length2(&segment);
                along = FastVec3Dot(&offset, &scaledSegment);
                if (length < along || along < 0.0f) {
                    length = FastVec3Length2(&offset);
                    if (!(length < radius))
                        goto nextSegment;
                    FastVec3Normalize(&scaledOffset, &offset, radius);
                    FastVec3Add(&working, &scaledOffset, current);
                    found = 1;
                }

                else {
                    FastVec3Normalize(&projected, &scaledSegment, along);
                    FastSubVec3(&scaledOffset, &offset, &projected);
                    FastVec3Normalize(&scaledOffset, &scaledOffset, radius);
                    FastVec3Add(&scaledOffset, &scaledOffset, &projected);
                    FastVec3Add(&working, &scaledOffset, current);
                    found = 1;
                }
            }
        nextSegment:
            index = next;
        } while (index < path->pointCount - 1);
    }

    if ((index = found)) {
        along = FastVec3Dot(&working, &Hero.gravityDir);
        FastVec3Normalize(&segment, &Hero.gravityDir, originalHeight - along);
        FastVec3Add(saved, &working, &segment);
    }
    return found;
}

int32_t MB_SplineFindRouteNode(int32_t *splineIds, int32_t splineCount, int32_t pathIndex, float radius, Vec4 *start, Vec4 *target, Vec4 *goal)
{
    Vec4 side;
    Vec4 left;
    Vec4 right;
    MobyPath *path;
    int32_t blocked = 0;
    int32_t mask;
    int32_t nearestPoint;
    int32_t pointIndex;
    int32_t splineIndex;
    float nearest;
    float sideX;
    int32_t fromMask, toMask;

    for (splineIndex = 0; splineIndex < splineCount; splineIndex++) {
        if (radius != 0.0f) {
            FastSubVec3(&side, start, target);
            FastVec3Normalize(&side, &side, radius);
            sideX = side.x;
            side.w = sideX;
            side.x = side.y;
            side.y = -sideX;
            FastSubVec3(&left, start, &side);
            FastVec3Add(&right, start, &side);
            if (MB_LineCrossesSpline(splineIds[splineIndex], &left, target))
                blocked = 1;

            else if (MB_LineCrossesSpline(splineIds[splineIndex], &right, target))
                blocked = 1;
        }

        else if (MB_LineCrossesSpline(splineIds[splineIndex], start, target))
            blocked = 1;

        if (blocked)
            break;
    }

    if (blocked) {
        path = Splines[pathIndex];
        fromMask = MB_SplineCrossCheck(splineIds, splineCount, radius, pathIndex, start);
        toMask = MB_SplineCrossCheck(splineIds, splineCount, radius, pathIndex, target);
        mask = MB_SplineSegmentsReachable(pathIndex, fromMask, toMask);
        if (mask != 0) {
            nearest = 10000.0f;
            nearestPoint = -1;
            for (pointIndex = 0; pointIndex < path->pointCount; pointIndex++) {
                if ((mask >> pointIndex) & 1) {
                    float distance = FastVec3DistLen(&path->points[pointIndex], target);
                    if (distance < nearest) {
                        nearest = distance;
                        nearestPoint = pointIndex;
                    }
                }
            }

            if (nearestPoint >= 0) {
                CopyVec4Inline(goal, &path->points[nearestPoint]);
                return 1;
            }
        }

        return 0;
    }

    CopyVec4Inline(goal, target);
    return 1;
}


void MB_PathPosAtDist(float distance, float spacing, MobyPath *path, int32_t *node, float *remaining, Vec4 *out)
{
    Vec4 point;

    int32_t segment = FastFloatToInt(distance / spacing);
    *node = segment;

    if (segment >= path->pointCount - 1) {
        *node = path->pointCount - 1;
        *remaining = 0.0f;
        CopyVec4(out, &path->points[*node]);
    }

    else if (segment < 0) {
        *node = 0;
        *remaining = 0.0f;
        CopyVec4(out, &path->points[*node]);
    }

    else {
        *remaining = distance - FastIntToFloat(segment) * spacing;

        FastSubVec3(&point, &path->points[*node + 1], &path->points[*node]);
        CopyVec4(out, &point);
        FastVec3Normalize(out, out, *remaining);
        FastVec3Add(&point, out, &path->points[*node]);
        CopyVec4(out, &point);
    }
}

void FastEulerToMtx1(Mtx4 *out, Vec4 *angles);
void MB_GetOrientationMtx(Mtx4 *matrix, Vec4 *out);

void MB_RotateMoby(MobyInstance *moby, float xAngle, float yAngle, float zAngle)
{
    Vec4 angles;
    Mtx4 rotationDelta;
    Mtx4 orientation;

    angles.x = xAngle;
    angles.y = yAngle;
    angles.z = zAngle;
    FastEulerToMtx1(&rotationDelta, &angles);
    FastEulerToMtx1(&orientation, &moby->rotation);
    FastMtxTransform(&orientation, &orientation, &rotationDelta);
    MB_GetOrientationMtx(&orientation, &moby->rotation);
}

void CreateMotionBlur(MobyInstance *pMoby, MotionBlur *blur)
{
    if (blur->active == 0) {
        blur->pMoby = pMoby;
        blur->head = 0;
        blur->filled = 0;
        blur->count = 0;
        blur->active = 1;
    }
}

void AddMotionBlurElem(MotionBlur *blur, int32_t alpha, int32_t delay)
{
    if (blur->count == 4)
        return;

    if (delay >= 9)
        return;

    MobyInstance *copy = CreateMoby((int16_t)blur->pMoby->oClass);
    if (!copy)
        return;

    copy->drawDistance = blur->pMoby->drawDistance;
    copy->lights = blur->pMoby->lights;
    copy->drawn = 1;
    copy->modeBits = 0x80A;
    copy->updateDistance = 0;
    copy->collision = 0;

    if ((int16_t)copy->oClass == 0)
        copy->lodTransition = 0;

    copy->alpha = alpha;
    blur->delay[blur->count] = delay;
    blur->alpha[blur->count] = alpha;
    blur->copies[blur->count] = copy;
    blur->count++;
}

void UpdateMotionBlur(MotionBlur *blur, int32_t fadeStep)
{
    MobyInstance *pMoby;
    MobyInstance *pCopy;
    int32_t writeIndex, copyIndex, historyIndex, allFaded;

    if (!blur->active)
        return;

    pMoby = blur->pMoby;
    if (!pMoby || pMoby->state == MOBY_STATE_DELETED_DYNAMIC || pMoby->state == MOBY_STATE_DELETED_PERMANENT) {
        DeleteMotionBlur(blur);
        return;
    }

    writeIndex = blur->head;
    CopyVec4Inline(&blur->posHistory[writeIndex], &pMoby->pos);
    CopyVec4Inline(&blur->rotHistory[writeIndex], &pMoby->rotation);
    blur->head = (writeIndex + 1) % 8;
    if (++blur->filled > 8)
        blur->filled = 8;

    for (copyIndex = 0; copyIndex < blur->count; copyIndex++) {
        int32_t delay;
        if (blur->filled >= (delay = blur->delay[copyIndex])) {
            pCopy = blur->copies[copyIndex];
            historyIndex = (blur->head - delay + 8) % 8;
            pCopy->updateId = blur->pMoby->updateId;
            pCopy->animationId = blur->pMoby->animationId;
            pCopy->previousAnimationFrame = blur->pMoby->previousAnimationFrame;
            pCopy->animationFrame = blur->pMoby->animationFrame;
            pCopy->animationBlend = blur->pMoby->animationBlend;
            UpdateMobyFrameData(pCopy);
            CopyVec4Inline(&pCopy->pos, &blur->posHistory[historyIndex]);
            CopyVec4Inline(&pCopy->rotation, &blur->rotHistory[historyIndex]);
            PostUpdateMoby(pCopy);
        }
    }

    if (fadeStep) {
        allFaded = 1;
        for (copyIndex = 0; copyIndex < blur->count; copyIndex++) {
            MobyInstance *pBlurMoby = blur->copies[copyIndex];
            if (pBlurMoby) {
                int32_t decrement = pBlurMoby->alpha;
                int32_t alpha = decrement;
                if (fadeStep < decrement)
                    decrement = fadeStep;

                alpha -= decrement;
                pBlurMoby->alpha = alpha;
                if ((uint8_t)alpha)
                    allFaded = 0;
            }
        }

        if (allFaded)
            DeleteMotionBlur(blur);
    }
}


void DeleteMotionBlur(MotionBlur *blur)
{
    int32_t slot;

    if (blur->active != 0) {
        for (slot = 0; slot < blur->count; slot++) {
            if (blur->copies[slot] != 0) {
                DeleteMoby(blur->copies[slot]);
                blur->copies[slot] = 0;
            }
        }

        blur->active = 0;
    }
}

TEXT_PADDING(0x27BD0030, 0x00000000, 0x27BD0040, 0x00000000, 0x27BD00C0, 0x00000000);

void MB_TurnHeadJoint(MobyInstance *pMoby, HeadJointManipulator *head, int32_t jointIndex, float gain, float damping)
{
    enum { HEAD_OWNER_DETACH_STATE_LIMIT = 0x7F };
    MobyInstance *pPreviousMoby = head->pMoby;
    float scale;

    if (!pPreviousMoby)
        head->pMoby = pMoby;

    else if (pPreviousMoby != pMoby) {
        if (head->manip.state && pPreviousMoby->state < HEAD_OWNER_DETACH_STATE_LIMIT)
            DetachManipulator(pPreviousMoby, &head->manip);

        head->manip.state = 0;
        head->pMoby = pMoby;
    }

    if (head->targetAngles.x == 0.0f && head->targetAngles.y == 0.0f && head->targetAngles.z == 0.0f && head->targetScale == 1.0f && FastAbsF(head->angles.x) < 0.005f && FastAbsF(head->angles.y) < 0.005f && FastAbsF(head->angles.z) < 0.005f) {
        if (head->manip.state)
            DetachManipulator(pMoby, &head->manip);

        return;
    }

    AccelDeltAng(head->angles.x, head->targetAngles.x, head->angularVelocity.x, gain, damping, 0.0f, 0);
    AccelDeltAng(head->angles.y, head->targetAngles.y, head->angularVelocity.y, gain, damping, 0.0f, 0);
    AccelDeltAng(head->angles.z, head->targetAngles.z, head->angularVelocity.z, gain, damping, 0.0f, 0);
    if (!head->manip.state)
        AttachManipulator(pMoby, jointIndex, &head->manip);

    MB_QuatToEuler(&head->manip.q, &head->angles);
    scale = head->targetScale;
    head->manip.scale.x = scale;
    head->manip.scale.y = scale;
    head->manip.scale.z = scale;
    FastVecZero(&head->targetAngles);
    head->targetScale = 1.0f;
}


void MB_BobMotion(MobyInstance *moby, float *phase, float *offset, float height, float phaseStep)
{
    *phase = FastAddRots(*phase, phaseStep);
    moby->pos.z -= *offset;
    *offset = FastAngleCosF(*phase) * height;
    moby->pos.z += *offset;
}

void MB_SwingMotion(MobyInstance *moby, float *phase, float *direction, float amplitude, float phaseStep, float directionStep)
{
    moby->rotation.x = amplitude * FastAngleCosF(*phase) * FastAngleCosF(*direction);
    moby->rotation.y = amplitude * FastAngleCosF(*phase) * FastAngleSinF(*direction);
    *phase = FastAddRots(*phase, phaseStep);
    *direction = FastAddRots(*direction, directionStep);
}

TEXT_PADDING(0x27BD0120, 0x00000000);

void MB_SphericalToVector(Vec4 *out, float radius, float azimuth, float elevation)
{
    out->x = FastAngleSinF(azimuth) * radius * FastAngleSinF(elevation);
    out->y = FastAngleCosF(azimuth) * radius * FastAngleSinF(elevation);
    out->z = FastAngleCosF(elevation) * radius;
}

void FastVec3Add(Vec4 *out, Vec4 *first, Vec4 *second);

void MB_AddVectorSphere(Vec4 *out, Vec4 *origin, float radius, float azimuth, float elevation)
{
    Vec4 offset;

    MB_SphericalToVector(&offset, radius, azimuth, elevation);
    FastVec3Add(out, &offset, origin);
}

void MB_ToastMessageByIndex(int32_t index)
{
    int32_t messageIds[19] = {0, 6, 0x3F1, 0x3F2, 0xBC6, 0x177B, 0xFA6, 0x1394, 0x1B58, 0x1F47, 0x1F48, 0x2719, 0x271A, 0x2EE5, 0x32C9, 0x36B1, 0x3AA1, 0x3AA2, 0x4269};

    if (index < 0)
        index = 0;

    if (index > 18)
        index = 18;

    MB_ToastMessage(messageIds[index], FastScaleRoundInt(0x49C));
}

void MB_PathEvalSpline(MobyPath *path, int32_t loop, Vec4 *position, Vec4 *rotation, int32_t rotationFlags, float progress)
{
    Vec4 currentPoint;
    Vec4 nextPoint;
    Vec4 followingPoint;
    Vec4 segment;
    int32_t pointIndex;
    int32_t nextIndex;
    int32_t followingIndex;
    int32_t clamped;
    float fraction;
    float pitch;
    float heading;
    float nextHeading;
    float bank;
    float nextBank;
    float nextPitch;

    clamped = 0;
    pointIndex = FastFloatToInt(progress);
    if (loop == 0) {
        int32_t lastSegment = path->pointCount - 2;
        if (!(pointIndex < lastSegment)) {
            pointIndex = lastSegment;
            clamped = 1;
        }
    }
    fraction = progress - (float)pointIndex;
    if (clamped) {
        if (1.0f < fraction)
            fraction = 1.0f;
    }
    followingIndex = pointIndex + 2;
    nextIndex = pointIndex + 1;
    if (!(followingIndex < path->pointCount)) {
        nextIndex = nextIndex % path->pointCount;
        followingIndex = followingIndex % path->pointCount;
    }

    nextBank = 0.0f;
    CopyVec4Inline(&currentPoint, &path->points[pointIndex]);
    CopyVec4Inline(&nextPoint, &path->points[nextIndex]);
    FastVecLerp(position, &currentPoint, &nextPoint, fraction);

    if ((rotationFlags & PATH_EVAL_SKIP_ROTATION) == 0) {
        FastSubVec3(&segment, &nextPoint, &currentPoint);
        heading = FastArcTan(segment.x, segment.y);
        pitch = FastArcTan(FastVec3Length(&segment.x), segment.z);
        bank = currentPoint.w;
        nextPitch = pitch;
        if (clamped) {
            nextHeading = heading;
            bank = nextBank;
        }

        else {
            CopyVec4Inline(&followingPoint, &path->points[followingIndex]);
            FastSubVec3(&segment, &followingPoint, &nextPoint);
            nextHeading = FastArcTan(segment.x, segment.y);
            nextPitch = FastArcTan(FastVec3Length(&segment.x), segment.z);
            nextBank = nextPoint.w;
        }
        rotation->x = 0.0f;
        rotation->y = -FastAddRots(FastSubRots(nextPitch, pitch) * fraction, pitch);
        rotation->z = FastAddRots(FastSubRots(nextHeading, heading) * fraction, heading);
        rotation->w = -FastAddRots(FastSubRots(nextBank, bank) * fraction, bank);
    }
}


int32_t MB_HeroStandingOnMoby(MobyInstance *moby)
{
    if (Hero.stateType == HERO_STATE_TYPE_LEDGE || Hero.state == HERO_STATE_LEDGE_JUMP) {
        if (Hero.ledgeMoby == moby)
            return 1;
    }

    else if (Hero.framesNotGrounded == 0 && Hero.standingOnMoby == moby)
        return 1;

    return 0;
}

TEXT_PADDING(0x27BD0080, 0x00000000, 0x27BD0040, 0x00000000);

float MB_SampleByteGrid(Vec4 *position)
{
    Vec4 sample;
    CopyVec4(&sample, position);
    int32_t row = sample.y;
    int32_t column = sample.x;

    return (byteGridMax - byteGridMin) * (1.0f - (byteGridData + byteGridStride * row)[column] / 255.0f) + byteGridMin;
}

extern void SpawnPart_001(Vec4 *, int32_t);
void MB_SpawnGridParticles(Vec4 *position)
{
    float step = (byteGridMax - byteGridMin) * 0.00390625f;
    Vec4 start;
    CopyVec4(&start, position);
    start.z = MB_SampleByteGrid(&start) + step;
    if (start.z < GameCamera.position.z + 5.0f) {
        Vec4 end;
        CopyVec4(&end, &start);
        end.z -= step + step;
        if (CollLine(&start, &end, 0x12, 0, 0)) {
            Vec4 delta;
            FastSubVec3(&delta, &MemSlots.collisionPoint, &GameCamera.position);
            uint8_t alpha = (int32_t)(FastVec3Length(&delta.x) / 60.0f * 191.0f + 64.0f);
            SpawnPart_001(&MemSlots.collisionPoint, alpha);
        }
    }
}

void MB_DrawGlowFX(Vec4 *position, uint32_t color, float scale, float offsetScale)
{
    GeometryQuad quad;
    Vec4 upAxis;
    Mtx4 matrix;
    Vec4 offset;
    int32_t corner;

    ClearVec4(&upAxis);
    upAxis.z = 1.0f;
    upAxis.w = 1.0f;
    quad.state[1] = FontSet(11);
    quad.state[3] = 0x8000000048UL;
    quad.state[2] = 0x0000FF9000000260UL;
    quad.state[0] = 5;
    quad.textureCoordinates[0][0] = 0.0f;
    quad.textureCoordinates[0][1] = 0.0f;
    quad.textureCoordinates[1][0] = 0.0f;
    quad.textureCoordinates[1][1] = 1.0f;
    quad.textureCoordinates[2][0] = 1.0f;
    quad.textureCoordinates[2][1] = 0.0f;
    quad.textureCoordinates[3][0] = 1.0f;
    quad.textureCoordinates[3][1] = 1.0f;

    CopyVec4Inline(&matrix.v3, position);
    FastSubVec3(&matrix.v0, &GameCamera.position, &matrix.v3);
    FastVec3Normalize(&matrix.v0, &matrix.v0, 1.0f);
    FastVec3Cross(&matrix.v1, &matrix.v0, &upAxis);
    FastVec3Normalize(&matrix.v1, &matrix.v1, 1.0f);
    FastVec3Cross(&matrix.v2, &matrix.v1, &matrix.v0);
    FastVec3Scale(&offset, &matrix.v0, offsetScale);
    FastVec3Add(&matrix.v3, &matrix.v3, &offset);

    quad.colors[3] = color;
    quad.colors[2] = color;
    quad.colors[1] = color;
    quad.colors[0] = color;
    for (corner = 0; corner < 4; corner++) {
        FastVec3Scale(&quad.positions[corner], &GlowQuadPositions[corner], scale);
        FastTransformVec4(&quad.positions[corner], &quad.positions[corner], &matrix);
    }

    FastDrawQuadReal(&quad, 0, 0);
}


TEXT_PADDING(0x27BD0040, 0x00000000);

void MB_SetPointAheadOfMoby(float distance, MobyInstance *moby)
{
    SceneLoad.request = 1;
    CopyVec4Inline(&SceneLoad.position, &moby->pos);
    SceneLoad.position.x += FastAngleSinF(moby->rotation.z) * distance;
    SceneLoad.position.y += FastAngleCosF(moby->rotation.z) * distance;
    FastVecZero(&SceneLoad.rotation);
    SceneLoad.rotation.z = FastAddRots(moby->rotation.z, 3.14159274101257324f);
}

enum { OCLASS_INFOBOT = 750 };

void MB_SpawnBonePartFx(MobyInstance *moby)
{
    Mtx4 bone;
    Vec4 position;
    Vec4 scaled;
    float fraction, jitter, lifetime, scale;
    int32_t remaining;
    int32_t state;
    PartInstance *particle;

    if ((int16_t)moby->oClass == OCLASS_INFOBOT && moby != 0) {
        MB_GetBoneTransformation(moby, 0, &bone);
        fraction = FastVec3Length2(&bone.v0) / 1.026f;
        if (1.0f < fraction)
            fraction = 1.0f;
        {
            int32_t alpha;
            scale = fraction * -0.025f + -0.025f;
            lifetime = fraction * 44000.0f + 6000.0f;
            jitter = fraction * 0.02f + 0.01f;
            state = PART_PULSE_CUSTOM_FADE_OUT;
            FastVec3Normalize(&scaled, &bone.v2, scale);
            FastVec3Add(&position, &bone.v3, &scaled);
            alpha = 0x50;
            remaining = 1;
            do {
                int32_t spin;
                spin = MB_randInt(0x10);
                if (MB_randInt(2) != 0)
                    spin = -spin;
                particle = SpawnPart_023(&position, jitter, 1.0f, 0.75f, spin, &ZeroVector, lifetime, 0x503030FF);
                if (particle) {
                    Part023 *part = (Part023 *)particle->update;
                    particle->timer = FastScaleRoundInt(6);
                    part->state = state;
                    part->initAlpha = alpha;
                    part->initTimer = particle->timer;
                }
                remaining--;
            } while (remaining >= 0);
        }
        {
            int32_t alpha;
            scale = fraction * -0.015000001f + -0.01f;
            lifetime = fraction * 25000.0f + 5000.0f;
            jitter = fraction * 0.015000001f + 0.01f;
            state = PART_PULSE_CUSTOM_FADE_OUT;
            alpha = 0x7f;
            FastVec3Normalize(&scaled, &bone.v2, scale);
            FastVec3Add(&position, &bone.v3, &scaled);
            remaining = 4;
            do {
                particle = SpawnPart_023(&position, jitter, 1.0f, 1.0f, 0x10, &ZeroVector, lifetime, 0x7FFFFFFF);
                if (particle) {
                    Part023 *part = (Part023 *)particle->update;
                    particle->timer = FastScaleRoundInt(2);
                    particle->rot = MB_randInt(0xFF);
                    part->state = state;
                    part->initAlpha = alpha;
                    part->initTimer = particle->timer;
                }
                remaining--;
            } while (remaining >= 0);
        }
    }
}


void MB_ToggleManipulator(MobyInstance *moby, int32_t animJoint, Manipulator *manipulator, float scale)
{
    if (CheatsActivated[CHEAT_BIG_HEAD] != 0) {
        if (manipulator->state == 0)
            AttachManipulator(moby, animJoint, manipulator);

        manipulator->scale.x = scale;
        manipulator->scale.y = scale;
        manipulator->scale.z = scale;
    }

    else if (manipulator->state != 0)
        DetachManipulator(moby, manipulator);
}

TEXT_PADDING(0xA480001C, 0x00000000, 0x27BD0120, 0x00000000);

enum { BOLTS_SPAWN = 2 };

extern Vec4 HeroPosition __attribute__((section(".data")));
float FastVec3DistLen(Vec4 *first, Vec4 *second);
void MB_DistributeBolts(MobyInstance *moby, int32_t minimum, int32_t maximum, uint32_t flags, int32_t splineIndex);

void MB_DistributeBoltsNearHero(MobyInstance *moby)
{
    int32_t flags = 0;
    if (FastVec3DistLen(&moby->pos, &HeroPosition) < 7.0f)
        flags = BOLTS_SPAWN;

    MB_DistributeBolts(moby, 4, 7, flags, -1);
}

void MB_SpawnSparksPair(Vec4 *firstPosition, Vec4 *secondPosition, Vec4 *velocity, float firstScale, float secondScale)
{
    enum { SPARK_TRAIL_STATE = 2, SPARK_ALPHA = 0x7F, SPARK_VIEW_DISTANCE_BASE = 0x40 };
    PartInstance *particle;
    Part023 *trail;

    for (int32_t spark = 0; spark < 2; spark++) {
        int32_t magnitude = MB_randInt(16);
        particle = SpawnPart_023(firstPosition, MB_randInt(2) == 0 ? magnitude : -magnitude, velocity, 0.1f, 1.0f, 0.9f, firstScale, 0x7F204080);
        if (particle) {
            trail = (Part023 *)particle->update;
            particle->timer = FastScaleRoundInt(30);
            particle->draw_dist = FastFloatToInt(4.0f) + SPARK_VIEW_DISTANCE_BASE;
            trail->state = SPARK_TRAIL_STATE;
            trail->initAlpha = SPARK_ALPHA;
            trail->initTimer = particle->timer;
        }
    }

    int32_t spin = 16;
    for (int32_t spark = 0; spark < 3; spark++) {
        particle = SpawnPart_023(secondPosition, spin, velocity, 0.05f, 1.0f, 0.97f, secondScale, 0x7FFFFFFF);
        spin = -spin;
        if (particle) {
            trail = (Part023 *)particle->update;
            particle->draw_dist = FastFloatToInt(4.0f) + SPARK_VIEW_DISTANCE_BASE;
            particle->timer = FastScaleRoundInt(6);
            particle->rot = MB_randInt(255);
            trail->state = SPARK_TRAIL_STATE;
            trail->initAlpha = SPARK_ALPHA;
            trail->initTimer = particle->timer;
        }
    }
}


extern int32_t ToastMsgTimer;
extern char ToastMsgBuff[];

void MB_ToastMessage(int32_t message, int32_t time)
{
    if (time == -1)
        time = FastScaleRoundInt(0xB4);

    strcpy(ToastMsgBuff, msg_string(message));
    ToastMsgTimer = time;
}

void MB_ToastMessageFmt(int32_t message, int32_t value, int32_t frames)
{
    if (frames == -1)
        frames = FastScaleRoundInt(180);
    sprintf(ToastMsgBuff, msg_string(message), value);
    ToastMsgTimer = frames;
}

TEXT_PADDING(0x27BD01D0, 0x00000000);

enum { MOBY_DEBRIS_ACTIVE = 1 };

MobyInstance *MB_SpawnDebrisMoby(MobyInstance *source, int32_t oClass, Vec4 *position, Vec4 *rotation, int32_t lifetime, int32_t mode, Vec4 *velocity, Vec4 *rotationVelocity, float gravity, Vec4 *sphere)
{
    MobyInstance *fragment = CreateMoby(oClass);
    MobyDebrisVars *motion;
    Vec4 scratch;
    float scaleRatio, angle, speed, sphereScale;

    if (fragment != 0) {
        scaleRatio = source->scale / source->pClass->scale;
        fragment->scale = fragment->pClass->scale * scaleRatio;
        fragment->drawn = 1;
        fragment->modeBits |= LOCK_ROTATION;
        motion = (MobyDebrisVars *)fragment->pVar;
        fragment->lights = source->lights;
        fragment->state = MOBY_DEBRIS_ACTIVE;
        CopyVec4Inline(&fragment->pos, position);
        FastEulerToMtx(&fragment->transform, rotation);
        fragment->updateDistance = 0xFF;
        fragment->drawDistance = 0x80;
        fragment->collision = 0;
        if (lifetime == 0)
            motion->lifetime = FastFloatToInt(FastScaleBySpeed(MB_randRangeFloat(60.0f, 120.0f)));

        else
            motion->lifetime = lifetime;
        motion->mode = mode;
        if (motion->gravity == 0.0f)
            motion->gravity = MB_randRangeFloat(10.0f, 15.0f) * frameTimeSq;

        else
            motion->gravity = gravity;
        if (FastVec3Length2(velocity) == 0.0f) {
            angle = MB_randRot();
            speed = MB_randRangeFloat(2.0f, 4.0f) * frameTime;
            scratch.x = FastAngleSinF(angle) * speed;
            scratch.y = FastAngleCosF(angle) * speed;
            scratch.z = 0.0f;
            scratch.z = MB_randRangeFloat(5.0f, 8.0f) * frameTime;
            CopyVec4Inline(&motion->velocity, &scratch);
        }

        else {
            CopyVec4Inline(&motion->velocity, velocity);
        }
        if (FastVec3Length2(rotationVelocity) == 0.0f) {
            float rotationScale = frameTime;
            MB_randSphere(&scratch, rotationScale * 3.1415927f, rotationScale * 6.2831855f);
            CopyVec4Inline(&motion->rotationVelocity, &scratch);
        }

        else {
            CopyVec4Inline(&motion->rotationVelocity, rotationVelocity);
        }
        if (FastVec3Length2(sphere) == 0.0f && sphere->w == 0.0f) {
            CopyVec4Inline(&scratch, (Vec4 *)&fragment->pClass->bSphere);
            sphereScale = fragment->scale;
            sphereScale = sphereScale * 0.0009765625f;
            FastVec3Scale(&scratch, &scratch, sphereScale);
            scratch.w = scratch.w * sphereScale;
            CopyVec4Inline(&motion->sphere, &scratch);
        }

        else {
            CopyVec4Inline(&motion->sphere, sphere);
        }
        PostUpdateMoby(fragment);
    }
    return fragment;
}


void MB_SpawnReplacementMoby(MobyInstance *moby, int32_t oClass)
{
    MobyInstance *replacement = CreateMoby(oClass);
    if (replacement) {
        replacement->drawDistance = 255;
        replacement->drawn = 1;
        replacement->scale *= moby->scale / moby->pClass->scale;
        CopyVec4Inline(&replacement->pos, &moby->pos);
        CopyVec4Inline(&replacement->rotation, &moby->rotation);
        replacement->lights = moby->lights;
        replacement->updateDistance = 0;
        replacement->modeBits = 0;
        PostUpdateMoby(replacement);
    }
}

void MB_HandleGameplayHud(void)
{
    if (PersistentMessageState != 0) {
        if (--PersistentMessageState == 0)
            ItemSelectorDisabled = 0;
    }

    if (ItemSelectorDisabled == 0 || PersistentMessageTextId == 0)
        PersistentMessageHudHandle = -1;

    else if (PersistentMessageHudHandle == -1)
        PersistentMessageHudHandle = RegisterHUDCallback(12, 0, HudEntry_InitCounterSlide, HudEntry_UpdateCounterWrap, Draw_PromptMsg, 0, 0);

    else
        Hud_SetEntryMinValueById(PersistentMessageHudHandle, 10);
}

int32_t MB_ShowPersistentMessage(int32_t selector, int32_t messageId)
{
    if (ItemSelectorDisabled == selector) {
        if (messageId)
            GetHelpLen(msg_string(messageId));

        PersistentMessageTextId = messageId;
        PersistentMessageState = PERSISTENT_MESSAGE_PENDING;
        return PERSISTENT_MESSAGE_PENDING;
    }

    else if (!ItemSelectorDisabled) {
        if (messageId)
            GetHelpLen(msg_string(messageId));

        ItemSelectorDisabled = selector;
        PersistentMessageState = PERSISTENT_MESSAGE_PENDING;
        PersistentMessageTextId = messageId;
        return 1;
    }

    return 0;
}

int32_t MB_RequestHelpMessage(int32_t selector, int32_t messageId)
{
    int32_t result = MB_ShowPersistentMessage(selector, messageId);
    if (!result) {
        if (messageId)
            GetHelpLen(msg_string(messageId));

        ItemSelectorDisabled = selector;
        PersistentMessageState = PERSISTENT_MESSAGE_PENDING;
        PersistentMessageTextId = messageId;
        result = HELP_MESSAGE_REQUESTED;
    }

    return result;
}

int32_t MB_ClearHelpMessage(int32_t selector)
{
    if (ItemSelectorDisabled == selector) {
        if (PersistentMessageHudHandle == -1)
            return 0;

        PersistentMessageState = 0;
        ItemSelectorDisabled = 0;
        Hud_SetEntryIconById(PersistentMessageHudHandle);
        PersistentMessageHudHandle = -1;
        return 1;
    }

    return 0;
}

enum { GOLD_WEAPON_GOLD_BOLT_COST = 4 };

int32_t MB_GetUnspentGoldBolts(void)
{
    int32_t goldBolts = MB_CountGoldBolts();
    int32_t balance = goldBolts - MB_CountGoldWeapons() * GOLD_WEAPON_GOLD_BOLT_COST;

    if (balance < 0)
        balance = 0;
    if (balance > 40)
        balance = 40;
    return balance;
}

int32_t MB_CountGoldBolts(void)
{
    int32_t count = 0;

    for (int32_t level = 0; level < GOLD_BOLT_LEVEL_COUNT; ++level) {
        uint8_t *flag = GoldBoltFlags[level];
        for (int32_t slot = GOLD_BOLT_SLOTS_PER_LEVEL - 1; slot >= 0; --slot) {
            if (*flag++)
                ++count;
        }
    }

    if (count < 0)
        count = 0;
    if (count > 40)
        count = 40;
    return count;
}

int32_t MB_CountGoldWeapons(void)
{
    int32_t count = 0;

    for (int32_t index = 0; index < GOLD_WEAPON_FLAG_COUNT; ++index) {
        if (GoldWeaponFlags[index])
            ++count;
    }

    if (count < 0)
        count = 0;
    if (count > 10)
        count = 10;
    return count;
}

int32_t MB_CountSkillPoints(void)
{
    int32_t count = 0;

    for (int32_t index = 0; index < SKILL_POINT_FLAG_COUNT; ++index) {
        if (SkillPointFlags[index])
            ++count;
    }

    if (count < 0)
        count = 0;
    if (count > 30)
        count = 30;
    return count;
}

void SetupMobyFunctions(int32_t oClass)
{
    MobyClass *mobyClass = MobyClasses[MobyClassIndex];
    int32_t index = 0;
    while (mobyupdate_vtbl.entries[index].oClass != -1 && mobyupdate_vtbl.entries[index].oClass != oClass)
        index++;
    MobyClassUpdate[MobyClassIndex] = mobyupdate_vtbl.entries[index].update;
    if (mobyClass)
        MobyClasses[MobyClassIndex]->handlers = mobyupdate_vtbl.entries[index].handlers;
}
