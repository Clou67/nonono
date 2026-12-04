#ifndef MOBYUTIL_H
#define MOBYUTIL_H

#include "stdint.h"

enum { MOBY_GROUP_INDEX_MASK = 0x7FFF };

#include "moby.h"
#include "subvars.h"
#include "volume.h"

struct MobyPath;
struct Manipulator;

enum KickFlags { KICK_NO_TURN = 4, KICK_STOP_AT_LEDGE = 0x10, KICK_STOP_AFTER_COLLISION = 0x20 };

enum KickResult {
    KICK_GROUNDED = 1,
    KICK_COLLISION = 2,
    KICK_ANIMATION_ENDED = 0x40,
    KICK_OUT_OF_BOUNDS = 0x100
};

// Shared PS2 knockback record; field names from DL's KickVars debug type.
struct KickVars {
    Vec4 kickVel; // 0x00
    float grav; // 0x10
    float drag;
    float xySpeed;
    float zSpeed;
    int32_t radius; // 0x20: in 1/1024 world units
    int32_t flag;
    float zOfs;
    int16_t timeout; // 0x2C
    uint8_t effectType;
    uint8_t effectPrimMask;
    float xyBounceDamp;
    float zBounceDamp;
    float wallBounceDamp;
    uint8_t kickActive;
    uint8_t type;
    int16_t stage;      // 0x3E
    float faceAng; // 0x40
    float faceSpeed;
    float faceLimit;
    float minXySpeed;
    float peakFrame; // 0x50
    float landFrame;
    float prevZHeight; // 0x58
    float hitWater; // 0x5C
};

enum BoltDropFlags {
    BOLT_DROP_INHERIT_VELOCITY = 4,
    BOLT_DROP_THREE_COINS = 8,
    BOLT_DROP_UNCOUNTED = 0x20
};

// Adaptive drop statistics count frames and bolts in uncleared missions.
extern int32_t CountAdaptiveBolts;
extern int32_t AdaptiveBoltFrames;
extern int32_t AdaptiveBoltCount;
extern char BoltScaleFiveMessage[];
extern char BoltIntegerScaleFormat[];
extern char BoltFloatScaleFormat[];
extern MobyPath *Splines[];

int32_t MB_SplineIntersect(int32_t splineIndex, Vec4 *start, Vec4 *end, Vec4 *intersection);
void SpawnBoltByValue(MobyInstance *moby, Vec4 *position, Vec4 *velocity, int32_t flags, int32_t value, int32_t counted);
void MB_DistributeBolts(MobyInstance *moby, int32_t minimum, int32_t maximum, uint32_t flags, int32_t splineIndex);

// Trail of translucent copies that follow a moby.
struct MotionBlur {
    Vec4 posHistory[8];        // 0x000
    Vec4 rotHistory[8];        // 0x080
    int32_t alpha[4];              // 0x100
    int32_t delay[4];              // 0x110
    MobyInstance *copies[4];   // 0x120
    int16_t head;                // 0x130
    int16_t filled;              // 0x132
    MobyInstance *pMoby;       // 0x134
    int32_t count;                 // 0x138
    int32_t active;                // 0x13C
};

int32_t MB_RequestHelpMessage(int32_t selector, int32_t messageId);

void DeleteMoby(MobyInstance *pMoby);
void AttachManipulator(MobyInstance *pMoby, int32_t animJoint, Manipulator *pManip);
void DetachManipulator(MobyInstance *pMoby, Manipulator *pManip);
void MB_ToastMessageByIndex(int32_t level);
extern MobyInstance *MobyInstances;
// The moby group walk MB_GetFirstMobyInGroup and MB_GetNextMobyInGroup share: where it is in the group.
extern MobyInstance *MobyGroupCurMoby;
extern int16_t *MobyGroupCurEntry;
extern int16_t MobyGroupCurIndex;
extern int32_t MobyGroupCnt;
extern MobyInstance *MobyGroupCurMoby_r;
extern int16_t *MobyGroupCurEntry_r;
int32_t MB_GetFirstMobyInGroup(MobyInstance **first, int32_t group, int32_t includeNegative, int32_t requireNegative);
// Retail's two-argument entry leaves the incoming group filters in $a2/$a3.
int32_t MB_GetNextMobyInGroup(MobyInstance **next, MobyInstance *target);
int32_t MB_GetNextMobyInGroup(MobyInstance **next, MobyInstance *target, int32_t includeNegative, int32_t requireNegative);
// The mobys that are near enough to update this frame, ended by a null entry.
extern MobyInstance *ActiveMobies[];

