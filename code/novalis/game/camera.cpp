#include "stdint.h"
#include "common.h"
#include "vuchain.h"
#include "draw.h"
#include "font.h"
#include "fastfunc.h"
#include "mathfunc_inline.h"
#include "vtbl.h"
#include "camera.h"
#include "vendor.h"
#include "loaders.h"
#include "debug.h"
#include "gameglobals.h"
#include "mobyutil.h"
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
    uint8_t data[0x280];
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
    for (int32_t index = 0; index < CameraPostUpdateCount; index++)
        CameraPostUpdateCallbacks[index]();
    CameraPostUpdateCount = 0;
}

UpdateCam *Camera_FindCameraOfType(int32_t cameraType)
{
    UpdateCam *camera = LevelCameras;

    do {
        if (camera->type != cameraType)
            camera++;

        else
            return camera;
    } while ((int32_t)camera < (int32_t)(LevelCameras + 48));

    return 0;
}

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

void Camera_switchtoNewCam(UpdateCam *camera)
{
    enum { CAMERA_CUT = 4, CAMERA_BLEND = 2, CAMERA_HANDOFF = 3, CAMERA_HANDOFF_BLEND = 5, BLEND_EASED = 1, BLEND_ORBIT = 5, BLEND_HANDOFF = 3, BLEND_HANDOFF_EASED = 6, BLEND_POLAR_OFFSET = 2, BLENDER_START = 1, BLENDER_RESTART = 2 };
    int32_t blendKind = 0;
    CameraActivationVars *parameters = (CameraActivationVars *)ImportCameras[camera->importCameraIdx].pVar;
    UpdateCam *previous = GameCamera.pCurrentUpdCam;
    int32_t previousTransition = previous->activation.deactivate;

    if (parameters)
        blendKind = parameters->blendKind;

    if (previousTransition == CAMERA_CUT)
        camera->active = 1;

    else if (previousTransition == CAMERA_BLEND || blendKind == BLEND_EASED || blendKind == BLEND_ORBIT) {
        if (blendKind == BLEND_EASED) {
            float blendSpeed = camera->activation.blendSpeed;
            GameCamera.blender.reqType = 0;

            if (blendSpeed > 0.0f) {
                GameCamera.blender.blendData.posData.reqPosInterpAdd = blendSpeed;
                GameCamera.blender.blendData.posData.reqQuatInterpAdd = blendSpeed;
            }

            else {
                GameCamera.blender.blendData.posData.reqPosInterpAdd = 0.018f;
                GameCamera.blender.blendData.posData.reqQuatInterpAdd = 0.018f;
            }
        }

        else if (blendKind == BLEND_ORBIT) {
            float blendFrames = camera->activation.blendSpeed;
            GameCamera.blender.reqType = BLEND_POLAR_OFFSET;

            if (blendFrames > 0.0f)
                GameCamera.blender.blendData.polarData.reqInterpFrames = FastFloatToInt(blendFrames);

            else
                GameCamera.blender.blendData.polarData.reqInterpFrames = 40;
        }

        if (!GameCamera.blender.state)
            GameCamera.blender.state = BLENDER_START;

        else
            GameCamera.blender.state = BLENDER_RESTART;
    }

    else if (previousTransition == CAMERA_HANDOFF || previousTransition == CAMERA_HANDOFF_BLEND || blendKind == BLEND_HANDOFF || blendKind == BLEND_HANDOFF_EASED) {
        CopyVec4Inline(&camera->pos, &previous->pos);
        CopyVec4Inline(&camera->mtx.v0, &previous->mtx.v0);
        CopyVec4Inline(&camera->mtx.v1, &previous->mtx.v1);
        CopyVec4Inline(&camera->mtx.v2, &previous->mtx.v2);
        camera->activation.activate = 2;

        if (previous->activation.deactivate == CAMERA_HANDOFF_BLEND || blendKind == BLEND_HANDOFF_EASED) {
            float blendSpeed = camera->activation.blendSpeed;
            GameCamera.blender.reqType = 0;

            if (blendSpeed > 0.0f) {
                GameCamera.blender.blendData.posData.reqPosInterpAdd = blendSpeed;
                GameCamera.blender.blendData.posData.reqQuatInterpAdd = blendSpeed;
            }

            else {
                GameCamera.blender.blendData.posData.reqPosInterpAdd = 0.018f;
                GameCamera.blender.blendData.posData.reqQuatInterpAdd = 0.018f;

                if (Level == LEVEL_NOVALIS) {
                    GameCamera.blender.blendData.posData.reqPosInterpAdd = 0.01f;
                    GameCamera.blender.blendData.posData.reqQuatInterpAdd = 0.01f;
                }
            }

            if (!GameCamera.blender.state)
                GameCamera.blender.state = BLENDER_START;

            else
                GameCamera.blender.state = BLENDER_RESTART;
        }
    }

    else
        camera->active = 1;

    Vec4 *position = &camera->pos;
    previous->activation.deactivate = 0;
    previous->activation.activate = 0;
    previous->active = 0;
    GameCamera.pLastUpdCam = previous;
    FastMemCopy16(&CameraControls.unk_280, &CameraControls.current, sizeof(CameraControlBlock));
    GameCamera.pLastUpdCam->control = &CameraControls.unk_280;
    GameCamera.pCurrentUpdCam = camera;
    camera->control = &CameraControls.current;
    GameCamera.camTimer = 0;

    Camera_runSetupToNewCam(camera);
    BackupCurrentCam();

    if (!CameraPositionFrozen[0])
        CopyVec4Inline(&GameCamera.position, &camera->pos);

    Vec3 *lastPosition = &camera->lPos;
    lastPosition->x = camera->pos.x;
    lastPosition->y = position->y;
    lastPosition->z = position->z;
}

