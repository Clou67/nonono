#ifndef CAMERA_H
#define CAMERA_H

#include "stdint.h"

#include "moby.h"

// Camera types from the PS3 project (game/camera.h); RC1 PS2 uses the same layout.

struct CameraControlActivation {
    int32_t activationType;
    float blendSpeed;
    uint8_t priority;
    uint8_t activate;
    int16_t deactivate;
    int16_t repCam;
    int16_t orgCam;
};

struct CameraControlBlock;

// Five-component polar camera record from the DL debug types.
struct Polar {
    float azimuth;
    float elevation;
    float radius;
    float rotY;
    float rotZ;
};

struct UpdateCam {
    Mtx3 mtx; // 0x00
    Vec4 pos; // 0x30
    Vec4 rot; // 0x40
    Polar pol; // 0x50
    Vec3 lPos; // 0x64
    CameraControlBlock *control;
    CameraControlActivation activation;
    int16_t importCameraIdx;
    int16_t type;
    char subType;
    char bumped;
    int16_t bumpOff;
    int16_t funcIdx;
    int16_t active;
    char unk_90[0x10];
};

struct PolarSm {
    float azimuth;
    float elevation;
    float radius;
};

// A blend around the hero in polar coordinates (DL's CamBlenderPolarQuat).
struct CamBlenderPolarQuat {
    // Where the last camera was, around the hero.
    PolarSm orgPol;
    int32_t interpFrames;
    float interpMaxInv;
    int32_t reqInterpFrames;
    uint8_t pad18[8];
    // The hero's axes at the start.
    Vec4 fwd;
    Vec4 up;
    Vec4 orgQuat;
    Vec4 pos;
    Vec4 q;
};

// A blend of the camera's position and rotation from where the last camera left off
// (DL's CamBlenderPosQuat).
struct CamBlenderPosQuat {
    // 0 to 1, and the step per frame.
    float quatInterpFac;
    float quatInterpAdd;
    // The next blend's step.
    float reqQuatInterpAdd;
    float posInterpFac;
    float posInterpAdd;
    float reqPosInterpAdd;
    uint8_t pad18[8];
    // The last camera's rotation and position.
    Vec4 orgQuat;
    Vec4 orgPos;
    // The blended camera's.
    Vec4 pos;
    Vec4 q;
};

struct CamBlenderData {
    CamBlenderPosQuat posData;
    CamBlenderPolarQuat polarData;
};

// Blends a camera switch in (GameCamera.blender).
struct CamBlender {
    // 0 off, 1 starting, 2 starting over a running blend, then running.
    int16_t state;
    // 0 position/rotation, else polar.
    uint8_t type;
    // The next blend's type.
    uint8_t reqType;
    uint8_t pad04[12];
    CamBlenderData blendData;
};

struct CameraMatrix {
    Vec4 forward;
    Vec4 right;
    Vec4 up;
    Vec4 position;
};

// A camera shake (DL's CameraShake): strength fades out with the square of the time left.
struct CamOffsetRec {
    float strength;
    // This frame's offset.
    float adjust;
    // Frames left, and the longest time it was set to.
    int32_t time;
    int32_t div;
};

// The camera's per-frame hero tracking and screen fade state (DL's CameraStatics up to
// fadeTimer; RC1 then tracks the moby the hero stands on).
struct CameraStatics {
    // The hero's position, its z held while jumping.
    Vec3 heroNoJump;
    float heroLastZ;
    float heroLastZSpeed;
    uint8_t pad14[12];
    // heroUpActual, smoothed.
    Vec4 heroUp;
    // Minus the hero's gravity direction.
    Vec4 heroUpActual;
    Vec4 heroUpLast;
    // Interpolation speeds for heroUp.
    Vec4 heroUpSpeed;
    Vec4 heroLastPos;
    // This frame's move, its part off heroUpActual and its part along it.
    Vec4 heroMoveVec;
    Vec4 heroMoveVec2D;
    Vec4 heroMoveVecUp;
    float heroSpeed;
    float heroSpeed2D;
    float heroSpeedUp;
    float heroLastRotZ[5];
    int32_t hotspot;
    // The moby that keeps the hero's collision off the camera.
    MobyInstance *pCamColl;
    float fadeSpeed;
    float fadeIdeal;
    int32_t fadeTimer;
    // The moby the hero stands on (not a train).
    MobyInstance *pGroundMoby;
    float groundMobyZ;
    // How far it rose this frame (0 under 0.001).
    float groundMobyDeltaZ;
};