void CreateMotionBlur(MobyInstance *pMoby, MotionBlur *blur);
void DeleteMotionBlur(MotionBlur *blur);
void MB_SetVarsFromEnvSample(MobyInstance *moby);
void SetMobyLightFromBlender(MobyInstance *moby);
void MB_ToastMessage(int32_t message, int32_t time);
void MB_ToggleManipulator(MobyInstance *moby, int32_t animJoint, Manipulator *manipulator, float scale);
float MB_WrapRot(float ang);
int32_t MB_PathFollowToPos(MobyPath *path, Vec4 *point, Vec4 *nearest, int32_t *segment, float *fraction, int32_t wrap, float limit, float step, float tolerance);
void MB_DeleteMobyFromDynamicGroup(MobyInstance *moby, int16_t *group);
void MB_InitMoveVars(MoveVars *vars);

enum MoveFlags {
    MOVE_NO_GRAVITY = 1,
    MOVE_USE_HEADING = 4,
    MOVE_ALLOW_FALLING = 8,
    MOVE_GROUND_QUERY = 0x20
};

enum MoveResult {
    MOVE_WALL = 1,
    MOVE_BLOCKED = 2,
    MOVE_ARRIVED = 4,
    MOVE_FALLING = 8,
    MOVE_UNSAFE_GROUND = 0x20
};

int32_t GetGroundZ(Vec4 *position, MobyInstance *ignore, int32_t flags, float down, float up);
int32_t MB_MoveAndCollide(MobyInstance *moby, MoveVars *vars, Vec4 *target, Vec4 *movement, float speedScale);

void MB_UnlockLevel(int32_t level);
void MB_UnlockItem(int32_t item, int32_t equip);

float Lerp(float val0, float val1, float alpha);

struct COLL_DAM_IN {
    Vec4 momentum;
    MobyInstance *pMoby;
    int32_t damageFlags;
    uint8_t damageClass;
    uint8_t damageStrength;
    uint16_t damageIndex;
    float damageHp;
    int32_t flags;
    float damageHeroHp;
    int32_t shotUID;
    int32_t pad;
};
// Damage reported against a moby by a collision query.
struct COLL_DAM_OUT {
    Vec4 ip;
    Vec4 momentum;
    MobyInstance *pDamager;
    int32_t damageFlags;
    uint8_t damageClass;
    uint8_t damageStrength;
    uint16_t damageIndex;
    float damageHp;
    int32_t flags;
    MobyInstance *pMoby; // 0x34: the moby that was hit
    int32_t shotUID;
    int32_t pad;
};

// Invalidates cached collision counters when changing levels.
#define COLLISION_COUNTER_INVALIDATE 0x80000000

// The result of the last collision query.
struct COLLOUTPUT {
    char *grid;               // 0x00: the env collision grid
    char *jointCache;         // 0x04
    char *jointCacheKeys;     // 0x08
    int32_t jointCacheNext;       // 0x0C
    int32_t collCount;            // 0x10
    int32_t damageNext;           // 0x14
    MobyInstance *pMoby;      // 0x18: the moby that was hit
    int32_t poly;                 // 0x1C
    Vec4 ip;                  // 0x20: impact point
    Vec4 push;                // 0x30
    Vec4 normal;              // 0x40
    Vec4 v0;                  // 0x50: the hit triangle
    Vec4 v1;                  // 0x60
    Vec4 v2;                  // 0x70
};

extern COLLOUTPUT CollOutput;



struct Vec4;
struct Mtx4;

void MB_SetZBoundsFromPos(MobyInstance *moby, float z);

int32_t TweenColor(int32_t col0, int32_t col1, float step);

int32_t DecAlpha(int32_t *rgba, int32_t decrement);

float MB_CollLineWrapper(Vec4 *position);

float MB_catmullRom(float first, float second, float third, float fourth, float fraction);

TargetVars *MB_GetTargetVars(MobyInstance *moby);