int32_t Camera_ActivationCheckPriority(UpdateCam *candidate, UpdateCam *current)
{
    enum { CAMERA_ACTIVATE_PRIORITY = 0, CAMERA_ACTIVATE_REQUEST = 1, CAMERA_ACTIVATE_REQUEST_ALT = 2, CAMERA_ACTIVATE_VOLUME = 4, CAMERA_ACTIVATE_HERO = 7, CAMERA_TYPE_GRIND = 3 };
    CameraControlActivation *activation = &candidate->activation;

    if (!candidate->activation.priority)
        return 0;

    int32_t (*check)(UpdateCam *, UpdateCam *) = cameraupdate_vtbl[candidate->funcIdx].check;

    if (check) {
        switch (check(candidate, current)) {
            case -1:
                return 0;
            case 1:
                return 1;
        }
    }

    switch (activation->activationType) {
        case CAMERA_ACTIVATE_REQUEST:
        case CAMERA_ACTIVATE_REQUEST_ALT:
            if (!activation->activate)
                return 0;

        case CAMERA_ACTIVATE_PRIORITY:
            if (!current)
                return 1;

            if (current->activation.deactivate)
                return 1;

            if (activation->priority > current->activation.priority)
                return 1;

            break;

        case CAMERA_ACTIVATE_VOLUME: {
            CameraActivationVars *parameters = (CameraActivationVars *)ImportCameras[candidate->importCameraIdx].pVar;

            if (current && !current->activation.deactivate && activation->priority <= current->activation.priority)
                return 0;

            if (MB_IsPntInCuboid(&HeroPosition, parameters->clipVolume))
                return 1;

            break;
        }

        case CAMERA_ACTIVATE_HERO: {
            HeroState *hero = &Hero;
            int16_t cameraType = candidate->type;

            if (cameraType != hero->requestedCamType)
                return 0;

            if (!current->activation.deactivate && activation->priority <= current->activation.priority)
                return 0;

            if (cameraType != CAMERA_TYPE_GRIND)
                return 1;

            ImportCamera *definition = &ImportCameras[candidate->importCameraIdx];
            CameraActivationVars *parameters = (CameraActivationVars *)definition->pVar;
            int32_t pathIndex = parameters->grindPathIndex;

            if (pathIndex < 0 || (hero->grindPath == (int32_t)GrindPaths[pathIndex].data && hero->railOffFrames == 0))
                return 1;

            break;
        }
    }

    return 0;
}

void Camera_Exit(UpdateCam *pCam)
{
    void (*callback)(UpdateCam *) = cameraupdate_vtbl[pCam->funcIdx].exit;

    if (callback)
        callback(pCam);
}

extern UpdateCam LevelCameras[48];
extern int32_t CameraActivationState[48];
int32_t Camera_ActivationCheckPriority(UpdateCam *candidate, UpdateCam *current);
void Camera_switchtoNewCam(UpdateCam *camera);
void camera_HandleCollWithHero(UpdateCam *camera);
void ExecuteCamPostUpdFuncs(void);
int32_t UpdateAllCameras(void)
{
    UpdateCam *current = GameCamera.pCurrentUpdCam;
    int32_t changed = 0;
    Camera_Exit(current);
    for (int32_t slot = 0; slot < 48; slot++) {
        if (CameraActivationState[slot] && &LevelCameras[slot] != current && Camera_ActivationCheckPriority(&LevelCameras[slot], current)) {
            current = &LevelCameras[slot];
            changed = 1;
        }
    }
    if (changed) Camera_switchtoNewCam(current);
    void (*update)(UpdateCam *) = cameraupdate_vtbl[current->funcIdx].update;
    camera_HandleCollWithHero(current);
    if (update) update(current);
    Vec4 *position = &current->pos;
    Vec3 *lastPosition = &current->lPos;
    lastPosition->x = position->x;
    lastPosition->y = position->y;
    lastPosition->z = position->z;
    ExecuteCamPostUpdFuncs();
    return -1;
}