// The game camera. From 0x140 on it follows DL's GAMECAMERA, with two shakes instead of
// three and a shorter CameraStatics.
struct GAMECAMERA {
    Mtx4 mtx0;
    Mtx4 matrix;
    Mtx4 mtx2;
    Mtx4 mtx3;
    Mtx4 mtx4;
    union {
        Vec4 position;
        struct {
            float posX;
            float posY;
            float posZ;
            float posW;
        };
    };
    Vec4 rot; // Euler rotation; z is yaw.
    // Up and down, and back and forth.
    CamOffsetRec shake;
    CamOffsetRec shakeFwd;
    UpdateCam *pCurrentUpdCam;
    UpdateCam *pLastUpdCam;
    uint8_t pad188[8];
    CameraStatics camStatics;
    CamBlender blender;
    CameraMatrix orientMtx;
    // Run by the follow camera (CamZoomOfs_Update).
    void (*ofsUpdate)(void);
    uint32_t camUnderWater;
    uint32_t camTimer;
};

extern GAMECAMERA GameCamera;

void Camera_ClearPolar(Polar *polar);

void Camera_DeactivateCurrent(void);

void Camera_runSetupToNewCam(UpdateCam *pCam);

void Camera_Exit(UpdateCam *pCam);

void Camera_CopyLastPolarToQuat(void);

void Cam_CopyRotWrapped(Polar *out, Polar *polar, float yawOffset);

void Camera_CopyLastQuatToPolar(void);

void Camera_Polar2Pos(Vec4 *out, PolarSm *polar, Vec4 *origin);

int32_t Camera_Pos2Polar(PolarSm *out, Vec4 *position, Vec4 *origin);

void Camera_CopyHeroPosition(MobyInstance *target, Vec4 *position);

void FUN_00318ad0(UpdateCam *camera);

void camera_HandleCollWithHero(UpdateCam *camera);

void Camera_HandleScreenFade(void);

void FUN_0030f338(UpdateCam *camera);

void FUN_00311008(UpdateCam *camera);

void FUN_0030f600(UpdateCam *camera, void *work);

void BackupCurrentCam(void);

void Camera_init(void);
void UpdateCameras(void);

extern int32_t CameraPositionFrozen[1] __attribute__((section(".data")));
int32_t Camera_BlendCamsPolQuat(UpdateCam *targetCamera, CamBlenderPolarQuat *orbit);

extern int32_t CameraPostUpdateCount;
extern void (*CameraPostUpdateCallbacks[])(void);
void ExecuteCamPostUpdFuncs(void);

int32_t Camera_GetFuncIdx(int32_t type);

float Cam_InterpValues(float start, float target, float gain, float damping, float limit, float *speed);

float Cam_InterpAngles(float start, float target, float gain, float damping, float limit, float *speed);

int32_t Camera_BlendCamsPosQuat(UpdateCam *camera, CamBlenderPosQuat *blend);
void Camera_BlendCams(UpdateCam *camera);

void Camera_InitBlenderPolarHero(void);

void HandleCameraShake(CamOffsetRec *shake, int32_t forward);

extern UpdateCam LevelCameras[48];
extern int32_t CameraActivationState[48];
int32_t Camera_ActivationCheckPriority(UpdateCam *candidate, UpdateCam *current);
void Camera_switchtoNewCam(UpdateCam *camera);
int32_t UpdateAllCameras(void);

UpdateCam *Camera_FindCameraOfType(int32_t cameraType);

void Camera_UpdateHeroInfo(void);
void Camera_resetToFollow(void);

void Camera_Pos2Polar3d(PolarSm *polar, Vec4 *position, Vec4 *origin, Vec4 *forward, Vec4 *right, Vec4 *up);

void Camera_InitBlender(Mtx4 *cameraMatrix);

struct CameraActivationVars {
    char unk_00[0xC];
    int32_t clipVolume;
    char unk_10[0xD];
    uint8_t blendKind;
    char unk_1E[6];
    int32_t grindPathIndex;
};

void Camera_UpdateUnderWater(void);

struct TargetCrosshair {
    Vec4 position;
    float scale;
    int32_t color;
    int32_t font;
    float rotation;
    MobyInstance *moby;
    int16_t hasPosition;
    int16_t spriteCount;
    float rotationStep;
    int32_t style;
};

struct TargetCrosshairQueue {
    TargetCrosshair entries[4];
    int32_t count;
};

extern TargetCrosshairQueue TargetCrosshairs;

void DrawTargetCrosshair(MobyInstance *moby, int32_t color, float scale, float rotation, Vec4 *position, int32_t font, int32_t style, float rotationStep);

void DrawCrosshairSprite(TargetCrosshair *crosshair, float x, float y);
void TargetCrosshairDraw(void);

extern int32_t CameraCollFlags;
extern int32_t CameraCollFlagsNoHotspots;
extern int32_t CameraHeroCollFlags;

void Camera_SetCollFlags(void);

// Named view of the blend state within GameCamera.
extern CamBlender CameraBlender;
void Camera_UpdateFog(Vec4 *position);

void FUN_00317070(int32_t mode);

#endif
