#ifndef MOBY_H
#define MOBY_H

#include "stdint.h"

struct Vec2 {
    float x;
    float y;
};

struct Vec3 {
    float x;
    float y;
    float z;
};

// Quadword vector; the VU loads it with lq/sq, so it is 16-byte aligned.
struct Vec4 {
    float x;
    float y;
    float z;
    float w;
} __attribute__((aligned(16)));

struct Mtx4 {
    Vec4 v0;
    Vec4 v1;
    Vec4 v2;
    Vec4 v3;
};

struct Mtx3 {
    Vec4 v0;
    Vec4 v1;
    Vec4 v2;
};

struct BSphere {
    float x;
    float y;
    float z;
    float rad;
};

enum { COLLPRIM_JOINT = 2, COLLPRIM_PILL = 3, COLLPRIM_CAPSULE = 4 };

struct JointPair { int16_t a; int16_t b; };

enum { COLLPRIM_RANDOM_POINTS = 0x20000, COLLPRIM_LAST = 0x80000000 };

union CollPrimShape {
    float length;
    int32_t joint;
    JointPair ends;
};

struct CollPrim {
    union {
        uint32_t flags;
        struct {
            uint8_t collType;
            uint8_t _pad01;
            int16_t sets;
        };
    };
    union {
        CollPrimShape shape;
        float length;
        int32_t joint;
        struct {
            int16_t jointA;
            int16_t jointB;
        } ends;
    };
    uint8_t _pad08[4];
    float radius;
    Vec4 offset;
};


struct MobyCollPrims {
    int16_t primSetA;
    int16_t primSetB;
    int32_t unk04;
    int32_t count;
    int32_t unk0C;
    CollPrim primitives[0]; // 0x10
};

// Packed animation keys use the fourth halfword for a joint index and its flags.
union MobySeqPackedKey {
    uint64_t packed;
    struct {
        int16_t x, y, z;
        uint16_t index;
    };
};

#define MOBY_SEQ_XYZ_MASK 0xFFFFFFFFFFFFUL
#define MOBY_SEQ_IDENTITY_ROTATION 0x7FFF000000000000UL
#define MOBY_SEQ_UNIT_SCALE 0x100010001000UL
#define MOBY_SEQ_SCALE_KEY 0x8000

struct MobyJointPose {
    Vec4 rotation;
    Vec4 scale;
    Vec4 translation;
    Vec4 unk_30;
};

struct MobySeqFrame {
    union {
        float length;
        struct {
            int16_t rateLo;
            int16_t rateHi;
        };
    };
    int16_t time;
    int16_t qwords;
    int16_t jointBytes;
    int16_t scaleKeys;
    int16_t transOffset;
    int16_t transKeys;
    uint64_t joints[0];
};

// The frame pointer table follows the 0x1C-byte RaC1 sequence header.
struct MobySeq {
    BSphere bSphere;              // 0x00
    uint8_t frameCount;    // 0x10
    int8_t sound;           // 0x11
    uint8_t triggerCount;  // 0x12
    uint8_t unk_13;
    int16_t *triggers;              // 0x14
    uint32_t unk_18;
    MobySeqFrame *frames[1];      // 0x1C, frameCount entries
};

// One GS texture setup of a moby packet (0x40 bytes); the loader fills it in from the
// class's texture definitions.
struct MobyGifDef {
    int32_t mipDist;        // 0x00
    int32_t filter;         // 0x04
    int32_t unk_08[2];
    int32_t clampU;         // 0x10
    int32_t clampV;         // 0x14
    int32_t unk_18[2];
    int32_t texIndex;       // 0x20, -1 for none
    int32_t unk_24[7];
};

// A packet group: high half of counts is the number of gif quadwords, low half the packet end.
struct MobyPacket {
    MobyGifDef *gifs;   // 0x00
    int32_t counts;         // 0x04
    void *data;         // 0x08
    int32_t unk_0C;
};

struct MobyDraw {
    uint32_t mip_tex;
    uint8_t pad_04[0x2C];
    uint32_t base_tex;
    uint8_t pad_34[0xC];
};

// Texture slots used by a run of draws; the last entry has the top bit of draws set.
struct MobyGifUsage {
    uint8_t stash[12];
    MobyDraw *draws;
};
struct SoundDef;

// The animation pointer table follows the 0x48-byte RaC1 class header.
// The state that ends the list of live mobys.
enum { MOBY_STATE_DELETED_PERMANENT = 0xFD, MOBY_STATE_DELETED_DYNAMIC = 0xFE };
#define MOBY_LIST_END 0xFF

struct MobyInstance;
typedef int32_t (*MobyClassCallback)(MobyInstance *moby);
typedef void (*MobyUpdateFunc)(MobyInstance *moby);

