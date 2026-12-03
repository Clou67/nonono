#ifndef MOBYUTIL_H
#define MOBYUTIL_H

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
    int radius; // 0x20: in 1/1024 world units
    int flag;
    float zOfs;
    short timeout; // 0x2C
    unsigned char effectType;
    unsigned char effectPrimMask;
    float xyBounceDamp;
    float zBounceDamp;
    float wallBounceDamp;
    unsigned char kickActive;
    unsigned char type;
    short stage;      // 0x3E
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
extern int CountAdaptiveBolts;
extern int AdaptiveBoltFrames;
extern int AdaptiveBoltCount;
extern char BoltScaleFiveMessage[];
extern char BoltIntegerScaleFormat[];
extern char BoltFloatScaleFormat[];
extern MobyPath *Splines[];

int MB_SplineIntersect(int splineIndex, Vec4 *start, Vec4 *end, Vec4 *intersection);
void SpawnBoltByValue(MobyInstance *moby, Vec4 *position, Vec4 *velocity, int flags, int value, int counted);
void MB_DistributeBolts(MobyInstance *moby, int minimum, int maximum, unsigned int flags, int splineIndex);

// Trail of translucent copies that follow a moby.
struct MotionBlur {
    Vec4 posHistory[8];        // 0x000
    Vec4 rotHistory[8];        // 0x080
    int alpha[4];              // 0x100
    int delay[4];              // 0x110
    MobyInstance *copies[4];   // 0x120
    short head;                // 0x130
    short filled;              // 0x132
    MobyInstance *pMoby;       // 0x134
    int count;                 // 0x138
    int active;                // 0x13C
};

int MB_RequestHelpMessage(int selector, int messageId);

void DeleteMoby(MobyInstance *pMoby);
void AttachManipulator(MobyInstance *pMoby, int animJoint, Manipulator *pManip);
void DetachManipulator(MobyInstance *pMoby, Manipulator *pManip);
void MB_ToastMessageByIndex(int level);
extern MobyInstance *MobyInstances;
// The moby group walk MB_GetFirstMobyInGroup and MB_GetNextMobyInGroup share: where it is in the group.
extern MobyInstance *MobyGroupCurMoby;
extern short *MobyGroupCurEntry;
extern short MobyGroupCurIndex;
int MB_GetNextMobyInGroup(MobyInstance **next, MobyInstance *target, int includeNegative, int requireNegative);
// The mobys that are near enough to update this frame, ended by a null entry.
extern MobyInstance *ActiveMobies[];

void CreateMotionBlur(MobyInstance *pMoby, MotionBlur *blur);
void DeleteMotionBlur(MotionBlur *blur);
void MB_SetVarsFromEnvSample(MobyInstance *moby);
void SetMobyLightFromBlender(MobyInstance *moby);
void MB_ToastMessage(int message, int time);
void MB_ToggleManipulator(MobyInstance *moby, int animJoint, Manipulator *manipulator, float scale);
float MB_WrapRot(float ang);
int MB_PathFollowToPos(MobyPath *path, Vec4 *point, Vec4 *nearest, int *segment, float *fraction, int wrap, float limit, float step, float tolerance);
void MB_DeleteMobyFromDynamicGroup(MobyInstance *moby, short *group);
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

int GetGroundZ(Vec4 *position, MobyInstance *ignore, int flags, float down, float up);
int MB_MoveAndCollide(MobyInstance *moby, MoveVars *vars, Vec4 *target, Vec4 *movement, float speedScale);

void MB_UnlockLevel(int level);
void MB_UnlockItem(int item, char equip);

float Lerp(float val0, float val1, float alpha);