void MB_CopyHeroLights(MobyInstance *moby);

int32_t MB_randInt(int32_t limit);
int32_t MB_randPrimPoints(MobyInstance *pMoby, float pointDensity, int32_t maxPoints, Vec4 *pPoints, int32_t primMask);

int32_t MB_randRange(int32_t low, int32_t high);

float MB_randRangeFloat(float low, float high);

float MB_randRangeSigned(float low, float high);

float MB_randRot(void);

void MB_randVector(Vec4 *v, float min, float max);

void SetCollDamIn(COLL_DAM_IN &damage, MobyInstance *damager, int32_t damageFlags, float damageHp);

void SetCollDamIn_2(COLL_DAM_IN &damage, MobyInstance *damager, int32_t damageFlags, float damageHp, Vec4 *momentum);

void ReorderRGB_Swap(int32_t *red, int32_t *green, int32_t *blue, int32_t mask);

ReactVars *MB_GetReactVars(MobyInstance *moby);

void MB_TransformToQuat(Vec4 *quaternion, Mtx4 *transform);

float Delt(float &val, float target, float speed);

void MB_AxisAngleToQuat(Vec4 *quaternion, Vec4 *axis, float angle);

void MB_AddVectorSphere(Vec4 *out, Vec4 *origin, float radius, float azimuth, float elevation);

TrackVars *MB_GetTrackVars(MobyInstance *moby);

void ClampVec3Magnitude(Vec4 *vector, float maximum);

int32_t MB_ScaledVecWrapper(Vec4 *vector, float radius);

enum { GOLD_BOLT_LEVEL_COUNT = 20, GOLD_BOLT_SLOTS_PER_LEVEL = 4 };
extern uint8_t GoldBoltFlags[GOLD_BOLT_LEVEL_COUNT][GOLD_BOLT_SLOTS_PER_LEVEL];

enum { GOLD_WEAPON_FLAG_COUNT = 37 };
extern uint8_t GoldWeaponFlags[GOLD_WEAPON_FLAG_COUNT];

enum { SKILL_POINT_FLAG_COUNT = 32 };
extern uint8_t SkillPointFlags[SKILL_POINT_FLAG_COUNT];

int32_t MB_CountGoldBolts(void);

int32_t MB_CountGoldWeapons(void);

int32_t MB_CountSkillPoints(void);

int32_t MB_GetUnspentGoldBolts(void);

void MB_SetGroupField(int32_t group, int32_t value);

float MB_CosineInterpolate(float a, float b, float x);

float MB_lerpRotCosine(float start, float end, float weight);

float MB_BallisticTicksToHeight(Vec4 *start, Vec4 *velocity, float gravity, int32_t *ticksOut);

void MB_BallisticPosAtTicks(Vec4 *out, Vec4 *start, Vec4 *velocity, float gravity, int32_t ticks);

void MB_RemoveVecComponent(Vec4 *out, Vec4 *vector, Vec4 *axis, float weight);

void MB_BobMotion(MobyInstance *moby, float *phase, float *offset, float height, float phaseStep);

void MB_SphericalToVector(Vec4 *out, float radius, float azimuth, float elevation);

void MB_randSphere(Vec4 *v, float minRad, float maxRad);

void MB_randOffset(Vec4 *vector, float range);

void MB_QuatMultiply(Vec4 *out, Vec4 *vector, Vec4 *rotation);

void MB_QuatToEuler(Vec4 *out, Vec4 *angles);

void MB_RotateQuatAxisAngle(Vec4 *out, Vec4 *vector, Vec4 *axis, float angle);

uint32_t Float_To_RGBA(float r, float g, float b, float alpha);

uint32_t ReorderRGB(uint32_t rgba, int32_t mask);

void MB_SetStateByGroup(int32_t group, int32_t value);

int32_t MB_PushMobyOutOfWalls(MobyInstance *moby, Vec4 *move, float height, int32_t radiusFixed, float stepHeight, int32_t flags);

void MB_RotateMoby(MobyInstance *moby, float xAngle, float yAngle, float zAngle);

float MB_computeLobVelocity(Vec4 *from, Vec4 *to, float speed, float gravity, float *timeOut);

int32_t MB_IsInvalidOrClass502(MobyInstance *moby);

