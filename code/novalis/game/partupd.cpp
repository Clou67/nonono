#include "ambience.h"
#include "camera.h"
#include "common.h"
#include "eeregs.h"
#include "fastfunc.h"
#include "gameglobals.h"
#include "hero.h"
#include "libc.h"
#include "mathfunc_inline.h"
#include "mobyutil.h"
#include "part.h"
#include "vuchain.h"

extern float frameTimeSq __attribute__((section(".sdata")));

int CollSphere(Vec4 *position, int flags, MobyInstance *ignore, float radius);
int CollSphere(float radius, Vec4 *position, int flags, MobyInstance *ignore);
int CollLine(Vec4 *start, Vec4 *end, int flags, MobyInstance *ignore, COLL_DAM_IN *damage);

#ifdef ALLOW_NON_MATCHING
extern void (*PartUpdate[])(PartInstance *);
void UpdatePart_000(PartInstance *particle);
void UpdatePart_001(PartInstance *particle);
void UpdatePart_002(PartInstance *particle);
void UpdatePart_003(PartInstance *particle);
void UpdatePart_004(PartInstance *particle);
void UpdatePart_005(PartInstance *particle);
void UpdatePart_006(PartInstance *particle);
void UpdatePart_007(PartInstance *particle);
void UpdatePart_008(PartInstance *particle);
void UpdatePart_009(PartInstance *particle);
void UpdatePart_010(PartInstance *particle);
void UpdatePart_011(PartInstance *particle);
void UpdatePart_012(PartInstance *particle);
void UpdatePart_013(PartInstance *particle);
void UpdatePart_014(PartInstance *particle);
void UpdatePart_015(PartInstance *particle);
void UpdatePart_016(PartInstance *particle);
void UpdatePart_017(PartInstance *particle);
void UpdatePart_018(PartInstance *particle);
void UpdatePart_019(PartInstance *particle);
void UpdatePart_020(PartInstance *particle);
void UpdatePart_021(PartInstance *particle);
void UpdatePart_022(PartInstance *particle);
void UpdatePart_023(PartInstance *particle);
void UpdatePart_024(PartInstance *particle);
void UpdatePart_025(PartInstance *particle);
void UpdatePart_026(PartInstance *particle);
void UpdatePart_027(PartInstance *particle);
void UpdatePart_028(PartInstance *particle);
void UpdatePart_029(PartInstance *particle);
void UpdatePart_030(PartInstance *particle);
void UpdatePart_031(PartInstance *particle);
void UpdatePart_032(PartInstance *particle);
void UpdatePart_033(PartInstance *particle);
void UpdatePart_034(PartInstance *particle);
void UpdatePart_035(PartInstance *particle);
void UpdatePart_036(PartInstance *particle);
void UpdatePart_037(PartInstance *particle);
void UpdatePart_038(PartInstance *particle);
void UpdatePart_039(PartInstance *particle);
void UpdatePart_040(PartInstance *particle);
void UpdatePart_041(PartInstance *particle);
void UpdatePart_042(PartInstance *particle);
void UpdatePart_043(PartInstance *particle);
void UpdatePart_044(PartInstance *particle);
void UpdatePart_045(PartInstance *particle);
void UpdatePart_046(PartInstance *particle);
void UpdatePart_047(PartInstance *particle);
void UpdatePart_048(PartInstance *particle);
void UpdatePart_049(PartInstance *particle);
void UpdatePart_050(PartInstance *particle);
void UpdatePart_051(PartInstance *particle);
void UpdatePart_052(PartInstance *particle);
void UpdatePart_053(PartInstance *particle);
void UpdatePart_054(PartInstance *particle);
void UpdatePart_055(PartInstance *particle);
void UpdatePart_056(PartInstance *particle);
void UpdatePart_057(PartInstance *particle);
void UpdatePart_058(PartInstance *particle);
void UpdatePart_059(PartInstance *particle);
void UpdatePart_060(PartInstance *particle);
void UpdatePart_061(PartInstance *particle);
void UpdatePart_062(PartInstance *particle);
void UpdatePart_063(PartInstance *particle);
void UpdatePart_064(PartInstance *particle);
void UpdatePart_065(PartInstance *particle);
void UpdatePart_066(PartInstance *particle);
void UpdatePart_067(PartInstance *particle);
void UpdatePart_068(PartInstance *particle);
void UpdatePart_069(PartInstance *particle);
void UpdatePart_070(PartInstance *particle);
void UpdatePart_071(PartInstance *particle);
void UpdatePart_072(PartInstance *particle);
void UpdatePart_073(PartInstance *particle);
void UpdatePart_074(PartInstance *particle);
void UpdatePart_075(PartInstance *particle);
void UpdatePart_076(PartInstance *particle);
void UpdatePart_077(PartInstance *particle);
void UpdatePart_078(PartInstance *particle);
void UpdatePart_079(PartInstance *particle);
void UpdatePart_080(PartInstance *particle);

void ResetParticles(void)
{
    PartUpdate[0] = UpdatePart_000;
    PartUpdate[1] = UpdatePart_001;
    PartUpdate[2] = UpdatePart_002;
    PartUpdate[3] = UpdatePart_003;
    PartUpdate[4] = UpdatePart_004;
    PartUpdate[5] = UpdatePart_005;
    PartUpdate[6] = UpdatePart_006;
    PartUpdate[7] = UpdatePart_007;
    PartUpdate[8] = UpdatePart_008;
    PartUpdate[9] = UpdatePart_009;
    PartUpdate[10] = UpdatePart_010;
    PartUpdate[11] = UpdatePart_011;
    PartUpdate[12] = UpdatePart_012;
    PartUpdate[13] = UpdatePart_013;
    PartUpdate[14] = UpdatePart_014;
    PartUpdate[15] = UpdatePart_015;
    PartUpdate[16] = UpdatePart_016;
    PartUpdate[17] = UpdatePart_017;
    PartUpdate[18] = UpdatePart_018;
    PartUpdate[19] = UpdatePart_019;
    PartUpdate[20] = UpdatePart_020;
    PartUpdate[21] = UpdatePart_021;
    PartUpdate[22] = UpdatePart_022;
    PartUpdate[23] = UpdatePart_023;
    PartUpdate[24] = UpdatePart_024;
    PartUpdate[25] = UpdatePart_025;
    PartUpdate[26] = UpdatePart_026;
    PartUpdate[27] = UpdatePart_027;
    PartUpdate[28] = UpdatePart_028;
    PartUpdate[29] = UpdatePart_029;
    PartUpdate[30] = UpdatePart_030;
    PartUpdate[31] = UpdatePart_031;
    PartUpdate[32] = UpdatePart_032;
    PartUpdate[33] = UpdatePart_033;
    PartUpdate[34] = UpdatePart_034;
    PartUpdate[35] = UpdatePart_035;
    PartUpdate[36] = UpdatePart_036;
    PartUpdate[37] = UpdatePart_037;
    PartUpdate[38] = UpdatePart_038;
    PartUpdate[39] = UpdatePart_039;
    PartUpdate[40] = UpdatePart_040;
    PartUpdate[41] = UpdatePart_041;
    PartUpdate[42] = UpdatePart_042;
    PartUpdate[43] = UpdatePart_043;
    PartUpdate[44] = UpdatePart_044;
    PartUpdate[45] = UpdatePart_045;
    PartUpdate[46] = UpdatePart_046;
    PartUpdate[47] = UpdatePart_047;
    PartUpdate[48] = UpdatePart_048;
    PartUpdate[49] = UpdatePart_049;
    PartUpdate[50] = UpdatePart_050;
    PartUpdate[51] = UpdatePart_051;
    PartUpdate[52] = UpdatePart_052;
    PartUpdate[53] = UpdatePart_053;
    PartUpdate[54] = UpdatePart_054;
    PartUpdate[55] = UpdatePart_055;
    PartUpdate[56] = UpdatePart_056;
    PartUpdate[57] = UpdatePart_057;
    PartUpdate[58] = UpdatePart_058;
    PartUpdate[59] = UpdatePart_059;
    PartUpdate[60] = UpdatePart_060;
    PartUpdate[61] = UpdatePart_061;
    PartUpdate[62] = UpdatePart_062;
    PartUpdate[63] = UpdatePart_063;
    PartUpdate[64] = UpdatePart_064;
    PartUpdate[65] = UpdatePart_065;
    PartUpdate[66] = UpdatePart_066;
    PartUpdate[67] = UpdatePart_067;
    PartUpdate[68] = UpdatePart_068;
    PartUpdate[69] = UpdatePart_069;
    PartUpdate[70] = UpdatePart_070;
    PartUpdate[71] = UpdatePart_071;
    PartUpdate[72] = UpdatePart_072;
    PartUpdate[73] = UpdatePart_073;
    PartUpdate[74] = UpdatePart_074;
    PartUpdate[75] = UpdatePart_075;
    PartUpdate[76] = UpdatePart_076;
    PartUpdate[77] = UpdatePart_077;
    PartUpdate[78] = UpdatePart_078;
    PartUpdate[79] = UpdatePart_079;
    PartUpdate[80] = UpdatePart_080;
}
#else
INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", ResetParticles);
#endif

void UpdatePart_000(PartInstance *particle)
{
    enum { PART_FALLING_SKIP_PROBE = 2 };
    Vec4 step;
    Vec4 groundProbe;
    Vec4 groundRecheck;
    Vec4 *velocity = &((Part000Falling *)particle->update)->vel;
    float groundHeight = velocity->w;
    int cellX;
    int cellY;

    if (particle->pos.z < groundHeight || particle->pos.x < 0.0f || particle->pos.y < 0.0f || 512.0f < particle->pos.x || 512.0f < particle->pos.y)
        goto die;

    cellX = ((Part000Falling *)particle->update)->probe.x;
    cellY = ((Part000Falling *)particle->update)->probe.y;
    FastVec3Add(&step, velocity, &PartGridConfig.drift);
    FastVec3Add(&((Part000Falling *)particle->update)->probe, &((Part000Falling *)particle->update)->probe, &step);
    FastVec3Add(&particle->pos, &particle->pos, &step);
    if (particle->timer != PART_FALLING_SKIP_PROBE) {
        if (cellX != (int)((Part000Falling *)particle->update)->probe.x || cellY != (int)((Part000Falling *)particle->update)->probe.y) {
            CopyVec4(&groundProbe, &((Part000Falling *)particle->update)->probe);
            if (MB_SampleByteGrid(&groundProbe) < PartGridConfig.minimumGround)
                groundHeight = PartGridConfig.minimumGround;

            else {
                CopyVec4(&groundRecheck, &((Part000Falling *)particle->update)->probe);
                groundHeight = MB_SampleByteGrid(&groundRecheck);
            }
            if (((Part000Falling *)particle->update)->probe.z < groundHeight) {
            die:
                DeletePart(particle);
                return;
            }
        }
    }

    velocity->z -= frameTimeSq * 9.8f;
    velocity->w = groundHeight + PartGridConfig.drift.z;
}

void SpawnPart_001(Vec4 *position, int initialHighByte)
{
    enum {
        PART_TIMED_CLASS = 1,
        PART_TIMED_TEXTURE = 1,
        PART_TIMED_BLEND = 0x48,
        PART_TIMED_RGB = 0x907070
    };
    PartInstance *particle = CreatePart(PART_TIMED_CLASS);
    if (particle) {
        position->z += 0.1f;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = (initialHighByte << 24) | PART_TIMED_RGB;
        particle->draw_dist = FastFloatToInt(2.0f) + 0x40;
        particle->gs_alpha = PART_TIMED_BLEND;
        particle->type = 0;
        particle->tex = *PartClassTexs[PART_TIMED_TEXTURE];
        particle->scale = 31500.002f;
        *(unsigned char *)&particle->rot = 0xA0;
        particle->timer = FastScaleRoundInt(27);
        ((Part001 *)particle->update)->alpha = initialHighByte;
    }
}

void UpdatePart_001(PartInstance *particle)
{
    enum { PART_TIMED_FRAMES = 27, PART_TIMED_TEXTURE = 1 };
    int duration = FastScaleRoundInt(PART_TIMED_FRAMES);
    int alpha = particle->timer * ((Part001 *)particle->update)->alpha / duration;
    particle->rgba = (particle->rgba & 0xFFFFFF) | (alpha << 24);
    if (FastDecTimer(particle->timer))
        DeletePart(particle);

    else {
        int lifetime = FastScaleRoundInt(PART_TIMED_FRAMES);
        int frameDuration = FastScaleRoundInt(PART_TIMED_FRAMES);
        particle->tex = PartClassTexs[PART_TIMED_TEXTURE][(lifetime - particle->timer) * 9 / frameDuration];
    }
}

PartInstance *SpawnPart_002(Vec4 *position, Vec4 *initialVelocity, Vec4 *finalVelocity, int initialColor, int finalColor, int shootFrames, int slowFrames, int fadeFrames, int textureFlags)
{
    enum { PART_THREE_PHASE_CLASS = 2, PART_THREE_PHASE_DEFAULT_TEXTURE = 23, PART_THREE_PHASE_BLEND_NORMAL = 0x44, PART_THREE_PHASE_BLEND_ADDITIVE = 0x48, PART_THREE_PHASE_TEXTURE_ADDITIVE = 0x10000 };
    PartInstance *particle;
    Part002 *motion;
    Vec4 initialMotion;
    Vec4 finalMotion;

    particle = CreatePart(PART_THREE_PHASE_CLASS);
    if (particle) {
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = initialColor;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->scale = 0.0f;
        particle->type = 0;
        particle->gs_alpha = PART_THREE_PHASE_BLEND_NORMAL;
        particle->rot = FastFloatToInt(MB_randRangeFloat(particle->scale, 255.0f));
        if (textureFlags == -1)
            particle->tex = *PartClassTexs[PART_THREE_PHASE_DEFAULT_TEXTURE];

        else {
            particle->tex = *PartClassTexs[(unsigned short)textureFlags];
            if (textureFlags & PART_THREE_PHASE_TEXTURE_ADDITIVE)
                particle->gs_alpha = PART_THREE_PHASE_BLEND_ADDITIVE;
        }
        particle->timer = shootFrames;
        motion = (Part002 *)particle->update;
        motion->initScale = FastFloatToInt(initialVelocity->w * 210000.0f / 1000.0f);
        motion->finalScale = FastFloatToInt(finalVelocity->w * 210000.0f / 1000.0f);
        MB_compressVector(initialVelocity, &motion->vel1);
        MB_compressVector(finalVelocity, &motion->vel2);
        MB_decompressVector(&initialMotion, &motion->vel1);
        MB_decompressVector(&finalMotion, &motion->vel2);
        motion->rgba1 = initialColor;
        motion->rgba2 = finalColor;
        motion->shootTimer = shootFrames;
        motion->slowTimer = slowFrames;
        motion->fadeTimer = fadeFrames;
    }

    return particle;
}