struct MobyClassCallbacks {
    int32_t unk_00;
    MobyClassCallback callback04;
    MobyClassCallback callback08;
    MobyClassCallback callback0C;
};

struct MobyAnimationJoints {
    int32_t count;
    uint8_t *joints[1];
};

struct MobyHandlers;

struct MobyClass {
    MobyPacket *packets;                // 0x00
    uint8_t packetCount0;        // 0x04
    uint8_t packetCount1;        // 0x05
    uint8_t metalCount;          // 0x06
    uint8_t unk_07;
    uint8_t jointCount;          // 0x08
    uint8_t unk_09;
    uint8_t unk_0A;
    uint8_t unk_0B;
    uint8_t sequenceCount;       // 0x0C
    uint8_t soundCount;          // 0x0D
    uint8_t lodTransition;       // 0x0E
    uint8_t shadowCount;         // 0x0F
    MobyCollPrims *collision;           // 0x10
    void *skeleton;                     // 0x14
    Vec4 *commonTranslations;           // 0x18
    MobyAnimationJoints *animationJoints;              // 0x1C
    MobyGifUsage *gifUsage;              // 0x20
    float scale;                        // 0x24
    SoundDef *soundDefs;                // 0x28
    // The loader saves mipDistance before the runtime slot can hold callbacks.
    union {                             // 0x2C
        uint32_t mipDistance;
        MobyClassCallbacks *callbacks;
        const MobyHandlers *handlers;
    };
    BSphere bSphere;                    // 0x30
    uint32_t glowRgba;              // 0x40
    uint16_t modeBits;            // 0x44
    int16_t type;                         // 0x46
    MobySeq *animations[1];              // 0x48, sequenceCount entries
};
struct Manipulator {
    uint8_t animJoint;
    uint8_t state;
    char scaleOn;
    char absolute;
    int32_t jointId;
    Manipulator *pChain;
    float interp;
    Vec4 q; // Quaternion in x/y/z/w representation (DL: q).
    Vec4 scale;
    Vec4 trans;
};

// Bits of MobyInstance::modeBits.
enum MobyModeBit {
    NONE = 0,
    DISABLED = 1,
    NO_UPDATE = 2,
    NO_POST_UPDATE = 4,
    TRANSPARENT = 8,
    HAS_GLOW = 16,
    HAS_SPECIAL_VARS = 32,
    UNK_40 = 64,
    NO_DRAW = 128,
    LOCK_ROTATION = 256,
    DRAW_TRANSPARENT_WEIRD = 512,
    DRAW_SHADOW = 1024,
    DISABLE_Z_WRITE = 2048,
    CAN_BE_AUTO_TARGETED = 4096,
    HIDE_BACKFACES = 8192,
    CAN_BE_DAMAGED = 16384,
    MIRROR = 32768
};

// A moby (game object) instance, 0x100 bytes.
struct AnimLayer;

enum { MOBY_ANIMATION_ENDED = 2 };

struct MobyInstance {
    BSphere bSphere;
    Vec4 pos;
    uint8_t state;
    uint8_t group;
    uint8_t mClass;
    uint8_t alpha;
    MobyClass *pClass;
    MobyInstance *pChain;
    float scale;
    uint8_t updateDistance;
    uint8_t drawn; // 0x31: visibility from the draw pass, not an enable switch
    int16_t drawDistance;
    uint16_t modeBits;
    uint16_t occlIndex;
    union {
        uint64_t lights;
        struct {
            uint32_t color;
            uint32_t light;
        };
    };
    Vec4 rotation;
    union {
        struct {
            uint8_t previousAnimationFrame;
            uint8_t animationFrame;
            uint8_t updateId;
            uint8_t animationId;
        };
        uint32_t animationState; // 0x50: frame and animation selection together
    };
    float animationBlend;
    float animIScale;
    float animSpeed;
    AnimLayer *pAnimationLayers;
    Manipulator *pManipulators;
    void *pPreviousAnimationData;
    void *pCurrentAnimationData;
    uint8_t animationFlags;
    uint8_t unk71;
    uint8_t lodTransition;
    uint8_t metal;
    MobyUpdateFunc pUpdate;
    void *pVar;
    uint8_t soundDesired;
    uint8_t soundChannel;
    uint8_t trigsCnt;
    uint8_t shadow;
    int32_t colorManipulator;
    float shadowPlane;
    float shadowRange;
    char unk8C[4];
    uint32_t glowRgba;
    union {
        uint16_t *collision;
        MobyCollPrims *pCollPrims;
    };
    int32_t collisionDisable; // 0x98: one disable bit per collision primitive
    int32_t collQueryStamp;
    union {
        uint32_t collCount;
        struct {
            uint8_t gridMinX;
            uint8_t gridMinY;
            uint8_t gridMaxX;
            uint8_t gridMaxY;
        };
    };
    uint8_t collDamage; // 0xA4: index into the CollDamage list, 0xFF for none
    uint8_t previousAnimationId;
    uint16_t oClass;
    int32_t handle;
    uint32_t index;
    uint8_t levelFlagIdx;
    uint8_t boltSourceSlot; // 0xB1: adaptive bolt-source slot, 0xFE disables drops
    uint16_t uid;
    int16_t bolts; // 0xB4: adjusted bolt drop
    int16_t baseBolts; // 0xB6: unadjusted bolt drop
    MobyInstance *pParent; // 0xB8: spawner
    uint8_t command; // 0xBC: command supplied by group and scripted events
    uint8_t shadowIndex;
    char unkBE[2];
    Mtx4 transform;
};