struct COLL_DAM_IN {
    Vec4 momentum;
    MobyInstance *pMoby;
    int damageFlags;
    unsigned char damageClass;
    unsigned char damageStrength;
    unsigned short damageIndex;
    float damageHp;
    int flags;
    float damageHeroHp;
    int shotUID;
    int pad;
};
// Damage reported against a moby by a collision query.
struct COLL_DAM_OUT {
    Vec4 ip;
    Vec4 momentum;
    MobyInstance *pDamager;
    int damageFlags;
    unsigned char damageClass;
    unsigned char damageStrength;
    unsigned short damageIndex;
    float damageHp;
    int flags;
    MobyInstance *pMoby; // 0x34: the moby that was hit
    int shotUID;
    int pad;
};

// Invalidates cached collision counters when changing levels.
#define COLLISION_COUNTER_INVALIDATE 0x80000000

// The result of the last collision query.
struct COLLOUTPUT {
    char *grid;               // 0x00: the env collision grid
    char *jointCache;         // 0x04
    char *jointCacheKeys;     // 0x08
    int jointCacheNext;       // 0x0C
    int collCount;            // 0x10
    int damageNext;           // 0x14
    MobyInstance *pMoby;      // 0x18: the moby that was hit
    int poly;                 // 0x1C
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

int TweenColor(int col0, int col1, float step);

int DecAlpha(int *rgba, int decrement);

float MB_CollLineWrapper(Vec4 *position);

float MB_catmullRom(float first, float second, float third, float fourth, float fraction);

TargetVars *MB_GetTargetVars(MobyInstance *moby);

void MB_CopyHeroLights(MobyInstance *moby);

int MB_randInt(int limit);
int MB_randPrimPoints(MobyInstance *pMoby, float pointDensity, int maxPoints, Vec4 *pPoints, int primMask);

int MB_randRange(int low, int high);

float MB_randRangeFloat(float low, float high);

float MB_randRangeSigned(float low, float high);

float MB_randRot(void);

void MB_randVector(Vec4 *v, float min, float max);

void SetCollDamIn(COLL_DAM_IN &damage, MobyInstance *damager, int damageFlags, float damageHp);

void SetCollDamIn_2(COLL_DAM_IN &damage, MobyInstance *damager, int damageFlags, float damageHp, Vec4 *momentum);

void ReorderRGB_Swap(int *red, int *green, int *blue, int mask);

ReactVars *MB_GetReactVars(MobyInstance *moby);

void MB_TransformToQuat(Vec4 *quaternion, Mtx4 *transform);

float Delt(float &val, float target, float speed);

void MB_AxisAngleToQuat(Vec4 *quaternion, Vec4 *axis, float angle);

void MB_AddVectorSphere(Vec4 *out, Vec4 *origin, float radius, float azimuth, float elevation);

TrackVars *MB_GetTrackVars(MobyInstance *moby);

void ClampVec3Magnitude(Vec4 *vector, float maximum);

int MB_ScaledVecWrapper(Vec4 *vector, float radius);

enum { GOLD_BOLT_LEVEL_COUNT = 20, GOLD_BOLT_SLOTS_PER_LEVEL = 4 };
extern unsigned char GoldBoltFlags[GOLD_BOLT_LEVEL_COUNT][GOLD_BOLT_SLOTS_PER_LEVEL];

enum { GOLD_WEAPON_FLAG_COUNT = 37 };
extern unsigned char GoldWeaponFlags[GOLD_WEAPON_FLAG_COUNT];

enum { SKILL_POINT_FLAG_COUNT = 32 };
extern unsigned char SkillPointFlags[SKILL_POINT_FLAG_COUNT];

int MB_CountGoldBolts(void);

int MB_CountGoldWeapons(void);

int MB_CountSkillPoints(void);

int MB_GetUnspentGoldBolts(void);

void MB_SetGroupField(int group, int value);

float MB_CosineInterpolate(float a, float b, float x);

float MB_lerpRotCosine(float start, float end, float weight);

float MB_BallisticTicksToHeight(Vec4 *start, Vec4 *velocity, float gravity, int *ticksOut);

void MB_BallisticPosAtTicks(Vec4 *out, Vec4 *start, Vec4 *velocity, float gravity, int ticks);

void MB_RemoveVecComponent(Vec4 *out, Vec4 *vector, Vec4 *axis, float weight);

void MB_BobMotion(MobyInstance *moby, float *phase, float *offset, float height, float phaseStep);

void MB_SphericalToVector(Vec4 *out, float radius, float azimuth, float elevation);

void MB_randSphere(Vec4 *v, float minRad, float maxRad);

void MB_randOffset(Vec4 *vector, float range);

void MB_QuatMultiply(Vec4 *out, Vec4 *vector, Vec4 *rotation);

void MB_QuatToEuler(Vec4 *out, Vec4 *angles);

void MB_RotateQuatAxisAngle(Vec4 *out, Vec4 *vector, Vec4 *axis, float angle);

unsigned int Float_To_RGBA(float r, float g, float b, float alpha);

unsigned int ReorderRGB(unsigned int rgba, int mask);

void MB_SetStateByGroup(int group, int value);

int MB_PushMobyOutOfWalls(MobyInstance *moby, Vec4 *move, float height, int radiusFixed, float stepHeight, int flags);

void MB_RotateMoby(MobyInstance *moby, float xAngle, float yAngle, float zAngle);

float MB_computeLobVelocity(Vec4 *from, Vec4 *to, float speed, float gravity, float *timeOut);

int MB_IsInvalidOrClass502(MobyInstance *moby);

int MB_HasCollPrims(MobyInstance *moby);

float MB_CollLineDown(Vec4 *position, float height, int flags);

float DeltAng(float &val, float target, float speed, int turnDir);

float AccelDelt(float &val, float target, float &speed, float gain, float damp, float limit);

float MB_RoundToDecimals(float value, int digits);

float SubRots(float rot1, float rot2, int turnDir);

int MB_SolveQuad(float first, float second, float third, float *largerRoot, float *smallerRoot);

void MB_CosineInterpolateUnitVec(float fraction, Vec4 *out, Vec4 *from, Vec4 *to);

unsigned int MB_SplineSegmentsReachable(int spline, unsigned int targets, unsigned int from);

void GainDampLimit(float delta, float &speed, float gain, float damping, float limit);

void MB_CosineInterpolateAngVec(float fraction, Vec4 *out, Vec4 *from, Vec4 *to);

int MB_isCrate(MobyInstance *pMoby);

void MB_DistributeBoltsNearHero(MobyInstance *moby);

float AccelDeltAng(float &val, float target, float &speed, float gain, float damp, float limit, int turnDir);

bool MB_isAmmo(MobyInstance *moby);

int MB_HeroStandingOnMoby(MobyInstance *moby);

int MB_MayaFrameTrigger(MobyInstance *pMoby, float frameTrig);

void MB_SetZBoundsFromGround(MobyInstance *moby);

int MB_IsPntInSphere(Vec4 *point, int index);

int MB_IsPntInCuboid(Vec4 *point, int index);

int MB_IsPntInCylinder(Vec4 *point, int index);

void MB_ReadDamagePush(Vec4 impact, float *angle, float *speed, float *height);


MobyInstance *CreateMoby(int oClass);
void InitMobyInstance(MobyInstance *moby, int oClass);
void PostUpdateMoby(MobyInstance *moby);
void MB_SetCollPrimFromWorld(MobyInstance *moby, int index, Vec4 *position, float radius, float length);
void SetMobyLights(MobyInstance *moby, int color, int a, int b, int c);
void MB_SetAnimationNoBlend(MobyInstance *moby, int animation, int frame);

// Plays an animation from a frame, blending from the current pose over blend frames.
void MB_SetAnimation(MobyInstance *moby, int animation, int frame, int blend);

// The frame the moby is currently showing, including the blend fraction.
enum {
    EXPLOSION_DAMAGE_FLAGS = 0x810001,
    EXPLOSION_DAMAGE_CLASS = 2,
    EXPLOSION_DAMAGE_STRENGTH = 1
};

MobyInstance *Spawn_Moby122(Vec4 *pos, Vec4 *vel, int timer, int type, int reorder);
MobyInstance *Spawn_Moby112(MobyInstance *pParent, Vec4 *pos, Vec4 *vel, float scale, int lifeSpan, int r, int g, int b, int a);
void MB_genericExplosion(MobyInstance *pMoby, void *unused, Vec4 *pos, float damageRadius, float damageHp, int burstCount, int particlePairCount, int smokeCount, float glowScale, float whiteGlowScale, float minGlowDistance, float scale, int sound, float pointlight_radius, int shakeCamera, int debrisCount, int reductionLevel, unsigned char colorSwap);

float MB_BlendAnimFrame(MobyInstance *moby);
int MB_UpdateKick(MobyInstance *moby, KickVars *motion);
void MB_MistDeathEffect(MobyInstance *moby, Vec4 *velocity, int primitiveMask);
void M775_SpawnSplash(Vec4 *position, float scale);
void OrganicDeltAngSpeed(MobyInstance *moby, float *speed, float target, float gain, float damping, float limit);
int CollHotspot(void);
int CollMobySphere(float radius, Vec4 *center, int flags, MobyInstance *ignore, COLL_DAM_IN *damage);
int CollSphere(Vec4 *center, float radius, int flags, MobyInstance *ignore);
void CollDamageMobyDirect_2(MobyInstance *target, MobyInstance *damager, int flags, Vec4 *position, Vec4 *momentum, float damage);
extern MobyInstance *HeroSphereQueryResults[];
void Map_RegisterLevelObject(MobyInstance *moby, int object);
void SetupSpaceShipVars(MobyInstance *moby);
void UpdateMoby_Spaceship(MobyInstance *moby);

// The level's trigger volumes, from the gameplay file.
extern Cuboid *CuboidVolumes;
extern Sphere *SphereVolumes;
extern Cylinder *CylinderVolumes;
extern AnimLayer AnimLayerPool[];

float MB_GetNormalizedMtxElem(Vec4 *origin, Mtx4 *matrix, Vec4 *position, int axis);


// Four signed bytes: xyz normalized to the largest component, plus a shared scale.
void MB_compressVector(Vec4 *vector, unsigned int *packed);
void MB_decompressVector(Vec4 *vector, unsigned int *packed);

float OrganicDelt(float *value, float *velocity, float target, float acceleration, float braking, float maximumSpeed);

float MB_SampleByteGrid(Vec4 *position);
void MB_SpawnGridParticles(Vec4 *position);

struct MobyPath;
void MB_PathPosAtDist(float distance, float spacing, MobyPath *path, int *node, float *remaining, Vec4 *out);
void MB_DamageMobyList(MobyInstance *damager, Vec4 *center, MobyInstance **list, int count, MobyInstance *skip, unsigned int flags, int damageClass, int damageStrength, float damageHp, float pushSpeed, float pushHeight);

void MB_TransformToQuat(Vec4 *quaternion, Mtx4 *matrix);

void MB_SwingMotion(MobyInstance *moby, float *phase, float *speed, float amplitude, float accel, float maxSpeed);

struct MobyPath;
int MB_PathStepIndex(MobyPath *path, int index, int step, int wrap);

void MB_ToastMessageFmt(int message, int value, int frames);
extern char ToastMsgBuff[];
extern int ToastMsgTimer;

void MB_AddMobyToDynamicGroup(MobyInstance *moby, short *group, short capacity);

void MB_NormalizeMtx3Columns(Mtx4 *matrix);

void MB_GetOrientation(Vec4 *rotation, Vec4 *position, Vec4 *firstRotation, Vec4 *secondRotation);
void MB_GetOrientationMtx(Mtx4 *matrix, Vec4 *rotation);

void MB_SpawnReplacementMoby(MobyInstance *moby, int oClass);

enum { PERSISTENT_MESSAGE_PENDING = 2, HELP_MESSAGE_REQUESTED = 3 };
extern int ItemSelectorDisabled;
extern int PersistentMessageState;
extern int PersistentMessageTextId;
int MB_ShowPersistentMessage(int selector, int messageId);

extern int PersistentMessageHudHandle;
int MB_ClearHelpMessage(int selector);

int MB_CountActiveMobysByGroup(int group, int excludedState);

// Shared prefix for mobys registered in MobyIdListA.
struct MobyVarId {
    char unk_00[0x18];
    int id;
};
MobyInstance *MB_FindMobyByVarId(int id);

int CollLine(Vec4 *start, Vec4 *end, int flags, MobyInstance *ignore, COLL_DAM_IN *damage);
float CollWaterHeight(Vec4 *point, Vec4 *normal);
int CollSoundSurface(void);

void MB_SetPointAheadOfMoby(float distance, MobyInstance *moby);

int MB_TransformBetweenFrames(MobyInstance *moby, MobyInstance *platform, Vec4 *position, Vec4 *rotation, Vec4 *outPosition, Vec4 *outRotation);

int MB_PlatformWorldToLocal(MobyInstance *moby, MobyInstance *platform, Vec4 *position, Vec4 *rotation, Vec4 *outPosition, Vec4 *outRotation);

void UpdateMobyFrameData(MobyInstance *moby);
void MB_SetAnimationNoBlend(MobyInstance *moby, int animation, int frame);

struct MobyColorTransition {
    short timer;
    short restart;
    unsigned char red, green, blue;
    char unk07[5];
    short duration;
    short previousDuration;
};
void GetColorOfMoby(MobyInstance *moby, int *red, int *green, int *blue);
void MB_UpdateLightsTransition(MobyInstance *moby, MobyColorTransition *transition);

void InterpolateAnimation(MobyInstance *moby, int flags);
extern Vec4 AnimationCachePositions[16];
void MB_SetAnimationFrame(MobyInstance *moby, int animation, int frame, int blend, int flags);

void MB_ClampVecToPlanes(Vec4 &start, Vec4 *end);

float MB_DeltAngSpeed(float current, float target, float *speed, float acceleration, float drag, float maximumSpeed);

void OrganicDeltAngSpeed(MobyInstance *moby, float target, float *speed, float acceleration, float drag, float maximumSpeed);

void MB_compressVector(Vec4 *vector, unsigned int *packed);

void MB_StartKick(MobyInstance *moby, KickVars *kick, int animation, int flags, int frame, float direction);

void MB_SpawnGridParticles(Vec4 *position);

struct LameShadow {
    Vec4 position;
    Vec4 normal;
};
extern LameShadow LameShadows[];
extern int LameShadowCount;
void MB_RegisterLameShadow(MobyInstance *moby, float radius);

float OrganicDeltAng(float *value, float target, float *velocity, float acceleration, float braking, float maximumSpeed);

float MB_SegmentPushDist2D(Vec4 *out, Vec4 *point, Vec4 *start, Vec4 *end);

void Lerp_vec4(Vec4 *out, Vec4 *start, Vec4 *end, float fraction);
float MB_DistIgnoreSmallZ(Vec4 *first, Vec4 *second, float tolerance);
float MB_SegmentPush(Vec4 *out, Vec4 *point, Vec4 *start, Vec4 *end, float tolerance);

int MB_LineCrossesSpline(int pathIndex, Vec4 *start, Vec4 *end);

void MB_SpawnSparksPair(Vec4 *firstPosition, Vec4 *secondPosition, Vec4 *velocity, float firstScale, float secondScale);

AnimLayer *MB_AllocAnimLayer(MobyInstance *moby, int joint);
void MB_FreeAnimLayer(MobyInstance *moby, AnimLayer **layer);
void MB_StartAnimLayer(MobyInstance *moby, AnimLayer *layer, int sequence, int frame, int blendFrames, int update);

#endif