int32_t MB_HasCollPrims(MobyInstance *moby);

float MB_CollLineDown(Vec4 *position, float height, int32_t flags);

float DeltAng(float &val, float target, float speed, int32_t turnDir);

float AccelDelt(float &val, float target, float &speed, float gain, float damp, float limit);

float MB_RoundToDecimals(float value, int32_t digits);

float SubRots(float rot1, float rot2, int32_t turnDir);

int32_t MB_SolveQuad(float first, float second, float third, float *largerRoot, float *smallerRoot);

void MB_CosineInterpolateUnitVec(float fraction, Vec4 *out, Vec4 *from, Vec4 *to);

uint32_t MB_SplineSegmentsReachable(int32_t spline, uint32_t targets, uint32_t from);

void GainDampLimit(float delta, float &speed, float gain, float damping, float limit);

void MB_CosineInterpolateAngVec(float fraction, Vec4 *out, Vec4 *from, Vec4 *to);

int32_t MB_isCrate(MobyInstance *pMoby);

void MB_DistributeBoltsNearHero(MobyInstance *moby);

float AccelDeltAng(float &val, float target, float &speed, float gain, float damp, float limit, int32_t turnDir);

bool MB_isAmmo(MobyInstance *moby);

int32_t MB_HeroStandingOnMoby(MobyInstance *moby);

int32_t MB_MayaFrameTrigger(MobyInstance *pMoby, float frameTrig);

void MB_SetZBoundsFromGround(MobyInstance *moby);

int32_t MB_IsPntInSphere(Vec4 *point, int32_t index);

int32_t MB_IsPntInCuboid(Vec4 *point, int32_t index);

int32_t MB_IsPntInCylinder(Vec4 *point, int32_t index);

void MB_ReadDamagePush(Vec4 impact, float *angle, float *speed, float *height);


MobyInstance *CreateMoby(int32_t oClass);
void InitMobyInstance(MobyInstance *moby, int32_t oClass);
void PostUpdateMoby(MobyInstance *moby);
void MB_SetCollPrimFromWorld(MobyInstance *moby, int32_t index, Vec4 *position, float radius, float length);
void SetMobyLights(MobyInstance *moby, int32_t color, int32_t a, int32_t b, int32_t c);
void MB_SetAnimationNoBlend(MobyInstance *moby, int32_t animation, int32_t frame);

// Plays an animation from a frame, blending from the current pose over blend frames.
void MB_SetAnimation(MobyInstance *moby, int32_t animation, int32_t frame, int32_t blend);

// The frame the moby is currently showing, including the blend fraction.
enum {
    EXPLOSION_DAMAGE_FLAGS = 0x810001,
    EXPLOSION_DAMAGE_CLASS = 2,
    EXPLOSION_DAMAGE_STRENGTH = 1
};

MobyInstance *Spawn_Moby122(Vec4 *pos, Vec4 *vel, int32_t timer, int32_t type, int32_t reorder);
MobyInstance *Spawn_Moby112(MobyInstance *pParent, Vec4 *pos, Vec4 *vel, float scale, int32_t lifeSpan, int32_t r, int32_t g, int32_t b, int32_t a);
void MB_genericExplosion(MobyInstance *pMoby, void *unused, Vec4 *pos, float damageRadius, float damageHp, int32_t burstCount, int32_t particlePairCount, int32_t smokeCount, float glowScale, float whiteGlowScale, float minGlowDistance, float scale, int32_t sound, float pointlight_radius, int32_t shakeCamera, int32_t debrisCount, int32_t reductionLevel, uint8_t colorSwap);

float MB_BlendAnimFrame(MobyInstance *moby);
int32_t MB_UpdateKick(MobyInstance *moby, KickVars *motion);
void MB_MistDeathEffect(MobyInstance *pMoby, Vec4 *velocity, int32_t primitiveMask);
void M775_SpawnSplash(Vec4 *position, float scale);
void OrganicDeltAngSpeed(MobyInstance *moby, float *speed, float target, float gain, float damping, float limit);
int32_t CollHotspot(void);
int32_t CollMobySphere(float radius, Vec4 *center, int32_t flags, MobyInstance *ignore, COLL_DAM_IN *damage);
int32_t CollSphere(Vec4 *center, float radius, int32_t flags, MobyInstance *ignore);
void CollDamageMobyDirect_2(MobyInstance *target, MobyInstance *damager, int32_t flags, Vec4 *position, Vec4 *momentum, float damage);
extern MobyInstance *HeroSphereQueryResults[];
void Map_RegisterLevelObject(MobyInstance *moby, int32_t object);
void SetupSpaceShipVars(MobyInstance *moby);
void UpdateMoby_Spaceship(MobyInstance *moby);

