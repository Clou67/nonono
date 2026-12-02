#include "common.h"
#include "vuchain.h"
#include "draw.h"
#include "font.h"
#include "fastfunc.h"
#include "mathfunc_inline.h"
#include "vtbl.h"
#include "camera.h"
#include "hero.h"
#include "part.h"

void Camera_ClearPolar(Polar *polar)
{
    polar->azimuth = 0.0f;
    polar->elevation = 0.0f;
    polar->radius = 0.0f;
    polar->rotY = 0.0f;
    polar->rotZ = 0.0f;
}

void Cam_CopyRotWrapped(Polar *out, Polar *polar, float yawOffset)
{
    out->azimuth = FastAddRots(polar->azimuth, yawOffset);
    out->elevation = polar->elevation;
    out->radius = polar->radius;
    out->rotY = polar->rotY;
    out->rotZ = polar->rotZ;
}

struct CameraControlBlock {
    unsigned char data[0x280];
};

struct CameraControlBuffers {
    CameraControlBlock current;
    CameraControlBlock unk_280;
    CameraControlBlock backup;
};

extern UpdateCam BackupCamera;
extern CameraControlBuffers CameraControls;

void BackupCurrentCam(void)
{
    FastMemCopy16(&BackupCamera, GameCamera.pCurrentUpdCam, sizeof(BackupCamera));
    FastMemCopy16(&CameraControls.backup, &CameraControls.current, sizeof(CameraControls.backup));
    BackupCamera.control = &CameraControls.backup;
}

void ExecuteCamPostUpdFuncs(void)
{
    for (int index = 0; index < CameraPostUpdateCount; index++)
        CameraPostUpdateCallbacks[index]();
    CameraPostUpdateCount = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_FindCameraOfType);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", func_0020CE30);

float Cam_InterpValues(float start, float target, float gain, float damping, float limit, float *speed)
{
    float delta = target - start;
    *speed += gain * delta - damping * *speed;
    if (limit != 0.0f) {
        if (*speed > limit)
            *speed = limit;

        else if (*speed < -limit)
            *speed = -limit;
    }

    if (*speed > FastAbsF(delta))
        *speed = FastAbsF(delta);

    else if (*speed < -FastAbsF(delta))
        *speed = -FastAbsF(delta);

    return start + *speed;
}

float Cam_InterpAngles(float start, float target, float gain, float damping, float limit, float *speed)
{
    float delta = FastSubRots(target, start);
    *speed += gain * delta - damping * *speed;
    if (limit != 0.0f) {
        if (*speed > limit)
            *speed = limit;

        else if (*speed < -limit)
            *speed = -limit;
    }

    if (*speed > FastAbsF(delta))
        *speed = FastAbsF(delta);

    else if (*speed < -FastAbsF(delta))
        *speed = -FastAbsF(delta);

    return FastAddRots(start, *speed);
}

void Camera_DeactivateCurrent(void)
{
    GameCamera.pCurrentUpdCam->activation.deactivate = 1;
    GameCamera.pCurrentUpdCam->activation.activate = 0;
}

MobyInstance *SpawnMoby_1007(Vec4 *position);
void DeleteMoby(MobyInstance *moby);

void camera_HandleCollWithHero(UpdateCam *camera)
{
    CameraStatics *statics = &GameCamera.camStatics;

    if (!camera->type) {
        if (!statics->pCamColl)
            statics->pCamColl = SpawnMoby_1007(&GameCamera.position);
    }
    else if (statics->pCamColl) {
        DeleteMoby(statics->pCamColl);
        statics->pCamColl = 0;
    }
}

void Camera_runSetupToNewCam(UpdateCam *pCam)
{
    void (*callback)(UpdateCam *) = cameraupdate_vtbl[pCam->funcIdx].activate;

    if (callback)
        callback(pCam);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_switchtoNewCam);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_ActivationCheckPriority);