void UpdatePart_002(PartInstance *particle)
{
    Part002 *motion = (Part002 *)particle->update;
    Vec4 positionStep;
    Vec4 initialMotion;
    Vec4 finalMotion;
    float ratio;

    if (worldUpdateTime & 1)
        particle->rot++;
    if (motion->shootTimer != 0) {
        *T0_COUNT = 0;
        MB_decompressVector(&positionStep, &motion->vel1);
        FastVec3Add(&particle->pos, &particle->pos, &positionStep);
        ratio = FastIntToFloat(particle->timer) / FastIntToFloat(motion->shootTimer);
        particle->rgba = FastTweenColor(motion->rgba1 & 0xFFFFFF, motion->rgba1, 1.0f - ratio);
        particle->scale = (float)(motion->initScale * 1000);
        if (FastDecTimer(particle->timer)) {
            motion->shootTimer = 0;
            particle->timer = motion->slowTimer;
        }
    }

    else if (motion->slowTimer != 0) {
        MB_decompressVector(&initialMotion, &motion->vel1);
        MB_decompressVector(&finalMotion, &motion->vel2);
        ratio = FastIntToFloat(particle->timer) / FastIntToFloat(motion->slowTimer);
        FastVecLerp(&positionStep, &finalMotion, &initialMotion, ratio);
        FastVec3Add(&particle->pos, &particle->pos, &positionStep);
        particle->scale = ((float)(motion->initScale - motion->finalScale) * ratio + (float)motion->finalScale) * 1000.0f;
        particle->rgba = FastTweenColor(motion->rgba2, motion->rgba1, ratio);
        if (FastDecTimer(particle->timer)) {
            motion->slowTimer = 0;
            particle->timer = motion->fadeTimer;
        }
    }

    else {
        int packedRgb;
        MB_decompressVector(&positionStep, &motion->vel2);
        FastVec3Add(&particle->pos, &particle->pos, &positionStep);
        packedRgb = motion->rgba2 & 0xFFFFFF;
        particle->rgba = FastTweenColor(packedRgb, motion->rgba2, FastIntToFloat(particle->timer) / FastIntToFloat(motion->fadeTimer));
        particle->scale = (float)(motion->finalScale * 1000);
        if (FastDecTimer(particle->timer))
            DeletePart(particle);
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_0027E0D0);

void UpdatePart_003(PartInstance *particle)
{
    Part003 *motion = (Part003 *)particle->update;
    Vec4 positionScratch;
    float cameraDistance, cameraAngleDelta;
    int collisionCounter, remainingLifetime, alpha;
    AmbienceState *wind;
    Vec4 *cameraPosition;
    GAMECAMERA *camera;
    Vec4 *particlePosition;

    collisionCounter = motion->numFramesSinceColl;
    if (collisionCounter >= 3) {
        remainingLifetime = particle->timer;
        particlePosition = &particle->pos;
        if (remainingLifetime > FastScaleRoundInt(0x78) && CollSphere(7.99f, particlePosition, PART_DRIFT_COLLISION_FLAGS, 0)) {
            motion->state = 1;
            particle->timer = FastScaleRoundInt(0x78);
            motion->numFramesSinceColl = -1;
        }

        else
            motion->numFramesSinceColl = 0;
    }

    else {
        particlePosition = &particle->pos;
        // Negative counters disable wind motion without skipping the distance fade.
        if (collisionCounter < 0)
            goto updateDistanceFade;
        motion->numFramesSinceColl = collisionCounter + 1;
    }

    if (motion->numFramesSinceColl >= 0) {
        wind = &WindState;
        motion->vel.x = FastAngleSinF(wind->rotation) * wind->strength / 2.5f;
        motion->vel.y = FastAngleCosF(wind->rotation) * wind->strength / 2.5f;
        motion->vel.z = 0.0f;
        FastVec3Add(particlePosition, particlePosition, &motion->vel);
    }
updateDistanceFade:
    cameraPosition = &GameCamera.position;
    camera = &GameCamera;

    cameraDistance = FastVec3Dist(particlePosition, cameraPosition);
    cameraAngleDelta = FastSubRots(FastArcTan(particle->pos.x - camera->position.x, particle->pos.y - camera->position.y), camera->rot.z);

    if (FastAbsF(cameraAngleDelta) > 1.0471976f) {
        if ((motion->numFlipColls)++ >= 6) {
            *motion->existFlag = 0;
            DeletePart(particle);
            return;
        }
        positionScratch.x = FastAngleSinF(FastAddRots(camera->rot.z, cameraAngleDelta > 0.0f ? -1.0471976f : 1.0471976f)) * cameraDistance;
        positionScratch.y = FastAngleCosF(FastAddRots(camera->rot.z, cameraAngleDelta > 0.0f ? -1.0471976f : 1.0471976f)) * cameraDistance;
        positionScratch.z = particle->pos.z - camera->position.z;
        FastVec3Add(particlePosition, &positionScratch, cameraPosition);
        CopyVec4Inline(&positionScratch, particlePosition);
        positionScratch.z = positionScratch.z + 32.0f;
        if (CollLine(particlePosition, &positionScratch, PART_DRIFT_COLLISION_FLAGS, 0, 0)) {
            *motion->existFlag = 0;
            DeletePart(particle);
            return;
        }
    }

    if ((worldUpdateTime & 3) == 0)
        particle->rot++;

    remainingLifetime = particle->timer;
    if (FastScaleRoundInt(0x78) >= remainingLifetime)
        if (motion->state)
            alpha = particle->timer * 0x14 / FastScaleRoundInt(0x78);

        else
            alpha = (FastScaleRoundInt(0x78) - particle->timer) * 0x14 / FastScaleRoundInt(0x78);

    else
        alpha = 0x14;

    if (cameraDistance < 8.0f || cameraDistance > 96.0f) {
        *motion->existFlag = 0;
        DeletePart(particle);
        return;
    }
    if (cameraDistance < 16.0f)
        alpha = FastFloatToInt(FastIntToFloat(alpha) * (cameraDistance - 8.0f) * 0.125f);

    else if (cameraDistance > 80.0f)
        alpha = FastFloatToInt(FastIntToFloat(alpha) * (96.0f - cameraDistance) * 0.0625f);

    particle->rgba = (alpha << 24) | (particle->rgba & 0xFFFFFF);

    if (FastDecTimer(particle->timer)) {
        if (motion->state) {
            *motion->existFlag = 0;
            DeletePart(particle);
        }

        else {
            motion->state = 1;
            particle->timer = MB_randRange(FastScaleRoundInt(0x78) * 3, FastScaleRoundInt(0x78) * 9);
        }
    }
}

void SpawnPart_004(Vec4 *position, Vec4 *velocity, int beginColor, int endColor, int lifetime, int startScale, int maxScale, int additive)
{
    PartInstance *particle = CreatePart(4);
    if (particle) {
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = beginColor;
        particle->draw_dist = FastFloatToInt(4.0f) + 0xA0;
        particle->gs_alpha = additive ? 0x48 : 0x44;
        particle->type = 0;
        particle->tex = *PartClassTexs[4];
        int rotation = rand();
        Part004 *motion = (Part004 *)particle->update;
        particle->rot = rotation;
        particle->scale = 0.0f;
        CopyVec4Inline(&particle->pos, position);
        CopyVec4Inline(&motion->vel, velocity);
        particle->timer = lifetime;
        motion->lifeSpan = lifetime;
        motion->beginColor = beginColor;
        motion->endColor = endColor;
        motion->maxScale = maxScale;
        motion->startScale = startScale;
    }
}

void UpdatePart_004(PartInstance *particle)
{
    Part004 *motion = (Part004 *)particle->update;

    particle->scale = FastIntToFloat(motion->maxScale * (motion->lifeSpan - particle->timer) / motion->lifeSpan + motion->startScale) * 1000.0f;
    FastVec3Scale(&motion->vel, &motion->vel, transStepScale * -0.019999980926513672f + 1.0f);
    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    particle->rot++;
    particle->rgba = TweenColor(motion->endColor, motion->beginColor, particle->timer / FastIntToFloat(motion->lifeSpan));
    if (FastDecTimer(particle->timer))
        DeletePart(particle);
}

void SpawnPart_005(Vec4 *position, unsigned char red, unsigned char green, unsigned char blue, int target, float scaleChange, float initialScale)
{
    enum { PART_FADE_CLASS = 5, PART_FADE_TEXTURE = 5, PART_FADE_BLEND_NORMAL = 0x48, PART_FADE_ALPHA = 0x7F000000 };
    PartInstance *particle;
    Part005 *motion;
    if (target) {
        particle = CreatePart(PART_FADE_CLASS);
        if (particle) {
            CopyVec4Inline(&particle->pos, position);
            particle->rgba = PART_FADE_ALPHA | (blue << 16) | (green << 8) | red;
            motion = (Part005 *)particle->update;
            particle->draw_dist = FastFloatToInt(4.0f) - 0x60;
            particle->gs_alpha = PART_FADE_BLEND_NORMAL;
            particle->scale = initialScale;
            particle->type = 0;
            particle->rot = 0;
            particle->tex = *PartClassTexs[PART_FADE_TEXTURE];
            particle->update[0] = target;
            motion->scaleDelta = scaleChange / FastIntToFloat(target);
        }
    }
}

void UpdatePart_005(PartInstance *part)
{
    Part005 *scale = (Part005 *)part->update;

    if (FastDecTimer(scale->fadeTimer)) {
        DeletePart(part);
        return;
    }

    part->scale += scale->scaleDelta;

    if (FastScaleRoundInt(6) > scale->fadeTimer)
        part->rgba = (part->rgba & 0xFFFFFF) | (((scale->fadeTimer * 0x7F) / FastScaleRoundInt(6)) << 24);
}

void SpawnPart_006(Part006Deltas *deltas, Vec4 *position, int lifetime, unsigned char kind, unsigned char textureClass, unsigned char blendOverride, float velocityX, float velocityY, float velocityZ, float scale, float rotation, float red, float green, float blue, float alpha)
{
    enum { PART_CONFIGURABLE_CLASS = 6, PART_CONFIGURABLE_BLEND_FROM_KIND = 0xFF, PART_CONFIGURABLE_KIND_ADDITIVE = 1, PART_CONFIGURABLE_BLEND_NORMAL = 0x44, PART_CONFIGURABLE_BLEND_ADDITIVE = 0x48 };
    PartInstance *particle;
    Part006 *motion;
    Vec4 positionSnapshot;
    Vec4 *source = &positionSnapshot;

    CopyVec4(&positionSnapshot, position);
    if (deltas == 0)
        return;

    particle = CreatePart(PART_CONFIGURABLE_CLASS);
    if (particle == 0)
        return;

    motion = (Part006 *)particle->update;
    CopyVec4Inline(&particle->pos, source);
    if (blendOverride == PART_CONFIGURABLE_BLEND_FROM_KIND) {
        particle->draw_dist = (kind >> 5) * 16 + FastFloatToInt(4.0f);
        if (kind & PART_CONFIGURABLE_KIND_ADDITIVE)
            particle->gs_alpha = PART_CONFIGURABLE_BLEND_ADDITIVE;

        else
            particle->gs_alpha = PART_CONFIGURABLE_BLEND_NORMAL;
    }

    else {
        particle->draw_dist = kind;
        particle->gs_alpha = blendOverride;
    }
    particle->type = 0;
    particle->tex = *PartClassTexs[textureClass];
    motion->vel.x = velocityX;
    motion->vel.y = velocityY;
    motion->vel.z = velocityZ;
    motion->rot = rotation;
    motion->rf = FastFloatToInt(red * 65535.0f);
    motion->gf = FastFloatToInt(green * 65535.0f);
    motion->bf = FastFloatToInt(blue * 65535.0f);
    motion->alpha = alpha;
    motion->d = deltas;
    particle->scale = scale;
    particle->rot = rotation * 255.0f;
    particle->timer = FastScaleRoundInt(lifetime);
    motion->flags = 0;
    particle->rgba = Float_To_RGBA(red, green, blue, alpha);
}


#ifdef ALLOW_NON_MATCHING
void UpdatePart_006(PartInstance *particle)
{
    Part006 *motion = (Part006 *)particle->update;
    Vec4 nextPosition;
    Vec4 reflectedVelocity;
    Vec3 velocity;
    Vec4 normal;
    Mtx4 parentMatrix;
    Part006Deltas *deltas;
    float red;
    float green;
    float blue;
    float limit;
    int redByte;
    int greenByte;
    int blueByte;

    nextPosition.x = particle->pos.x + motion->vel.x;
    nextPosition.y = particle->pos.y + motion->vel.y;
    nextPosition.z = particle->pos.z + motion->vel.z;
    deltas = motion->d;

    if ((deltas->flags & 1) && CollLine(&particle->pos, &nextPosition, 4, (MobyInstance *)particle, 0)) {
        velocity.x = motion->vel.x;
        velocity.y = motion->vel.y;
        velocity.z = motion->vel.z;
        MB_RemoveVecComponent(&reflectedVelocity, (Vec4 *)&velocity, &CollOutput.normal, deltas->bounce);
        motion->vel.x = reflectedVelocity.x;
        motion->vel.y = reflectedVelocity.y;
        motion->vel.z = reflectedVelocity.z;
        FastVec3Normalize(&normal, &CollOutput.normal, 0.055f);
        FastVec3Add(&particle->pos, &CollOutput.ip, &normal);
    }
    else
        particle->pos = nextPosition;

    if (deltas->flags & 2) {
        red = FastIntToFloat(((particle->rgba & 0xFF) << 8) | motion->rf) / 65535.0f;
        green = FastFloatToInt((particle->rgba & 0xFF00) | motion->gf) / 65535.0f;
        blue = FastFloatToInt((int)(((unsigned int)particle->rgba >> 8) & 0xFF00) | motion->bf) / 65535.0f;
        {
            float timeScale;
            if (motion->flags & 0x10) {
                red -= deltas->dr * transStepScale;
                timeScale = transStepScale;
            }
            else {
                red += deltas->dr * transStepScale;
                timeScale = transStepScale;
            }
            if (motion->flags & 0x20)
                green -= deltas->dg * timeScale;
            else
                green += deltas->dg * timeScale;
        }
        if (motion->flags & 0x40)
            blue -= deltas->db * transStepScale;
        else
            blue += deltas->db * transStepScale;
        limit = deltas->maxr;
        if (limit < red) {
            red = limit;
            if (deltas->flags & 0x100)
                motion->flags ^= 0x10;
        }
        limit = deltas->minr;
        if (red < limit) {
            red = limit;
            if (deltas->flags & 0x10)
                motion->flags ^= 0x10;
        }
        limit = deltas->maxg;
        if (limit < green) {
            green = limit;
            if (deltas->flags & 0x200)
                motion->flags ^= 0x20;
        }
        limit = deltas->ming;
        if (green < limit) {
            green = limit;
            if (deltas->flags & 0x20)
                motion->flags ^= 0x20;
        }
        limit = deltas->maxb;
        if (limit < blue) {
            blue = limit;
            if (deltas->flags & 0x400)
                motion->flags ^= 0x40;
        }
        limit = deltas->minb;
        if (blue < limit) {
            blue = limit;
            if (deltas->flags & 0x40)
                motion->flags ^= 0x40;
        }
        motion->rf = FastFloatToInt(red * 65535.0f);
        motion->gf = FastFloatToInt(green * 65535.0f);
        motion->bf = FastFloatToInt(blue * 65535.0f);
        redByte = FastFloatToInt(red * 255.0f);
        greenByte = FastFloatToInt(green * 255.0f);
        blueByte = FastFloatToInt(blue * 255.0f);
        particle->rgba = (redByte & 0xFF) | ((greenByte & 0xFF) << 8) | ((blueByte & 0xFF) << 16) | (FastFloatToInt(motion->alpha * 255.0f) << 24);
    }
    else if (deltas->flags & 4)
        particle->rgba = (particle->rgba & 0xFFFFFF) | (FastFloatToInt(motion->alpha * 255.0f) << 24);

    if (deltas->flags & 4) {
        if (motion->flags & 0x80)
            motion->alpha -= deltas->dalpha * transStepScale;
        else
            motion->alpha += deltas->dalpha * transStepScale;
        if (motion->alpha > deltas->maxalpha) {
            motion->alpha = deltas->maxalpha;
            if (deltas->flags & 0x800)
                motion->flags ^= 0x80;
        }
        if (motion->alpha < deltas->minalpha) {
            motion->alpha = deltas->minalpha;
            if (deltas->flags & 0x80)
                motion->flags ^= 0x80;
        }
    }
    particle->rot = FastFloatToInt(motion->rot * 255.0f);
    if (deltas->flags & 8) {
        nextPosition.x = motion->vel.x;
        nextPosition.y = motion->vel.y;
        nextPosition.z = motion->vel.z;
        if (deltas->flags & 0x8000) {
            FastEulerToMtx1(&parentMatrix, &deltas->parent->rotation);
            FastTransformVec4(&reflectedVelocity, &deltas->acc, &parentMatrix);
        }
        else
            CopyVec4(&reflectedVelocity, &deltas->acc);
        FastVec3Add(&nextPosition, &nextPosition, &reflectedVelocity);
        FastVec4ScaleLength(&nextPosition, &nextPosition, deltas->velmax);
        motion->vel.x = nextPosition.x;
        motion->vel.y = nextPosition.y;
        motion->vel.z = nextPosition.z;
    }
    particle->scale += deltas->dscale * transStepScale;
    if (particle->scale < deltas->minscale)
        particle->scale = deltas->minscale;
    if (particle->scale > deltas->maxscale)
        particle->scale = deltas->maxscale;
    motion->rot += deltas->drot * transStepScale;
    if (motion->alpha <= 0.0f || FastDecTimer(particle->timer) || particle->pos.x < deltas->min.x || particle->pos.y < deltas->min.y || particle->pos.z < deltas->min.z || particle->pos.x > deltas->max.x || particle->pos.y > deltas->max.y || particle->pos.z > deltas->max.z)
        DeletePart(particle);
}
#else
INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", UpdatePart_006);
#endif

void UpdatePart_007(PartInstance *part)
{
    Part007 *scale = (Part007 *)part->update;

    if (FastDecTimer(scale->fadeTimer)) {
        DeletePart(part);
        return;
    }

    part->scale += scale->scaleDelta;

    if (FastScaleRoundInt(6) > scale->fadeTimer)
        part->rgba = (part->rgba & 0xFFFFFF) | (((scale->fadeTimer * 0x7F) / FastScaleRoundInt(6)) << 24);
}

void SpawnPart_008(Vec4 *position, Vec4 *velocity, int startColor, int endColor, int lifetime, float scale)
{
    if (!lifetime)
        return;

    PartInstance *particle = CreatePart(8);
    if (particle) {
        CopyVec4Inline(&particle->pos, position);
        Part008 *motion = (Part008 *)particle->update;
        particle->rgba = startColor;
        particle->draw_dist = FastFloatToInt(4.0f) + 0xA0;
        particle->gs_alpha = 0x48;
        particle->type = 0;
        particle->scale = 0.0f;
        particle->rot = 0;
        particle->tex = *PartClassTexs[8];
        CopyVec4Inline(&motion->vel, velocity);
        particle->timer = lifetime;
        motion->lifeSpan = lifetime;
        motion->scaleDelta = scale / FastIntToFloat(lifetime);
        motion->beginRGBA = startColor;
        motion->endRGBA = endColor;
    }
}

void UpdatePart_008(PartInstance *particle)
{
    Part008 *motion = (Part008 *)particle->update;

    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    if (FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    particle->scale += motion->scaleDelta;
    particle->rgba = FastTweenColor(motion->endRGBA, motion->beginRGBA, particle->timer / FastIntToFloat(motion->lifeSpan));
    if (particle->timer < FastScaleRoundInt(6)) {
        unsigned char alpha = (unsigned int)particle->rgba >> 24;
        particle->rgba = (particle->rgba & 0xFFFFFF) | ((particle->timer * alpha / FastScaleRoundInt(6)) << 24);
    }
    particle->tex = PartClassTexs[PART_TEXTURE_ANIMATED_FADE][(motion->lifeSpan - particle->timer) * 10 / motion->lifeSpan];
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_0027F4D0);

int PartUpdateStash[2] __attribute__((section(".sdata"))) = {0, 0};
extern const unsigned int PartRetainedSmallDataWords[2] __attribute__((section(".sdata"))) = {0xCDCDCDCD, 0xCDCDCDCD};
float PartLiteralFifteen = 15.0f;

int PartGrayscaleFadeFrames = 600;
void UpdatePart_009(PartInstance *particle)
{
    Part009 *motion = (Part009 *)particle->update;
    int alpha;

    if (FastDecTimer(motion->timer)) {
        DeletePart(particle);
        return;
    }

    motion->curRot = FastAddRots(motion->curRot, motion->rotRange);
    particle->rot = FastFloatToInt(motion->curRot * 128.0f / 3.1415927f) - 0x80;
    if (FastScaleRoundInt(PartGrayscaleFadeFrames) * 3 / 4 < motion->timer) {
        int fadeDuration = FastScaleRoundInt(PartGrayscaleFadeFrames);
        alpha = motion->alpha * (fadeDuration - motion->timer) / (FastScaleRoundInt(PartGrayscaleFadeFrames) / 4);
    }

    else if (motion->timer < FastScaleRoundInt(PartGrayscaleFadeFrames) / 4)
        alpha = motion->alpha * motion->timer / (FastScaleRoundInt(PartGrayscaleFadeFrames) / 4);

    else
        alpha = motion->alpha;

    particle->rgba = (alpha << 24) + ((unsigned char)particle->gs_alpha == 0x48 ? 0x4F4F4F : 0x7F7F7F);
}

void SpawnPart_010(Vec4 *position, Vec4 *velocity)
{
    enum { PART_NUMBER_CLASS = 10, PART_NUMBER_TEXTURE = 3, PART_NUMBER_BLEND_NORMAL = 0x48 };
    PartInstance *particle = CreatePart(PART_NUMBER_CLASS);
    if (particle) {
        Part010 *motion = (Part010 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = Float_To_RGBA(0.425f, 0.425f, 0.225f, 1.0f);
        particle->draw_dist = FastFloatToInt(8.0f) - 0x60;
        particle->type = 0;
        particle->gs_alpha = PART_NUMBER_BLEND_NORMAL;
        particle->scale = MB_randRangeFloat(60900.0f, 90300.0f);
        particle->rot = 0;
        particle->tex = *PartClassTexs[PART_NUMBER_TEXTURE];
        motion->r = 0.425f;
        motion->g = 0.425f;
        motion->b = 0.225f;
        motion->alpha = 1.0f;
        particle->timer = FastScaleRoundInt(0x57);
        CopyVec4Inline(&motion->vel, velocity);
    }
}

void UpdatePart_010(PartInstance *particle)
{
    Part010 *motion = (Part010 *)particle->update;
    int blue, alpha;
    float timeScale;

    motion->alpha += transStepScale * -0.04f;
    if (motion->alpha <= 0.0f || FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    timeScale = transStepScale;
    particle->scale += timeScale * 12000.0f;
    if (motion->b < 0.225f)
        motion->b += timeScale * 0.0484f;
    blue = FastFloatToInt(motion->b * 255.0f) & 0xFF;
    alpha = FastFloatToInt(motion->alpha * 255.0f);
    particle->rgba = *(unsigned short *)&particle->rgba | (blue << 16) | (alpha << 24);

    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    FastVec3Scale(&motion->vel, &motion->vel, transStepScale * -0.100000024f + 1.0f);
    particle->rot--;
}

void SpawnPart_011(Vec4 *position, Vec4 *velocity, int beginRGBA, int endRGBA, float maxScale, int lifetime, int totalTime, int generationCount, int state, float randomVelSpeed)
{
    enum { PART_CHILD_CLASS = 11, PART_CHILD_BLEND_NORMAL = 0x44, PART_CHILD_BLEND_ADDITIVE = 0x48 };
    PartInstance *particle;
    Part011 *motion;
    Vec4 velocityOffset;
    Vec4 randomDirection;

    if (lifetime == 0)
        return;

    if (0.85f < FrameLoad || 0.85f < PerfLoad) {
        if (MB_randInt(3) == 0)
            return;
    }
    if (0.9f < FrameLoad || 0.9f < PerfLoad) {
        if (MB_randInt(2) == 0)
            return;
    }
    if (1.0f < FrameLoad || 1.0f < PerfLoad) {
        if (MB_randInt(1) == 0)
            return;
    }

    particle = CreatePart(PART_CHILD_CLASS);
    if (particle == 0)
        return;

    CopyVec4Inline(&particle->pos, position);
    particle->rgba = beginRGBA;
    particle->draw_dist = FastFloatToInt(4.0f) - 0x60;
    particle->gs_alpha = MB_randInt(100) < 20 ? PART_CHILD_BLEND_NORMAL : PART_CHILD_BLEND_ADDITIVE;
    particle->type = 0;
    motion = (Part011 *)particle->update;
    particle->scale = 0.0f;
    particle->rot = rand();
    particle->tex = *PartClassTexs[PART_CHILD_CLASS];
    ClearVec4(&randomDirection);
    randomDirection.x = MB_randRangeFloat(-1.0f, 1.0f);
    randomDirection.y = MB_randRangeFloat(-1.0f, 1.0f);
    randomDirection.z = MB_randRangeFloat(-1.0f, 1.0f);
    CopyVec4(&velocityOffset, &randomDirection);
    FastVec3Normalize(&velocityOffset, &velocityOffset, randomVelSpeed);
    FastVec3Add(&motion->vel, velocity, &velocityOffset);
    motion->vel.w = randomVelSpeed * 0.75f;
    particle->timer = lifetime;
    motion->lifeSpan = lifetime;
    motion->totalTime = totalTime;
    motion->maxScale = maxScale;
    motion->beginRGBA = beginRGBA;
    motion->endRGBA = endRGBA;
    motion->generationCount = generationCount;
    motion->stateFlags = state;
}


void UpdatePart_011(PartInstance *particle)
{
    Part011 *motion = (Part011 *)particle->update;
    particle->rot++;
    if (!(motion->stateFlags & PART_BRANCH_FADING)) {
        int childIndex;
        FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
        if (motion->stateFlags & PART_BRANCH_GRAVITY)
            motion->vel.z += frameTimeSq * 9.8f;
        {
            float scaleFactor = 0.8f;
            if (motion->stateFlags & PART_BRANCH_BOOST)
                scaleFactor = 0.6f;
            FastVec3Scale(&motion->vel, &motion->vel, scaleFactor);
        }

        if (particle->timer == FastFloatToInt((float)motion->lifeSpan * 0.85f) && motion->generationCount < 2 && !(motion->stateFlags & PART_BRANCH_GRAVITY)) {
            for (childIndex = 4; childIndex >= 0; childIndex--) {
                int childLifetime = FastFloatToInt((float)motion->lifeSpan * MB_randRangeFloat(0.9f, 1.1f));
                int childTimer = motion->totalTime;
                float childVelocityScale = MB_randRangeFloat(0.85f, 1.0f);
                SpawnPart_011(&particle->pos, &motion->vel, motion->beginRGBA, motion->endRGBA, motion->maxScale, childLifetime, childTimer, motion->generationCount + 1, motion->stateFlags, motion->vel.w * childVelocityScale);
            }
        }

        if (!(motion->stateFlags & PART_BRANCH_GRAVITY)) {
            float sizeCurve = motion->maxScale;
            float totalFrames = FastIntToFloat(motion->lifeSpan);
            float linearCoeff = (totalFrames * 8.0f - totalFrames * 3.0f * sizeCurve) / (sizeCurve * 8.0f * sizeCurve + sizeCurve * 8.0f);
            float quadraticCoeff = (totalFrames * 3.0f + linearCoeff * 8.0f * sizeCurve) / (sizeCurve * -8.0f);
            float remainingFrames = FastIntToFloat(particle->timer);
            float scaleFactor = FastFSqrt(linearCoeff * linearCoeff - quadraticCoeff * 4.0f * (totalFrames - remainingFrames));
            float rootPlus = (-linearCoeff + scaleFactor) / (quadraticCoeff + quadraticCoeff);
            float rootMinus = (-linearCoeff - scaleFactor) / (quadraticCoeff + quadraticCoeff);
            float referenceDistance;
            if (rootMinus < rootPlus)
                particle->scale = rootPlus;

            else
                particle->scale = rootMinus;
            referenceDistance = FastVec3Dist(&particle->pos, &GameCamera.position);
            if (referenceDistance < 10.0f)
                particle->scale *= referenceDistance * 0.075f + 0.25f;
        }

        if (motion->stateFlags & PART_BRANCH_BOOST)
            particle->rgba = FastTweenColor(motion->beginRGBA, 0xFFFFFFF, (float)particle->timer / (float)motion->lifeSpan);

        else
            particle->rgba = FastTweenColor(motion->endRGBA, motion->beginRGBA, (float)particle->timer / (float)motion->lifeSpan);

        FastDecTimer(motion->totalTime);
        if (FastDecTimer(particle->timer)) {
            if (motion->stateFlags & PART_BRANCH_BOOST) {
                int tripledLifetime = motion->lifeSpan * 3;
                particle->timer = tripledLifetime;
                motion->lifeSpan = tripledLifetime;
                motion->stateFlags = (motion->stateFlags & ~PART_BRANCH_BOOST) | PART_BRANCH_GRAVITY;
                FastVec3Normalize(&motion->vel, &motion->vel, motion->vel.w * MB_randRangeFloat(1.6f, 2.0f));
            }

            else {
                int fadeLifetime;
                motion->beginRGBA = motion->endRGBA;
                motion->endRGBA = ((unsigned char)particle->gs_alpha == 0x48) ? 0 : 0xF2F3F3F;
                motion->stateFlags |= PART_BRANCH_FADING;
                fadeLifetime = MB_randRange(motion->lifeSpan * 2, motion->lifeSpan * 3);
                if (motion->stateFlags & PART_BRANCH_LONG_FADE)
                    fadeLifetime *= 5;
                motion->lifeSpan = fadeLifetime;
                particle->timer = (unsigned char)fadeLifetime;
            }
        }
    }

    else {
        int fadeDuration = FastFloatToInt((float)motion->lifeSpan * 0.75f) + 1;
        int blendDuration = FastFloatToInt((float)motion->lifeSpan * 0.25f) + 1;
        int timer;
        motion->vel.z += frameTimeSq * 3.0f;
        FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
        FastVec3Scale(&motion->vel, &motion->vel, 0.98f);
        timer = particle->timer;
        if (fadeDuration < timer)
            particle->rgba = FastTweenColor(motion->endRGBA, motion->beginRGBA, (float)(timer - fadeDuration) / (float)blendDuration);

        else if ((unsigned char)particle->gs_alpha == 0x48)
            particle->timer = 0;

        else
            particle->rgba = (particle->rgba & 0xFFFFFF) | ((timer * 15 / fadeDuration) << 24);

        if (FrameLoad > 1.0f)
            FastDecTimer(particle->timer);
        if (FastDecTimer(particle->timer))
            DeletePart(particle);
    }
}

int PartSpinInitialColorSource = 0x20202080;
int PartSpinInitialColorTarget = 0x20208080;
int PartSpinFinalColorSource = 0x1820c0c0;
int PartSpinFinalColorTarget = 0x182080c0;
float PartSpinInitialScale = 0.25f;
float PartSpinFinalScale = 1.25f;
int PartSpinMinLifetime = 0x14;
int PartSpinMaxLifetime = 0x1e;
int PartSpinAlternateInitialColorSource = 0x8002040;
int PartSpinAlternateInitialColorTarget = 0x8004040;
int PartSpinAlternateFinalColorSource = 0x10004040;
int PartSpinAlternateFinalColorTarget = 0x10002040;
float PartSpinAlternateInitialScale = 1.0f;
float PartSpinAlternateFinalScale = 3.0f;
int PartSpinAlternateMinLifetime = 0x19;
int PartSpinAlternateMaxLifetime = 0x23;
float PartSpinDeceleration = 48.0f;
float PartSpinVerticalSpeed = 1.0f;
// Unreferenced retail literal-pool words retained between the tuning values.
extern const unsigned int PartSpinLiteral00 __attribute__((section(".sdata"))) = 0x80000000;
float PartBeamFirstOffsetScale = 0.93f;
float PartBeamSecondOffsetScale = 0.929f;
extern const unsigned int PartSpinLiteral03 __attribute__((section(".sdata"))) = 0x0000005A;
float PartAnimatedOffsetScale = 140000.0f;
int PartAnimatedOffsetColor = 0x20FFFF20;
float PartAnimatedOffsetDistance = 0.0f;
unsigned char PartAnimatedOffsetRotationStep = 1;
float PartHeightCullScaleRate = 0.25f;
extern const unsigned int PartSpinLiteral09 __attribute__((section(".sdata"))) = 0x3E800000;
extern const unsigned int PartSpinLiteral10 __attribute__((section(".sdata"))) = 0x3F000000;
extern const unsigned int PartSpinLiteral11 __attribute__((section(".sdata"))) = 0x3F000000;
extern const unsigned int PartSpinLiteral12 __attribute__((section(".sdata"))) = 0x3F400000;
extern const unsigned int PartSpinLiteral13 __attribute__((section(".sdata"))) = 0x0000000A;

PartInstance *SpawnPart_012(Vec4 *position, Vec4 *velocity, unsigned char flags, float travelDistance)
{
    enum { PART_SPIN_CLASS = 12, PART_SPIN_ALTERNATE_TEXTURE = 24, PART_SPIN_GOLD_WEAPON_INDEX = 16, PART_SPIN_TEXTURE_BANK_SIZE = 8, PART_SPIN_BLEND_DEFAULT = 0x44, PART_SPIN_BLEND_ALTERNATE = 0x48 };
    Vec4 *source = position;
    PartInstance *particle = CreatePartEx(PART_SPIN_CLASS, 0);

    if (particle) {
        Part012 *motion = (Part012 *)particle->update;
        CopyVec4Inline(&particle->pos, source);
        CopyVec4Inline(&motion->vel, velocity);

        if (flags & PART_SPIN_ALTERNATE_SCALE) {
            float one = 1.0f;
            float zero = 0.0f;
            float scale = PartSpinAlternateInitialScale;
            float maxLifetime = (float)PartSpinAlternateMaxLifetime;
            float minLifetime = (float)PartSpinAlternateMinLifetime;

            particle->rgba = PartSpinAlternateInitialColorSource;
            particle->scale = scale * 210000.0f;
            particle->timer = FastFloatToInt(FastScaleBySpeed(MB_randRangeFloat(minLifetime, maxLifetime)));
            motion->initRGBA = FastTweenColor(PartSpinAlternateInitialColorSource, PartSpinAlternateInitialColorTarget, MB_randRangeFloat(zero, one));
            motion->finalRGBA = FastTweenColor(PartSpinAlternateFinalColorSource, PartSpinAlternateFinalColorTarget, MB_randRangeFloat(zero, one));

            unsigned char texture = *PartClassTexs[PART_SPIN_ALTERNATE_TEXTURE];
            particle->gs_alpha = PART_SPIN_BLEND_ALTERNATE;
            particle->tex = texture;
        }

        else {
            int textureBank = 0;
            float one = 1.0f;
            float zero = 0.0f;
            float scale = PartSpinInitialScale;
            float maxLifetime = (float)PartSpinMaxLifetime;
            float minLifetime = (float)PartSpinMinLifetime;

            particle->rgba = PartSpinInitialColorSource;
            particle->scale = scale * 210000.0f;
            particle->timer = FastFloatToInt(FastScaleBySpeed(MB_randRangeFloat(minLifetime, maxLifetime)));
            motion->initRGBA = FastTweenColor(PartSpinInitialColorSource, PartSpinInitialColorTarget, MB_randRangeFloat(zero, one));
            motion->finalRGBA = FastTweenColor(PartSpinFinalColorSource, PartSpinFinalColorTarget, MB_randRangeFloat(zero, one));

            if (flags & PART_SPIN_SIZE_BOOST) {
                textureBank = PART_SPIN_TEXTURE_BANK_SIZE;
                if (!GoldWeaponFlags[PART_SPIN_GOLD_WEAPON_INDEX])
                    textureBank = 0;
            }
            particle->tex = PartClassTexs[PART_SPIN_CLASS][MB_randInt(PART_SPIN_TEXTURE_BANK_SIZE) + textureBank];
            particle->gs_alpha = PART_SPIN_BLEND_DEFAULT;
        }

        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->rot = MB_randInt(0xFF);
        motion->rotSpeed = FastFloatToInt(MB_randRangeSigned(1.0f, 4.0f));
        motion->dist = travelDistance;
        motion->flags = flags;

        if (flags & PART_SPIN_SIZE_BOOST) {
            particle->timer = particle->timer * (GoldWeaponFlags[PART_SPIN_GOLD_WEAPON_INDEX] + 2) / 2;
            ReorderRGB(particle->rgba, GoldWeaponFlags[PART_SPIN_GOLD_WEAPON_INDEX]);
            ReorderRGB(motion->initRGBA, GoldWeaponFlags[PART_SPIN_GOLD_WEAPON_INDEX]);
            ReorderRGB(motion->finalRGBA, GoldWeaponFlags[PART_SPIN_GOLD_WEAPON_INDEX]);
        }
        motion->lifetime = (unsigned char)particle->timer;
    }

    return particle;
}


void UpdatePart_012(PartInstance *particle)
{
    Part012 *motion = (Part012 *)particle->update;
    float negativeSpeed;
    float endpointScale = 1.0f;
    float ratio;

    particle->rot += (unsigned char)motion->rotSpeed;
    if ((unsigned char)motion->flags & PART_SPIN_SIZE_BOOST)
        endpointScale = FastIntToFloat(PartSpinSizeBoost[0]) * 0.5f + endpointScale;
    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    negativeSpeed = -FastVec3Length2(&motion->vel);
    OrganicDelt(&motion->dist, &negativeSpeed, 0.0f, 0.0f, PartSpinDeceleration * frameTimeSq, negativeSpeed);
    FastVec3Normalize(&motion->vel, &motion->vel, -negativeSpeed);
    particle->pos.z += PartSpinVerticalSpeed * frameTime;
    ratio = FastIntToFloat(particle->timer) / FastIntToFloat((unsigned char)motion->lifetime);
    if ((unsigned char)motion->flags & PART_SPIN_ALTERNATE_SCALE) {
        float finalScale = PartSpinAlternateFinalScale * endpointScale;
        particle->scale = ((PartSpinAlternateInitialScale - finalScale) * ratio + finalScale) * 210000.0f;
    }

    else {
        float finalScale = PartSpinFinalScale * endpointScale;
        particle->scale = ((PartSpinInitialScale - finalScale) * ratio + finalScale) * 210000.0f;
    }
    particle->rgba = FastTweenColor(motion->finalRGBA, motion->initRGBA, ratio);
    if (particle->timer < FastScaleRoundInt(15)) {
        float remaining = FastIntToFloat(particle->timer);
        float fadeRatio = remaining / FastIntToFloat(FastScaleRoundInt(10));
        particle->rgba = FastTweenColor(particle->rgba & 0xFFFFFF, particle->rgba, fadeRatio);
    }
    if (particle->pos.x < 2.0f || particle->pos.x > 1021.0f || particle->pos.y < 2.0f || particle->pos.y > 1021.0f || particle->pos.z < 2.0f || particle->pos.z > 1021.0f || FastDecTimer(particle->timer) != 0)
        DeletePart(particle);

    else if (motion->dist < 0.01f)
        particle->timer--;
}

PartInstance *SpawnPart_013(Vec4 *position, int rotationSpeed, int color, float spread, float minScale, float maxScale, float zSpeed, float initialScale)
{
    PartInstance *particle = CreatePart(13);
    if (particle) {
        CopyVec4Inline(&particle->pos, position);
        Part013 *motion = (Part013 *)particle->update;
        particle->rgba = color;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->gs_alpha = 0x48;
        particle->scale = initialScale;
        particle->type = 0;
        particle->rot = 0;
        particle->tex = *PartClassTexs[13];
        particle->pos.x += MB_randRangeSigned(0.0f, spread);
        particle->pos.y += MB_randRangeSigned(0.0f, spread);
        particle->pos.z += MB_randRangeSigned(0.0f, spread);
        particle->timer = FastScaleRoundInt(10);
        motion->state = 0;
        if (MB_randInt(2))
            motion->rotDir = rotationSpeed;
        else
            motion->rotDir = -rotationSpeed;
        motion->rgb = color & 0xFFFFFF;
        motion->scale = MB_randRangeFloat(minScale, maxScale);
        motion->zSpeed = zSpeed;
    }
    return particle;
}

void UpdatePart_013(PartInstance *particle)
{
    enum { PART_SPIN_FADE_IN = 0, PART_SPIN_FADE_OUT = 1 };
    Part013 *motion = (Part013 *)particle->update;

    particle->rot += (unsigned char)motion->rotDir;
    particle->pos.z += motion->zSpeed;
    particle->scale *= motion->scale;
    if (motion->state == PART_SPIN_FADE_IN) {
        if (FastDecTimer(particle->timer)) {
            motion->state = PART_SPIN_FADE_OUT;
            particle->timer = FastScaleRoundInt(30);
            particle->rgba = motion->rgb | 0x7F000000;
        }

        else {
            int duration = FastScaleRoundInt(10);
            float scale = 96.0f / (float)FastScaleRoundInt(10);
            particle->rgba = ((FastFloatToInt((float)(duration - particle->timer) * scale) + 0x20) << 24) | motion->rgb;
        }
    }

    else {
        if (FastDecTimer(particle->timer)) {
            DeletePart(particle);
            return;
        }
        particle->rgba = (FastFloatToInt((float)particle->timer * (127.0f / (float)FastScaleRoundInt(30))) << 24) | motion->rgb;
    }
}

PartInstance *SpawnPart_014(int particleValue, MobyInstance *owner)
{
    enum { PART_NUMBER_TRAIL_CLASS = 14, PART_NUMBER_TRAIL_TEXTURE = 14, PART_NUMBER_TRAIL_BLEND = 0x48 };
    PartInstance *particle = CreatePart(PART_NUMBER_TRAIL_CLASS);
    if (particle) {
        Part014 *motion;
        CopyVec4Inline(&particle->pos, &owner->pos);
        particle->pos.x += MB_randRangeSigned(0.0f, 0.03f);
        particle->pos.y += MB_randRangeSigned(0.0f, 0.03f);
        particle->pos.z += MB_randRangeSigned(0.0f, 0.03f);
        particle->rgba = -1;
        particle->draw_dist = FastFloatToInt(4.0f) - 0x60;
        particle->type = 0;
        particle->gs_alpha = PART_NUMBER_TRAIL_BLEND;
        particle->scale = 29400.0f;
        particle->rot = MB_randInt(255);
        particle->tex = *PartClassTexs[PART_NUMBER_TRAIL_TEXTURE];
        particle->timer = FastScaleRoundInt(6);
        motion = (Part014 *)particle->update;
        motion->state = 1;
        motion->pMoby = owner;
        if (particleValue == 0)
            motion->rot = 0;
        else if (MB_randInt(2))
            motion->rot = particleValue;
        else
            motion->rot = -particleValue;
    }
    return particle;
}

void UpdatePart_014(PartInstance *particle)
{
    enum { PART_MOBY_ATTACHED = 0 };
    Part014 *motion = (Part014 *)particle->update;

    particle->rot += (unsigned char)motion->rot;
    if (motion->state == PART_MOBY_ATTACHED) {
        Vec4 *position = &particle->pos;
        Vec4 offset;
        CopyVec4Inline(position, &motion->pMoby->pos);
        FastSubVec3(&offset, &GameCamera.position, position);
        FastVec3Normalize(&offset, &offset, 0.01f);
        FastVec3Add(position, position, &offset);
    }

    else if (FastDecTimer(particle->timer))
        DeletePart(particle);

    else
        particle->rgba = (FastFloatToInt(particle->timer * (127.0f / FastScaleRoundInt(6))) << 24) | 0xFFFFFF;
}

PartInstance *SpawnPart_015(Vec4 *pos, Vec4 *vel, int beginRGBA, int endRGBA, float maxScale, int numFrames, int master, int useTex, int useGsAlpha)
{
    enum { PART_SHRINK_CLASS = 15, PART_SHRINK_TEXTURE = 15, PART_SHRINK_BLEND_NORMAL = 0x48, PART_DEFAULT_SLOT = -1 };
    PartInstance *particle;
    Part015 *motion;
    if (!numFrames)
        return 0;
    particle = CreatePart(PART_SHRINK_CLASS);
    if (particle) {
        CopyVec4Inline(&particle->pos, pos);
        particle->rgba = beginRGBA;
        particle->draw_dist = FastFloatToInt(4.0f) - 0x60;
        particle->gs_alpha = useGsAlpha != PART_DEFAULT_SLOT ? useGsAlpha : PART_SHRINK_BLEND_NORMAL;
        particle->type = 0;
        particle->scale = maxScale;
        particle->rot = rand();
        if (useTex == PART_DEFAULT_SLOT)
            particle->tex = *PartClassTexs[PART_SHRINK_TEXTURE];
        else
            particle->tex = useTex;
        motion = (Part015 *)particle->update;
        particle->timer = numFrames;
        motion->lifeSpan = numFrames;
        motion->maxScale = maxScale;
        motion->beginRGBA = beginRGBA;
        motion->endRGBA = endRGBA;
        motion->master = master;
        CopyVec4Inline(&motion->vel, vel);
    }
    return particle;
}

void UpdatePart_015(PartInstance *particle)
{
    Vec4 updatedPosition, spawnVelocity, randomDirection;
    Part015 *motion = (Part015 *)particle->update;
    Vec4 *position;
    float lifetimeSize, lifetimeOrSpeed;

    if (FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    position = &particle->pos;
    lifetimeSize = FastIntToFloat(particle->timer);
    lifetimeOrSpeed = FastIntToFloat(motion->lifeSpan);
    lifetimeSize *= motion->maxScale;
    lifetimeSize /= lifetimeOrSpeed;
    particle->scale = lifetimeSize;
    lifetimeSize = FastIntToFloat(particle->timer);
    particle->rgba = TweenColor(motion->endRGBA, motion->beginRGBA, lifetimeSize / FastIntToFloat(motion->lifeSpan));
    FastVec3Add(position, position, &motion->vel);
    motion->vel.z -= frameTimeSq * 14.6f;
    CopyVec4Inline(&updatedPosition, position);

    if (motion->master && (worldUpdateTime & 1)) {
        ClearVec4(&randomDirection);
        randomDirection.x = MB_randRangeFloat(-1.0f, 1.0f);
        randomDirection.y = MB_randRangeFloat(-1.0f, 1.0f);
        randomDirection.z = MB_randRangeFloat(-1.0f, 1.0f);
        CopyVec4(&spawnVelocity, &randomDirection);
        lifetimeOrSpeed = FastVec3Length2(&motion->vel);
        FastVec3Normalize(&spawnVelocity, &spawnVelocity, lifetimeOrSpeed * MB_randRangeFloat(0.15f, 0.25f));
        FastVec3Add(&spawnVelocity, &spawnVelocity, &motion->vel);
        FastVec3Scale(&spawnVelocity, &spawnVelocity, MB_randRangeFloat(0.75f, 0.95f));
        SpawnPart_015(position, &spawnVelocity, particle->rgba, motion->endRGBA, particle->scale, FastScaleRoundInt(MB_randRange(15, 30)), 0, (unsigned char)particle->tex, (unsigned char)particle->gs_alpha);
    }

    else
        FastVec3Scale(&motion->vel, &motion->vel, 0.96f);
}

PartInstance *SpawnPart_016(Vec4 *position, Vec4 *velocity, int startColor, int endColor, float scale, int lifetime, int kind)
{
    enum { PART_DEBRIS_CLASS = 16, PART_DEBRIS_BLEND = 0x44 };
    PartInstance *particle;
    Part016 *motion;

    if (lifetime == 0)
        return 0;
    if (FrameLoad > 0.9f && MB_randInt(3) == 0)
        return 0;
    if (FrameLoad > 0.95f && MB_randInt(2) == 0)
        return 0;
    if (FrameLoad > 1.0f && MB_randInt(1) == 0)
        return 0;

    particle = CreatePart(PART_DEBRIS_CLASS);
    if (particle) {
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = startColor;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->scale = scale;
        particle->gs_alpha = PART_DEBRIS_BLEND;
        particle->rot = rand();
        {
            unsigned char *textureTable = PartClassTexs[PART_DEBRIS_CLASS];
            particle->tex = *(kind != PART_DEBRIS_UPWARD_ACCELERATING ? textureTable + kind : textureTable);
        }
        motion = (Part016 *)particle->update;
        particle->timer = lifetime;
        motion->lifeSpan = lifetime;
        motion->maxScale = scale;
        motion->beginRGBA = startColor;
        motion->endRGBA = endColor;
        motion->partClass = kind;
        CopyVec4Inline(&motion->vel, velocity);
        motion->vel.w = position->z - 0.5f;
    }

    return particle;
}


void UpdatePart_016(PartInstance *particle)
{
    Vec4 savedPosition;
    float gravity[4] = {frameTimeSq * 4.8f, frameTimeSq * 24.5f, frameTimeSq * 9.8f, -(frameTimeSq * 0.24f)};
    Part016 *motion = (Part016 *)particle->update;
    int alpha, spawnLifetime, kind;
    float distanceOrSpawnScale;

    if (motion->partClass == PART_DEBRIS_UPWARD_ACCELERATING && FrameLoad > 0.95f)
        FastDecTimer(particle->timer);
    if (FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    {
        float remaining_lifetime_float = FastIntToFloat(particle->timer);
        particle->rgba = TweenColor(motion->endRGBA, motion->beginRGBA, remaining_lifetime_float / FastIntToFloat(motion->lifeSpan));
        alpha = particle->rgba >> 24;
        distanceOrSpawnScale = FastVec3Dist(&particle->pos, &GameCamera.position);
        if (particle->timer < FastScaleRoundInt(6))
            alpha = alpha * particle->timer / FastScaleRoundInt(6);
        if (distanceOrSpawnScale < 4.0f) {

            DeletePart(particle);
            return;
        }
        if (distanceOrSpawnScale < 8.0f)
            alpha = FastFloatToInt(FastIntToFloat(alpha) * (distanceOrSpawnScale - 4.0f) * 0.25f);

        particle->rgba = (alpha << 24) | (particle->rgba & 0xFFFFFF);

        FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
        kind = motion->partClass;
        motion->vel.z -= gravity[kind];
        CopyVec4Inline(&savedPosition, &particle->pos);

        if (particle->pos.z < motion->vel.w) {
            if (kind == PART_DEBRIS_SPAWN_ON_LANDING) {
                int spawnStartColor, spawnEndColor, minSpawnLifetime;
                spawnStartColor = TweenColor(0x7F000000, 0x7F182030, MB_randRangeFloat(0.25f, 1.0f));
                spawnEndColor = TweenColor(0, 0x5F5F5F, MB_randRangeFloat(0.5f, 1.0f));

                motion->vel.z = 0;
                distanceOrSpawnScale = MB_randRangeFloat(200000.0f, 300000.0f);
                minSpawnLifetime = FastScaleRoundInt(0x5A);
                spawnLifetime = MB_randRange(minSpawnLifetime, FastScaleRoundInt(0x96));
                SpawnPart_016(&particle->pos, &motion->vel, spawnStartColor, spawnEndColor, distanceOrSpawnScale, spawnLifetime, PART_DEBRIS_UPWARD_ACCELERATING);
            }

            DeletePart(particle);
        }

        else
            particle->rot++;
    }
}

void UpdatePart_017(PartInstance *part)
{
}

void SpawnPart_018(Vec4 *position, Mtx3 *rotation)
{
    PartInstance *particle = CreatePart(18);
    if (particle) {
        Part018 *motion = (Part018 *)particle->update;
        Vec4 transformedOffset, offset;
        Mtx4 basis;
        ZeroVec4Inline(&basis.v3);
        CopyVec4(&basis.v0, &rotation->v0);
        CopyVec4(&basis.v1, &rotation->v1);
        CopyVec4(&basis.v2, &rotation->v2);
        offset.x = MB_randRangeFloat(-0.1f, 0.1f);
        offset.y = MB_randRangeFloat(-0.3f, 0.3f);
        offset.z = MB_randRangeFloat(-0.3f, 0.3f);
        FastTransformVec4(&transformedOffset, &offset, &basis);
        FastVec3Add(&particle->pos, &transformedOffset, position);
        particle->rgba = 0x806040;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->gs_alpha = 0x48;
        particle->type = 0;
        particle->rot = rand();
        particle->tex = *PartClassTexs[18];
        motion->alpha = 0.08f;
        particle->scale = MB_randRangeFloat(27993.001953125f, 49980.0f);
        particle->timer = FastScaleRoundInt(210);
        motion->asign = 1.0f;
    }
}

void UpdatePart_018(PartInstance *particle)
{
    Part018 *motion = (Part018 *)particle->update;

    motion->alpha += transStepScale * 0.013f * motion->asign;
    if (motion->alpha <= 0.0f || FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }
    if (0.22f <= motion->alpha) {
        motion->asign = -motion->asign;
        motion->alpha = motion->alpha + transStepScale * 0.013f * motion->asign;
    }

    particle->scale += transStepScale * 8190.0f;
    particle->rgba = (particle->rgba & 0xFFFFFF) | (FastFloatToInt(motion->alpha * 255.0f) << 24);
    motion->rot += transStepScale * 0.012f;
    if (1.0f < motion->rot)
        motion->rot -= 1.0f;

    particle->rot = (int)(motion->rot * 255.0f);
    particle->pos.z -= 0.02f;
}

void SpawnPart_019(Vec4 *position, Vec4 *velocity)
{
    PartInstance *particle = CreatePart(19);
    if (particle) {
        int color = (MB_randInt(6) * 6 + 0x40) | 0x78404000;
        particle->rgba = color;
        *(int *)&particle->scale = color;
        particle->draw_dist = FastFloatToInt(2.0f) + 0x20;
        particle->gs_alpha = 0x48;
        particle->type = 3;
        particle->tex = *PartClassTexs[19];
        CopyVec4Inline(&particle->pos, position);
        CopyVec4Inline(&((PartLineMotion *)particle->update)->velocity, velocity);
        velocity = &((PartLineMotion *)particle->update)->velocity;
        PartLineMotion *motion = (PartLineMotion *)particle->update;
        FastSubVec3(&motion->origin, position, velocity);
        FastSubVec3(&motion->origin, &motion->origin, velocity);
        particle->pos.w = 0.09f;
        ((PartLineMotion *)particle->update)->origin.w = 0.5f;
    }
}

void FastVec3Add(Vec4 *out, Vec4 *first, Vec4 *second);
int FastDecTimer(short &timer);
void DeletePart(PartInstance *part);

void UpdatePart_019(PartInstance *part)
{
    FastVec3Add(&part->pos, &part->pos, &((PartLineMotion *)part->update)->velocity);
    FastVec3Add(&((PartLineMotion *)part->update)->origin, &((PartLineMotion *)part->update)->origin, &((PartLineMotion *)part->update)->velocity);

    part->rgba -= 6 << 24;
    *(int *)&part->scale = part->rgba;
    if (part->rgba < 0)
        DeletePart(part);
}

void UpdatePart_020(PartInstance *particle)
{
    Part020 *motion = (Part020 *)particle->update;
    Vec4 targetPosition, offset, rotatedOffset;
    Mtx4 basis;

    if (motion->offset != 0.0f) {
        float zero = 0.0f;
        CopyVec4(&basis.v0, &motion->rotmatrix->v0);
        CopyVec4(&basis.v1, &motion->rotmatrix->v1);
        CopyVec4(&basis.v2, &motion->rotmatrix->v2);
        offset.y = FastAngleCosF(motion->angle) * motion->offset;
        offset.z = FastAngleSinF(motion->angle) * motion->offset;
        offset.x = zero;
        offset.w = zero;
        FastTransformVec4(&rotatedOffset, &offset, &basis);
        FastSubVec3(&particle->pos, &particle->pos, &rotatedOffset);

        motion->vel += transStepScale * 0.06001f;
        MB_GetBonePos(motion->target, 0, &targetPosition);
        FastSubVec3(&offset, &targetPosition, &particle->pos);
        FastVec3Normalize(&offset, &offset, motion->vel);
        FastVec3Add(&particle->pos, &particle->pos, &offset);

        motion->angle = FastAddRots(motion->angle, transStepScale * 0.5235988f);
        motion->offset *= transStepScale * -0.10000002384185791f + 1.0f;
        offset.y = FastAngleCosF(motion->angle) * motion->offset;
        offset.z = FastAngleSinF(motion->angle) * motion->offset;
        offset.x = zero;
        offset.w = zero;
        FastTransformVec4(&rotatedOffset, &offset, &basis);
        FastVec3Add(&particle->pos, &particle->pos, &rotatedOffset);
        if (zero < MB_GetNormalizedMtxElem(&targetPosition, &motion->target->transform, &particle->pos, 1)) {
            DeletePart(particle);
            return;
        }
    }

    motion->alpha += transStepScale * 0.011f * motion->asign;
    if (motion->alpha <= 0.0f || FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    if (1.0f <= motion->alpha) {
        motion->asign = -motion->asign;
        motion->alpha += transStepScale * 0.011f * motion->asign;
    }

    particle->scale += transStepScale * -2940.0f;
    particle->rgba = (particle->rgba & 0xFFFFFF) | (FastFloatToInt(motion->alpha * 255.0f) << 24);

    motion->rot += transStepScale * 0.006f;
    if (1.0f < motion->rot)
        motion->rot -= 1.0f;

    particle->rot = (int)(motion->rot * 255.0f);
}

PartInstance *SpawnPart_021(Vec4 *position, Vec4 *velocity, int beginRGBA, int endRGBA, float maxScale, int lifetime, int master)
{
    enum { PART_BURST_CLASS = 21, PART_BURST_TEXTURE = 21, PART_BURST_BLEND_ADDITIVE = 0x48 };
    PartInstance *particle;
    Part021 *motion;
    if (!lifetime)
        return 0;
    particle = CreatePart(PART_BURST_CLASS);
    if (particle) {
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = beginRGBA;
        particle->draw_dist = FastFloatToInt(4.0f) - 0x60;
        particle->type = 0;
        particle->scale = maxScale;
        particle->gs_alpha = PART_BURST_BLEND_ADDITIVE;
        particle->rot = rand();
        particle->tex = *PartClassTexs[PART_BURST_TEXTURE];
        particle->timer = lifetime;
        motion = (Part021 *)particle->update;
        motion->lifeSpan = lifetime;
        motion->maxScale = maxScale;
        motion->beginRGBA = beginRGBA;
        motion->endRGBA = endRGBA;
        motion->master = master;
        CopyVec4Inline(&motion->vel, velocity);
    }
    return particle;
}

void UpdatePart_021(PartInstance *particle)
{
    Vec4 updatedPosition, spawnVelocity, randomDirection;
    Part021 *motion = (Part021 *)particle->update;
    Vec4 *position;
    float lifetimeSize, lifetimeOrSpeed;

    if (FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    position = &particle->pos;
    lifetimeSize = FastIntToFloat(particle->timer);
    lifetimeOrSpeed = FastIntToFloat(motion->lifeSpan);
    lifetimeSize *= motion->maxScale;
    lifetimeSize /= lifetimeOrSpeed;
    particle->scale = lifetimeSize;
    lifetimeSize = FastIntToFloat(particle->timer);
    particle->rgba = TweenColor(motion->endRGBA, motion->beginRGBA, lifetimeSize / FastIntToFloat(motion->lifeSpan));
    FastVec3Add(position, position, &motion->vel);
    motion->vel.z -= transStepScaleSq * 0.001f;
    CopyVec4Inline(&updatedPosition, position);

    if (motion->master && (worldUpdateTime & 1)) {
        ClearVec4(&randomDirection);
        randomDirection.x = MB_randRangeFloat(-1.0f, 1.0f);
        randomDirection.y = MB_randRangeFloat(-1.0f, 1.0f);
        randomDirection.z = MB_randRangeFloat(-1.0f, 1.0f);
        CopyVec4(&spawnVelocity, &randomDirection);
        lifetimeOrSpeed = FastVec3Length2(&motion->vel);
        FastVec3Normalize(&spawnVelocity, &spawnVelocity, lifetimeOrSpeed * MB_randRangeFloat(0.21f, 0.25f));
        FastVec3Add(&spawnVelocity, &spawnVelocity, &motion->vel);
        FastVec3Scale(&spawnVelocity, &spawnVelocity, MB_randRangeFloat(0.75f, 0.95f));
        SpawnPart_021(position, &spawnVelocity, particle->rgba, motion->endRGBA, particle->scale, FastScaleRoundInt(MB_randRange(15, 20)), 0);
    }

    else
        FastVec3Scale(&motion->vel, &motion->vel, 0.96f);
}

void SpawnPart_022(Vec4 *position, Vec4 *velocity, int startColor, int endColor, int lifetime, float targetScale)
{
    enum { PART_SHRINK_CLASS = 22, PART_SHRINK_TEXTURE = 22, PART_SHRINK_BLEND_NORMAL = 0x44 };
    PartInstance *particle = CreatePart(PART_SHRINK_CLASS);
    if (particle) {
        Part022 *motion = (Part022 *)particle->update;
        particle->rgba = startColor;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x70;
        particle->type = 0;
        particle->gs_alpha = PART_SHRINK_BLEND_NORMAL;
        particle->scale = targetScale * 0.2f;
        particle->rot = rand();
        particle->tex = *PartClassTexs[PART_SHRINK_TEXTURE];
        particle->timer = lifetime;
        motion->lifeSpan = lifetime;
        motion->dScale = (targetScale - particle->scale) / FastIntToFloat(lifetime);
        motion->beginRGBA = startColor;
        motion->endRGBA = endColor;
        CopyVec4Inline(&motion->vel, velocity);
        CopyVec4Inline(&particle->pos, position);
        motion->vel.w = frameTimeSq * 1.24f;
    }
}

PartInstance *SpawnPart_023(Vec4 *position, int spinRate, Vec4 *velocity, int color, float jitterScale, float minScaleMultiplier, float maxScaleMultiplier, float scale)
{
    enum { PART_JITTERED_FADE_CLASS = 23, PART_JITTERED_FADE_BLEND = 0x48, PART_JITTERED_FADE_INITIAL = 0 };
    PartInstance *particle = CreatePart(PART_JITTERED_FADE_CLASS);

    if (particle) {
        Part023 *motion;
        float zero;

        CopyVec4Inline(&particle->pos, position);
        particle->rgba = color | 0x20000000;
        zero = 0.0f;
        motion = (Part023 *)particle->update;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x70;
        particle->gs_alpha = PART_JITTERED_FADE_BLEND;
        particle->scale = scale;
        particle->type = 0;
        particle->rot = 0;
        particle->tex = *PartClassTexs[PART_JITTERED_FADE_CLASS];
        particle->pos.x += MB_randRangeSigned(zero, jitterScale);
        particle->pos.y += MB_randRangeSigned(zero, jitterScale);
        particle->pos.z += MB_randRangeSigned(zero, jitterScale);
        particle->timer = FastScaleRoundInt(10);
        motion->state = PART_JITTERED_FADE_INITIAL;
        motion->rgb = color;
        if (MB_randInt(2))
            motion->rotDir = FastFloatToInt(transStepScale * spinRate);

        else
            motion->rotDir = FastFloatToInt(-spinRate * transStepScale);

        motion->scale = MB_randRangeFloat(minScaleMultiplier, maxScaleMultiplier);
        CopyVec4Inline(&motion->vel, velocity);
    }

    return particle;
}


void UpdatePart_023(PartInstance *particle)
{
    Part023 *motion = (Part023 *)particle->update;
    float alphaFade;
    int phaseDuration;
    int alpha;

    particle->rot += (unsigned char)motion->rotDir;
    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    particle->scale *= (motion->scale - 1.0f) * transStepScale + 1.0f;
    if (motion->state == PART_PULSE_FADE_IN) {
        if (FastDecTimer(particle->timer)) {
            motion->state = PART_PULSE_FADE_OUT;
            particle->timer = FastScaleRoundInt(20);
            particle->rgba = motion->rgb | 0x7F000000;
        }

        else {
            phaseDuration = FastScaleRoundInt(10);
            alpha = FastFloatToInt((float)(phaseDuration - particle->timer) * (96.0f / (float)FastScaleRoundInt(10)));
            particle->rgba = ((alpha + 0x20) << 24) | motion->rgb;
        }
    }

    else if (motion->state == PART_PULSE_CUSTOM_FADE_OUT) {
        if (FastDecTimer(particle->timer))
            goto kill;
        alphaFade = FastIntToFloat(motion->initTimer);
        alpha = FastFloatToInt((float)motion->initAlpha * ((float)particle->timer / alphaFade) + 0.0f);
        particle->rgba = (alpha << 24) | (motion->rgb & 0xFFFFFF);
    }

    else if (motion->state == PART_PULSE_CUSTOM_FADE_IN) {
        FastDecTimer(particle->timer);
        alphaFade = FastIntToFloat(motion->initTimer - particle->timer);
        alphaFade = alphaFade / FastIntToFloat(FastScaleRoundInt(30));
        if (1.0f < alphaFade)
            alphaFade = 1.0f;
        alpha = FastFloatToInt((float)motion->initAlpha * alphaFade + 0.0f);
        particle->rgba = (alpha << 24) | (motion->rgb & 0xFFFFFF);
        if (motion->initTimer - particle->timer >= FastScaleRoundInt(30)) {
            phaseDuration = FastScaleRoundInt(30);
            motion->state = PART_PULSE_CUSTOM_FADE_OUT;
            motion->initTimer -= phaseDuration;
        }
    }

    else {
        if (FastDecTimer(particle->timer)) {
        kill:
            DeletePart(particle);
            return;
        }
        alpha = FastFloatToInt((float)particle->timer * (127.0f / (float)FastScaleRoundInt(20)));
        particle->rgba = (alpha << 24) | motion->rgb;
    }
}

void UpdatePart_024(PartInstance *particle)
{
    PartInstance *parent;
    Part024 *motion;
    float alpha;
    unsigned int rgb;

    if (!particle)
        return;

    parent = ((Part024 *)particle->update)->parent;
    motion = (Part024 *)particle->update;
    if (parent == 0 || ((unsigned char)parent->type & 0x80)) {
        DeletePart(particle);
        return;
    }

    CopyVec4Inline(&particle->pos, &parent->pos);
    particle->rot = parent->rot;
    particle->scale = parent->scale * motion->scalemul + motion->scaleadd;
    alpha = motion->alpha + motion->dalpha;
    motion->alpha = alpha;
    if (alpha < 0.0f) {
        motion->alpha = 0.0f;
        return;
    }
    if (1.0f < alpha)
        motion->alpha = 1.0f;

    rgb = particle->rgba & 0xFFFFFF;
    particle->rgba = rgb | (FastFloatToInt((FastIntToFloat((unsigned int)motion->parent->rgba >> 24) * (motion->alphamul * 0.00390625f) + motion->alpha) * 256.0f) << 24);
}

void SpawnPart_025(Vec4 *position, Vec4 *velocity, int flag)
{
    enum { PART_COLOR_FADE_CLASS = 25, PART_COLOR_FADE_TEXTURE = 25, PART_COLOR_FADE_BLEND_NORMAL = 0x48 };
    PartInstance *particle = CreatePart(PART_COLOR_FADE_CLASS);
    if (particle) {
        Part025 *motion = (Part025 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        if (flag == 0) {
            particle->rgba = Float_To_RGBA(1.0f, 1.0f, 1.0f, 0.6f);
            motion->r = 1.0f;
            motion->g = 1.0f;
            motion->b = 1.0f;
        } else {
            particle->rgba = Float_To_RGBA(1.0f, 1.0f, 1.0f, 0.6f);
            motion->r = -1.0f;
            motion->g = -1.0f;
            motion->b = -1.0f;
        }
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->gs_alpha = PART_COLOR_FADE_BLEND_NORMAL;
        particle->scale = MB_randRangeFloat(5000.0f, 30000.0f);
        particle->rot = 0;
        particle->tex = *PartClassTexs[PART_COLOR_FADE_TEXTURE];
        motion->alpha = 0.6f;
        particle->timer = FastScaleRoundInt(0x50);
        CopyVec4Inline(&motion->vel, velocity);
    }
}

void UpdatePart_025(PartInstance *particle)
{
    Vec4 nextPosition;
    Part025 *motion;
    float red, green, blue, timeScale;
    int reverseColors;
    if (particle == 0)
        return;

    motion = (Part025 *)particle->update;
    red = motion->r;
    reverseColors = 0;
    green = motion->g;
    blue = motion->b;
    if (red < 0.0f || green < 0.0f || blue < 0.0f) {
        red = -red;
        reverseColors = 1;
        green = -green;
        blue = -blue;
    }

    motion->alpha += transStepScale * 0.0f;
    particle->scale += transStepScale * -100.0f;
    FastVec3Add(&nextPosition, &particle->pos, &motion->vel);
    if (motion->vel.x != 0.0f || motion->vel.y != 0.0f || motion->vel.z != 0.0f) {
        if (CollLine(&particle->pos, &nextPosition, PART_COLOR_DECAY_COLLISION_FLAGS, Hero.moby, 0)) {
            CopyVec4(&particle->pos, &MemSlots.collisionPoint);
            FastVecZero(&motion->vel);
            particle->scale += particle->scale;
        }

        else {
            CopyVec4(&particle->pos, &nextPosition);
            if (motion->vel.w != 0.0f)
                motion->vel.z += motion->vel.w;

            else
                motion->vel.z += transStepScaleSq * -0.0063f;
        }
    }

    if (motion->alpha <= 0.0f || FastDecTimer(particle->timer) || particle->scale < 0.0f || nextPosition.x < 0.01f || nextPosition.y < 0.01f || nextPosition.z < 0.01f) {
        DeletePart(particle);
        return;
    }

    if (!reverseColors) {
        red += transStepScale * -0.01f;
        timeScale = transStepScale;
        if (red < 0.0f)
            red = 0.0f;
        green += timeScale * -0.03001f;
        if (green < 0.0f)
            green = 0.0f;
    }

    else {
        green += transStepScale * -0.01f;
        timeScale = transStepScale;
        if (green < 0.0f)
            green = 0.0f;
        red += timeScale * -0.03001f;
        if (red < 0.0f)
            red = 0.0f;
    }

    blue += timeScale * -0.05f;
    if (blue < 0.0f)
        blue = 0.0f;

    motion->alpha += timeScale * 0.0f;
    if (motion->alpha < 0.0f)
        motion->alpha = 0.0f;

    particle->rgba = Float_To_RGBA(red, green, blue, motion->alpha);

    if (reverseColors > 0) {
        motion->r = -red;
        motion->g = -green;
        motion->b = -blue;
    }

    else {
        motion->r = red;
        motion->g = green;
        motion->b = blue;
    }

    particle->rot--;
}

PartInstance *SpawnPart_026(MobyInstance *parent, int color, int lifetime, int joint, float scale)
{
    enum { PART_ATTACHED_CLASS = 26, PART_ATTACHED_TEXTURE = 26, PART_ATTACHED_BLEND_NORMAL = 0x48 };
    PartInstance *particle = CreatePart(PART_ATTACHED_CLASS);
    if (particle) {
        Part026 *motion = (Part026 *)particle->update;
        Vec4 sourcePosition;
        Vec4 offset;
        motion->parent = parent;
        motion->joint = joint;
        motion->alpha = color >> 24;
        motion->lifeSpan = lifetime;
        motion->timer = lifetime;
        if ((short)joint == -1) {
            CopyVec4Inline(&particle->pos, &parent->pos);
        } else {
            MB_GetBonePos(motion->parent, (short)joint, &sourcePosition);
            FastSubVec3(&offset, &GameCamera.position, &sourcePosition);
            FastVec3Normalize(&offset, &offset, 0.4f);
            FastVec3Add(&particle->pos, &sourcePosition, &offset);
        }
        particle->rot = rand();
        particle->rgba = color;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x70;
        particle->gs_alpha = PART_ATTACHED_BLEND_NORMAL;
        particle->type = 0;
        particle->scale = scale;
        particle->tex = *PartClassTexs[PART_ATTACHED_TEXTURE];
    }
    return particle;
}

void UpdatePart_026(PartInstance *particle)
{
    Part026 *motion;
    Vec4 sourcePosition;
    Vec4 offset;

    if (particle == 0)
        return;

    motion = (Part026 *)particle->update;
    if (FastDecTimer(motion->timer) || motion->parent == 0 || (signed char)motion->parent->state < 0) {
        DeletePart(particle);
        return;
    }
    if (motion->timer < motion->lifeSpan / 5)
        particle->rgba = (particle->rgba & 0xFFFFFF) + ((motion->alpha * motion->timer / (motion->lifeSpan / 3)) << 24);
    if (motion->joint == -1) {
        CopyVec4Inline(&particle->pos, &motion->parent->pos);
        return;
    }

    MB_GetBonePos(motion->parent, motion->joint, &sourcePosition);
    FastSubVec3(&offset, &GameCamera.position, &sourcePosition);
    FastVec3Normalize(&offset, &offset, 0.4f);
    FastVec3Add(&particle->pos, &sourcePosition, &offset);
}

PartInstance *SpawnPart_027(Vec4 *position, Vec4 *velocity, int color, int lifetime, float scale)
{
    enum { PART_SPARK_CLASS = 27, PART_SPARK_TEXTURE = 27, PART_SPARK_BLEND_ADDITIVE = 0x48 };
    PartInstance *particle = CreatePart(PART_SPARK_CLASS);
    if (particle) {
        Part027 *motion = (Part027 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        particle->rot = rand();
        particle->rgba = color;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->gs_alpha = PART_SPARK_BLEND_ADDITIVE;
        particle->scale = scale;
        particle->type = 0;
        particle->tex = *PartClassTexs[PART_SPARK_TEXTURE];
        motion->alpha = (signed char)((unsigned int)particle->rgba >> 24);
        CopyVec4Inline(&motion->vel, velocity);
        motion->timer = lifetime;
        motion->lifeSpan = lifetime;
    }
    return particle;
}

void UpdatePart_027(PartInstance *part)
{
    Part027 *fade = (Part027 *)part->update;

    FastVec3Add(&part->pos, &part->pos, &fade->vel);

    part->rgba = (part->rgba & 0xFFFFFF) + (((fade->alpha * fade->timer) / fade->lifeSpan) << 24);

    if (FastDecTimer(fade->timer) != 0)
        DeletePart(part);
}

void SpawnPart_028(Vec4 *position, Mtx4 *basis, float velocityScale)
{
    enum { PART_JITTERED_CLASS = 28, PART_JITTERED_BLEND = 0x48 };
    PartInstance *particle;
    Vec4 transformedOffset;
    Vec4 spawnOffset;
    Vec4 localVelocity;
    Mtx4 rotation;
    int red;
    int green;
    int blue;
    Part028 *motion;

    particle = CreatePart(PART_JITTERED_CLASS);
    if (particle) {
        motion = (Part028 *)particle->update;
        spawnOffset.x = MB_randRangeFloat(-0.03f, 0.03f);
        spawnOffset.y = MB_randRangeFloat(-0.03f, 0.03f);
        spawnOffset.z = 0.0f;
        if (basis) {
            FastMtx3x4Copy(&rotation, basis);
            FastTransformVec4(&transformedOffset, &spawnOffset, &rotation);
            FastVec3Add(&particle->pos, &transformedOffset, position);
        }

        else
            FastVec3Add(&particle->pos, &spawnOffset, position);

        particle->pos.z -= 0.05f;
        red = rand() % 0x60;
        if (!red)
            red = 1;
        green = rand() % red % 64;
        if (!green)
            green = 1;
        blue = rand() % green % 0x30;
        particle->rgba = (red + 0x8F) | ((green + 0x8F) << 8) | ((blue + 0x6F) << 16);
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->gs_alpha = PART_JITTERED_BLEND;
        particle->type = 0;
        particle->rot = 0;
        particle->tex = *PartClassTexs[PART_JITTERED_CLASS];
        motion->alpha = MB_randRangeFloat(0.0f, 0.0223456f) + 0.00001f;
        particle->scale = MB_randRangeFloat(10080.0f, 19950.0f);
        motion->rot = 0.0f;
        particle->timer = FastScaleRoundInt(0xFC);
        motion->asign = 1.0f;
        ZeroVec4Inline(&localVelocity);
        if (basis) {
            localVelocity.x = velocityScale;
            localVelocity.z = -0.0025f;
            FastVecMtx3Mult(&motion->vel, &localVelocity, basis);
        }

        else {
            motion->vel.x = MB_randRangeFloat(-velocityScale, velocityScale);
            motion->vel.y = MB_randRangeFloat(-velocityScale, velocityScale);
            motion->vel.z = -0.0025f;
        }
    }
}


void UpdatePart_028(PartInstance *particle)
{
    Part028 *motion = (Part028 *)particle->update;
    float direction = motion->asign;
    float alphaBeforeReversal;
    float timeScale;

    if (0.0f < direction)
        motion->alpha += transStepScale * 0.007f * direction;

    else if (0.03f < motion->alpha)
        motion->alpha = motion->alpha + transStepScale * 0.007f * direction;

    else {
        timeScale = transStepScale;
        motion->alpha = motion->alpha + timeScale * 0.007f * direction * 0.2f;
        particle->scale += timeScale * 5460.0f;
    }

    if (motion->alpha <= 0.0244f || FastDecTimer(particle->timer) != 0) {
        DeletePart(particle);
        return;
    }

    alphaBeforeReversal = motion->alpha;
    if (0.12f <= alphaBeforeReversal) {
        motion->asign = -motion->asign;
        motion->alpha = alphaBeforeReversal + transStepScale * 0.007f * motion->asign;
    }

    particle->scale += transStepScale * 5460.0f;
    particle->rgba = (particle->rgba & 0xFFFFFF) | (FastFloatToInt(motion->alpha * 255.0f) << 24);
    motion->rot += transStepScale * 0.002f;
    if (1.0f < motion->rot)
        motion->rot -= 1.0f;
    particle->rot = (int)(motion->rot * 255.0f);
    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_00283400);

void UpdatePart_029(PartInstance *particle)
{
    Part029Attachment *motion;
    float alphaThreshold;
    Vec4 attachmentPosition;
    Vec4 cameraOffset;

    if (particle == 0)
        return;

    motion = (Part029Attachment *)particle->update;
    if (FastDecTimer(particle->timer) || motion->parent == 0 || (signed char)motion->parent->state < 0)
        goto kill;

    motion->textureFrame = (motion->textureFrame + 1) & PART_ATTACHMENT_FRAME_MASK;
    if (particle->scale < 159600.0f) {
        particle->scale += transStepScale * 3989.99976f;
        if (159600.0f < particle->scale)
            particle->scale = 159600.0f;
    }

    else if (159600.0f < particle->scale) {
        particle->scale -= transStepScale * 15959.999f;
        if (particle->scale < 159600.0f)
            particle->scale = 159600.0f;
    }

    motion->rot += transStepScale * 0.001f;
    particle->rot = FastFloatToInt(motion->rot * 255.0f);
    particle->tex = PartClassTexs[PART_TEXTURE_ATTACHMENT_PULSE][motion->textureFrame];
    if (particle->scale <= 159600.0f || 0.0f < motion->alphaStep)
        motion->alpha += motion->alphaStep;
    {
        float alpha;
        if (particle->scale <= 159600.0f) {
            alpha = motion->alpha;
            alphaThreshold = 0.3f;
        }

        else {
            alpha = motion->alpha;
            alphaThreshold = 0.15f;
        }
        if (!(alphaThreshold < alpha)) {
            if (alpha < 0.0f) {
            kill:
                DeletePart(particle);
                return;
            }
        }

        else {
            motion->alphaStep = -motion->alphaStep;
            motion->alpha = alpha + motion->alphaStep;
        }
    }

    particle->rgba = (particle->rgba & 0xFFFFFF) + (FastFloatToInt(motion->alpha * 256.0f) << 24);
    motion->cameraOffset += (1.0f - motion->cameraOffset) * (transStepScale * 0.175f);
    if (motion->bone != -1) {
        MB_GetBonePos(motion->parent, motion->bone, &attachmentPosition);
        FastSubVec3(&cameraOffset, &GameCamera.position, &attachmentPosition);
        FastVec3Normalize(&cameraOffset, &cameraOffset, motion->cameraOffset);
        FastVec3Add(&particle->pos, &attachmentPosition, &cameraOffset);
    }
}

void UpdatePart_030(PartInstance *particle)
{
    Vec4 nextPosition, displacement, acceleration, projectedPosition;
    Part030 *motion = (Part030 *)particle->update;

    if (!(motion->type & PART_LINK_FIXED)) {
        PartInstance *linkedParticle = motion->next;
        Part030 *linkedMotion = 0;
        float linkRank = 2.0f, velocityScale;
        if (linkedParticle)
            linkedMotion = (Part030 *)linkedParticle->update;

        FastVecZero(&acceleration);
        velocityScale = 0.15f;
        if (motion->grounded == 0 && linkedParticle != 0 && !((*(long long *)&linkedMotion->ground) & PART_LINK_BLOCKED_MASK)) {
            float squaredRank;
            float linkStrength = 0.2f, rankStep = 1.0f, gainDecay = 0.999f;
            do {
                squaredRank = linkRank * linkRank;
                FastSubVec3(&nextPosition, &linkedParticle->pos, &particle->pos);
                linkRank += rankStep;
                velocityScale *= gainDecay;
                FastVec3Normalize(&nextPosition, &nextPosition, linkStrength / squaredRank);
                FastVec3Add(&acceleration, &acceleration, &nextPosition);
                linkedParticle = linkedMotion->next;
                if (linkedParticle)
                    linkedMotion = (Part030 *)linkedParticle->update;
                if (!linkedParticle)
                    break;
            } while (!((*(long long *)&linkedMotion->ground) & PART_LINK_BLOCKED_MASK));
        }

        velocityScale = (0.15f - velocityScale) + 1.07f;
        if (linkedMotion == 0 || linkedMotion->grounded == 0)
            FastVec3Add(&motion->vel, &motion->vel, &acceleration);

        else
            FastVec3Scale(&motion->vel, &motion->vel, 0.5f);

        if (motion->next)
            FastVec3Scale(&motion->vel, &motion->vel, velocityScale);

        else
            FastVec3Scale(&motion->vel, &motion->vel, 0.97f);

        motion->vel.z -= transStepScaleSq * 0.02f;
        FastVec3Add(&nextPosition, &particle->pos, &motion->vel);
    }

    else
        CopyVec4Inline(&nextPosition, &particle->pos);

    if (motion->prev) {
        FastSubVec3(&acceleration, &nextPosition, &motion->prev->pos);
        if (0.1f < FastAbsF(FastVec3Length2(&acceleration) - 0.15f)) {
            FastVec3Normalize(&acceleration, &acceleration, 0.15f);
            FastVec3Add(&nextPosition, &acceleration, &motion->prev->pos);
        }
        if (CollSphere(&nextPosition, 0, 0, 0.15f)) {
            if (motion->grounded == 0)
                CopyVec4Inline(&nextPosition, &MemSlots.collisionPush);

            else
                CopyVec4Inline(&nextPosition, &particle->pos);
            motion->grounded = 1;
        }

        else
            motion->grounded = 0;

        FastSubVec3(&acceleration, &motion->prev->pos, &GameCamera.position);
        FastTransformVec4(&acceleration, &acceleration, &GameCamera.mtx3);
        FastVec3Scale(&acceleration, &acceleration, 1.0f / acceleration.w);
        FastSubVec3(&projectedPosition, &nextPosition, &GameCamera.position);
        FastTransformVec4(&projectedPosition, &projectedPosition, &GameCamera.mtx3);
        FastVec3Scale(&projectedPosition, &projectedPosition, 1.0f / projectedPosition.w);
        FastSubVec3(&acceleration, &acceleration, &projectedPosition);
        particle->rot = FastFloatToInt(FastArcTan(acceleration.x, acceleration.y) * 128.0f / 3.1415927f) - 0x20;

        if (motion->grounded) {
            FastVec3NormalizeFrom(&motion->vel, &motion->vel, &MemSlots.collisionNormal);
            FastVec3Scale(&motion->vel, &motion->vel, 0.95f);
        }

        else {
            FastSubVec3(&displacement, &nextPosition, &particle->pos);
            FastVec3Add(&motion->vel, &motion->vel, &displacement);
            FastVec3Scale(&motion->vel, &motion->vel, 0.5f);
        }
        FastSubVec3(&displacement, &nextPosition, &particle->pos);
        FastVec3Add(&motion->vel, &motion->vel, &displacement);
        FastVec3Scale(&motion->vel, &motion->vel, 0.5f);
    }

    CopyVec4Inline(&particle->pos, &nextPosition);

    if (motion->type & PART_LINK_FADING) {
        int fadedAlpha = ((unsigned int)particle->rgba >> 24) - 2;
        if (fadedAlpha > 0)
            particle->rgba = (particle->rgba & 0xFFFFFF) | (fadedAlpha << 24);

        else if (motion->next == 0) {
            if (motion->prev)
                ((Part030 *)motion->prev->update)->next = 0;
            DeletePart(particle);
        }
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_00283BE0);

void UpdatePart_031(PartInstance *particle)
{
    Vec4 offset[1];
    Vec4 position;
    MobyInstance *target = ((Part031TwoPoint *)particle->update)->attachment.target;
    if (target == 0 || target->state == 0xFE || target->state == 0xFD || FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    FastSubVec3(&position, &((Part031TwoPoint *)particle->update)->attachment.target->pos, &particle->pos);
    CopyVec4(offset, &position);
    FastVec3Scale(offset, offset, (PartBeamFirstOffsetScale - 1.0f) * transStepScale + 1.0f);
    FastVec3Add(&position, offset, &((Part031TwoPoint *)particle->update)->attachment.target->pos);
    CopyVec4(&particle->pos, &position);
    FastSubVec3(&position, &((Part031TwoPoint *)particle->update)->attachment.target->pos, &((Part031TwoPoint *)particle->update)->end);
    CopyVec4(offset, &position);
    FastVec3Scale(offset, offset, (PartBeamSecondOffsetScale - 1.0f) * transStepScale + 1.0f);
    FastVec3Add(&position, offset, &((Part031TwoPoint *)particle->update)->attachment.target->pos);
    CopyVec4(&((Part031TwoPoint *)particle->update)->end, &position);

    if (FastVec3Dist(&particle->pos, &((Part031TwoPoint *)particle->update)->end) < 0.1f || FastVec3Dist(&particle->pos, &((Part031TwoPoint *)particle->update)->attachment.target->pos) < 1.0f)
        DeletePart(particle);
}

PartInstance *SpawnPart_032(MobyInstance *parent)
{
    enum { PART_BOUND_CLASS = 32, PART_BOUND_TEXTURE = 8, PART_BOUND_BLEND_NORMAL = 0x48 };
    PartInstance *particle = CreatePart(PART_BOUND_CLASS);
    if (particle) {
        Part032 *motion = (Part032 *)particle->update;
        motion->parent = parent;
        motion->alpha = 0.0f;
        motion->dalpha = transStepScale * 0.016f;
        motion->rot = MB_randRangeFloat(motion->alpha, 1.0f);
        motion->r = 1.0f;
        motion->g = 1.0f;
        motion->b = 1.0f;
        CopyVec4Inline(&particle->pos, &parent->pos);
        particle->rgba = Float_To_RGBA(1.0f, 1.0f, 1.0f, motion->alpha);
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->gs_alpha = PART_BOUND_BLEND_NORMAL;
        particle->scale = MB_randRangeFloat(50000.0f, 50000.0f);
        particle->rot = FastFloatToInt(motion->rot * 255.0f);
        particle->tex = *PartClassTexs[PART_BOUND_TEXTURE];
    }
    return particle;
}

void UpdatePart_032(PartInstance *particle)
{
    Part032 *motion;
    MobyInstance *parent;

    if (particle == 0)
        return;

    motion = (Part032 *)particle->update;
    parent = motion->parent;
    if (parent == 0 || (parent->state & 0xF0) == 0xF0)
        goto kill;

    CopyVec4Inline(&particle->pos, &parent->pos);
    motion->alpha += motion->dalpha;
    if (motion->alpha < 0.0f) {
    kill:
        DeletePart(particle);
        return;
    }
    if (0.6f < motion->alpha) {
        motion->dalpha = -motion->dalpha;
        motion->alpha += motion->dalpha;
    }

    motion->r += transStepScale * -0.0174f;
    if (motion->r < 0.0f)
        motion->r = 0.0f;
    motion->g += transStepScale * -0.01446f;
    if (motion->g < 0.0f)
        motion->g = 0.0f;
    motion->b += transStepScale * -0.0015f;
    if (motion->b < 0.0f)
        motion->b = 0.0f;
    {
        int packedColor = Float_To_RGBA(motion->r, motion->g, motion->b, motion->alpha);
        float phaseIncrement = transStepScale * 0.0011f;
        particle->rgba = packedColor;
        motion->rot += phaseIncrement;
    }
    if (1.0f < motion->rot)
        motion->rot -= 1.0f;

    particle->rot = FastFloatToInt(motion->rot * 255.0f);
    particle->scale = motion->parent->scale * 100000.0f * 30.0f + 50000.0f;
}

int FastDecTimer(short &timer);
void DeletePart(PartInstance *part);

void UpdatePart_033(PartInstance *part)
{
    if (FastDecTimer(part->timer))
        DeletePart(part);
}

PartInstance *SpawnPart_034(Vec4 *position, Vec3 *velocity, float idealScale, float waterHeight)
{
    enum { PART_WATER_SWIRL_CLASS = 34, PART_WATER_SWIRL_BLEND = 0x44 };
    PartInstance *particle = CreatePart(PART_WATER_SWIRL_CLASS);

    if (particle) {
        Part034 *motion = (Part034 *)particle->update;
        int minLifetime;

        particle->rgba = 0x88A0A0A0;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->gs_alpha = PART_WATER_SWIRL_BLEND;
        motion->idealScale = MB_randRangeFloat(0.75f, 1.25f) * idealScale;
        particle->scale = 5250.0f;
        particle->rot = MB_randRange(-10, 10) - 0x80;
        particle->tex = *PartClassTexs[PART_WATER_SWIRL_CLASS];
        minLifetime = FastScaleRoundInt(70);
        particle->timer = MB_randRange(minLifetime, FastScaleRoundInt(140));

        if (waterHeight == -1.0f) {
            HeroState *hero = &Hero;
            if (hero->state == HERO_STATE_SLIDE)
                motion->waterHeight = hero->position.z + 0.4f;

            else
                motion->waterHeight = hero->waterHeight;
        }

        else
            motion->waterHeight = waterHeight;

        motion->t = MB_randRot();
        motion->dt = MB_randRangeFloat(frameTime * 1.7453293f, frameTime * 6.981317f);
        motion->waveSpeed = MB_randRangeFloat(frameTime * 0.5f, frameTime * 1.4f);
        motion->velx = velocity->x;
        motion->vely = velocity->y;
        motion->velz = velocity->z;
        CopyVec4Inline(&particle->pos, position);
    }

    return particle;
}


void UpdatePart_034(PartInstance *particle)
{
    Part034 *motion = (Part034 *)particle->update;
    Vec4 velocity;
    float length;
    float cameraAngle;
    float wave;

    if (FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    if (particle->pos.z > motion->waterHeight) {
        motion->velz = 0.0f;
        if (particle->timer > FastScaleRoundInt(PART_WATER_FADE_FRAMES) - 2)
            particle->timer = FastScaleRoundInt(PART_WATER_FADE_FRAMES) - 2;
    }
    if (motion->waterHeight < particle->pos.z + frameTime * 1.3f * 40.0f) {
        if (MB_randInt(20) == 0) {
            if (particle->timer > FastScaleRoundInt(PART_WATER_FADE_FRAMES) - 2)
                particle->timer = FastScaleRoundInt(PART_WATER_FADE_FRAMES) - 2;
        }
    }
    if (particle->timer < FastScaleRoundInt(PART_WATER_FADE_FRAMES)) {
        int alpha = (unsigned int)particle->rgba >> 24;
        particle->rgba = ((alpha * (int)particle->timer / FastScaleRoundInt(PART_WATER_FADE_FRAMES)) << 24) | (particle->rgba & 0xFFFFFF);
    }

    particle->scale += transStepScale * 840.00006103515625f;
    if (motion->idealScale < particle->scale)
        particle->scale = motion->idealScale;

    velocity.x = motion->velx;
    velocity.y = motion->vely;
    velocity.z = motion->velz;
    length = FastVec3Length(&velocity.x);
    FastVec3RSqrtScale(&velocity, &velocity, transStepScale * -0.029999971389770508f * length + length);
    FastVec3Add(&particle->pos, &particle->pos, &velocity);
    Delt(velocity.z, frameTime * 1.3f, frameTimeSq * 5.0f);
    motion->velx = velocity.x;
    motion->vely = velocity.y;
    motion->velz = velocity.z;
    motion->t = FastAddRots(motion->t, motion->dt);
    cameraAngle = FastAddRots(GameCamera.rot.z, 1.5707963705062866f);
    wave = FastAngleCosF(motion->t) * motion->waveSpeed;
    velocity.x = FastAngleSinF(cameraAngle) * wave;
    velocity.y = FastAngleCosF(cameraAngle) * wave;
    velocity.z = 0.0f;
    FastVec3Add(&particle->pos, &particle->pos, &velocity);
}

void SpawnPart_035(Vec4 *position, Vec4 *velocity, int type, int timer)
{
    enum { PART_DEBRIS_CHUNK_CLASS = 35, PART_DEBRIS_CHUNK_TEXTURE = 35, PART_DEBRIS_CHUNK_RGBA = 0x80808080 };
    PartInstance *particle = CreatePart(PART_DEBRIS_CHUNK_CLASS);
    if (particle) {
        Part035 *motion;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = PART_DEBRIS_CHUNK_RGBA;
        particle->draw_dist = FastFloatToInt(2.0f) + 0x10;
        particle->type = 0;
        particle->gs_alpha = 0x44;
        particle->scale = MB_randRangeFloat(10500.0f, 16800.0f);
        particle->tex = *PartClassTexs[PART_DEBRIS_CHUNK_TEXTURE];
        motion = (Part035 *)particle->update;
        CopyVec4Inline(&motion->vel, velocity);
        motion->timer = timer;
        motion->type = type;
        motion->spawn_height = particle->pos.z;
        if (type == 2)
            motion->spawn_height = 0.0f;
        motion->gravity = MB_randRangeFloat(frameTimeSq * 10.5f, frameTimeSq * 18.0f);
    }
}

void UpdatePart_035(PartInstance *particle)
{
    Part035 *motion = (Part035 *)particle->update;
    int mode = motion->type;
    Vec4 nextPosition;
    Vec4 *position;

    if (mode == PART_BALLISTIC_NO_CONTACT)
        FastVec3Add(&particle->pos, &particle->pos, &motion->vel);

    else if (mode == PART_BALLISTIC_LINE_CONTACT) {
        position = &particle->pos;
        FastVec3Add(&nextPosition, position, &motion->vel);
        if (CollLine(position, &nextPosition, PART_COLOR_DECAY_COLLISION_FLAGS, 0, 0)) {
            if (CollHotspot() == 0)
                SpawnPart_045(&CollOutput.ip, 0, -1, 0.2f, 5250.0f);
            DeletePart(particle);
            return;
        }
        CopyVec4Inline(position, &nextPosition);
    }

    else if (mode == PART_BALLISTIC_WATER_CONTACT) {
        float waterHeight;
        position = &particle->pos;
        FastVec3Add(position, position, &motion->vel);
        waterHeight = Hero.waterHeight;
        if (particle->pos.z < waterHeight) {
            particle->pos.z = waterHeight;
            SpawnPart_045(position, 0, -1, 0.2f, 5250.0f);
            DeletePart(particle);
            return;
        }
    }

    else {
        position = &particle->pos;
        FastVec3Add(&nextPosition, position, &motion->vel);
        if (CollLine(position, &nextPosition, PART_COLOR_DECAY_COLLISION_FLAGS, 0, 0)) {
            if (CollHotspot() != 0) {
                COLLOUTPUT *collision = &CollOutput;
                collision->ip.z += 0.05f;
                SpawnPart_066(&collision->ip, -1, 0.25f, 3150.0f);
            }
            DeletePart(particle);
            return;
        }
        CopyVec4Inline(position, &nextPosition);
    }

    motion->vel.z -= motion->gravity;
    particle->rot += 2;
    motion->timer--;
    if (motion->timer <= 0 || particle->pos.z < motion->spawn_height) {
        particle->rgba += 0xF0000000;
        if (particle->rgba < 0)
            DeletePart(particle);
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_002848F0);

void UpdatePart_036(PartInstance *particle)
{
    Vec4 offset;
    Part036 *motion;
    float cosine;

    FastSubVec3(&offset, &GameCamera.position, &((Part036 *)particle->update)->pos);
    motion = (Part036 *)particle->update;
    if (1.0f < FastVec3Length2(&offset))
        FastVec3Normalize(&offset, &offset, 0.25f);

    else
        FastVec3Scale(&offset, &offset, 0.25f);

    FastVec3Add(&particle->pos, &motion->pos, &offset);
    motion->ang = FastAddRots(motion->ang, motion->pos.w);
    cosine = FastAngleCosF(motion->ang);
    if (FastDecTimer(particle->timer) && (cosine < motion->thresh || cosine < -0.9f))
        goto kill;
    if (*motion->pLightOn == 0) {
    kill:
        *motion->pLightOn = 0;
        DeletePart(particle);
        return;
    }

    if (motion->thresh < cosine)
        particle->rgba = TweenColor(0, motion->rgba, (cosine - motion->thresh) / (1.0f - motion->thresh));

    else
        particle->rgba = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_00284A58);

void UpdatePart_037(PartInstance *particle)
{
    Vec4 offset;
    Part037 *motion = (Part037 *)particle->update;
    int peakTicks, distanceFromPeak;

    if (FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    FastSubVec3(&offset, &GameCamera.position, &motion->pos);
    if (5.0f < FastVec3Length2(&offset))
        FastVec3Normalize(&offset, &offset, 1.25f);

    else
        FastVec3Scale(&offset, &offset, 0.25f);
    FastVec3Add(&particle->pos, &motion->pos, &offset);
    peakTicks = motion->thresh;
    distanceFromPeak = particle->timer - peakTicks;
    distanceFromPeak = distanceFromPeak < 0 ? -distanceFromPeak : distanceFromPeak;
    particle->rgba = TweenColor(0, motion->rgba, (float)(peakTicks - distanceFromPeak) / (float)peakTicks);
}

void UpdatePart_038(PartInstance *particle)
{
    Part038 *motion = (Part038 *)particle->update;
    float zero, alpha, clampedAlpha;

    if (FastDecTimer(particle->timer))
        goto kill;

    particle->scale += motion->scale_delta;
    particle->rot++;
    zero = 0.0f;
    alpha = motion->alpha - transStepScale * 0.01f;
    motion->alpha = alpha;
    clampedAlpha = zero;
    if (!(alpha < zero))
        clampedAlpha = alpha;
    motion->alpha = clampedAlpha;
    particle->rgba &= 0xFFFFFF;
    particle->rgba |= FastFloatToInt(motion->alpha * 255.0f) << 24;
    if (motion->alpha <= zero) {
    kill:
        DeletePart(particle);
        return;
    }

    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    FastVec3Scale(&motion->vel, &motion->vel, transStepScale * -0.019999981f + 1.0f);
}

void UpdatePart_039(PartInstance *particle)
{
    Vec4 offset;
    Part039 *motion = (Part039 *)particle->update;
    particle->scale = PartAnimatedOffsetScale;
    particle->rgba = PartAnimatedOffsetColor;
    particle->rot += PartAnimatedOffsetRotationStep;
    FastSubVec3(&offset, &motion->pMoby->pos, &GameCamera.position);
    FastVec3Normalize(&offset, &offset, PartAnimatedOffsetDistance);
    FastVec3Add(&particle->pos, &motion->pMoby->pos, &offset);
    particle->tex = PartClassTexs[PART_TEXTURE_ANIMATED_OFFSET][FastFloatToInt((float)(motion->texIdx / 2))];
    motion->texIdx++;
    if (motion->texIdx >= 31)
        motion->texIdx = 0;
    if (particle->timer == 0)
        DeletePart(particle);
}

PartInstance *SpawnPart_040(Vec4 *position, Vec4 *velocity, unsigned char flags, MobyInstance *owner)
{
    enum { PART_SPLITTING_RESPONSE_CLASS = 40, PART_SPLITTING_RESPONSE_BLEND = 0x44, PART_SPLITTING_RESPONSE_CHILD_LIMIT = 5 };
    PartInstance *particle = CreatePart(PART_SPLITTING_RESPONSE_CLASS);

    if (particle) {
        Part040 *motion = (Part040 *)particle->update;
        float rotationPhase;
        int randomValue;

        CopyVec4Inline(&particle->pos, position);
        CopyVec4Inline(&motion->vel, velocity);
        particle->rgba = Float_To_RGBA(0.7f, 0.7f, 0.7f, 0.08f);
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->gs_alpha = PART_SPLITTING_RESPONSE_BLEND;
        rotationPhase = MB_randRot();
        motion->rot = rotationPhase;
        particle->rot = (int)(rotationPhase * 256.0f);
        particle->tex = PartClassTexs[PART_TEXTURE_SPLITTING][rand() & 7];
        motion->flags = flags;
        motion->timer = 0;
        motion->posttimer = 0;

        if (flags < PART_SPLITTING_RESPONSE_CHILD_LIMIT) {
            int baseLifetime;
            int lifetimeRange;

            particle->scale = MB_randRangeFloat(7000.0f, 10000.0f);
            randomValue = rand();
            baseLifetime = (int)(8.0f / (transStepScale * 0.443f));
            lifetimeRange = baseLifetime * 6 / 7;
            particle->timer = baseLifetime - randomValue % lifetimeRange;
        }

        else {
            particle->scale = 10000.0f;
            particle->timer = (int)(8.0f / (transStepScale * 0.443f));
        }
        motion->parent = owner;
    }

    return particle;
}


void UpdatePart_040(PartInstance *particle)
{
    Vec4 nextPosition;
    Vec4 probeStart;
    COLL_DAM_IN damage;
    Vec4 collisionOffset;
    Part040 *motion;
    PartInstance *spawnedParticle;
    unsigned char *textureFrames;
    unsigned char motionFlags;
    int rotationFlags;
    long long hitCollision;
    int age, collisionFlags, frameDivisor, dampingAge;
    COLL_DAM_IN *damageInput;
    MobyInstance *owner;
    Vec4 *start, *end;
    float factor, rotationSign, alpha;

    motion = (Part040 *)particle->update;
    if (particle->timer != 0 && FastDecTimer(particle->timer) != 0) {
        float positionSpread, minVelocityScale, maxVelocityScale, velocitySpread, zeroVelocity, minPositionSpread;
        motion->flags |= PART_SPLIT_FADING | PART_SPLIT_CHILD;
        minVelocityScale = 0.5f;
        positionSpread = particle->scale / 900000.0f;
        maxVelocityScale = 0.7f;
        velocitySpread = 0.2f;
        particle->scale = particle->scale * 0.8f;
        zeroVelocity = 0.0f;
        factor = MB_randRangeFloat(minVelocityScale, maxVelocityScale);
        minPositionSpread = -positionSpread;
        FastVec3Scale(&nextPosition, &motion->vel, factor);
        probeStart.x = particle->pos.x + MB_randRangeFloat(minPositionSpread, positionSpread);
        probeStart.y = particle->pos.y + MB_randRangeFloat(minPositionSpread, positionSpread);
        probeStart.z = particle->pos.z + MB_randRangeFloat(minPositionSpread, positionSpread);
        nextPosition.x = nextPosition.x + MB_randRangeFloat(-((Part040 *)particle->update)->vel.x * velocitySpread, ((Part040 *)particle->update)->vel.x * velocitySpread);
        nextPosition.y = nextPosition.y + MB_randRangeFloat(-motion->vel.y * velocitySpread, motion->vel.y * velocitySpread);
        nextPosition.z = nextPosition.z + MB_randRangeFloat(-motion->vel.z * velocitySpread, zeroVelocity);
        spawnedParticle = SpawnPart_040(&probeStart, &nextPosition, PART_SPLIT_FADING | PART_SPLIT_CHILD, motion->parent);
        if (spawnedParticle != 0) {
            spawnedParticle->timer = FastScaleRoundInt(2);
            spawnedParticle->scale = particle->scale;
        }
        FastVec3Scale(&motion->vel, &motion->vel, MB_randRangeFloat(minVelocityScale, maxVelocityScale));
        ((Part040 *)particle->update)->vel.x = ((Part040 *)particle->update)->vel.x + MB_randRangeFloat(-((Part040 *)particle->update)->vel.x * velocitySpread, ((Part040 *)particle->update)->vel.x * velocitySpread);
        motion->vel.y = motion->vel.y + MB_randRangeFloat(-motion->vel.y * velocitySpread, motion->vel.y * velocitySpread);
        motion->vel.z = motion->vel.z + MB_randRangeFloat(-motion->vel.z * velocitySpread, zeroVelocity);
        particle->pos.x = particle->pos.x + MB_randRangeFloat(minPositionSpread, positionSpread);
        particle->pos.y = particle->pos.y + MB_randRangeFloat(minPositionSpread, positionSpread);
        particle->pos.z = particle->pos.z + MB_randRangeFloat(minPositionSpread, positionSpread);
    }

    textureFrames = PartClassTexs[PART_TEXTURE_SPLITTING];
    particle->tex = textureFrames[(particle->timer + motion->posttimer + ((unsigned char)particle->tex - textureFrames[0])) &
                                  7];
    FastVec3Add(&nextPosition, &particle->pos, &motion->vel);
    age = motion->timer;
    if (FastScaleRoundInt(3) < age)
        FastSubVec3(&probeStart, &particle->pos, &motion->vel);

    else
        CopyVec4(&probeStart, &particle->pos);

    // Retail scales this scratch vector before filling the damage record.
    FastVec3Scale(&damage.momentum, &damage.momentum, 0.01f);
    motionFlags = motion->flags;
    if (motionFlags & PART_SPLIT_FADING) {
        if ((particle->rgba & 0xFF000000) == 0) {
            DeletePart(particle);
            return;
        }
        motion->flags = motionFlags | PART_SPLIT_FADING;
        owner = motion->parent;
        start = &probeStart;
        end = &nextPosition;
        collisionFlags = PART_SPLIT_COLLISION_NO_DAMAGE;
        damageInput = 0;
    }

    else {
        damage.pMoby = motion->parent;
        damage.damageFlags = PART_SPLIT_DAMAGE_FLAGS;
        damage.damageHp = 1.0f;
        CopyVec4(&damage.momentum, &motion->vel);
        if (motionFlags & PART_SPLIT_NO_MOMENTUM)
            FastVecZero(&damage.momentum);
        damage.flags = 1;
        owner = motion->parent;
        damageInput = &damage;
        start = &probeStart;
        end = &nextPosition;
        collisionFlags = 0;
    }

    hitCollision = CollLine(start, end, collisionFlags, owner, damageInput) != 0;
    if (hitCollision) {
        FastVec3Normalize(&collisionOffset, &MemSlots.collisionNormal, 1.0f);
        FastVec3NormalizeFrom(&motion->vel, &motion->vel, &MemSlots.collisionNormal);
        FastVec3Scale(&motion->vel, &motion->vel, 0.02f);
        FastVec3Normalize(&collisionOffset, &MemSlots.collisionNormal, 0.055f);
        FastVec3Add(&particle->pos, &MemSlots.collisionPoint, &collisionOffset);
        if (particle->scale < 200000.0f && (motion->flags & PART_SPLIT_FADING) == 0)
            particle->scale = particle->scale + particle->scale;
        motion->flags |= PART_SPLIT_FADING;
    }

    else {
        CopyVec4Inline(&particle->pos, &nextPosition);
    }

    if (motion->flags & PART_SPLIT_FADING) {
        float timeScale = transStepScale;
        float decayedScale;
        frameDivisor = (int)(8.0f / (timeScale * 0.443f));
        motion->posttimer++;
        decayedScale = particle->scale - 260000.0f / (float)frameDivisor * timeScale * 1.25f;
        particle->scale = decayedScale;
        if (decayedScale <= 0.0f) {
            DeletePart(particle);
            return;
        }
    }

    else {
        float timeScale = transStepScale;
        frameDivisor = (int)(8.0f / (timeScale * 0.443f));
        particle->scale = particle->scale + 260000.0f / (float)frameDivisor * timeScale;
    }

    factor = FastIntToFloat(motion->timer);
    {
        float timeScale = transStepScale;
        float divisor;
        frameDivisor = (int)(8.0f / (timeScale * 0.443f));
        divisor = (float)frameDivisor;
        alpha = 0.08f / divisor * timeScale * (factor / divisor) + 0.08f;
        if (alpha < 0.0f)
            alpha = 0.0f;
        if (0.08f < alpha)
            alpha = 0.08f;
    }
    if (motion->flags & PART_SPLIT_FADING)
        alpha = alpha / ((float)motion->posttimer / 7.0f + 1.0f);

    particle->rgba = (particle->rgba & 0xFFFFFF) | (FastFloatToInt(alpha * 256.0f) << 24);
    motion->vel.z = motion->vel.z + transStepScaleSq * 0.008f;
    dampingAge = motion->timer;
    if (FastScaleRoundInt(25) < dampingAge || (motion->flags & PART_SPLIT_FADING)) {
        motion->vel.x = motion->vel.x * 0.95f;
        motion->vel.y = motion->vel.y * 0.95f;
    }

    rotationFlags = motion->flags;
    rotationSign = -1.0f;
    if (rotationFlags & PART_SPLIT_REVERSE_ROTATION)
        rotationSign = 1.0f;
    if (rotationFlags & PART_SPLIT_FADING) {
        motion->vel.z = motion->vel.z + transStepScaleSq * 0.008f;
        factor = FastIntToFloat(motion->posttimer);
        motion->rot = motion->rot + rotationSign * (transStepScale * -0.01f) / factor;
    }

    else {
        motion->rot = motion->rot + rotationSign * (transStepScale * -0.01f);
    }

    if (1.0f < motion->rot)
        motion->rot = motion->rot - 1.0f;
    if (motion->rot < 0.0f)
        motion->rot = motion->rot + 1.0f;

    particle->rot = (int)(motion->rot * 256.0f);
}

PartInstance *SpawnPart_041(Vec4 *position, MobyInstance *parent, float scale, int texture, int color, unsigned char drawFlags, short lifetime, unsigned char blend)
{
    PartInstance *particle = CreatePart(41);
    if (particle) {
        Part041 *motion = (Part041 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = color;
        if (blend == 0xFF) {
            particle->draw_dist = ((drawFlags >> 5) << 4) + FastFloatToInt(4.0f);
            if (drawFlags & 1)
                particle->gs_alpha = 0x48;
            else
                particle->gs_alpha = 0x44;
        }
        else {
            particle->draw_dist = drawFlags;
            particle->gs_alpha = blend;
        }
        particle->type = 0;
        particle->tex = PartClassTexs[41][texture];
        particle->scale = scale * 210000.0f;
        particle->timer = lifetime;
        *(unsigned char *)&particle->rot = 0xA0;
        motion->parent = parent;
    }
    return particle;
}

void UpdatePart_041(PartInstance *part)
{
    if (part->timer != -1 && FastDecTimer(part->timer))
        DeletePart(part);
}

PartInstance *SpawnPart_042(Vec4 *position, Vec4 *velocity, unsigned char flags, MobyInstance *owner)
{
    enum { PART_SPLITTING_FADE_CLASS = 42, PART_SPLITTING_FADE_BLEND = 0x44, PART_SPLITTING_FADE_CHILD_LIMIT = 5 };
    PartInstance *particle = CreatePart(PART_SPLITTING_FADE_CLASS);

    if (particle) {
        Part042 *motion = (Part042 *)particle->update;
        float rotationPhase;
        int randomValue;

        CopyVec4Inline(&particle->pos, position);
        CopyVec4Inline(&motion->vel, velocity);
        particle->rgba = Float_To_RGBA(0.7f, 0.7f, 0.7f, 0.08f);
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->gs_alpha = PART_SPLITTING_FADE_BLEND;
        rotationPhase = MB_randRangeFloat(0.0f, 1.0f);
        motion->rot = rotationPhase;
        particle->rot = (int)(rotationPhase * 256.0f);
        particle->tex = PartClassTexs[PART_TEXTURE_SPLITTING][rand() & 7];
        motion->flags = flags;
        motion->timer = 0;
        motion->posttimer = 0;

        if (flags < PART_SPLITTING_FADE_CHILD_LIMIT) {
            int baseLifetime;
            int lifetimeRange;

            particle->scale = MB_randRangeFloat(7000.0f, 10000.0f);
            randomValue = rand();
            baseLifetime = (int)(8.0f / (transStepScale * 0.443f));
            lifetimeRange = baseLifetime * 6 / 7;
            particle->timer = baseLifetime - randomValue % lifetimeRange;
        }

        else {
            particle->timer = (int)(8.0f / (transStepScale * 0.443f));
            particle->scale = 10000.0f;
        }
        motion->parent = owner;
    }

    return particle;
}


void UpdatePart_042(PartInstance *particle)
{
    Vec4 nextPosition, probeStart;
    COLL_DAM_IN damage;
    Part042 *motion = (Part042 *)particle->update;
    PartInstance *spawnedParticle;
    float positionSpread, minPositionSpread, alpha, factor;
    int hitCollision;
    unsigned char motionFlags;

    if (particle->timer != 0 && FastDecTimer(particle->timer)) {
        motion->flags |= PART_SPLIT_FADING | PART_SPLIT_CHILD;
        positionSpread = particle->scale / 900000.0f;
        particle->scale *= 0.8f;
        minPositionSpread = -positionSpread;
        FastVec3Scale(&nextPosition, &motion->vel, MB_randRangeFloat(0.5f, 0.7f));
        probeStart.x = particle->pos.x + MB_randRangeFloat(minPositionSpread, positionSpread);
        probeStart.y = particle->pos.y + MB_randRangeFloat(minPositionSpread, positionSpread);
        probeStart.z = particle->pos.z + MB_randRangeFloat(minPositionSpread, positionSpread);
        nextPosition.x += MB_randRangeFloat(-motion->vel.x * 0.2f, motion->vel.x * 0.2f);
        nextPosition.y += MB_randRangeFloat(-motion->vel.y * 0.2f, motion->vel.y * 0.2f);
        nextPosition.z += MB_randRangeFloat(-motion->vel.z * 0.2f, 0.0f);
        spawnedParticle = SpawnPart_042(&probeStart, &nextPosition, PART_SPLIT_FADING | PART_SPLIT_CHILD, motion->parent);
        if (spawnedParticle) {
            spawnedParticle->timer = FastScaleRoundInt(2);
            spawnedParticle->scale = particle->scale;
        }
        FastVec3Scale(&motion->vel, &motion->vel, MB_randRangeFloat(0.5f, 0.7f));
        motion->vel.x += MB_randRangeFloat(-motion->vel.x * 0.2f, motion->vel.x * 0.2f);
        motion->vel.y += MB_randRangeFloat(-motion->vel.y * 0.2f, motion->vel.y * 0.2f);
        motion->vel.z += MB_randRangeFloat(-motion->vel.z * 0.2f, 0.0f);
        particle->pos.x += MB_randRangeFloat(minPositionSpread, positionSpread);
        particle->pos.y += MB_randRangeFloat(minPositionSpread, positionSpread);
        particle->pos.z += MB_randRangeFloat(minPositionSpread, positionSpread);
    }

    particle->tex = PartClassTexs[PART_TEXTURE_SPLITTING]
                                [(particle->timer + motion->posttimer + ((unsigned char)particle->tex - PartClassTexs[PART_TEXTURE_SPLITTING][0])) &
                                 7];
    FastVec3Add(&nextPosition, &particle->pos, &motion->vel);
    hitCollision = 0;
    if (motion->timer > FastScaleRoundInt(3))
        FastSubVec3(&probeStart, &particle->pos, &motion->vel);

    else
        CopyVec4(&probeStart, &particle->pos);

    // Retail scales this scratch vector before filling the damage record.
    FastVec3Scale(&damage.momentum, &damage.momentum, 0.01f);
    motionFlags = motion->flags;
    if (motionFlags & PART_SPLIT_FADING) {
        if (!(particle->rgba & 0xFF000000)) {
            DeletePart(particle);
            return;
        }
        motion->flags = motionFlags | PART_SPLIT_FADING;
        if (!MB_randInt(3))
            hitCollision = CollLine(&probeStart, &nextPosition, 0, motion->parent, 0) != 0;
    }

    else {
        damage.pMoby = motion->parent;
        damage.damageHp = 1.0f;
        CopyVec4(&damage.momentum, &motion->vel);
        damage.damageFlags = 1;
        damage.flags = 1;
        if (!MB_randInt(3))
            hitCollision = CollLine(&probeStart, &nextPosition, 0, motion->parent, &damage) != 0;
    }

    if (hitCollision)
        motion->flags |= PART_SPLIT_FADING;

    else
        CopyVec4Inline(&particle->pos, &nextPosition);

    if (motion->flags & PART_SPLIT_FADING) {
        motion->posttimer++;
        particle->scale -= 260000.0f / (float)(int)(8.0f / (transStepScale * 0.443f)) * transStepScale * 1.25f;
        if (particle->scale <= 0.0f) {
            DeletePart(particle);
            return;
        }
    }

    else
        particle->scale += 260000.0f / (float)(int)(8.0f / (transStepScale * 0.443f)) * transStepScale;

    factor = FastIntToFloat(motion->timer);
    {
        float divisor = (float)(int)(8.0f / (transStepScale * 0.443f));
        alpha = 0.08f / divisor * transStepScale * (factor / divisor) + 0.08f;
    }
    if (alpha < 0.0f)
        alpha = 0.0f;
    if (0.08f < alpha)
        alpha = 0.08f;
    if (motion->flags & PART_SPLIT_FADING)
        alpha /= (float)motion->posttimer / 7.0f + 1.0f;

    particle->rgba = (particle->rgba & 0xFFFFFF) | (FastFloatToInt(alpha * 256.0f) << 24);
    motion->vel.z += transStepScaleSq * 0.008f;
    if (motion->timer > FastScaleRoundInt(0x19) || (motion->flags & PART_SPLIT_FADING)) {
        motion->vel.x *= 0.95f;
        motion->vel.y *= 0.95f;
    }

    {
        unsigned char rotationFlags = motion->flags;
        factor = -1.0f;
        if (rotationFlags & PART_SPLIT_REVERSE_ROTATION)
            factor = 1.0f;
        if (rotationFlags & PART_SPLIT_FADING) {
            motion->vel.z += transStepScaleSq * 0.008f;
            motion->rot += factor * (transStepScale * -0.01f) / FastIntToFloat(motion->posttimer);
        }

        else
            motion->rot += factor * (transStepScale * -0.01f);
    }

    if (1.0f < motion->rot)
        motion->rot -= 1.0f;
    if (motion->rot < 0.0f)
        motion->rot += 1.0f;

    particle->rot = (int)(motion->rot * 256.0f);
}

void UpdatePart_043(PartInstance *particle)
{
    Part043 *motion = (Part043 *)particle->update;
    short elapsed;
    float fadeRatio, initialAlpha;
    unsigned char red, green, blue, alpha;

    elapsed = ++particle->timer;
    if (motion->lifetime < elapsed) {
        DeletePart(particle);
        return;
    }

    fadeRatio = FastIntToFloat(elapsed);
    fadeRatio = fadeRatio / FastIntToFloat(motion->lifetime);
    fadeRatio = 1.0f - fadeRatio;
    red = FastFloatToInt(FastIntToFloat((unsigned char)motion->r) + fadeRatio * -0.001f);
    green = FastFloatToInt(FastIntToFloat((unsigned char)motion->g) + fadeRatio * -0.0011f);
    blue = FastFloatToInt(FastIntToFloat((unsigned char)motion->b) + fadeRatio * -0.00111f);
    if (particle->timer < FastScaleRoundInt(30)) {
        fadeRatio = FastIntToFloat(particle->timer);
        fadeRatio = fadeRatio / FastIntToFloat(FastScaleRoundInt(30));
        initialAlpha = FastIntToFloat((unsigned char)motion->a);
        alpha = FastFloatToInt(initialAlpha * fadeRatio);
    }

    else {
        fadeRatio = FastIntToFloat(particle->timer - FastScaleRoundInt(30));
        fadeRatio = fadeRatio / FastIntToFloat(motion->lifetime - FastScaleRoundInt(30));
        initialAlpha = FastIntToFloat((unsigned char)motion->a);
        fadeRatio = 1.0f - fadeRatio;
        alpha = FastFloatToInt(initialAlpha * fadeRatio);
    }
    {
        unsigned int packedColor = alpha << 24;
        packedColor |= blue << 16;
        packedColor |= green << 8;
        packedColor |= red;
        particle->rgba = packedColor;
    }

    particle->rot++;
    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    motion->vel.z += transStepScaleSq * 0.0005f;
}

PartInstance *SpawnPart_044(Vec4 *position, Vec4 *velocity, int lifetime, int alpha, int color, int rotationSpeed, float scale, float scaleSpeed, float damping, float gravity, float positionW)
{
    enum { PART_FADE_CLASS = 44, PART_FADE_BLEND = 0x48 };
    PartInstance *particle = CreatePart(PART_FADE_CLASS);
    if (particle) {
        Part044 *motion;
        float timeScale;
        float scaledRotation;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = (alpha << 24) | color;
        particle->pos.w = positionW;
        motion = (Part044 *)particle->update;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->scale = scale;
        particle->type = 0;
        particle->gs_alpha = PART_FADE_BLEND;
        particle->rot = MB_randInt(0xFF);
        particle->tex = *PartClassTexs[PART_FADE_CLASS];
        particle->timer = lifetime;
        scaledRotation = (float)rotationSpeed * transStepScale;
        motion->vel.x = velocity->x;
        motion->vel.y = velocity->y;
        motion->vel.z = velocity->z;
        motion->rotSpeed = FastFloatToInt(scaledRotation);
        timeScale = transStepScale;
        motion->gravity = gravity;
        motion->g = color >> 8;
        motion->scaleSpeed = scaleSpeed * timeScale;
        motion->r = color;
        motion->b = color >> 16;
        motion->frames = lifetime;
        motion->alpha = alpha;
        motion->damp = (damping - 1.0f) * timeScale + 1.0f;
    }
    return particle;
}


void UpdatePart_044(PartInstance *particle)
{
    Vec4 velocity;
    Vec4 platformCarry[1];
    Vec4 gravityDelta[1];
    Part044 *motion;
    Vec4 *position;
    float initialAlpha;
    int color;

    if (FastDecTimer(particle->timer))
        DeletePart(particle);

    else {
        motion = (Part044 *)particle->update;
        position = &particle->pos;
        initialAlpha = FastIntToFloat(motion->alpha);
        color = FastFloatToInt(initialAlpha * ((float)particle->timer / FastIntToFloat(motion->frames)));
        color = (color << 24) | (motion->b << 16);
        color |= motion->g << 8;
        color |= motion->r;
        particle->rgba = color;

        velocity.x = motion->vel.x;
        velocity.y = motion->vel.y;
        velocity.z = motion->vel.z;
        velocity.w = 0.0f;
        FastVec3Add(position, position, &velocity);

        CopyVec4(platformCarry, &Hero.frameMove);
        FastVecScaleSelf(gravityDelta, platformCarry, particle->pos.w);
        FastVecAddSelf(gravityDelta, position, platformCarry);
        FastVec3Scale(gravityDelta, &Hero.gravityDir, motion->gravity);
        FastVec3Add(&velocity, &velocity, gravityDelta);
        FastVec3Scale(&velocity, &velocity, motion->damp);
        motion->vel.x = velocity.x;
        motion->vel.y = velocity.y;
        motion->vel.z = velocity.z;

        particle->rot += (unsigned char)motion->rotSpeed;
        particle->scale += motion->scaleSpeed;
    }
}

PartInstance *SpawnPart_045(Vec4 *position, int x, int color, float size, float sizeIncrement)
{
    PartInstance *particle = CreatePart(45);
    if (particle) {
        Part045 *motion;
        int resolvedColor;
        float angle;
        float speed;
        CopyVec4Inline(&particle->pos, position);
        if (color == -1)
            resolvedColor = ((MB_randInt(6) + 0x14) << 24) | 0x808080;
        else
            resolvedColor = color;
        motion = (Part045 *)particle->update;
        particle->rgba = resolvedColor;
        particle->draw_dist = FastFloatToInt(2.0f) + 0x20;
        particle->gs_alpha = 0x48;
        particle->type = 1;
        particle->tex = *PartClassTexs[45];
        particle->rot = rand();
        particle->timer = 4;
        particle->scale = size * 210000.0f;
        angle = MB_randRot();
        speed = MB_randRangeFloat(0.0015f, 0.0025f);
        motion->vel.x = FastAngleSinF(angle) * speed;
        motion->vel.y = FastAngleCosF(angle) * speed;
        motion->vel.z = 0.0f;
        motion->expandSpeed = sizeIncrement;
        motion->zHeight = (float *)x;
    }
    return particle;
}

void UpdatePart_045(PartInstance *particle)
{
    Part045 *motion = (Part045 *)particle->update;
    float height;

    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    if (particle->pos.x < 2.0f || 1021.0f < particle->pos.x || particle->pos.y < 2.0f || 1021.0f < particle->pos.y || (height = particle->pos.z) < 2.0f || 1021.0f < height) {
        DeletePart(particle);
        return;
    }

    particle->scale += motion->expandSpeed;
    particle->rot++;
    if (motion->zHeight && FastAbsF(height - *motion->zHeight) < 0.2f)
        particle->pos.z = *motion->zHeight + 0.02f;

    if (--particle->timer == 0) {
        particle->timer = 4;
        particle->rgba += 0xFF000000;
    }

    if (!(particle->rgba & 0xFF000000))
        DeletePart(particle);
}

PartInstance *SpawnPart_046(Vec4 *position, Vec4 *velocity, int surfaceHeight, float scale, float speed)
{
    PartInstance *particle = CreatePart(46);
    if (particle) {
        Part046 *motion;
        float rotation;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = ((MB_randInt(10) + 0x26) << 24) | 0x808080;
        particle->draw_dist = FastFloatToInt(2.0f) + 0x20;
        particle->gs_alpha = 0x48;
        particle->type = 1;
        particle->tex = *PartClassTexs[46];
        particle->timer = 5;
        particle->scale = scale * 210000.0f;
        motion = (Part046 *)particle->update;
        CopyVec4Inline(&motion->vel, velocity);
        rotation = MB_randRangeFloat(0.0f, 256.0f);
        motion->rot = rotation;
        particle->rot = FastFloatToInt(rotation);
        motion->spin = speed;
        motion->zHeight = (float *)surfaceHeight;
    }
    return particle;
}

void UpdatePart_046(PartInstance *particle)
{
    Part046 *motion = (Part046 *)particle->update;

    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    particle->scale += 5880.0f;
    motion->spin *= 0.98f;
    motion->rot += motion->spin;
    particle->rot = FastFloatToInt(motion->rot);
    if (motion->zHeight != 0) {
        if (FastAbsF(particle->pos.z - *motion->zHeight) < 0.2f)
            particle->pos.z = *motion->zHeight + 0.02f;
    }

    if (--particle->timer == 0) {
        particle->timer = 1;
        particle->rgba += 0xFF000000;
    }
    if ((particle->rgba & 0xFF000000) == 0)
        DeletePart(particle);
}

PartInstance *SpawnPart_047(Vec4 *position, Vec4 *velocity, float scale)
{
    PartInstance *part = CreatePart(0x2F);

    if (part != 0) {
        CopyVec4Inline(&part->pos, position);

        part->rgba = ((MB_randInt(8) + 0x28) << 0x18) | 0x808080;
        part->draw_dist = FastFloatToInt(2.0f) + 0x20;

        part->gs_alpha = 0x48;
        part->type = 0;
        part->tex = *PartClassTexs[0x2F];
        part->scale = scale;

        CopyVec4Inline(&((Part000 *)part->update)->vel, velocity);
        part->rot = MB_randInt(0x100);
    }

    return part;
}

void UpdatePart_047(PartInstance *part)
{
    PartSpinMotion *motion = (PartSpinMotion *)part->update;
    int rgba;

    FastVec3Scale(&motion->velocity, &motion->velocity, 0.975f);
    FastVec3Add(&part->pos, &part->pos, &motion->velocity);

    part->scale += 14700.0f;
    part->rot += motion->rotationStep;
    rgba = part->rgba + 0xFE000000;
    part->rgba = rgba;

    if (rgba < 0)
        DeletePart(part);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_00286E18);

void UpdatePart_048(PartInstance *part)
{
    Part048 *spin = (Part048 *)part->update;

    part->rot += spin->rotSpeed;
    FastVec3Add(&part->pos, &part->pos, &spin->vel);

    part->rgba = FastTweenColor(spin->RGBA2, spin->RGBA1, FastAbsF(FastIntToFloat(part->timer) * spin->invTimer - 1.0f));

    if (FastDecTimer(part->timer) != 0)
        DeletePart(part);
}

void UpdatePart_049(PartInstance *particle)
{
    Vec4 delta;
    Part049 *motion = &((Part049TwoPoint *)particle->update)->motion;
    Vec4 *position = &particle->pos;
    Vec4 *end = &((Part049TwoPoint *)particle->update)->end;

    delta.x = motion->vel.x;
    delta.y = motion->vel.y;
    delta.z = motion->vel.z;
    delta.w = 0.0f;
    FastVec3Add(position, position, &delta);
    FastVec3Add(end, end, &delta);
    if (FastDecTimer(particle->timer))
        DeletePart(particle);

    else if (CollLine(end, position, 0x10, motion->pParent, 0)) {
        CopyVec4(&particle->pos, &MemSlots.collisionPoint);
        particle->timer = 0;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_00286F88);

void UpdatePart_050(PartInstance *particle)
{
    Part050 *motion = (Part050 *)particle->update;

    if (FastDecTimer(particle->timer))
        motion->vel.z -= motion->gravity;
    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    particle->rot += (unsigned char)motion->rotSpeed;
    if ((unsigned char)particle->tex == PartClassTexs[PART_TEXTURE_HEIGHT_CULLED][0])
        particle->scale += PartHeightCullScaleRate * frameTime * 210000.0f;
    if (particle->pos.z < motion->height)
        DeletePart(particle);
}

void UpdatePart_051(PartInstance *particle)
{
    Vec4 unusedVector;
    Vec4 *velocity = &((Part051 *)particle->update)->vel;
    unsigned int color;

    FastVecScaleSelf(&unusedVector, velocity, 0.95f);
    velocity->z += frameTimeSq * 5.0f;
    FastVecAddSelf(&unusedVector, &particle->pos, velocity);
    color = (unsigned int)particle->rgba + 0xFE000000;
    particle->rgba = color;
    if ((color & 0xFF000000) - 1 > 0x5EFFFFFF || FastDecTimer(particle->timer) != 0)
        DeletePart(particle);

    else {
        float scale = particle->scale;
        particle->rot++;
        particle->scale = scale + (210000.0f - scale) * 0.07f;
    }
}

PartInstance *SpawnPart_052(Vec4 *position, int color, int finalColor, int lifetime, float scale, float finalScale)
{
    PartInstance *particle = CreatePart(52);
    if (particle) {
        Part052 *fade = (Part052 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        particle->pos.z += 0.05f;
        particle->rgba = color;
        particle->gs_alpha = 0x44;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x20;
        particle->type = 1;
        particle->tex = *PartClassTexs[52];
        particle->timer = lifetime;
        particle->scale = scale * 210000.0f;
        particle->rot = MB_randInt(0xFF);
        fade->initRGBA = color;
        fade->finalRGBA = finalColor;
        fade->initScale = scale;
        fade->finalScale = finalScale;
        fade->invTime = 1.0f / FastIntToFloat(lifetime);
    }
    return particle;
}

void UpdatePart_052(PartInstance *part)
{
    if (FastDecTimer(part->timer))
        DeletePart(part);

    else {
        Part052 *fade = (Part052 *)part->update;
        float fraction = FastIntToFloat(part->timer) * fade->invTime;

        part->rgba = FastTweenColor(fade->finalRGBA, fade->initRGBA, fraction);
        part->scale = ((fade->initScale - fade->finalScale) * fraction + fade->finalScale) * 210000.0f;
    }
}

PartInstance *SpawnPart_053(Vec4 *position, int lifetime, int color, int mode, int rotationSpeed, Vec3 *velocity, float initialScale, float finalScale, float gravity)
{
    PartInstance *particle = CreatePart(53);
    if (particle) {
        Vec3 *particleVelocity;
        Part053 *motion = (Part053 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        particle->pos.z += 0.05f;
        particle->rgba = color;
        particle->gs_alpha = 0x48;
        particle->draw_dist = FastFloatToInt(0.4f) + 0x20;
        particle->type = 0;
        particle->tex = *PartClassTexs[53];
        particle->timer = lifetime;
        particle->scale = initialScale * 210000.0f;
        if (mode == 0)
            particle->rot = 0;
        else if (mode == 1)
            particle->rot = 0x20;
        else
            particle->rot = MB_randInt(0xFF);
        motion->initScale = particle->scale;
        motion->finalScale = finalScale * 210000.0f;
        motion->initTime = lifetime;
        motion->rotSpeed = rotationSpeed;
        motion->initAlpha = color >> 24;
        motion->gravity = gravity;
        particleVelocity = &motion->vel;
        particleVelocity->x = velocity->x;
        particleVelocity->y = velocity->y;
        particleVelocity->z = velocity->z;
    }
    return particle;
}

static inline void CopyPartVelocity(Vec4 *destination, Vec3 *source)
{
    destination->x = source->x;
    destination->y = source->y;
    destination->z = source->z;
    destination->w = 0.0f;
}

void UpdatePart_053(PartInstance *particle)
{
    Part053 *motion = (Part053 *)particle->update;
    float fraction;
    Vec4 velocity;
    int alpha;

    particle->rot += (unsigned char)motion->rotSpeed;
    if (motion->initTime - particle->timer < 6) {
        int initialAlpha;
        int halfAlpha;
        fraction = (float)(motion->initTime - particle->timer) / 5.0f;
        particle->scale = motion->finalScale + ((motion->initScale + motion->finalScale) * 0.5f - motion->finalScale) * fraction;
        halfAlpha = (unsigned char)motion->initAlpha >> 1;
        initialAlpha = (unsigned char)motion->initAlpha;
        alpha = FastFloatToInt((float)initialAlpha + (float)(halfAlpha - initialAlpha) * fraction);
    }

    else {
        fraction = (float)particle->timer / FastIntToFloat(motion->initTime - 6);
        particle->scale = motion->initScale + ((motion->initScale + motion->finalScale) * 0.5f - motion->initScale) * fraction;
        alpha = FastFloatToInt((float)((unsigned char)motion->initAlpha >> 1) * fraction + 0.0f);
    }

    particle->rgba = (alpha << 24) | (particle->rgba & 0xFFFFFF);
    CopyPartVelocity(&velocity, &motion->vel);
    FastVec3Add(&particle->pos, &particle->pos, &velocity);
    motion->vel.z -= motion->gravity;

    if (particle->pos.x < 2.0f || particle->pos.x > 1021.0f || particle->pos.y < 2.0f || particle->pos.y > 1021.0f || particle->pos.z < 2.0f || particle->pos.z > 1021.0f)
        DeletePart(particle);

    else if (FastDecTimer(particle->timer))
        DeletePart(particle);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_002876F8);

void UpdatePart_054(PartInstance *particle)
{
    enum { PART_PATH_QUERY_FLAGS = 0x10, PART_PATH_DAMAGE_FLAGS = 0x810001 };
    Vec4 *position = &particle->pos;
    Part054 *motion = (Part054 *)particle->update;
    Vec4 previousPosition;
    Vec4 damagePosition;
    int node;
    float remaining;
    int count;

    CopyVec4(&previousPosition, position);
    motion->curDist += motion->flowSpeed;
    MB_PathPosAtDist(motion->curDist, motion->segmentLength, motion->pPath, &node, &remaining, position);
    if (FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }
    if ((float)particle->timer < (float)FastScaleRoundInt(30) * 0.25f) {
        float lifetime = FastIntToFloat(particle->timer);
        particle->rgba = Float_To_RGBA(0.7f, 0.7f, 0.7f, lifetime * 0.08f / ((float)FastScaleRoundInt(30) * 0.25f));
    }

    count = CollMobySphere(0.15f, position, PART_PATH_QUERY_FLAGS, motion->pParent, 0);
    CopyVec4(&damagePosition, position);
    MB_DamageMobyList(motion->pParent, &damagePosition, HeroSphereQueryResults, count, 0, PART_PATH_DAMAGE_FLAGS, 2, 1, 2.0f, 1.0f, 1.0f);
}

PartInstance *SpawnPart_055(float width, float length, MobyInstance *parent, int joint, int color, int endColor)
{
    PartInstance *particle = CreatePart(55);
    if (particle) {
        particle->rgba = color;
        *(int *)&particle->scale = endColor;
        Vec4 *position = &particle->pos;
        particle->draw_dist = FastFloatToInt(0.4f) + 0x20;
        particle->gs_alpha = 0x48;
        particle->type = 3;
        particle->tex = *PartClassTexs[55];
        MB_GetBonePos(parent, joint, position);
        Part055TwoPoint *motion = (Part055TwoPoint *)particle->update;
        CopyVec4Inline(&motion->end, position);
        ((Vec4 *)particle->update)->w = length;
        particle->pos.w = width;
        Part055 *attachment = &motion->attachment;
        attachment->pParent = parent;
        attachment->parent_oClass = (short)parent->oClass;
        attachment->joint = joint;
        attachment->start_width = width;
    }
    return particle;
}

void UpdatePart_055(PartInstance *particle)
{
    Part055 *attachment = &((Part055TwoPoint *)particle->update)->attachment;
    Vec4 positionDelta;
    float savedWidth, width, lengthJitter, targetLength;

    if (attachment->pParent == 0 || (short)attachment->pParent->oClass != attachment->parent_oClass || attachment->pParent->state == 0xFE || attachment->pParent->state == 0xFD) {
        DeletePart(particle);
        return;
    }

    width = attachment->start_width * MB_randRangeFloat(0.5f, 1.0f);
    savedWidth = ((Part055TwoPoint *)particle->update)->end.w;
    CopyVec4Inline(&positionDelta, &particle->pos);
    MB_GetBonePos(attachment->pParent, attachment->joint, &particle->pos);
    FastSubVec3(&positionDelta, &positionDelta, &particle->pos);
    lengthJitter = MB_randRangeFloat(-0.021f, 0.021f);
    if (FastVec3Length2(&positionDelta) < 0.0625f)
        targetLength = lengthJitter + 0.0625f;

    else
        targetLength = FastVec3Length2(&positionDelta) + lengthJitter;
    FastVec3Normalize(&positionDelta, &positionDelta, targetLength);
    FastVec3Add(&((Part055TwoPoint *)particle->update)->end, &particle->pos, &positionDelta);
    particle->pos.w = width;
    ((Part055TwoPoint *)particle->update)->end.w = savedWidth;
}

PartInstance *SpawnPart_056(Vec4 *position, Vec4 *velocity, float scale)
{
    PartInstance *part = CreatePart(0x38);
    int shade;

    if (part != 0) {
        int greenAlpha;

        CopyVec4Inline(&part->pos, position);

        shade = (MB_randInt(0x10) * 2) + 0x60;
        greenAlpha = (shade << 8) | 0x40000000;
        part->rgba = (shade << 0x10) | greenAlpha | shade;
        part->draw_dist = FastFloatToInt(4.0f) + 0x20;
        part->gs_alpha = 0x48;
        part->type = 0;
        part->tex = *PartClassTexs[0x38];
        part->scale = scale;

        CopyVec4Inline(&((Part000 *)part->update)->vel, velocity);
        part->rot = MB_randInt(0x100);
    }

    return part;
}

void UpdatePart_056(PartInstance *part)
{
    Part000 *motion = (Part000 *)part->update;
    FastVec3Scale(&motion->vel, &motion->vel, 0.975f);
    FastVec3Add(&part->pos, &part->pos, &motion->vel);

    part->scale += 6300.0f;
    int intensity = (part->rgba & 0xFF) - 4;
    if (intensity <= 0)
        DeletePart(part);

    else
        part->rgba = 0x60000000 | (intensity << 16) | (intensity << 8) | intensity;
}

PartInstance *SpawnPart_057(Vec4 *position, Vec4 *velocity, float scale, float speed)
{
    PartInstance *particle = CreatePart(57);
    if (particle) {
        Part057 *motion;
        float randomSpin;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = (MB_randInt(16) << 25) | 0x808080;
        particle->draw_dist = FastFloatToInt(12.0f) + 0x20;
        particle->gs_alpha = 0x48;
        particle->type = 1;
        particle->tex = *PartClassTexs[57];
        particle->timer = 0x80;
        particle->scale = scale * 210000.0f;
        motion = (Part057 *)particle->update;
        CopyVec4Inline(&motion->vel, velocity);
        randomSpin = MB_randRangeFloat(0.0f, 256.0f);
        motion->rot = randomSpin;
        particle->rot = FastFloatToInt(randomSpin);
        motion->spin = speed;
    }
    return particle;
}

void UpdatePart_057(PartInstance *particle)
{
    Part057 *motion = (Part057 *)particle->update;

    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    particle->scale += 5880.0f;
    motion->spin *= 0.98f;
    motion->rot += motion->spin;
    particle->rot = FastFloatToInt(motion->rot);
    if (--particle->timer <= 0)
        DeletePart(particle);
    if (particle->timer > 0x40)
        particle->rgba = ((0x80 - particle->timer) << 24) | 0x808080;

    else
        particle->rgba = (particle->timer << 24) | 0x808080;
}

PartInstance *SpawnPart_058(Vec4 *position, unsigned char phase, unsigned char tweenFrames, unsigned char emitFrames, unsigned char emitCount, unsigned char lifetime, MobyInstance *parent, float damageScale, float speedScale)
{
    enum { PART_TWEEN_BLEND_NORMAL = 0x44 };
    PartInstance *particle = CreatePart(PART_TEXTURE_TWEEN_EMITTER);

    if (particle) {
        Part058 *motion;
        float radius;
        float azimuth;
        float elevation;
        int alpha;
        int mode;

        CopyVec4Inline(&particle->pos, position);
        motion = (Part058 *)particle->update;
        particle->draw_dist = FastFloatToInt(0.0f) + 0x70;
        particle->type = 0;
        particle->gs_alpha = PART_TWEEN_BLEND_NORMAL;
        particle->tex = PartClassTexs[PART_TEXTURE_TWEEN_EMITTER][rand() & 7];
        particle->scale = 21000.0f;
        particle->rot = rand();
        motion->type = phase;
        motion->burst_time = emitFrames;
        motion->spawn_rate = emitCount;
        motion->pParent = parent;
        motion->damageHp = damageScale;
        motion->fade_time = tweenFrames;
        motion->flame_time = lifetime;
        mode = motion->type;

        switch (mode) {
        case PART_TWEEN_INITIAL:
        case PART_TWEEN_EMITTING:
            particle->timer = tweenFrames;
            particle->rgba = 0xFF808080;
            motion->state = 0;
            break;

        case PART_TWEEN_EMITTED:
            radius = MB_randRangeFloat(3.0f, 9.0f) * speedScale * frameTime;
            azimuth = MB_randRot();
            elevation = MB_randRangeFloat(1.3439035f, 1.7976891f);
            MB_SphericalToVector(&motion->vel, radius, azimuth, elevation);
            particle->scale = 42000.0f;
            alpha = (rand() & 0x1F) + 0x10;
            motion->alpha_top = alpha;
            particle->rgba = (motion->alpha_top << 24) | 0x808080;
            particle->timer = lifetime;
            motion->state = mode;
            break;
        }
    }

    return particle;
}


void UpdatePart_058(PartInstance *particle)
{
    Vec4 scratch;
    Part058 *motion;
    Vec4 *heroPosition;
    HeroState *hero;
    int childIndex;
    float lifetime;
    float fraction;

    motion = (Part058 *)particle->update;

    switch (motion->state) {
    case PART_TWEEN_INITIAL: {
        float tweenDuration = FastIntToFloat(motion->fade_time);
        particle->rgba = FastTweenColor(0xFF4080FF, 0, (tweenDuration - FastIntToFloat(particle->timer)) / tweenDuration);
    }

        if (FastDecTimer(particle->timer)) {
            if (motion->type == 1)
                DeletePart(particle);

            else {
                motion->state = PART_TWEEN_EMITTING;
                particle->timer = motion->burst_time;
            }
        }
        break;
    case PART_TWEEN_EMITTING: {
        float speedScale;
        for (childIndex = 0; childIndex < motion->spawn_rate; childIndex++) {
            CopyVec4Inline(&scratch, &particle->pos);
            speedScale = 1.0f;
            MB_randOffset(&scratch, 0.05f);
            if (particle->timer < FastScaleRoundInt(10))
                speedScale = FastIntToFloat(particle->timer) / (float)FastScaleRoundInt(10);
            SpawnPart_058(&scratch, PART_TWEEN_EMITTED, motion->fade_time, motion->burst_time, motion->spawn_rate, motion->flame_time, motion->pParent, motion->damageHp, speedScale);
        }
    }

        if (FastDecTimer(particle->timer))
            DeletePart(particle);

        heroPosition = &Hero.position;
        if (FastVec3DistLen(&particle->pos, heroPosition) < 0.3f) {
            hero = &Hero;
            if (hero->position.z < particle->pos.z + 1.2f) {
                FastSubVec3(&scratch, heroPosition, &particle->pos);
                FastVec3Normalize(&scratch, &scratch, 1.0f);
                scratch.z = 1.0f;
                CollDamageMobyDirect_2(hero->moby, motion->pParent, 1, &particle->pos, &scratch, motion->damageHp);
            }
        }
        break;
    case PART_TWEEN_EMITTED:
        FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
        lifetime = FastIntToFloat(motion->flame_time);
        fraction = lifetime - FastIntToFloat(particle->timer);
        fraction = fraction / lifetime;
        particle->rgba = FastTweenColor((motion->alpha_top << 24) | 0x4060, 0x8FAFFF, fraction);
        if (fraction < 0.6f)
            particle->scale += transStepScale * 0.043f * 210000.0f;

        else
            particle->scale -= transStepScale * 0.08f * 210000.0f;

        particle->tex = PartClassTexs[PART_TEXTURE_TWEEN_EMITTER][rand() & 7];

        if ((particle - (PartInstance *)PartInstances) & 1)
            particle->rot++;

        else
            particle->rot--;

        if (FastDecTimer(particle->timer))
            DeletePart(particle);
        break;
    }
}

PartInstance *SpawnPart_059(Vec4 *position, int color, unsigned char initialRotation, int textureIndex, int flag, int lifetime, int positionMode, float sizeScale)
{
    PartInstance *particle = CreatePart(59);
    if (particle) {
        Part059 *motion = (Part059 *)particle->update;
        motion->type = positionMode;
        if (positionMode == 1)
            FastSubVec3(&motion->ofs, position, &Hero.position);
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = color;
        particle->draw_dist = FastFloatToInt(1.0f) + 0x20;
        particle->gs_alpha = flag ? 0x44 : 0x48;
        particle->rot = initialRotation;
        particle->type = 0;
        particle->scale = sizeScale * 210000.0f;
        particle->tex = *PartClassTexs[textureIndex];
        particle->timer = lifetime;
    }
    return particle;
}

enum { PART_RELATIVE_TO_HERO = 1 };

void UpdatePart_059(PartInstance *part)
{
    Part059 *motion = (Part059 *)part->update;
    if (motion->type == PART_RELATIVE_TO_HERO)
        FastVec3Add(&part->pos, &Hero.position, &motion->ofs);

    if (FastDecTimer(part->timer))
        DeletePart(part);
}

PartInstance *SpawnPart_060(Vec4 *position, Vec4 *velocity, int color, unsigned char lifetime, unsigned char rotation, int mode, float scale)
{
    enum { PART_MOVING_CLASS = 60, PART_MOVING_HERO_RELATIVE = 1, PART_MOVING_TEXTURE_CLASS = 53, PART_MOVING_BLEND = 0x48 };
    PartInstance *particle;
    Part060Moving *motion;

    if (position->x < 2.0f || 1021.0f < position->x || position->y < 2.0f || 1021.0f < position->y || position->z < 2.0f || 1021.0f < position->z)
        return 0;

    particle = CreatePart(PART_MOVING_CLASS);
    if (particle) {
        motion = (Part060Moving *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        CopyVec4Inline(&motion->vel, velocity);
        motion->type = mode;
        if (mode == PART_MOVING_HERO_RELATIVE) {
            HeroState *hero = &Hero;
            motion->ofs.x = particle->pos.x - hero->position.x;
            motion->ofs.y = particle->pos.y - hero->position.y;
            motion->ofs.z = particle->pos.z - hero->position.z;
        }
        particle->rgba = color;
        particle->draw_dist = FastFloatToInt(1.0f) + 0x20;
        particle->gs_alpha = PART_MOVING_BLEND;
        particle->rot = rotation;
        particle->type = 0;
        particle->scale = scale * 210000.0f;
        particle->tex = *PartClassTexs[PART_MOVING_TEXTURE_CLASS];
        particle->timer = lifetime;
    }

    return particle;
}


void UpdatePart_060(PartInstance *particle)
{
    enum { PART_MOVING_HERO_RELATIVE = 1 };
    Part060Moving *motion = (Part060Moving *)particle->update;
    float remaining;
    unsigned int color;

    if (motion->type == PART_MOVING_HERO_RELATIVE) {
        HeroState *hero = &Hero;
        particle->pos.x = hero->position.x + motion->ofs.x;
        particle->pos.y = hero->position.y + motion->ofs.y;
        particle->pos.z = hero->position.z + motion->ofs.z;
        FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
        motion->ofs.x = particle->pos.x - hero->position.x;
        motion->ofs.y = particle->pos.y - hero->position.y;
        motion->ofs.z = particle->pos.z - hero->position.z;
    }

    else
        FastVec3Add(&particle->pos, &particle->pos, &motion->vel);

    if (particle->pos.x < 2.0f || 1021.0f < particle->pos.x || particle->pos.y < 2.0f || 1021.0f < particle->pos.y || particle->pos.z < 2.0f || 1021.0f < particle->pos.z || FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    color = particle->rgba & 0xFFFFFF;
    remaining = FastIntToFloat(particle->timer - 1);
    particle->rgba = FastTweenColor(color, particle->rgba, remaining / FastIntToFloat(particle->timer));
}

void UpdatePart_061(PartInstance *particle)
{
    Part061 *motion;
    float alphaThreshold;
    Vec4 attachmentPosition;
    Vec4 cameraOffset;

    if (particle == 0)
        return;

    motion = (Part061 *)particle->update;
    if (FastDecTimer(particle->timer) || motion->parent == 0 || (signed char)motion->parent->state < 0)
        goto kill;

    motion->frame = (motion->frame + 1) & PART_ATTACHMENT_FRAME_MASK;
    if (particle->scale < 159600.0f) {
        particle->scale += transStepScale * 3989.99976f;
        if (159600.0f < particle->scale)
            particle->scale = 159600.0f;
    }

    else if (159600.0f < particle->scale) {
        particle->scale -= transStepScale * 15959.999f;
        if (particle->scale < 159600.0f)
            particle->scale = 159600.0f;
    }
    motion->rot += transStepScale * 0.001f;
    particle->rot = FastFloatToInt(motion->rot * 255.0f);
    particle->tex = PartClassTexs[PART_TEXTURE_JOINT_PULSE][motion->frame];
    if (particle->scale <= 159600.0f || 0.0f < motion->dalpha)
        motion->alpha += motion->dalpha;
    {
        float alpha;
        if (particle->scale <= 159600.0f) {
            alpha = motion->alpha;
            alphaThreshold = 0.3f;
        }

        else {
            alpha = motion->alpha;
            alphaThreshold = 0.15f;
        }
        if (!(alphaThreshold < alpha)) {
            if (alpha < 0.0f) {
            kill:
                DeletePart(particle);
                return;
            }
        }

        else {
            motion->dalpha = -motion->dalpha;
            motion->alpha = alpha + motion->dalpha;
        }
    }
    particle->rgba = (particle->rgba & 0xFFFFFF) + (FastFloatToInt(motion->alpha * 256.0f) << 24);
    motion->dist += (1.0f - motion->dist) * (transStepScale * 0.175f);
    MB_GetBonePos(motion->parent, motion->joint, &attachmentPosition);
    FastSubVec3(&cameraOffset, &GameCamera.position, &attachmentPosition);
    FastVec3Normalize(&cameraOffset, &cameraOffset, motion->dist);
    FastVec3Add(&particle->pos, &attachmentPosition, &cameraOffset);
}

PartInstance *SpawnPart_062(Vec4 *position, int alphaFadeDivisor, int particleMode)
{
    PartInstance *particle = CreatePart(62);
    if (particle) {
        Part062 *fade = (Part062 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = 0x7F7F4040;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->gs_alpha = 0x48;
        particle->scale = 30000.0f;
        particle->rot = MB_randInt(0xFF);
        *(short *)&fade->type = particleMode;
        if (particleMode >= 2)
            particleMode = 0;
        particle->tex = PartClassTexs[62][particleMode];
        fade->alphaSub = FastFloatToInt(127.0f / FastIntToFloat(alphaFadeDivisor));
        particle->timer = alphaFadeDivisor;
    }
    return particle;
}

void UpdatePart_062(PartInstance *part)
{
    PartFollowFade *fade = (PartFollowFade *)part->update;
    int rgba;
    int alpha;

    if (fade->mode == 1)
        return;

    if (fade->mode == 2) {
        part->pos.x = fade->pMoby->pos.x + fade->offset.x;
        part->pos.y = fade->pMoby->pos.y + fade->offset.y;
        part->pos.z = fade->pMoby->pos.z + fade->offset.z;
    }

    rgba = part->rgba;
    alpha = rgba >> 24;
    alpha -= fade->fadeStep;

    if (alpha <= 0) {
        DeletePart(part);
        return;
    }

    part->rgba = (rgba & 0xFFFFFF) | (alpha << 24);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_00288D50);

void UpdatePart_063(PartInstance *part)
{
    if (FastDecTimer(part->timer))
        DeletePart(part);
}

PartInstance *SpawnPart_064(Vec4 *position, Vec4 *velocity, float scale, int lifetime, float height, int beginColor, float gravity, int endColor, int additive)
{
    PartInstance *particle = CreatePart(64);
    if (particle) {
        Part064 *motion = (Part064 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        if (FastVec3DistLen(&HeroPosition, position) < 80.0f)
            particle->draw_dist = FastFloatToInt(1.0f) + 0x30;
        else
            particle->draw_dist = FastFloatToInt(1.0f) + 0x20;
        particle->gs_alpha = additive ? 0x48 : 0x44;
        particle->type = 0;
        particle->tex = PartClassTexs[64][1];
        particle->rgba = beginColor;
        particle->scale = scale * 210000.0f;
        particle->rot = (int)MB_randRangeFloat(0.0f, 255.0f);
        particle->timer = lifetime;
        CopyVec4Inline(&motion->vel, velocity);
        motion->height = height;
        motion->gravity = gravity;
        motion->endRGBA = endColor;
    }
    return particle;
}

unsigned int PartFloorBurstRandomLimit = 15;

void UpdatePart_064(PartInstance *particle)
{
    Part064 *motion = (Part064 *)particle->update;
    Vec4 emittedPosition;
    int red, green, blue;
    int emittedLifetime, debrisStartColor, debrisEndColor;
    float spawnScale;

    if (FastDecTimer(particle->timer))
        motion->vel.z -= motion->gravity;

    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    particle->rot += 2;
    if (!(particle->pos.z < motion->height))
        return;

    red = particle->rgba & 0xFF;
    green = (particle->rgba & 0xFF00) >> 8;
    blue = ((unsigned int)particle->rgba >> 16) & 0xFF;

    if (!MB_randInt(PartFloorBurstRandomLimit - 1)) {
        particle->pos.z = motion->height;
        motion->vel.x *= MB_randRangeFloat(1.0f, 3.5f);
        motion->vel.y *= MB_randRangeFloat(1.0f, 3.5f);
        motion->vel.z *= MB_randRangeFloat(-1.0f, -1.5f);
        spawnScale = particle->scale;
        spawnScale *= 0.5f;
        emittedLifetime = MB_randRange(FastScaleRoundInt(0x3C), FastScaleRoundInt(0x78));
        SpawnPart_015(&particle->pos, &motion->vel, particle->rgba, motion->endRGBA, spawnScale, emittedLifetime, 0, (unsigned char)particle->tex, (unsigned char)particle->gs_alpha);
    }

    else {
        particle->pos.z = motion->height;
        motion->vel.x += MB_randRangeFloat(-5.0f, 5.0f) * frameTime;
        motion->vel.y += MB_randRangeFloat(-5.0f, 5.0f) * frameTime;
        motion->vel.z *= MB_randRangeFloat(-0.5f, -1.0f);
        spawnScale = particle->scale;
        spawnScale *= 0.25f;
        emittedLifetime = MB_randRange(FastScaleRoundInt(0x1E), FastScaleRoundInt(0x3C));
        SpawnPart_015(&particle->pos, &motion->vel, particle->rgba, motion->endRGBA, spawnScale, emittedLifetime, 0, (unsigned char)particle->tex, (unsigned char)particle->gs_alpha);
    }

    if (Level == LEVEL_ORXON) {
        if (!MB_randInt(0x13)) {
            CopyVec4(&emittedPosition, &particle->pos);
            emittedPosition.z += 0.1f;
            SpawnPart_045(&emittedPosition, 0, ((MB_randInt(6) + 0x34) << 24) | (blue << 16) | (green << 8) | red, 0.05f, 10500.0f);
        }
        if (!MB_randInt(9)) {
            debrisStartColor = TweenColor(0x7F000000, 0x7F000000 | (blue << 16) | (green << 8) | red, MB_randRangeFloat(0.25f, 1.0f));
            debrisEndColor = TweenColor(0, 0x5F00, MB_randRangeFloat(0.5f, 1.0f));
            motion->vel.x = MB_randRangeFloat(-1.0f, 1.0f);
            motion->vel.y = MB_randRangeFloat(-1.0f, 1.0f);
            motion->vel.z = 0.0f;
            FastVec3Normalize(&motion->vel, &motion->vel, MB_randRangeFloat(1.5f, 3.0f) * frameTime);
            motion->vel.z = frameTime * 3.0f;
            CopyVec4(&emittedPosition, &particle->pos);
            emittedPosition.z -= 1.5f;
            spawnScale = MB_randRangeFloat(420000.0f, 630000.0f);
            emittedLifetime = MB_randRange(FastScaleRoundInt(0x5A), FastScaleRoundInt(0x96));
            SpawnPart_016(&emittedPosition, &motion->vel, debrisStartColor, debrisEndColor, spawnScale, emittedLifetime, 3);
        }
    }

    DeletePart(particle);
}

void UpdatePart_065(PartInstance *particle)
{
    Vec4 nextPosition;
    Part065 *motion;
    Vec4 *position;

    if (particle == 0)
        return;

    motion = (Part065 *)particle->update;
    position = &particle->pos;
    motion->alpha += transStepScale * 0.0f;
    particle->scale += transStepScale * -100.0f;
    FastVec3Add(&nextPosition, position, &motion->vel);
    if (motion->vel.x != 0.0f || motion->vel.y != 0.0f || motion->vel.z != 0.0f) {
        if (CollLine(&particle->pos, &nextPosition, PART_COLOR_DECAY_COLLISION_FLAGS, (MobyInstance *)particle, 0)) {
            CopyVec4(&particle->pos, &MemSlots.collisionPoint);
            FastVecZero(&motion->vel);
            particle->scale += particle->scale;
        }

        else {
            CopyVec4(&particle->pos, &nextPosition);
            if (motion->vel.w != 0.0f)
                motion->vel.z += motion->vel.w;

            else
                motion->vel.z += transStepScaleSq * -0.0063f;
        }
    }

    if (motion->alpha <= 0.0f || FastDecTimer(particle->timer) || particle->scale < 0.0f || nextPosition.x < 0.01f || nextPosition.y < 0.01f || nextPosition.z < 0.01f) {
        DeletePart(particle);
        return;
    }

    motion->r += transStepScale * -0.01f;
    if (motion->r < 0.0f)
        motion->r = 0.0f;
    motion->g += transStepScale * -0.03001f;
    if (motion->g < 0.0f)
        motion->g = 0.0f;
    motion->b += transStepScale * -0.05f;
    if (motion->b < 0.0f)
        motion->b = 0.0f;
    motion->alpha += transStepScale * 0.0f;
    if (motion->alpha < 0.0f)
        motion->alpha = 0.0f;

    particle->rgba = Float_To_RGBA(motion->r, motion->g, motion->b, motion->alpha);
    particle->rot--;
}

PartInstance *SpawnPart_066(Vec4 *position, int color, float size, float z)
{
    PartInstance *particle = CreatePart(66);
    if (particle) {
        Part066 *motion;
        int resolvedColor;
        float angle;
        float speed;
        CopyVec4Inline(&particle->pos, position);
        if (color == -1)
            resolvedColor = ((MB_randInt(6) + 0x14) << 24) | 0x808080;
        else
            resolvedColor = color;
        particle->rgba = resolvedColor;
        particle->draw_dist = FastFloatToInt(2.0f) + 0x20;
        particle->gs_alpha = 0x48;
        particle->type = 1;
        if (MB_randInt(0x100) & 1)
            particle->tex = *PartClassTexs[66];
        else
            particle->tex = PartClassTexs[66][1];
        particle->rot = rand();
        motion = (Part066 *)particle->update;
        particle->timer = 4;
        particle->scale = size * 210000.0f;
        angle = MB_randRot();
        speed = MB_randRangeFloat(0.0015f, 0.0025f);
        motion->vel.x = FastAngleSinF(angle) * speed;
        motion->vel.y = FastAngleCosF(angle) * speed;
        motion->vel.z = 0.0f;
        motion->expandSpeed = z;
    }
    return particle;
}

void UpdatePart_066(PartInstance *part)
{
    Part066 *motion = (Part066 *)part->update;
    int timer;

    FastVec3Add(&part->pos, &part->pos, &motion->vel);

    part->scale += motion->expandSpeed;
    part->rot += 1;

    timer = (unsigned short)part->timer - 1;
    part->timer = timer;

    if ((short)timer == 0) {
        part->rgba += 0xFF000000;
        part->timer = 2;
    }

    if ((part->rgba & 0xFF000000) == 0)
        DeletePart(part);
}

PartInstance *SpawnPart_067(MobyInstance *parent, Vec4 *position, int lifetime, float x, float y, int mode, int color, Vec4 *offset)
{
    PartInstance *particle = CreatePart(67);
    if (particle) {
        Part067 *motion = (Part067 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        motion->pParent = parent;
        motion->tOuter = x;
        motion->tInner = y;
        particle->rgba = color | 0x409B9B00;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->type = 0;
        particle->gs_alpha = 0x48;
        particle->scale = 52500.0f;
        particle->rot = MB_randInt(0xFF);
        motion->type = mode;
        motion->aliveTime = 0;
        if (mode == 0)
            particle->tex = PartClassTexs[67][0];
        else
            particle->tex = PartClassTexs[67][1];
        if (mode == 0)
            motion->alphaSub = FastFloatToInt(127.0f / FastIntToFloat(lifetime));
        if (offset) {
            motion->vel.x = offset->x;
            motion->vel.y = offset->y;
            motion->vel.z = offset->z;
        }
        particle->timer = lifetime;
    }
    return particle;
}

void UpdatePart_067(PartInstance *particle)
{
    Part067 *motion = (Part067 *)particle->update;
    Vec4 positionOffset;
    Vec4 secondaryOffset;
    Vec4 angles;
    Mtx4 secondaryRotation;
    PartInstance *spawnedParticle;
    float orbitRadius;
    float wobbleRadius;
    float initialAngle;

    if (motion->type == PART_ORBIT_TRAIL_FADE) {
        if (DecAlpha(&particle->rgba, motion->alphaSub))
            goto kill;
        if (motion->pParent == 0)
            return;
        positionOffset.x = motion->vel.x;
        positionOffset.y = motion->vel.y;
        positionOffset.z = motion->vel.z;
        FastVec3Scale(&positionOffset, &positionOffset, FastIntToFloat(motion->aliveTime));
        FastVec3Add(&particle->pos, &motion->pParent->pos, &positionOffset);
        return;
    }
    if (FastDecTimer(particle->timer))
        goto kill;
    if (particle->timer < FastScaleRoundInt(PART_ORBIT_FADE_FRAMES)) {
        if (DecAlpha(&particle->rgba, PART_ORBIT_ALPHA_STEP)) {
        kill:
            DeletePart(particle);
            return;
        }
    }
    if (motion->type == PART_ORBIT_EMITTER) {
        initialAngle = 0.0f;
        SpawnPart_067(0, &particle->pos, FastScaleRoundInt(PART_ORBIT_FADE_FRAMES), initialAngle, initialAngle, PART_ORBIT_TRAIL_FADE, (signed char)((unsigned int)particle->rgba >> 24), 0);
    }

    else {
        positionOffset.x = motion->vel.x;
        positionOffset.y = motion->vel.y;
        positionOffset.z = motion->vel.z;
        initialAngle = 0.0f;
        spawnedParticle = SpawnPart_067(motion->pParent, &particle->pos, FastScaleRoundInt(PART_ORBIT_FADE_FRAMES), initialAngle, initialAngle, PART_ORBIT_TRAIL_FADE, (signed char)((unsigned int)particle->rgba >> 24), &positionOffset);
        if (spawnedParticle)
            ((Part067 *)spawnedParticle->update)->aliveTime = motion->aliveTime;
    }
    if (motion->type != PART_ORBIT_EMITTER)
        return;
    CopyVec4Inline(&particle->pos, &motion->pParent->pos);
    orbitRadius = 2.25f;
    positionOffset.x = FastAngleSinF(motion->tOuter) * orbitRadius;
    wobbleRadius = 0.28f;
    positionOffset.y = FastAngleCosF(motion->tOuter) * orbitRadius;
    positionOffset.z = positionOffset.x;
    positionOffset.x = 0.0f;
    secondaryOffset.x = FastAngleSinF(motion->tInner) * wobbleRadius;
    secondaryOffset.y = FastAngleCosF(motion->tInner) * wobbleRadius;
    secondaryOffset.z = secondaryOffset.x;
    secondaryOffset.x = 0.0f;
    FastVecZero(&angles);
    angles.y = motion->tOuter;
    FastEulerToMtx1(&secondaryRotation, &angles);
    FastTransformVec4(&secondaryOffset, &secondaryOffset, &secondaryRotation);
    FastVec3Add(&positionOffset, &positionOffset, &secondaryOffset);
    FastVecMtx3Mult(&positionOffset, &positionOffset, &motion->pParent->transform);
    FastVec3Add(&particle->pos, &particle->pos, &positionOffset);
    motion->tOuter = FastAddRots(motion->tOuter, frameTime * 0.9599310755729675f);
    motion->tInner = FastAddRots(motion->tInner, frameTime * 4.363323211669922f);
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_00289CB8);

void UpdatePart_068(PartInstance *particle)
{
    Part068 *attachment = &((Part068TwoPoint *)particle->update)->attachment;
    MobyInstance *parent = attachment->pParent;
    Mtx4 transform;
    Vec4 offset;
    float one, width, savedWidth, jitter;
    Vec4 *position;

    if (parent == 0 || (short)parent->oClass != attachment->parent_oClass || parent->state == 0xFE || parent->state == 0xFD) {
        DeletePart(particle);
        return;
    }

    position = &particle->pos;
    one = 1.0f;
    width = attachment->start_width * MB_randRangeFloat(0.05f, one);
    savedWidth = ((Part068TwoPoint *)particle->update)->end.w;
    MB_GetBonePos(attachment->pParent, (unsigned char)attachment->joint, position);
    MB_GetBoneTransformation(attachment->pParent, (unsigned char)attachment->joint, &transform);
    jitter = FastIntToFloat(attachment->vary_percent);
    jitter = MB_randRangeFloat(-jitter, jitter);
    FastVec3Normalize(&offset, &transform.v0, (jitter / 100.0f - one) * attachment->length);
    FastVec3Add(&((Part068TwoPoint *)particle->update)->end, position, &offset);
    particle->pos.w = width;
    ((Part068TwoPoint *)particle->update)->end.w = savedWidth;
}

void UpdatePart_069(PartInstance *particle)
{
    enum { PART_SPARK_BEAM_START = 1, PART_SPARK_BEAM_END = 2, PART_SPARK_EMITTER = 3, PART_SPARK_PARENT = 4 };
    Part069 *motion = (Part069 *)particle->update;
    int mode, rotation;

    if (particle->pos.x < 2.0f || 1021.0f < particle->pos.x || particle->pos.y < 2.0f || 1021.0f < particle->pos.y || particle->pos.z < 2.0f || 1021.0f < particle->pos.z)
        goto kill;
    mode = motion->state;
    if (mode == PART_SPARK_BEAM_START)
        CopyVec4Inline(&particle->pos, &((BeamSparkVarsView *)motion->pParent->pVar)->start);

    else if (mode == PART_SPARK_EMITTER)
        CopyVec4Inline(&particle->pos, &((EmitterSparkVarsView *)motion->pParent->pVar)->position);

    else if (mode == PART_SPARK_BEAM_END)
        CopyVec4Inline(&particle->pos, &((BeamSparkVarsView *)motion->pParent->pVar)->end);

    else if (mode == PART_SPARK_PARENT) {
        float height = particle->pos.z;
        CopyVec4Inline(&particle->pos, &motion->pParent->pos);
        particle->pos.z = height + 0.2f;
    }

    else
        FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    if (particle->pos.x < 2.0f || 1021.0f < particle->pos.x || particle->pos.y < 2.0f || 1021.0f < particle->pos.y || particle->pos.z < 2.0f || 1021.0f < particle->pos.z)
        goto kill;
    rotation = (unsigned char)particle->rot;
    rotation += FastFloatToInt(MB_randRangeSigned(0.0f, 64.0f));
    if (rotation >= 0x100)
        rotation -= 0xFF;
    particle->rot = rotation;
    if (FastDecTimer(particle->timer) != 0) {
    kill:
        DeletePart(particle);
        return;
    }
    particle->rgba = (FastFloatToInt(FastIntToFloat(particle->timer) * motion->initTimerInv * FastIntToFloat(motion->initAlpha)) << 24) | motion->color;
}

void UpdatePart_070(PartInstance *part)
{
    if (--part->timer == 0) {
        part->rgba -= 1 << 24;
        part->timer = 2;
    }

    if (!(part->rgba & 0xFF000000))
        DeletePart(part);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_0028A0D8);

void UpdatePart_071(PartInstance *particle)
{
    Part071 *motion = (Part071 *)particle->update;
    Vec4 appliedDelta, motionScratch, finalMotion;
    float blendOrDistance;
    int rgb;

    if (worldUpdateTime & 1)
        particle->rot++;

    blendOrDistance = FastVec3Dist(&particle->pos, &Hero.cgPos);
    if (blendOrDistance < 5.0f && 0.0f < motion->p78Var->closePt.z) {
        FastSubVec3(&motionScratch, &motion->p78Var->closePt, &particle->pos);
        if (0.5f < FastVec3Length2(&motionScratch)) {
            FastVec3Normalize(&motionScratch, &motionScratch, 0.1f / blendOrDistance);
            FastVec3Add(&particle->pos, &particle->pos, &motionScratch);
        }

        else {
            FastVec3Normalize(&motionScratch, &motionScratch, 0.005f);
            MB_compressVector(&motionScratch, &motion->vel2);
        }
    }

    blendOrDistance = (2.5f - (blendOrDistance - 0.5f)) / 2.5f;
    if (1.0f < blendOrDistance)
        blendOrDistance = 1.0f;

    else if (blendOrDistance < 0.0f)
        blendOrDistance = 0.0f;

    particle->rgba = FastTweenColor(motion->rgba1, motion->rgba2, blendOrDistance);

    if (motion->shootTimer) {
        *T0_COUNT = 0;
        MB_decompressVector(&appliedDelta, &motion->vel1);
        FastVec3Add(&particle->pos, &particle->pos, &appliedDelta);
        blendOrDistance = FastIntToFloat(particle->timer) / FastIntToFloat(motion->shootTimer);
        particle->rgba = FastTweenColor(particle->rgba & 0xFFFFFF, particle->rgba, 1.0f - blendOrDistance);
        if (FastDecTimer(particle->timer)) {
            motion->shootTimer = 0;
            particle->timer = motion->slowTimer;
        }
    }

    else if (motion->slowTimer) {
        MB_decompressVector(&motionScratch, &motion->vel1);
        MB_decompressVector(&finalMotion, &motion->vel2);
        FastVecLerp(&appliedDelta, &finalMotion, &motionScratch, FastIntToFloat(particle->timer) / FastIntToFloat(motion->slowTimer));
        FastVec3Add(&particle->pos, &particle->pos, &appliedDelta);
        if (FastDecTimer(particle->timer)) {
            motion->slowTimer = 0;
            particle->timer = motion->fadeTimer;
        }
    }

    else {
        MB_decompressVector(&appliedDelta, &motion->vel2);
        FastVec3Add(&particle->pos, &particle->pos, &appliedDelta);
        rgb = particle->rgba & 0xFFFFFF;
        particle->rgba = FastTweenColor(rgb, particle->rgba, FastIntToFloat(particle->timer) / FastIntToFloat(motion->fadeTimer));
        if (FastDecTimer(particle->timer))
            DeletePart(particle);
    }
}

PartInstance *SpawnPart_072(Vec4 *position, Vec4 *velocity, int type, float velocityW)
{
    PartInstance *particle = CreatePart(72);
    if (particle) {
        Part072 *motion;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = 0x7FFFFFFF;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x40;
        particle->gs_alpha = 0x48;
        particle->type = 0;
        if (type >= 0)
            particle->scale = MB_randRangeFloat(20000.0f, 40000.0f);
        else
            particle->scale = MB_randRangeFloat(40000.0f, 80000.0f);
        motion = (Part072 *)particle->update;
        particle->rot = MB_randInt(8) + 0x1C;
        particle->tex = *PartClassTexs[72];
        motion->type = type;
        CopyVec4Inline(&motion->vel, velocity);
        motion->spawnedSmoke = 0;
        motion->rot = MB_randInt(12) - 6;
        motion->vel.w = velocityW;
        motion->scaleFactor = particle->scale * 0.1f;
        if (type >= 0) {
            motion->scaleFactor = particle->scale * 0.05f;
            if (MB_randInt(30) == 0)
                motion->spawnedSmoke = -40;
            else if (MB_randInt(30) == 0)
                motion->spawnedSmoke = -1;
        }
    }
    return particle;
}

void UpdatePart_072(PartInstance *part)
{
    part->rot += ((PartRotationMotion *)part->update)->rotationStep;
    if (part->scale <= 0.0f) {
        part->scale = 0.0f;
        DeletePart(part);
    }
}

void UpdatePart_073(PartInstance *particle)
{
    Vec4 velocity;
    Vec4 groundProbe;
    Vec4 groundRecheck;
    Vec4 *motion = &((Part000 *)particle->update)->vel;
    float groundHeight;
    int gridX;
    int gridY;
    Vec4 *position;

    groundHeight = motion->w;
    if (particle->pos.x < 0.0f || particle->pos.y < 0.0f || 512.0f < particle->pos.x || 512.0f < particle->pos.y) {
        DeletePart(particle);
        return;
    }
    if (particle->pos.z < groundHeight) {
        CopyVec4(&velocity, &particle->pos);
        MB_SpawnGridParticles(&velocity);
        DeletePart(particle);
        return;
    }

    CopyVec4(&velocity, motion);
    gridX = particle->pos.x;
    gridY = particle->pos.y;
    velocity.w = 0.0f;
    FastVec3Add(&particle->pos, &particle->pos, &velocity);
    FastVec3Add(&particle->pos, &particle->pos, &PartGridDrift);
    if (gridX != (int)particle->pos.x || gridY != (int)particle->pos.y) {
        CopyVec4(&groundProbe, &particle->pos);
        groundHeight = MB_SampleByteGrid(&groundProbe);
        if (groundHeight < PartGridMinimumGround)
            groundHeight = PartGridMinimumGround;

        else {
            CopyVec4(&groundRecheck, &particle->pos);
            groundHeight = MB_SampleByteGrid(&groundRecheck);
        }
        if (particle->pos.z < groundHeight) {
            CopyVec4(&groundProbe, &particle->pos);
            MB_SpawnGridParticles(&groundProbe);
            DeletePart(particle);
            return;
        }
    }

    velocity.x = 0.0f;
    velocity.y = 0.0f;
    velocity.w = 0.0f;
    velocity.z = -(frameTimeSq * 0.5f);
    FastVec3Add(motion, &velocity, motion);
    motion->w = groundHeight + PartGridClearance;
}

void FastMtx3Transpose(Mtx4 *out, Mtx4 *source);

PartInstance *SpawnPart_074(MobyInstance *parent, Vec4 *position, Vec3 *velocity, Part074_fixed *fixed, int additive)
{
    PartInstance *particle = CreatePart(74);
    if (particle) {
        Vec4 offset;
        Mtx4 inverse;
        particle->draw_dist = FastFloatToInt(4.0f) + 0xA0;
        particle->gs_alpha = additive ? 0x48 : 0x44;
        particle->type = 0;
        particle->tex = *PartClassTexs[74];
        Part074 *motion = (Part074 *)particle->update;
        particle->rot = rand();
        particle->scale = 0.0f;
        CopyVec4Inline(&particle->pos, position);
        motion->vel.x = velocity->x;
        motion->vel.y = velocity->y;
        motion->vel.z = velocity->z;
        FastSubVec3(&offset, position, &parent->pos);
        ZeroVec4Inline(&inverse.v0);
        ZeroVec4Inline(&inverse.v1);
        ZeroVec4Inline(&inverse.v2);
        ZeroVec4Inline(&inverse.v3);
        FastMtx3Transpose(&inverse, &parent->transform);
        FastTransformVec4(&offset, &offset, &inverse);
        motion->ofs.x = offset.x;
        motion->ofs.y = offset.y;
        motion->ofs.z = offset.z;
        motion->pParent = parent;
        motion->fixed = fixed;
        particle->timer = fixed->lifeSpan;
        particle->rgba = fixed->beginColor;
    }
    return particle;
}

void UpdatePart_074(PartInstance *particle)
{
    Part074 *motion = (Part074 *)particle->update;
    Part074_fixed *appearance = motion->fixed;
    Vec4 velocity;
    Vec4 offset;
    Vec4 transformedOffset;
    MobyInstance *parent;
    float decay;
    float scale;
    int elapsed;

    elapsed = appearance->lifeSpan - particle->timer;
    scale = FastIntToFloat(appearance->maxScale * elapsed / appearance->lifeSpan + appearance->startScale);
    decay = transStepScale * -0.01999998f + 1.0f;
    particle->scale = scale * 1000.0f;
    velocity.x = motion->vel.x;
    velocity.y = motion->vel.y;
    velocity.z = motion->vel.z;
    FastVec3Scale(&velocity, &velocity, decay);
    motion->vel.x = velocity.x;
    motion->vel.y = velocity.y;
    motion->vel.z = velocity.z;
    parent = motion->pParent;
    if (parent != 0 && parent->state != 0xFE && parent->state != 0xFD) {
        offset.x = motion->ofs.x;
        offset.y = motion->ofs.y;
        offset.z = motion->ofs.z;
        FastVec3Add(&offset, &offset, &velocity);
        motion->ofs.x = offset.x;
        motion->ofs.y = offset.y;
        motion->ofs.z = offset.z;
        FastVecMtx3Mult(&transformedOffset, &offset, &motion->pParent->transform);
        FastVec3Add(&particle->pos, &motion->pParent->pos, &transformedOffset);
    }

    else {
        DeletePart(particle);
        return;
    }

    particle->rot++;
    particle->rgba = TweenColor(appearance->endColor, appearance->beginColor, (float)particle->timer / FastIntToFloat(appearance->lifeSpan));
    if (FastDecTimer(particle->timer))
        DeletePart(particle);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_0028AAE0);

void UpdatePart_075(PartInstance *particle)
{
    Part075 *motion = (Part075 *)particle->update;
    float speed, velocityScale, scale;

    particle->rot += (unsigned char)motion->rot;
    FastVec3Add(&particle->pos, &particle->pos, &motion->vel);
    motion->vel.z -= transStepScaleSq * 0.003f;
    speed = FastVec3Length(&motion->vel.x);
    velocityScale = ((speed * 0.97f - 1.0f) * transStepScale + 1.0f) / speed;
    motion->vel.x *= velocityScale;
    motion->vel.y *= velocityScale;
    if (!FastDecTimer(particle->timer)) {
        scale = particle->scale + (motion->scaleFactor + motion->scaleFactor);
        particle->scale = scale;
        if (scale < 15000.0f)
            particle->scale = 15000.0f;
    }

    else if (DecAlpha(&particle->rgba, motion->alphaDec)) {
        particle->scale = 0;
        DeletePart(particle);
    }
}

// Unreferenced retail literal-pool entries between the two live small-data scalars.
extern const unsigned int PartLiteralSignedMask __attribute__((section(".sdata"))) = 0x7FFFFFFF;
extern const unsigned int PartLiteralByteMask __attribute__((section(".sdata"))) = 0xFF;
extern const float PartLiteralHalf __attribute__((section(".sdata"))) = 0.5f;
extern const float PartLiteralZero __attribute__((section(".sdata"))) = 0.0f;
extern const unsigned int PartLiteralNine __attribute__((section(".sdata"))) = 9;

int PartFadeAlphaStep = 19;

void UpdatePart_076(PartInstance *part)
{
    DecAlpha(&part->rgba, PartFadeAlphaStep);

    if (FastDecTimer(part->timer) != 0)
        DeletePart(part);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_0028AC50);

typedef int Vec4Quad __attribute__((mode(TI)));

void UpdatePart_077(PartInstance *part)
{
    Vec4 origin;
    float duration;
    float fraction;

    *(Vec4Quad *)&origin = *(Vec4Quad *)&((Part000 *)part->update)->vel;

    duration = origin.w;
    origin.w = 0.0f;

    fraction = FastIntToFloat(part->timer) / duration;
    part->rgba = (FastFloatToInt(fraction * 38.0f) << 24) | 0x808080;
    part->rot = FastFloatToInt(fraction * 33.0f);

    FastVec3Add(&part->pos, &part->pos, &origin);

    if (FastDecTimer(part->timer))
        DeletePart(part);
}

PartInstance *SpawnPart_078(Vec4 *position, int lifetime, int color, int mode, int rotationSpeed, Vec3 *velocity, MobyInstance *target, float initialScale, float finalScale)
{
    PartInstance *particle = CreatePart(78);
    if (particle) {
        Vec3 *particleVelocity;
        Part078 *motion = (Part078 *)particle->update;
        CopyVec4Inline(&particle->pos, position);
        particle->rgba = color;
        particle->gs_alpha = 0x48;
        particle->draw_dist = FastFloatToInt(4.0f) + 0x20;
        particle->type = 0;
        particle->tex = *PartClassTexs[78];
        particle->timer = lifetime;
        particle->scale = initialScale * 210000.0f;
        if (mode == 0)
            particle->rot = 0;
        else if (mode == 1)
            particle->rot = 0x20;
        else
            particle->rot = MB_randInt(0xFF);
        motion->initScale = particle->scale;
        motion->finalScale = finalScale * 210000.0f;
        motion->initTime = lifetime;
        motion->rotSpeed = rotationSpeed;
        motion->initAlpha = color >> 24;
        motion->pTarget = target;
        motion->zOfs = 0;
        if (target) {
            TargetVars *data = MB_GetTargetVars(target);
            if (data)
                motion->zOfs = data->targetHeight;
        }
        particleVelocity = &motion->vel;
        particleVelocity->x = velocity->x;
        particleVelocity->y = velocity->y;
        particleVelocity->z = velocity->z;
    }
    return particle;
}



extern const unsigned int PartLiteralReservedZero __attribute__((section(".sdata"))) = 0;
extern const unsigned int PartLiteralSeventySix __attribute__((section(".sdata"))) = 76;
float PartProximityCorrectionLength = 0.2f;

void UpdatePart_078(PartInstance *particle)
{
    Part078 *motion = (Part078 *)particle->update;
    Vec4 *position;
    float fraction;
    Vec4 velocity;
    Vec4 targetDelta;
    Vec4 correction;
    Vec3 *particleVelocity;
    int alpha;

    particle->rot += (unsigned char)motion->rotSpeed;
    if (motion->initTime - particle->timer < 6) {
        int initialAlpha;
        int halfAlpha;
        fraction = (float)(motion->initTime - particle->timer) / 5.0f;
        particle->scale = motion->finalScale + ((motion->initScale + motion->finalScale) * 0.5f - motion->finalScale) * fraction;
        halfAlpha = (unsigned char)motion->initAlpha >> 1;
        initialAlpha = (unsigned char)motion->initAlpha;
        alpha = FastFloatToInt((float)initialAlpha + (float)(halfAlpha - initialAlpha) * fraction);
    }

    else {
        fraction = (float)particle->timer / FastIntToFloat(motion->initTime - 6);
        particle->scale = motion->initScale + ((motion->initScale + motion->finalScale) * 0.5f - motion->initScale) * fraction;
        alpha = FastFloatToInt((float)((unsigned char)motion->initAlpha >> 1) * fraction + 0.0f);
    }

    position = &particle->pos;
    particle->rgba = (alpha << 24) | (particle->rgba & 0xFFFFFF);
    CopyPartVelocity(&velocity, &motion->vel);
    FastVec3Add(position, position, &velocity);

    if (motion->pTarget != 0) {
        FastSubVec3(&targetDelta, &motion->pTarget->pos, position);
        if (targetDelta.x <= 2.0f && targetDelta.y <= 2.0f) {
            FastVec3Cross(&correction, &targetDelta, &ParticleProximityAxis);
            FastVec3Normalize(&correction, &correction, PartProximityCorrectionLength);
            FastVec3Add(position, position, &correction);
            if (targetDelta.x <= 0.5f && targetDelta.y <= 0.5f)
                FastVec3Normalize(&velocity, &targetDelta, 0.03f);

            else
                FastVec3Normalize(&velocity, &targetDelta, FastVec3Length2(&velocity));
            particleVelocity = &motion->vel;
            particleVelocity->x = velocity.x;
            particleVelocity->y = velocity.y;
            velocity.z += 0.02f;
            particleVelocity->z = velocity.z;
        }
    }

    if (FastDecTimer(particle->timer))
        DeletePart(particle);
}

void UpdatePart_079(PartInstance *particle)
{
    Part079 *motion = (Part079 *)particle->update;
    int color;

    if (motion->pParent) {
        motion->ofs.x += motion->vel.x;
        motion->ofs.y += motion->vel.y;
        motion->ofs.z += motion->vel.z;
        FastVec3Add(&particle->pos, &motion->pParent->pos, &motion->ofs);
    }

    else {
        particle->pos.x += motion->vel.x;
        particle->pos.y += motion->vel.y;
        particle->pos.z += motion->vel.z;
    }

    if (FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }
    if (motion->pParent) {
        color = particle->rgba & 0xFFFFFF;
        particle->rgba = FastTweenColor(color, particle->rgba, FastIntToFloat(particle->timer - 1) / FastIntToFloat(particle->timer));
    }

    else
        particle->rgba = FastTweenColor(0, particle->rgba, FastIntToFloat(particle->timer - 1) / FastIntToFloat(particle->timer));
}

void UpdatePart_080(PartInstance *particle)
{
    float remaining;

    if (particle->pos.x < 2.0f || 1021.0f < particle->pos.x || particle->pos.y < 2.0f || 1021.0f < particle->pos.y || particle->pos.z < 2.0f || 1021.0f < particle->pos.z || FastDecTimer(particle->timer)) {
        DeletePart(particle);
        return;
    }

    if (((Part080 *)particle->update)->type) {
        particle->scale *= 0.99f;
        remaining = FastIntToFloat(particle->timer - 1);
        particle->rgba = FastTweenColor(0x30FFFFFF, particle->rgba, remaining / FastIntToFloat(particle->timer));
    }

    else {
        particle->scale *= 0.95f;
        remaining = FastIntToFloat(particle->timer - 1);
        particle->rgba = FastTweenColor(0x603F1008, particle->rgba, remaining / FastIntToFloat(particle->timer));
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/partupd", func_0028B408);

PartGridSettings PartGridConfig __attribute__((section(".sdata"))) = {{0.0f, 0.0f, 0.0f, 0.0f}, 0.0f};