// The level's trigger volumes, from the gameplay file.
extern Cuboid *CuboidVolumes;
extern Sphere *SphereVolumes;
extern Cylinder *CylinderVolumes;
extern AnimLayer AnimLayerPool[];

float MB_GetNormalizedMtxElem(Vec4 *origin, Mtx4 *matrix, Vec4 *position, int32_t axis);


// Four signed bytes: xyz normalized to the largest component, plus a shared scale.
void MB_compressVector(Vec4 *vector, uint32_t *packed);
void MB_decompressVector(Vec4 *vector, uint32_t *packed);

float OrganicDelt(float *value, float *velocity, float target, float acceleration, float braking, float maximumSpeed);

float MB_SampleByteGrid(Vec4 *position);
void MB_SpawnGridParticles(Vec4 *position);

struct MobyPath;
void MB_PathPosAtDist(float distance, float spacing, MobyPath *path, int32_t *node, float *remaining, Vec4 *out);
void MB_DamageMobyList(MobyInstance *pMoby, Vec4 *pCenter, MobyInstance **mobyList, int32_t mobyCount, MobyInstance *pSkipMoby, uint32_t flags, int32_t damageClass, int32_t damageStrength, float damageHp, float pushSpeed, float pushHeight);

void MB_TransformToQuat(Vec4 *quaternion, Mtx4 *matrix);

void MB_SwingMotion(MobyInstance *moby, float *phase, float *speed, float amplitude, float accel, float maxSpeed);

struct MobyPath;
int32_t MB_PathStepIndex(MobyPath *path, int32_t index, int32_t step, int32_t wrap);

void MB_ToastMessageFmt(int32_t message, int32_t value, int32_t frames);
extern char ToastMsgBuff[];
extern int32_t ToastMsgTimer;

void MB_AddMobyToDynamicGroup(MobyInstance *moby, int16_t *group, int16_t capacity);

void MB_NormalizeMtx3Columns(Mtx4 *matrix);

void MB_GetOrientation(Vec4 *rotation, Vec4 *position, Vec4 *firstRotation, Vec4 *secondRotation);
void MB_GetOrientationMtx(Mtx4 *matrix, Vec4 *rotation);

void MB_SpawnReplacementMoby(MobyInstance *moby, int32_t oClass);

enum { PERSISTENT_MESSAGE_PENDING = 2, HELP_MESSAGE_REQUESTED = 3 };
extern int32_t ItemSelectorDisabled;
extern int32_t PersistentMessageState;
extern int32_t PersistentMessageTextId;
int32_t MB_ShowPersistentMessage(int32_t selector, int32_t messageId);

extern int32_t PersistentMessageHudHandle;
int32_t MB_ClearHelpMessage(int32_t selector);

int32_t MB_CountActiveMobysByGroup(int32_t group, int32_t excludedState);

// Shared prefix for mobys registered in MobyIdListA.
struct MobyVarId {
    char unk_00[0x18];
    int32_t id;
};
MobyInstance *MB_FindMobyByVarId(int32_t id);

int32_t CollLine(Vec4 *start, Vec4 *end, int32_t flags, MobyInstance *ignore, COLL_DAM_IN *damage);
float CollWaterHeight(Vec4 *point, Vec4 *normal);
int32_t CollSoundSurface(void);

void MB_SetPointAheadOfMoby(float distance, MobyInstance *moby);

int32_t MB_TransformBetweenFrames(MobyInstance *moby, MobyInstance *platform, Vec4 *position, Vec4 *rotation, Vec4 *outPosition, Vec4 *outRotation);

int32_t MB_PlatformWorldToLocal(MobyInstance *moby, MobyInstance *platform, Vec4 *position, Vec4 *rotation, Vec4 *outPosition, Vec4 *outRotation);