void Camera_Pos2Polar3d(PolarSm *polar, Vec4 *position, Vec4 *origin, Vec4 *forward, Vec4 *right, Vec4 *up)
{
    const float halfPi = 1.5707963267948966f;
    Vec4 delta;
    Vec4 verticalDelta;
    Vec4 planarDelta;
    Vec4 direction;
    Vec4 rotatedForward;

    FastSubVec3(&delta, position, origin);
    float height = FastVec3Dot(&delta, up);
    FastVec3Normalize(&verticalDelta, up, height);
    FastSubVec3(&planarDelta, &delta, &verticalDelta);

    float forwardDistance = FastVec3Dot(forward, &planarDelta);
    float planarDistance = FastVec3Length2(&planarDelta);

    if (planarDistance == 0.0f)
        planarDistance = 0.0001f;

    float azimuth = halfPi - FastArcSin(forwardDistance / planarDistance);
    FastVec3Normalize(&direction, &planarDelta, 1.0f);

    if (FastVec3Dot(right, &direction) < 0.0f)
        azimuth = -azimuth;

    polar->azimuth = azimuth;
    MB_RotateQuatAxisAngle(&rotatedForward, forward, up, azimuth);

    float rotatedDistance = FastVec3Dot(&rotatedForward, &delta);
    float distance = FastVec3Length2(&delta);

    if (distance == 0.0f)
        distance = 0.0001f;

    float elevation = halfPi - FastArcSin(rotatedDistance / distance);
    FastVec3Normalize(&direction, &delta, 1.0f);

    float signedElevation = -elevation;

    if (FastVec3Dot(up, &direction) < 0.0f)
        signedElevation = elevation;

    polar->elevation = signedElevation;

    polar->radius = FastVec3Length2(&delta);
}