enum { ANIM_CACHE_COUNT = 16 };
extern MobyInstance *AnimationCacheRegistry[ANIM_CACHE_COUNT];

void SetLevelFlag(int32_t flag);

extern int32_t StashedMobyClassDists[];

// Loaded moby classes by mClass, the next free mClass and each mClass's oClass.
enum { MOBY_CLASS_CAPACITY = 0xE0 };
extern MobyClass *MobyClasses[MOBY_CLASS_CAPACITY];
extern MobyUpdateFunc MobyClassUpdate[MOBY_CLASS_CAPACITY];
extern int32_t MobyClassIndex;
extern int16_t MobyOClasses[MOBY_CLASS_CAPACITY];

void SetupMobyFunctions(int32_t oClass);

void InitMobyClassDists(void);

void StashMobyClassDists(void);

void RestoreMobyClassDists(void);

void MB_GetBonePos(MobyInstance *moby, int32_t index, Vec4 *out);

void GetMobyJointMatrix(MobyInstance *moby, int32_t index, Mtx4 *out);

int32_t MB_FindNearestAnimTrigger(MobySeq *sequence, float time);

void MB_GetJointsWorldMtx(MobyInstance *moby, int32_t count, int32_t *indices, Mtx4 *joints);

int32_t M849_CallClassCallback04(MobyInstance *moby);

int32_t M849_CallClassCallback0C(MobyInstance *moby);

int32_t AnimCache_Register(MobyInstance *moby);

void GetMobyJointsWorldPos(MobyInstance *moby, int32_t count, int32_t *joints, Vec4 *out);

struct AnimLayer {
    int16_t joint;               /* 0x00 */
    uint16_t jointCount;          /* 0x02 */
    uint8_t inUse;                /* 0x04 */
    uint8_t stepped;              /* 0x05  */
    uint8_t prevFromBuffer;       /* 0x06 */
    uint8_t curFromBuffer;        /* 0x07   */
    float weight;            /* 0x08   */
    uint8_t *jointMap;            /* 0x0c */
    void *jointBuf;          /* 0x10  */
    struct MobyClass *pClass;     /* 0x14  */
    struct MobyClass *animClass;  /* 0x18 */
    struct AnimLayer *next;  /* 0x1c */
    uint8_t prevFrame;            /* 0x20 */
    uint8_t curFrame;             /* 0x21 */
    uint8_t prevSeq;              /* 0x22 */
    uint8_t curSeq;               /* 0x23 */
    float blend;             /* 0x24   */
    float speed;             /* 0x28 */
    float frameScale;        /* 0x2c */
    int16_t sequenceChanging;  /* 0x30: blending from prevSeq to curSeq */
    uint8_t aimBlending;          /* 0x32 */
    uint8_t aimBlendStarted;      /* 0x33 */
    int32_t fadingOut;           /* 0x34 */
    void *prevFrameData;     /* 0x38 */
    void *curFrameData;      /* 0x3c */
};


void MB_UpdateAnimLayer(MobyInstance *moby, AnimLayer *layer);
extern Vec4 LightDirection __attribute__((section(".data")));
void MB_GetLightDirection(MobyInstance *moby, Vec4 *out);
void MB_GetLightColor(MobyInstance *moby, Vec4 *out);
void MB_UpdateLightAngle(void);

void MobyComputeJointMtxs(MobyInstance *moby, int32_t count, Mtx4 *out);

void DrawMobyListProc(MobyInstance *moby, int32_t mode);

void UpdateMobyAnimFrame(MobyInstance *moby);
void PostUpdateMobyBsphere(MobyInstance *moby);

void Moby_BuildJointMatrices(MobyInstance *moby);

#endif