void UpdateMobyFrameData(MobyInstance *moby);
void MB_SetAnimationNoBlend(MobyInstance *moby, int32_t animation, int32_t frame);

struct MobyColorTransition {
    int16_t timer;
    int16_t phase;
    uint8_t red, green, blue;
    uint8_t flashRed;
    uint8_t flashGreen;
    uint8_t flashBlue;
    char unk_0A[2];
    int16_t duration;
    int16_t previousDuration;
};
void GetColorOfMoby(MobyInstance *moby, int32_t *red, int32_t *green, int32_t *blue);
void MB_UpdateLightsTransition(MobyInstance *moby, MobyColorTransition *transition);

void InterpolateAnimation(MobyInstance *moby, int32_t flags);
extern Vec4 AnimationCachePositions[16];
void MB_SetAnimationFrame(MobyInstance *moby, int32_t animation, int32_t frame, int32_t blend, int32_t flags);

void MB_ClampVecToPlanes(Vec4 &start, Vec4 *end);

float MB_DeltAngSpeed(float current, float target, float *speed, float acceleration, float drag, float maximumSpeed);

void OrganicDeltAngSpeed(MobyInstance *moby, float target, float *speed, float acceleration, float drag, float maximumSpeed);

void MB_compressVector(Vec4 *vector, uint32_t *packed);

void MB_StartKick(MobyInstance *moby, KickVars *kick, int32_t animation, int32_t flags, int32_t frame, float direction);

void MB_SpawnGridParticles(Vec4 *position);

struct LameShadow {
    Vec4 position;
    Vec4 normal;
};
extern LameShadow LameShadows[];
extern int32_t LameShadowCount;
void MB_RegisterLameShadow(MobyInstance *moby, float radius);

float OrganicDeltAng(float *value, float target, float *velocity, float acceleration, float braking, float maximumSpeed);

float MB_SegmentPushDist2D(Vec4 *out, Vec4 *point, Vec4 *start, Vec4 *end);

void Lerp_vec4(Vec4 *out, Vec4 start, Vec4 end, float fraction);
float MB_DistIgnoreSmallZ(Vec4 *first, Vec4 *second, float tolerance);
float MB_SegmentPush(Vec4 *out, Vec4 *point, Vec4 *start, Vec4 *end, float tolerance);

int32_t MB_LineCrossesSpline(int32_t pathIndex, Vec4 *start, Vec4 *end);

void MB_SpawnSparksPair(Vec4 *firstPosition, Vec4 *secondPosition, Vec4 *velocity, float firstScale, float secondScale);

AnimLayer *MB_AllocAnimLayer(MobyInstance *moby, int32_t joint);
void MB_FreeAnimLayer(MobyInstance *moby, AnimLayer **layer);
void MB_StartAnimLayer(MobyInstance *moby, AnimLayer *layer, int32_t sequence, int32_t frame, int32_t blendFrames, int32_t update);



void CollDamageMobyDirect(MobyInstance *target, COLL_DAM_IN damage);

void SetColorOfMoby_Part(MobyInstance *pMoby, int32_t red, int32_t green, int32_t blue);

void MB_ColorDyingMoby(MobyInstance *pMoby, MobyColorTransition *transition);

void MB_DrawGlowFX(Vec4 *position, uint32_t color, float scale, float offsetScale);

extern int32_t QuaternionNextAxes[];
void MB_MtxToQuat(Vec4 *quaternion, Mtx4 *matrix);

uint32_t MB_SplineCrossCheck(int32_t *splineIds, int32_t count, float radius, int32_t spline, Vec4 *position);
int32_t MB_SplineFindRouteNode(int32_t *splineIds, int32_t splineCount, int32_t pathIndex, float radius, Vec4 *start, Vec4 *target, Vec4 *goal);

void UpdateMotionBlur(MotionBlur *blur, int32_t fadeStep);

struct HeadJointManipulator {
    Manipulator manip;
    Vec4 angles;
    Vec4 angularVelocity;
    Vec4 targetAngles;
    float targetScale;
    uint8_t unk_74[4];
    MobyInstance *pMoby;
};