void Camera_InitBlenderPolarHero(void)
{
    Vec4 forward, right, up;
    CamBlender *blender = &GameCamera.blender;
    FastVec3Normalize(&forward, &Hero.moby->transform.v0, 1.0f);
    FastVec3Normalize(&right, &Hero.moby->transform.v1, 1.0f);
    FastVec3Normalize(&up, &Hero.moby->transform.v2, 1.0f);
    CopyVec4Inline(&blender->blendData.polarData.fwd, &forward);
    CopyVec4Inline(&blender->blendData.polarData.up, &up);
    Camera_Pos2Polar3d(&blender->blendData.polarData.orgPol, &blender->blendData.polarData.pos, &Hero.position, &forward, &right, &up);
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

void Camera_InitBlender(Mtx4 *cameraMatrix)
{
    enum { CAMERA_BLEND_START = 1, CAMERA_BLEND_RUNNING = 3, CAMERA_BLEND_CARTESIAN = 0, CAMERA_BLEND_POLAR = 1 };
    Vec4 forward;
    Vec4 right;
    Vec4 up;
    CamBlender *blender = &GameCamera.blender;

    if (blender->state == CAMERA_BLEND_START) {
        if (blender->reqType == CAMERA_BLEND_CARTESIAN) {
            CopyVec4Inline(&blender->blendData.posData.pos, &cameraMatrix->v3);
            MB_TransformToQuat(&blender->blendData.posData.q, cameraMatrix);
        }

        else if (blender->reqType == CAMERA_BLEND_WITH_POSITION_OFFSET) {
            CopyVec4Inline(&blender->blendData.polarData.pos, &cameraMatrix->v3);
            MB_TransformToQuat(&blender->blendData.polarData.q, cameraMatrix);
            Camera_InitBlenderPolarHero();
        }

        else {
            FastVec3Normalize(&forward, &Hero.moby->transform.v0, 1.0f);
            FastVec3Normalize(&right, &Hero.moby->transform.v1, 1.0f);
            FastVec3Normalize(&up, &Hero.moby->transform.v2, 1.0f);
            Camera_Pos2Polar3d(&blender->blendData.polarData.orgPol, &cameraMatrix->v3, &GameCamera.pCurrentUpdCam->pos, &forward, &right, &up);
            MB_TransformToQuat(&blender->blendData.polarData.orgQuat, cameraMatrix);
            CopyVec4Inline(&blender->blendData.polarData.q, &blender->blendData.polarData.orgQuat);
        }
    }

    else if (blender->reqType == CAMERA_BLEND_WITH_POSITION_OFFSET) {
        Camera_CopyLastQuatToPolar();
        Camera_InitBlenderPolarHero();
    }

    else if (blender->reqType == CAMERA_BLEND_POLAR) {
        Camera_CopyLastQuatToPolar();
        CopyVec4Inline(&blender->blendData.polarData.orgQuat, &blender->blendData.polarData.q);
    }

    else if (blender->reqType == CAMERA_BLEND_CARTESIAN)
        Camera_CopyLastPolarToQuat();

    GameCamera.blender.state = CAMERA_BLEND_RUNNING;
    blender->type = blender->reqType;

    if (blender->type == CAMERA_BLEND_CARTESIAN) {
        CamBlenderPosQuat *blend = &blender->blendData.posData;
        blend->posInterpFac = 0.0f;
        blend->posInterpAdd = blend->reqPosInterpAdd;
        CopyVec4Inline(&blend->orgPos, &blend->pos);
        blend->quatInterpFac = 0.0f;
        blend->quatInterpAdd = blend->reqQuatInterpAdd;
        CopyVec4Inline(&blend->orgQuat, &blend->q);
    }

    else {
        CamBlenderPolarQuat *blend = &blender->blendData.polarData;
        blend->reqInterpFrames++;
        blend->interpFrames = FastScaleRoundInt(blend->reqInterpFrames);
        blend->interpMaxInv = 1.0f / FastIntToFloat(blend->interpFrames);
    }
}

int32_t Camera_BlendCamsPosQuat(UpdateCam *camera, CamBlenderPosQuat *blend)
{
    Vec4 targetQuaternion;
    Mtx4 rotationMatrix;

    if (blend->posInterpFac == 1.0f && blend->quatInterpFac == 1.0f)
        return 1;

    float positionFraction = MB_CosineInterpolate(0.0f, 1.0f, blend->posInterpFac);
    FastVec3Add(&blend->orgPos, &camPosOffset, &blend->orgPos);
    blend->pos.x = blend->orgPos.x + (camera->pos.x - blend->orgPos.x) * positionFraction;
    blend->pos.y = blend->orgPos.y + (camera->pos.y - blend->orgPos.y) * positionFraction;
    blend->pos.z = blend->orgPos.z + (camera->pos.z - blend->orgPos.z) * positionFraction;

    if (!Debug.freezeCamera)
        CopyVec4Inline(&GameCamera.position, &blend->pos);

    MB_TransformToQuat(&targetQuaternion, (Mtx4 *)camera);
    float rotationFraction = MB_CosineInterpolate(0.0f, 1.0f, blend->quatInterpFac);
    FastQuaternionLerp(&blend->q, &blend->orgQuat, &targetQuaternion, rotationFraction);
    FastQuaternionToMtx4(&blend->q, &rotationMatrix);

    if (!Debug.freezeCamera)
        FastMtx4Copy((Mtx4 *)&GameCamera.orientMtx, &rotationMatrix);

    blend->posInterpFac += blend->posInterpAdd * transStepScale;

    if (blend->posInterpFac > 1.0f)
        blend->posInterpFac = 1.0f;

    blend->quatInterpFac += blend->quatInterpAdd * transStepScale;

    if (blend->quatInterpFac > 1.0f)
        blend->quatInterpFac = 1.0f;

    return 0;
}

int32_t Camera_BlendCamsPolQuat(UpdateCam *targetCamera, CamBlenderPolarQuat *orbit)
{
    enum {
        CAMERA_TRANSITION_KIND_STORED_FOCUS_ORBIT = 2 };
    Vec4 orbitAngles;
    Vec4 forwardAxis;
    Vec4 horizontalAxis;
    Vec4 verticalAxis;
    Vec4 focusPosition;
    Vec4 cameraOffset;
    Vec4 projectedDifference;
    Vec4 axisProjection;
    Mtx3 rotationMatrix;
    Vec4 smoothedAxis0;
    Vec4 smoothedAxis1;
    Vec4 rotationReference;
    Vec4 rotationQuaternion;
    float step;
    float orbitYawDelta;
    float orbitPitchDelta;
    float alignmentAngle;
    float rotationStep;
    float rollSign;
    float tiltSign;
    float projection;
    HeroState *heroState;

    if (orbit->interpFrames <= 0) {
        return 1;
    }
    step = 1.0f / MB_CosineInterpolate( 1.0f, (float)orbit->reqInterpFrames, (float)orbit->interpFrames * orbit->interpMaxInv);
    if (GameCamera.blender.type == CAMERA_TRANSITION_KIND_STORED_FOCUS_ORBIT) {
        CopyVec4Inline(&focusPosition, &HeroPosition);
        CopyVec4Inline(&forwardAxis, &orbit->fwd);
        CopyVec4Inline(&verticalAxis, &orbit->up);
        FastVec3Cross(&horizontalAxis, &forwardAxis, &verticalAxis);
        Camera_Pos2Polar3d((PolarSm *)&orbitAngles, &targetCamera->pos, &focusPosition, &forwardAxis, &horizontalAxis, &verticalAxis);
    } else {
        CopyVec4Inline(&focusPosition, &targetCamera->pos);
        heroState = &Hero;
        FastVec3Normalize(&forwardAxis, &heroState->moby->transform.v0, 1.0f);
        FastVec3Normalize(&verticalAxis, &heroState->moby->transform.v2, 1.0f);
        orbitAngles.z = 0.0f;
        orbitAngles.y = 0.0f;
        orbitAngles.x = 3.1415927f;
    }
    orbitYawDelta = FastSubRots(orbitAngles.x, orbit->orgPol.azimuth);
    orbit->orgPol.azimuth = FastAddRots(orbit->orgPol.azimuth, orbitYawDelta * step);
    orbitPitchDelta = FastSubRots(orbitAngles.y, orbit->orgPol.elevation);
    orbit->orgPol.elevation = FastAddRots(orbit->orgPol.elevation, orbitPitchDelta * step);
    orbit->orgPol.radius = orbit->orgPol.radius + (orbitAngles.z - orbit->orgPol.radius) * step;
    FastVec3Normalize(&cameraOffset, &forwardAxis, orbit->orgPol.radius);
    MB_RotateQuatAxisAngle(&cameraOffset, &cameraOffset, &verticalAxis, orbit->orgPol.azimuth);
    FastVec3Cross(&horizontalAxis, &cameraOffset, &verticalAxis);
    FastVec3Normalize(&horizontalAxis, &horizontalAxis, 1.0f);
    MB_RotateQuatAxisAngle(&cameraOffset, &cameraOffset, &horizontalAxis, orbit->orgPol.elevation);
    FastVec3Add(&orbit->pos, &focusPosition, &cameraOffset);
    if (CameraPositionFrozen[0] == 0) {
        CopyVec4Inline(&GameCamera.position, &orbit->pos);
    }
    FastQuaternionToMtx4Identity(&orbit->orgQuat, (Mtx4 *)&rotationMatrix);
    projection = FastVec3Dot(&rotationMatrix.v2, &targetCamera->mtx.v0);
    FastVec3Scale(&axisProjection, &rotationMatrix.v2, projection);
    FastSubVec3(&projectedDifference, &targetCamera->mtx.v0, &axisProjection);
    alignmentAngle = 1.5707964f - FastArcSin(FastVec3Dot(&rotationMatrix.v0, &projectedDifference) / FastVec3Length2(&projectedDifference));
    rollSign = -1.0f;
    if (FastVec3Dot(&projectedDifference, &rotationMatrix.v1) >= 0.0f) {
        rollSign = 1.0f;
    }
    alignmentAngle = alignmentAngle * rollSign;
    if (FastAbsF(orbitYawDelta) > 1.5707964f && ((orbitYawDelta >= 0.0f && rollSign < 0.0f) || (orbitYawDelta < 0.0f && rollSign >= 0.0f))) {
        if (alignmentAngle < 0.0f) {
            alignmentAngle += 6.2831855f;
        } else {
            alignmentAngle -= 6.2831855f;
        }
    }
    rotationStep = alignmentAngle * step;
    if (FastAbsF(rotationStep) < 1e-5f) {
        CopyVec4Inline(&smoothedAxis0, &rotationMatrix.v0);
        CopyVec4Inline(&smoothedAxis1, &rotationMatrix.v1);
    } else {
        MB_AxisAngleToQuat(&rotationReference, &rotationMatrix.v2, rotationStep);
        MB_QuatMultiply(&smoothedAxis0, &rotationMatrix.v0, &rotationReference);
        MB_QuatMultiply(&smoothedAxis1, &rotationMatrix.v1, &rotationReference);
    }
    if (FastAbsF(alignmentAngle) < 1e-5f) {
        CopyVec4Inline(&rotationReference, &rotationMatrix.v0);
    } else {
        MB_AxisAngleToQuat( &rotationQuaternion, &rotationMatrix.v2, alignmentAngle);
        MB_QuatMultiply(&rotationReference, &rotationMatrix.v0, &rotationQuaternion);
    }
    alignmentAngle = 1.5707964f - FastArcSin(FastVec3Dot(&rotationReference, &targetCamera->mtx.v0));
    projection = FastVec3Dot(&rotationReference, &targetCamera->mtx.v2);
    tiltSign = -1.0f;
    if (projection >= 0.0f) {
        tiltSign = 1.0f;
    }
    alignmentAngle *= tiltSign;
    MB_RotateQuatAxisAngle( &smoothedAxis0, &smoothedAxis0, &smoothedAxis1, alignmentAngle * step);
    FastVec3Normalize(&GameCamera.orientMtx.forward, &smoothedAxis0, 1.0f);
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
    int32_t complete;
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

void HandleCameraShake(CamOffsetRec *shake, int32_t forward)
{
    Vec4 offset;
    if (GameCamera.pCurrentUpdCam && GameCamera.pCurrentUpdCam->type == 6) {
        shake->time = 0;
        shake->div = 0;
    } else if (shake->time) {
    if (shake->div < shake->time) shake->div = shake->time;
    FastDecTimer(shake->time);
    float factor = FastIntToFloat(shake->time) / FastIntToFloat(shake->div);
    float phase = FastIntToFloat(shake->time);
    shake->adjust = shake->strength * FastAngleSinF(FastWrapRot(phase + phase)) * factor * factor;
    if (!forward)
        FastVec3Normalize(&offset, &GameCamera.orientMtx.up, shake->adjust);
    else
        FastVec3Normalize(&offset, &GameCamera.orientMtx.forward, shake->adjust);
    FastVec3Add(&GameCamera.position, &GameCamera.position, &offset);
    } else {
        shake->div = 0;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_UpdateHeroInfo);

void Camera_UpdateUnderWater(void)
{
    enum { CAMERA_TYPE_MOVIE = 6, CAMERA_WATER_TRACE_FLAGS = 0x12, CAMERA_WATER_TRACE_LIMIT = 6 };
    Vec4 start;
    Vec4 end;

    if (GameCamera.pCurrentUpdCam->type == CAMERA_TYPE_MOVIE || gameMode) {
        GameCamera.camUnderWater = 0;
        return;
    }

    CopyVec4Inline(&start, &GameCamera.position);
    CopyVec4Inline(&end, &GameCamera.position);
    start.z += 0.75f;
    end.z -= 0.75f;

    for (int32_t trace = 0; trace < CAMERA_WATER_TRACE_LIMIT && CollLine(&start, &end, CAMERA_WATER_TRACE_FLAGS, 0, 0); trace++) {
        if (!CollHotspot()) {
            float waterHeight = CollWaterHeight(&MemSlots.collisionPoint, 0);

            if (GameCamera.position.z < waterHeight + 0.04f)
                GameCamera.camUnderWater = 1;

            else
                GameCamera.camUnderWater = 0;

            return;
        }

        CopyVec4Inline(&start, &MemSlots.collisionPoint);
        start.z -= 0.01f;
    }
}



void Camera_SetCollFlags(void)
{
    enum { CAMERA_COLL_DEFAULT = 0x14, CAMERA_COLL_WATER = 0x34, CAMERA_COLL_HOTSPOTS = 0x80, CAMERA_HERO_COLL_DEFAULT = 0xB4, CAMERA_HOTSPOT_LAVA = 0x100, CAMERA_HOTSPOT_DEATHSAND = 0xB00, CAMERA_HOTSPOT_QUICKSAND = 0x300, CAMERA_HOTSPOT_ICEWATER = 0xD00 };
    CameraStatics *statics = &GameCamera.camStatics;

    CameraCollFlags = CAMERA_COLL_DEFAULT;

    if (Hero.stateType == HERO_STATE_TYPE_SWIM || Hero.stateType == HERO_STATE_TYPE_WATER_SURFACE || Hero.state == HERO_STATE_WADE)
        CameraCollFlags = CAMERA_COLL_WATER;

    if (Hero.stateType != HERO_STATE_TYPE_SWIM && Hero.waterHeight < GameCamera.position.z)
        CameraCollFlags = CAMERA_COLL_DEFAULT;

    CameraCollFlagsNoHotspots = CameraCollFlags;
    CameraCollFlags |= CAMERA_COLL_HOTSPOTS;
    CameraHeroCollFlags = CAMERA_HERO_COLL_DEFAULT;

    if (Hero.hotSpotLava) {
        statics->hotspot = CAMERA_HOTSPOT_LAVA;
        CameraHeroCollFlags = CAMERA_HOTSPOT_LAVA | CAMERA_HERO_COLL_DEFAULT;
    }

    else if (Hero.hotSpotDeathSand) {
        statics->hotspot = CAMERA_HOTSPOT_DEATHSAND;
        CameraHeroCollFlags = CAMERA_HOTSPOT_DEATHSAND | CAMERA_HERO_COLL_DEFAULT;
    }

    else if (Hero.hotSpotQuickSand) {
        statics->hotspot = CAMERA_HOTSPOT_QUICKSAND;
        CameraHeroCollFlags = CAMERA_HOTSPOT_QUICKSAND | CAMERA_HERO_COLL_DEFAULT;
    }

    else if (Hero.hotSpotIceWater) {
        statics->hotspot = CAMERA_HOTSPOT_ICEWATER;
        CameraHeroCollFlags = CAMERA_HOTSPOT_ICEWATER | CAMERA_HERO_COLL_DEFAULT;
    }

    else if (Hero.hotSpotWater) {
        statics->hotspot = 0;
        CameraHeroCollFlags = CAMERA_HERO_COLL_DEFAULT;
    }

    else
        CameraHeroCollFlags = statics->hotspot | CAMERA_HERO_COLL_DEFAULT;
}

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

void UpdateCameras(void)
{
    enum { CAMERA_BLEND_START = 1, CAMERA_BLEND_RESTART = 2, CAMERA_BLEND_RUNNING = 3 };
    Mtx4 orientation;

    if (gameMode == GAME_MODE_VENDOR) {
        if (VendorMenu.ammoDiscount)
            return;

        CamBlender *blender = &CameraBlender;
        CameraBlender.state = 0;
        blender->type = 0;
    }

    GameCamera.camTimer++;
    Camera_HandleScreenFade();
    Camera_SetCollFlags();
    Camera_UpdateHeroInfo();
    UpdateAllCameras();

    UpdateCam *camera = GameCamera.pCurrentUpdCam;

    if (GameCamera.blender.state == CAMERA_BLEND_START || GameCamera.blender.state == CAMERA_BLEND_RESTART)
        Camera_InitBlender((Mtx4 *)GameCamera.pLastUpdCam);

    if (GameCamera.blender.state == CAMERA_BLEND_RUNNING)
        Camera_BlendCams(camera);

    else if (!Debug.freezeCamera) {
        CopyVec4Inline(&GameCamera.position, &camera->pos);
        CopyVec4Inline(&GameCamera.orientMtx.forward, &camera->mtx.v0);
        CopyVec4Inline(&GameCamera.orientMtx.right, &camera->mtx.v1);
        CopyVec4Inline(&GameCamera.orientMtx.up, &camera->mtx.v2);
    }

    if (!Debug.freezeCamera) {
        FastMtx3x4Copy(&orientation, (Mtx4 *)&GameCamera.orientMtx);
        MB_GetOrientationMtx(&orientation, &GameCamera.rot);
    }

    HandleCameraShake(&GameCamera.shake, 0);
    HandleCameraShake(&GameCamera.shakeFwd, 1);
    Camera_UpdateUnderWater();
    Camera_UpdateFog(&GameCamera.position);

    if (MapMirrored)
        FastVec3Cross(&GameCamera.orientMtx.right, &GameCamera.orientMtx.up, &GameCamera.orientMtx.forward);
}

int32_t Camera_GetFuncIdx(int32_t type)
{
    int32_t index;
    for (index = 0; cameraupdate_vtbl[index].id != -1 && cameraupdate_vtbl[index].id != type; index++)
        ;
    return index;
}

void Camera_resetToFollow(void)
{
    enum { CAMERA_FOLLOW = 0 };

    if (GameCamera.pCurrentUpdCam) {
        GameCamera.pCurrentUpdCam->active = 0;
        GameCamera.pCurrentUpdCam->activation.activate = 0;
        GameCamera.pCurrentUpdCam->activation.deactivate = 0;
    }

    GameCamera.pCurrentUpdCam = Camera_FindCameraOfType(CAMERA_FOLLOW);
    GameCamera.pCurrentUpdCam->active = 1;
    GameCamera.pCurrentUpdCam->control = &CameraControls.current;
    GameCamera.blender.state = 0;

    Camera_UpdateHeroInfo();
    Camera_runSetupToNewCam(GameCamera.pCurrentUpdCam);
    BackupCurrentCam();

    UpdateCam *camera = GameCamera.pCurrentUpdCam;
    Vec4 *position = &GameCamera.position;

    CopyVec4Inline(position, &camera->pos);
    Vec3 *lastPosition = &camera->lPos;

    lastPosition->x = position->x;
    lastPosition->y = position->y;
    lastPosition->z = position->z;
    Vec3 *heroPosition = &GameCamera.camStatics.heroNoJump;

    heroPosition->x = HeroPosition.x;
    heroPosition->y = HeroPosition.y;
    heroPosition->z = HeroPosition.z;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_init);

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

int32_t Camera_Pos2Polar(PolarSm *out, Vec4 *position, Vec4 *origin)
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
    uint8_t flags;
};

// The lens flare: 16 sprites along the line from the flare source's screen
// position through the screen centre.
struct LensFlare {
    LensFlareMoby *moby;
    int32_t state;
    float intensity;
    int32_t pad_0C;
    int16_t alpha[16];
    int16_t tex[16];
    int32_t color[16];
    float dist[16];
    float scale[16];
};

extern LensFlare LensFlareState;

void Camera_DrawReticule(void)
{
    float scr[4];
    float ctr[4];
    float screenCenterDelta[4];
    float spriteCenterOffset[4];
    float at[4];
    float dist;
    float fade;
    float fadeX;
    float fadeY;
    float half;
    int32_t flareIndex;
    int32_t textureSize;
    int64_t tex;
    int32_t rgba;
    int32_t quadSize;
    int32_t x;
    int32_t y;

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
    ScreenPosFromWorldSpace((ScreenPoint *)scr, (Vec4 *)LensFlareState.moby->pos);
    scr[0] = (scr[0] - FastIntToFloat(Scrn.minX)) * 0.0625f;
    scr[1] = (scr[1] - FastIntToFloat(Scrn.minY)) * 0.0625f;
    screenCenterDelta[0] = ctr[0] - scr[0];
    screenCenterDelta[1] = ctr[1] - scr[1];
    for (flareIndex = 0; flareIndex < 16; flareIndex++) {
        tex = FontSet(LensFlareState.tex[flareIndex] + 6);
        textureSize = (flareIndex != 0) ? 0x20 : 0x40;
        spriteCenterOffset[0] = screenCenterDelta[0] * LensFlareState.dist[flareIndex];
        spriteCenterOffset[1] = screenCenterDelta[1] * LensFlareState.dist[flareIndex];
        at[0] = ctr[0] + spriteCenterOffset[0];
        at[1] = ctr[1] + spriteCenterOffset[1];
        fade = dist - 5.0f;
        if (fade > 1.0f) {
            fade = 1.0f;
        } else if (fade < 0.0f) {
            fade = 0.0f;
        }
        fadeX = FastAbsF(screenCenterDelta[0]) / ctr[0] * -5.0f + 5.5f;
        if (fadeX > 1.0f) {
            fadeX = 1.0f;
        } else if (fadeX < 0.0f) {
            fadeX = 0.0f;
        }
        fadeY = FastAbsF(screenCenterDelta[1]) / ctr[1] * -5.0f + 5.5f;
        if (fadeY > 1.0f) {
            fadeY = 1.0f;
        } else if (fadeY < 0.0f) {
            fadeY = 0.0f;
        }
        fade = fade * (fadeX * fadeY);
        rgba = (FastFloatToInt(fade * LensFlareState.alpha[flareIndex]) << 24) | (LensFlareState.color[flareIndex] & 0xFFFFFF);
        quadSize = FastFloatToInt(textureSize * LensFlareState.scale[flareIndex]);
        half = quadSize >> 1;
        x = FastFloatToInt(at[0] - half);
        y = FastFloatToInt(at[1] - half);
        DrawSprite(x, y, quadSize, quadSize, 0, 0, textureSize, textureSize, rgba, tex);
    }
    LensFlareState.intensity = 0.0f;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", DrawCrosshairSprite);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", func_0020FB58);

void DrawTargetCrosshair(MobyInstance *moby, int32_t color, float scale, float rotation, Vec4 *position, int32_t font, int32_t style, float rotationStep)
{
    enum { CROSSHAIR_DEFAULT_STYLE = -1, CROSSHAIR_ROTATED_STYLE = 2, CROSSHAIR_ROTATED_FONT = 13, CROSSHAIR_WEAPON_FONT_FIRST = 31, CROSSHAIR_WEAPON_FONT_LAST = 39, CROSSHAIR_MAX_COUNT = 3 };

    if (gameMode == GAME_MODE_SCENE)
        return;

    if (TargetCrosshairs.count >= CROSSHAIR_MAX_COUNT)
        return;

    TargetCrosshair *crosshair = &TargetCrosshairs.entries[TargetCrosshairs.count];
    crosshair->moby = moby;
    crosshair->color = color;
    crosshair->scale = scale;
    crosshair->rotation = rotation;
    crosshair->font = font;

    if (position) {
        CopyVec4Inline(&crosshair->position, position);
        crosshair->hasPosition = 1;
    }

    else
        crosshair->hasPosition = 0;

    if (style == CROSSHAIR_DEFAULT_STYLE) {
        switch (font) {
            case CROSSHAIR_ROTATED_FONT:
            case CROSSHAIR_WEAPON_FONT_FIRST:
            case CROSSHAIR_WEAPON_FONT_FIRST + 1:
            case CROSSHAIR_WEAPON_FONT_FIRST + 2:
            case CROSSHAIR_WEAPON_FONT_FIRST + 3:
            case CROSSHAIR_WEAPON_FONT_FIRST + 4:
            case CROSSHAIR_WEAPON_FONT_FIRST + 5:
            case CROSSHAIR_WEAPON_FONT_FIRST + 6:
            case CROSSHAIR_WEAPON_FONT_FIRST + 7:
            case CROSSHAIR_WEAPON_FONT_LAST:
                crosshair->style = CROSSHAIR_ROTATED_STYLE;
                crosshair->rotationStep = 1.5707963267948966f;
                crosshair->spriteCount = 0;
                break;
        }
    }

    else {
        crosshair->style = style;
        crosshair->rotationStep = rotationStep;
        crosshair->spriteCount = 4;
    }

    TargetCrosshairs.count++;
}

void TargetCrosshairDraw(void)
{
    enum { CROSSHAIR_MOBY_STATE_FE = 0xFE, CROSSHAIR_MOBY_STATE_FD = 0xFD };
    Vec4 center;
    Vec4 screenPosition;

    if (Hero.state == HERO_STATE_CUT_SCENE)
        TargetCrosshairs.count = 0;

    if (TargetCrosshairs.count) {
        center.x = FastIntToFloat(Scrn.halfX);
        center.y = FastIntToFloat(Scrn.halfY);

        for (int32_t index = 0; index < TargetCrosshairs.count; index++) {
            TargetCrosshair *crosshair = &TargetCrosshairs.entries[index];

            if (crosshair->moby && crosshair->moby->state != CROSSHAIR_MOBY_STATE_FE && crosshair->moby->state != CROSSHAIR_MOBY_STATE_FD) {
                if (crosshair->hasPosition) {
                    ScreenPosFromWorldSpace((ScreenPoint *)&screenPosition, &crosshair->position);
                    screenPosition.x = (screenPosition.x - FastIntToFloat(Scrn.minX)) * 0.0625f;
                    screenPosition.y = (screenPosition.y - FastIntToFloat(Scrn.minY)) * 0.0625f;
                }

                else
                    CopyVec4Inline(&screenPosition, &center);

                DrawCrosshairSprite(crosshair, screenPosition.x, screenPosition.y);
            }
        }

        TargetCrosshairs.count = 0;
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", Camera_CollPrimTest);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", IsPntInCollPrim);

int32_t GetBlenderAtPnt_Test(Vec4 *position, float *blend, int32_t *index);

void Camera_UpdateFog(Vec4 *position)
{
    float blend;
    int32_t index;
    Blender *region;
    uint32_t weight2;
    uint32_t weight1;
    int32_t color1;
    int32_t color2;
    float invBlend;
    uint32_t red;
    uint32_t green;
    uint32_t red2;
    uint32_t red1;
    uint32_t green2;
    uint32_t green1;
    uint32_t blue2;
    uint32_t blue1;

    if (GetBlenderAtPnt_Test(position, &blend, &index) == 0)
        return;

    region = &Blenders[index];
    if (!(region->flags & 2))
        return;

    weight2 = FastFloatToInt(blend * 255.0f);
    weight1 = 255 - weight2;
    invBlend = 1.0f - blend;
    color2 = region->fogColor2;
    color1 = region->fogColor1;
    red2 = (color2 & 0xFF) * weight2;
    green2 = ((color2 >> 8) & 0xFF) * weight2;
    blue2 = (color2 >> 16) & 0xFF;
    red1 = (color1 & 0xFF) * weight1;
    green1 = ((color1 >> 8) & 0xFF) * weight1;
    blue1 = (color1 >> 16) & 0xFF;
    red = (int32_t)(red2 + red1) >> 8;
    green = (int32_t)(green2 + green1) >> 8;
    level_FogB = (int32_t)(blue2 * weight2 + blue1 * weight1) >> 8;
    level_FogR = red;
    level_FogG = green;
    level_FogNearDist = (region->fogNearDist2 * blend + region->fogNearDist1 * invBlend) * 1024.0f;
    level_FogFarDist = (region->fogFarDist2 * blend + region->fogFarDist1 * invBlend) * 1024.0f;
    level_FogNearIntensity = 255.0f - (region->fogNearIntensity2 * blend + region->fogNearIntensity1 * invBlend) * 255.0f;
    level_FogFarIntensity = 255.0f - (region->fogFarIntensity2 * blend + region->fogFarIntensity1 * invBlend) * 255.0f;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/camera", func_00210448);