void Camera_Exit(UpdateCam *pCam)
{
    void (*callback)(UpdateCam *) = cameraupdate_vtbl[pCam->funcIdx].exit;

    if (callback)
        callback(pCam);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", UpdateAllCameras);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_Pos2Polar3d);

void Camera_InitBlenderPolarHero(void)
{
    Vec4 forward, right, up;
    CamBlender *blender = &GameCamera.blender;
    FastVec3Normalize(&forward, &Hero.moby->transform.v0, 1.0f);
    FastVec3Normalize(&right, &Hero.moby->transform.v1, 1.0f);
    FastVec3Normalize(&up, &Hero.moby->transform.v2, 1.0f);
    CopyVec4Inline(&blender->blendData.polarData.fwd, &forward);
    CopyVec4Inline(&blender->blendData.polarData.up, &up);
    Camera_Pos2Polar3d((Vec4 *)&blender->blendData.polarData.orgPol, &blender->blendData.polarData.pos, &Hero.position, &forward, &right, &up);
    CopyVec4Inline(&blender->blendData.polarData.orgQuat, &blender->blendData.polarData.q);
}

extern Vec4 camPosOffset __attribute__((section(".data")));
void FastVec3Add(Vec4 *out, Vec4 *first, Vec4 *second);
enum { CAMERA_BLEND_WITH_POSITION_OFFSET = 2 };

void Camera_CopyLastQuatToPolar(void)
{
    CamBlender *blender = &GameCamera.blender;

    if (!blender->type) {
        Vec4 *position = &blender->blendData.polarData.pos;
        CopyVec4Inline(position, &blender->blendData.posData.pos);
        if (blender->reqType == CAMERA_BLEND_WITH_POSITION_OFFSET)
            FastVec3Add(position, &camPosOffset, position);
        CopyVec4Inline(&blender->blendData.polarData.q, &blender->blendData.posData.q);
    }
}

void Camera_CopyLastPolarToQuat(void)
{
    CamBlender *blender = &GameCamera.blender;

    if (blender->type) {
        CopyVec4Inline(&blender->blendData.posData.pos, &blender->blendData.polarData.pos);
        CopyVec4Inline(&blender->blendData.posData.q, &blender->blendData.polarData.q);
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_InitBlender);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_BlendCamsPosQuat);

int Camera_BlendCamsPolQuat(UpdateCam *targetCamera, CamBlenderPolarQuat *orbit) {
    enum {
        CAMERA_TRANSITION_KIND_STORED_FOCUS_ORBIT = 2
    };
    Vec4 orbitAngles;
    Vec4 forward_axis;
    Vec4 horizontal_axis;
    Vec4 vertical_axis;
    Vec4 focus_position;
    Vec4 camera_offset;
    Vec4 projected_difference;
    Vec4 axis_projection;
    Mtx3 rotationMatrix;
    Vec4 smoothed_axis_0;
    Vec4 smoothed_axis_1;
    Vec4 rotation_reference;
    Vec4 rotation_quaternion;
    float          step;
    float          orbit_yaw_delta;
    float          orbit_pitch_delta;
    float          alignment_angle;
    float          rotation_step;
    float          roll_sign;
    float          tilt_sign;
    float          projection;
    HeroState *hero_state;

    if (orbit->interpFrames <= 0) {
        return 1;
    }
    step = 1.0f / MB_CosineInterpolate(
                      1.0f, (float)orbit->reqInterpFrames, (float)orbit->interpFrames * orbit->interpMaxInv);
    if (GameCamera.blender.type == CAMERA_TRANSITION_KIND_STORED_FOCUS_ORBIT) {
        CopyVec4Inline(&focus_position, &HeroPosition);
        CopyVec4Inline(&forward_axis, &orbit->fwd);
        CopyVec4Inline(&vertical_axis, &orbit->up);
        FastVec3Cross(&horizontal_axis, &forward_axis, &vertical_axis);
        Camera_Pos2Polar3d(&orbitAngles,
                              &targetCamera->pos,
                              &focus_position,
                              &forward_axis,
                              &horizontal_axis,
                              &vertical_axis);
    } else {
        CopyVec4Inline(&focus_position, &targetCamera->pos);
        hero_state = &Hero;
        FastVec3Normalize(&forward_axis, &hero_state->moby->transform.v0, 1.0f);
        FastVec3Normalize(&vertical_axis, &hero_state->moby->transform.v2, 1.0f);
        orbitAngles.z = 0.0f;
        orbitAngles.y = 0.0f;
        orbitAngles.x = 3.1415927f;
    }
    orbit_yaw_delta = FastSubRots(orbitAngles.x, orbit->orgPol.azimuth);
    orbit->orgPol.azimuth = FastAddRots(orbit->orgPol.azimuth, orbit_yaw_delta * step);
    orbit_pitch_delta = FastSubRots(orbitAngles.y, orbit->orgPol.elevation);
    orbit->orgPol.elevation = FastAddRots(orbit->orgPol.elevation, orbit_pitch_delta * step);
    orbit->orgPol.radius = orbit->orgPol.radius + (orbitAngles.z - orbit->orgPol.radius) * step;
    FastVec3Normalize(&camera_offset, &forward_axis, orbit->orgPol.radius);
    MB_RotateQuatAxisAngle(&camera_offset, &camera_offset, &vertical_axis, orbit->orgPol.azimuth);
    FastVec3Cross(&horizontal_axis, &camera_offset, &vertical_axis);
    FastVec3Normalize(&horizontal_axis, &horizontal_axis, 1.0f);
    MB_RotateQuatAxisAngle(&camera_offset, &camera_offset, &horizontal_axis, orbit->orgPol.elevation);
    FastVec3Add(&orbit->pos, &focus_position, &camera_offset);
    if (CameraPositionFrozen[0] == 0) {
        CopyVec4Inline(&GameCamera.position, &orbit->pos);
    }
    FastQuaternionToMtx4Identity(&orbit->orgQuat, (Mtx4 *)&rotationMatrix);
    projection = FastVec3Dot(&rotationMatrix.v2, &targetCamera->mtx.v0);
    FastVec3Scale(&axis_projection, &rotationMatrix.v2, projection);
    FastSubVec3(&projected_difference, &targetCamera->mtx.v0, &axis_projection);
    alignment_angle =
        1.5707964f - FastArcSin(FastVec3Dot(&rotationMatrix.v0, &projected_difference) /
                                  FastVec3Length2(&projected_difference));
    roll_sign = -1.0f;
    if (FastVec3Dot(&projected_difference, &rotationMatrix.v1) >= 0.0f) {
        roll_sign = 1.0f;
    }
    alignment_angle = alignment_angle * roll_sign;
    if (FastAbsF(orbit_yaw_delta) > 1.5707964f &&
        ((orbit_yaw_delta >= 0.0f && roll_sign < 0.0f) ||
         (orbit_yaw_delta < 0.0f && roll_sign >= 0.0f))) {
        if (alignment_angle < 0.0f) {
            alignment_angle += 6.2831855f;
        } else {
            alignment_angle -= 6.2831855f;
        }
    }
    rotation_step = alignment_angle * step;
    if (FastAbsF(rotation_step) < 1e-5f) {
        CopyVec4Inline(&smoothed_axis_0, &rotationMatrix.v0);
        CopyVec4Inline(&smoothed_axis_1, &rotationMatrix.v1);
    } else {
        MB_AxisAngleToQuat(&rotation_reference, &rotationMatrix.v2, rotation_step);
        MB_QuatMultiply(&smoothed_axis_0, &rotationMatrix.v0, &rotation_reference);
        MB_QuatMultiply(&smoothed_axis_1, &rotationMatrix.v1, &rotation_reference);
    }
    if (FastAbsF(alignment_angle) < 1e-5f) {
        CopyVec4Inline(&rotation_reference, &rotationMatrix.v0);
    } else {
        MB_AxisAngleToQuat(
            &rotation_quaternion, &rotationMatrix.v2, alignment_angle);
        MB_QuatMultiply(&rotation_reference, &rotationMatrix.v0, &rotation_quaternion);
    }
    alignment_angle = 1.5707964f - FastArcSin(FastVec3Dot(&rotation_reference, &targetCamera->mtx.v0));
    projection = FastVec3Dot(&rotation_reference, &targetCamera->mtx.v2);
    tilt_sign = -1.0f;
    if (projection >= 0.0f) {
        tilt_sign = 1.0f;
    }
    alignment_angle *= tilt_sign;
    MB_RotateQuatAxisAngle(
        &smoothed_axis_0, &smoothed_axis_0, &smoothed_axis_1, alignment_angle * step);
    FastVec3Normalize(&GameCamera.orientMtx.forward, &smoothed_axis_0, 1.0f);
    FastVec3Cross(&GameCamera.orientMtx.right, &GameCamera.orientMtx.forward, &ParticleProximityAxis);
    FastVec3Normalize(&GameCamera.orientMtx.right, &GameCamera.orientMtx.right, -1.0f);
    FastVec3Cross(&GameCamera.orientMtx.up, &GameCamera.orientMtx.right, &GameCamera.orientMtx.forward);
    MB_TransformToQuat(&orbit->q, (Mtx4 *)&GameCamera.orientMtx);
    MB_TransformToQuat(&orbit->orgQuat, (Mtx4 *)&GameCamera.orientMtx);
    FastDecTimer(orbit->interpFrames);
    return 0;
}

void Camera_BlendCams(UpdateCam *camera)
{
    CamBlender *blender = &GameCamera.blender;
    int complete;
    if (!blender->type)
        complete = Camera_BlendCamsPosQuat(camera, &blender->blendData.posData);

    else
        complete = Camera_BlendCamsPolQuat(camera, &blender->blendData.polarData);

    if (complete) {
        if (!CameraPositionFrozen[0]) {
            CopyVec4Inline(&GameCamera.orientMtx.forward, &camera->mtx.v0);
            CopyVec4Inline(&GameCamera.orientMtx.right, &camera->mtx.v1);
            CopyVec4Inline(&GameCamera.orientMtx.up, &camera->mtx.v2);
            CopyVec4Inline(&GameCamera.position, &camera->pos);
            blender->type = 0;
        }

        else
            blender->type = 0;

        blender->state = 0;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", HandleCameraShake);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_UpdateHeroInfo);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_UpdateUnderWater);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", func_0020EB38);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_SetCollFlags);

void Camera_HandleScreenFade(void)
{
    if (GameCamera.camStatics.fadeSpeed != 0.0f) {
        screenFade -= GameCamera.camStatics.fadeSpeed;
        if (screenFade <= 0.0f) {
            GameCamera.camStatics.fadeSpeed = 0.0f;
            screenFade = 0.0f;
        }
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", UpdateCameras);

int Camera_GetFuncIdx(int type)
{
    int index;
    for (index = 0; cameraupdate_vtbl[index].id != -1 && cameraupdate_vtbl[index].id != type; index++)
        ;
    return index;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_resetToFollow);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", InitCameras);

void Camera_Polar2Pos(Vec4 *out, PolarSm *polar, Vec4 *origin)
{
    out->x = polar->radius * FastAngleSinF(polar->elevation) * FastAngleSinF(polar->azimuth);
    out->y = polar->radius * FastAngleSinF(polar->elevation) * FastAngleCosF(polar->azimuth);
    out->z = polar->radius * FastAngleCosF(polar->elevation);
    out->w = 0.0f;

    FastVec3Add(out, out, origin);
}

void FastSubVec3(Vec4 *out, Vec4 *first, Vec4 *second);
float FastSubRots(float first, float second);
float FastVec3Length2(Vec4 *vector);

int Camera_Pos2Polar(PolarSm *out, Vec4 *position, Vec4 *origin)
{
    Vec4 delta;
    FastSubVec3(&delta, position, origin);
    out->elevation = FastArcTan(FastVec3Length(&delta.x), delta.z);
    float azimuth = FastArcTan(delta.x, delta.y);
    FastSubRots(azimuth, out->azimuth);
    out->azimuth = azimuth;
    out->radius = FastVec3Length2(&delta);

    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_CollSphereBump);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", func_0020F478);

struct LensFlareMoby {
    char pad_00[0x10];
    float pos[4];
    unsigned char flags;
};

// The lens flare: 16 sprites along the line from the flare source's screen
// position through the screen centre.
struct LensFlare {
    LensFlareMoby *moby;
    int state;
    float intensity;
    int pad_0C;
    short alpha[16];
    short tex[16];
    int color[16];
    float dist[16];
    float scale[16];
};

extern LensFlare LensFlareState;
void ScreenPosFromWorldSpace(float *out, float *position);

void Camera_DrawReticule(void)
{
    float scr[4];
    float ctr[4];
    float screen_center_delta[4];
    float sprite_center_offset[4];
    float at[4];
    float dist;
    float fade;
    float fx;
    float fy;
    float half;
    int i;
    int texture_size;
    long tex;
    int rgba;
    int quad_size;
    int x;
    int y;

    if (LensFlareState.state != 1 || (LensFlareState.moby->flags & 0x80)) {
        LensFlareState.state = 0;
        return;
    }
    if (LensFlareState.intensity <= 0.0f) {
        return;
    }
    dist = FastVec3Dist((Vec4 *)&GameCamera.position, (Vec4 *)LensFlareState.moby->pos);
    ctr[0] = FastIntToFloat(Scrn.halfX);
    ctr[1] = FastIntToFloat(Scrn.halfY);
    ScreenPosFromWorldSpace(scr, LensFlareState.moby->pos);
    scr[0] = (scr[0] - FastIntToFloat(Scrn.minX)) * 0.0625f;
    scr[1] = (scr[1] - FastIntToFloat(Scrn.minY)) * 0.0625f;
    screen_center_delta[0] = ctr[0] - scr[0];
    screen_center_delta[1] = ctr[1] - scr[1];
    for (i = 0; i < 16; i++) {
        tex = FontSet(LensFlareState.tex[i] + 6);
        texture_size = (i != 0) ? 0x20 : 0x40;
        sprite_center_offset[0] = screen_center_delta[0] * LensFlareState.dist[i];
        sprite_center_offset[1] = screen_center_delta[1] * LensFlareState.dist[i];
        at[0] = ctr[0] + sprite_center_offset[0];
        at[1] = ctr[1] + sprite_center_offset[1];
        fade = dist - 5.0f;
        if (fade > 1.0f) {
            fade = 1.0f;
        } else if (fade < 0.0f) {
            fade = 0.0f;
        }
        fx = FastAbsF(screen_center_delta[0]) / ctr[0] * -5.0f + 5.5f;
        if (fx > 1.0f) {
            fx = 1.0f;
        } else if (fx < 0.0f) {
            fx = 0.0f;
        }
        fy = FastAbsF(screen_center_delta[1]) / ctr[1] * -5.0f + 5.5f;
        if (fy > 1.0f) {
            fy = 1.0f;
        } else if (fy < 0.0f) {
            fy = 0.0f;
        }
        fade = fade * (fx * fy);
        rgba = (FastFloatToInt(fade * LensFlareState.alpha[i]) << 24) | (LensFlareState.color[i] & 0xFFFFFF);
        quad_size = FastFloatToInt(texture_size * LensFlareState.scale[i]);
        half = quad_size >> 1;
        x = FastFloatToInt(at[0] - half);
        y = FastFloatToInt(at[1] - half);
        DrawSprite(x, y, quad_size, quad_size, 0, 0, texture_size, texture_size, rgba, tex);
    }
    LensFlareState.intensity = 0.0f;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", DrawCrosshairSprite);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", func_0020FB58);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", DrawTargetCrosshair);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", TargetCrosshairDraw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_CollPrimTest);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", IsPntInCollPrim);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_UpdateFog);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", func_00210448);