void MB_TurnHeadJoint(MobyInstance *pMoby, HeadJointManipulator *head, int32_t jointIndex, float gain, float damping);

enum { COLL_LINE_SHADOW = 0x22 };
void MB_SetZBoundsFromFloorCeil(MobyInstance *pMoby);

enum { PATH_EVAL_SKIP_ROTATION = 1 };
void MB_PathEvalSpline(MobyPath *path, int32_t loop, Vec4 *position, Vec4 *rotation, int32_t rotationFlags, float progress);

extern int32_t ItemUnlockMessages[];

int32_t MB_DropAmmo(MobyInstance *sourceMoby, int32_t *itemType);


struct MobyTargetInfo {
    Vec4 position;
    Vec4 rotation;
    Vec4 groundPoint;
    Vec4 center;
    MobyInstance *moby;
    int32_t status;
};
extern MobyInstance *MorphedChickenMobys[20];
int32_t MB_getTarget(MobyInstance *sourceMoby, MobyTargetInfo *target, float maxDistance);

int32_t MB_getTargetInArea(MobyInstance *sourceMoby, MobyTargetInfo *target, float maxDistance, int32_t *exclusions, int32_t exclusionCount, Vec4 *vertices, int32_t vertexCount);

struct MobyJumpMotion {
    char unk00[8];
    float landingHeight; // 0x08
    char unk0C[4];
    float verticalSpeed; // 0x10
    float horizontalSpeed;
    float heading;
    float gravity;
    char unk20[4];
    float startFrame; // 0x24
    float landingFrames;
    uint8_t startAnimation;
    uint8_t jumpAnimation;
    uint8_t landAnimation;
    uint8_t state;
    float turnSpeed;
    float turnGain;
    float turnDamping;
    float turnLimit;
};

int32_t MB_updateJump(MobyInstance *moby, MobyJumpMotion *motion);

int32_t CollMobySphere(Vec4 *center, float radius, int32_t flags, MobyInstance *ignore, COLL_DAM_IN *damage);
int32_t DamageSphereAtPos(MobyInstance *moby, Vec4 *position, int32_t damageFlags, float radius, float damageHp, float momentumScale, int32_t damageClass, int32_t damageStrength, int32_t collisionFlags);

void MB_SpawnExplosionSparks(MobyInstance *moby, Vec4 *position, int32_t sound, float scale, float flash);

void MB_SpawnExplosionSparks2(MobyInstance *moby, Vec4 *position, float scale, float flash);

void MB_SpawnBonePartFx(MobyInstance *moby);

int32_t MB_PushOutOfWalls(MobyInstance *moby, Vec4 *velocity, int32_t flags, float stepHeight, float radius, float height);

struct MobyDebrisVars {
    Vec4 velocity;
    Vec4 rotationVelocity;
    Vec4 sphere;
    int32_t lifetime;
    int32_t mode;
    float gravity;
};
MobyInstance *MB_SpawnDebrisMoby(MobyInstance *source, int32_t oClass, Vec4 *position, Vec4 *rotation, int32_t lifetime, int32_t mode, Vec4 *velocity, Vec4 *rotationVelocity, float gravity, Vec4 *sphere);

int32_t CollMovingSphere(MobyInstance *ignore, Vec4 *position, Vec4 *proposed, int32_t flags, float height, float radius, float maxHeightDifference, float slopeLimit);

extern float HitDamageOverrides[4];
extern uint8_t HitResponseCodes[18][4];
extern float HitMomentumScales[4][8];
extern uint8_t ShortHitCooldowns[];
extern const char MobyNoCollisionDataMessage[];
extern const char MobyStrangeCollisionMessage[];
int32_t MB_HandleDamage(MobyInstance *moby, COLL_DAM_OUT *hit, TargetVars *target, uint32_t overrideFlags, int32_t *status, float *damageHp, int32_t *sourceClass, int32_t scaleRow);

extern int32_t numSpawnableMobys;
extern const char CrateBoltReportFormat[];
extern const char CrateBoltRememberedFormat[];
void MB_DistributeBolts(MobyInstance *moby, int32_t minimum, int32_t maximum, uint32_t flags, int32_t splineIndex);
void MB_SpawnBoltsFromCrate(MobyInstance *moby, int32_t flags, int32_t splineIndex);

#endif
