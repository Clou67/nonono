#ifndef PART_H
#define PART_H

#include "stdint.h"

#include "moby.h"

struct PartInstance;

// DL particle records, including later-game effects. Shared RaC1 layouts retain verified differences.
// RaC1 uses unsigned state bytes in Part011, Part030, Part040, Part042 and Part058.
// Part048::rotSpeed is 8-bit in RaC1, 16-bit in DL.

struct MobyPath;

struct Part000 {
    Vec4 vel;
};

// The grid drift vector also supplies ground clearance through its z component.
struct PartGridSettings {
    Vec4 drift;
    float minimumGround;
};
extern PartGridSettings PartGridConfig __attribute__((section(".sdata")));
struct Part000Falling {
    Vec4 probe;
    Vec4 vel;
};

// RaC1 timed-particle alpha, absent from the DL records.
struct Part001 {
    int32_t alpha;
};

struct Part002 {
    uint32_t vel1;
    uint32_t vel2;
    int32_t rgba1;
    int32_t rgba2;
    int16_t shootTimer;
    int16_t slowTimer;
    int16_t fadeTimer;
    int16_t initScale;
    int16_t finalScale;
    uint8_t unk_1A;
    uint8_t unk_1B;
};

struct Part003 {
    Vec4 vel;
    char *existFlag;
    int32_t state;
    int32_t numFlipColls;
    int32_t numFramesSinceColl;
};

struct Part004 {
    Vec4 vel;
    int32_t beginColor;
    int32_t endColor;
    int16_t maxScale;
    int16_t startScale;
    int32_t lifeSpan;
};

struct Part005 {
    int32_t fadeTimer;
    float scaleDelta;
};

struct Part006Deltas {
    Vec4 acc;
    Vec4 min;
    Vec4 max;
    float dscale;
    float drot;
    float dalpha;
    float bounce;
    float velmax;
    float minalpha;
    float maxalpha;
    float dr;
    float dg;
    float db;
    float minr;
    float ming;
    float minb;
    float maxr;
    float maxg;
    float maxb;
    int32_t flags;
    float minscale;
    float maxscale;
    MobyInstance *parent;
};

struct Part006 {
    Vec3 vel;
    struct Part006Deltas *d;
    float alpha;
    float rot;
    uint8_t rf;
    uint8_t gf;
    uint8_t bf;
    uint8_t flags;
};

struct Part007 {
    int32_t fadeTimer;
    float scaleDelta;
};

struct Part008 {
    Vec4 vel;
    int32_t beginRGBA;
    int32_t endRGBA;
    int32_t lifeSpan;
    float scaleDelta;
};

struct Part009 {
    int32_t timer;
    MobyInstance *pParent;
    float rotRange;
    float curRot;
    int32_t alpha;
};

struct Part010 {
    Vec4 vel;
    float r;
    float g;
    float b;
    float alpha;
};

struct Part011 {
    Vec4 vel;
    int32_t beginRGBA;
    int32_t endRGBA;
    uint8_t totalTime;
    uint8_t stateFlags;
    uint8_t generationCount;
    uint8_t lifeSpan;
    float maxScale;
};

struct Part012 {
    Vec4 vel;
    float dist;
    int32_t initRGBA;
    int32_t finalRGBA;
    char timer;
    char lifetime;
    char rotSpeed;
    char flags;
};

struct Part013 {
    int32_t timer;
    int32_t state;
    int32_t rotDir;
    float scale;
    float zSpeed;
    int32_t rgb;
};

struct Part014 {
    int32_t rot;
    int32_t state;
    MobyInstance *pMoby;
};

struct Part015 {
    Vec4 vel;
    int32_t beginRGBA;
    int32_t endRGBA;
    int16_t lifeSpan;
    int16_t master;
    float maxScale;
};

struct Part016 {
    Vec4 vel;
    int32_t beginRGBA;
    int32_t endRGBA;
    int16_t lifeSpan;
    int16_t partClass;
    float maxScale;
};

struct Part018 {
    Mtx3 *rotmatrix;
    float alpha;
    float rot;
    float asign;
};

struct Part020 {
    Mtx3 *rotmatrix;
    float alpha;
    float rot;
    float asign;
    float offset;
    float angle;
    MobyInstance *target;
    float vel;
};

struct Part021 {
    Vec4 vel;
    int32_t beginRGBA;
    int32_t endRGBA;
    int16_t lifeSpan;
    int16_t master;
    float maxScale;
};

struct Part022 {
    Vec4 vel;
    int32_t beginRGBA;
    int32_t endRGBA;
    int16_t lifeSpan;
    int16_t pad;
    float dScale;
};

struct Part023 {
    int32_t rgb;
    int32_t state;
    int16_t rotDir;
    uint8_t initAlpha;
    uint8_t initTimer;
    float scale;
    Vec4 vel;
};

struct Part024 {
    PartInstance *parent;
    float scalemul;
    float scaleadd;
    float alpha;
    float alphamul;
    float dalpha;
};

struct Part025 {
    Vec4 vel;
    float r;
    float g;
    float b;
    float alpha;
};

struct Part026 {
    MobyInstance *parent;
    int16_t timer;
    int16_t joint;
    int32_t lifeSpan;
    int32_t alpha;
};

struct Part027 {
    Vec4 vel;
    int32_t timer;
    int32_t lifeSpan;
    int32_t alpha;
};

struct Part028 {
    Mtx3 *rotmatrix;
    float alpha;
    float rot;
    float asign;
    Vec4 vel;
};

// RaC1 attachment data; DL uses a different Part029 layout.
struct Part029Attachment {
    MobyInstance *parent;
    float alpha;
    float rot;
    int16_t textureFrame;
    int16_t bone;
    float alphaStep;
    float cameraOffset;
};

struct Part029_Style {
    float fWidth;
    float fLengthScale;
    float fSlowDownFactor;
    float fpad[1];
};

struct Part030 {
    Vec4 vel;
    PartInstance *prev;
    PartInstance *next;
    float ground;
    int16_t grounded;
    uint16_t type;
};

struct Part031 {
    MobyInstance *target;
};

// RaC1 stores the second point before the DL attachment record.
struct Part031TwoPoint {
    Vec4 end;
    Part031 attachment;
};

struct Part032 {
    MobyInstance *parent;
    float alpha;
    float dalpha;
    float rot;
    float r;
    float g;
    float b;
};

struct Part034 {
    float velx;
    float vely;
    float velz;
    float idealScale;
    float waterHeight;
    float t;
    float dt;
    float waveSpeed;
};

struct Part035 {
    Vec4 vel;
    int32_t type;
    int32_t timer;
    float spawn_height;
    float gravity;
};

struct Part036 {
    int32_t *pLightOn;
    float ang;
    float thresh;
    int32_t rgba;
    Vec4 pos;
};

struct Part037 {
    Vec4 pos;
    int32_t rgba;
    int32_t thresh;
    uint8_t unk_18;
    uint8_t unk_19;
    uint8_t unk_1A;
    uint8_t unk_1B;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part038 {
    Vec4 vel;
    float scale_delta;
    float alpha;
    uint8_t unk_18;
    uint8_t unk_19;
    uint8_t unk_1A;
    uint8_t unk_1B;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part039 {
    float alpha;
    MobyInstance *pMoby;
    int32_t texIdx;
};

struct Part040 {
    Vec4 vel;
    float rot;
    int16_t timer;
    int16_t posttimer;
    uint8_t flags;
    uint8_t scaleFactor;
    int16_t sPad;
    MobyInstance *parent;
};

struct Part041 {
    struct MobyInstance *parent;
};

struct Part042 {
    Vec4 vel;
    float rot;
    int16_t timer;
    int16_t posttimer;
    uint8_t flags;
    uint8_t pad_19[3];
    MobyInstance *parent;
};

struct Part043 {
    Vec4 vel;
    struct MobyInstance *parent;
    char r;
    char g;
    char b;
    char a;
    int16_t lifetime;
    uint8_t unk_1A;
    uint8_t unk_1B;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part044 {
    Vec3 vel;
    float gravity;
    char rotSpeed;
    uint8_t r;
    uint8_t g;
    uint8_t b;
    float scaleSpeed;
    float damp;
    int16_t frames;
    int16_t alpha;
};

struct Part045 {
    Vec4 vel;
    float expandSpeed;
    float *zHeight;
    uint8_t unk_18;
    uint8_t unk_19;
    uint8_t unk_1A;
    uint8_t unk_1B;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part046 {
    Vec4 vel;
    float rot;
    float spin;
    float *zHeight;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part048 {
    Vec4 vel;
    float invTimer;
    int32_t RGBA1;
    int32_t RGBA2;
    char rotSpeed;
    uint8_t pad_1D[3];
};

struct Part049 {
    Vec3 vel;
    MobyInstance *pParent;
};

// RaC1 stores the second point before the DL motion record.
struct Part049TwoPoint {
    Vec4 end;
    Part049 motion;
};

struct Part050 {
    Vec4 vel;
    float height;
    int32_t rotSpeed;
    float gravity;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

// RaC1 uses a velocity-only record for this particle.
struct Part051 {
    Vec4 vel;
};

struct Part052 {
    float initScale;
    float finalScale;
    int32_t initRGBA;
    int32_t finalRGBA;
    float invTime;
};

struct Part053 {
    float initScale;
    float finalScale;
    int16_t initTime;
    char rotSpeed;
    char initAlpha;
    Vec3 vel;
    float gravity;
    int16_t alphaSub;
    int16_t pad;
};

struct Part054 {
    MobyPath *pPath;
    float curDist;
    float flowSpeed;
    float segmentLength;
    float rot;
    MobyInstance *pParent;
};

struct Part055 {
    MobyInstance *pParent;
    int32_t joint;
    int32_t parent_oClass;
    float start_width;
};

// RaC1 stores the second point before the DL attachment record.
struct Part055TwoPoint {
    Vec4 end;
    Part055 attachment;
};

struct Part057 {
    Vec4 vel;
    float rot;
    float spin;
    uint8_t unk_18;
    uint8_t unk_19;
    uint8_t unk_1A;
    uint8_t unk_1B;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part058 {
    Vec4 vel;
    uint8_t type;
    uint8_t fade_time;
    uint8_t burst_time;
    uint8_t spawn_rate;
    uint8_t state;
    uint8_t flame_time;
    uint8_t alpha_top;
    uint8_t pad;
    MobyInstance *pParent;
    float damageHp;
};

struct Part059 {
    Vec4 ofs;
    int32_t type;
    MobyInstance *hero;
    int32_t pad[2];
};

struct Part060 {
    Vec3 vel;
    MobyInstance *hero;
    Vec3 ofs;
    int32_t type;
};

// RaC1 copies all four velocity components; DL uses the fourth word for a hero pointer.
struct Part060Moving {
    Vec4 vel;
    Vec3 ofs;
    int32_t type;
};

struct Part061 {
    MobyInstance *parent;
    float alpha;
    float rot;
    int16_t frame;
    int16_t joint;
    float dalpha;
    float dist;
};

struct Part062 {
    int16_t alphaSub;
    char type;
    char addHero;
    Vec3 vel;
    Vec3 pos;
    int16_t maxTimer;
    int16_t timer;
};

struct Part064 {
    Vec4 vel;
    float height;
    float gravity;
    int32_t endRGBA;
};

struct Part065 {
    Vec4 vel;
    float r;
    float g;
    float b;
    float alpha;
};

struct Part066 {
    Vec4 vel;
    float expandSpeed;
};

enum PartOrbitMode { PART_ORBIT_TRAIL_FADE = 0, PART_ORBIT_EMITTER = 1 };
enum { PART_ORBIT_FADE_FRAMES = 10, PART_ORBIT_ALPHA_STEP = 0x10 };

struct Part067 {
    Vec3 vel;
    MobyInstance *pParent;
    float tOuter;
    float tInner;
    int16_t aliveTime;
    int16_t alphaSub;
    int16_t type;
    int16_t timer;
};

struct Part068 {
    MobyInstance *pParent;
    char joint;
    uint8_t vary_percent;
    int16_t parent_oClass;
    float start_width;
    float length;
};

// RaC1 stores the second point before the DL attachment record.
struct Part068TwoPoint {
    Vec4 end;
    Part068 attachment;
};

// Partial views of the RaC1 parent variable records used by the attachment modes.
struct BeamSparkVarsView {
    uint8_t unk_00[0xD0];
    Vec4 start;
    uint8_t unk_E0[0x110];
    Vec4 end;
};
struct EmitterSparkVarsView {
    uint8_t unk_00[0xE0];
    Vec4 position;
};

struct Part069 {
    Vec4 vel;
    float initTimerInv;
    int16_t initAlpha;
    int16_t state;
    int32_t color;
    MobyInstance *pParent;
};

struct update78 {
    Vec4 closePt;
    int32_t generator;
    int32_t fadeTime;
    int32_t pad[2];
};

struct Part071 {
    uint32_t vel1;
    uint32_t vel2;
    int32_t rgba1;
    int32_t rgba2;
    int16_t shootTimer;
    int16_t slowTimer;
    int16_t fadeTimer;
    int16_t pad_16;
    update78 *p78Var;
};

struct Part072 {
    Vec4 vel;
    int32_t type;
    int32_t spawnedSmoke;
    int32_t rot;
    float scaleFactor;
};

struct Part074_fixed {
    int32_t beginColor;
    int32_t endColor;
    int16_t maxScale;
    int16_t startScale;
    int32_t lifeSpan;
};

struct Part074 {
    Vec3 vel;
    MobyInstance *pParent;
    Vec3 ofs;
    struct Part074_fixed *fixed;
};

struct Part075 {
    Vec4 vel;
    int16_t type;
    int16_t rot;
    float scaleFactor;
    float timerInv;
    int32_t alphaDec;
};

struct Part078 {
    float initScale;
    float finalScale;
    int16_t initTime;
    char rotSpeed;
    char initAlpha;
    Vec3 vel;
    MobyInstance *pTarget;
    float zOfs;
};

struct Part079 {
    Vec4 ofs;
    Vec3 vel;
    MobyInstance *pParent;
};

struct Part080 {
    int32_t type;
};

struct Part081 {
    Vec4 vel;
    int16_t burst_time;
    char type;
    char spawn_rate;
    char state;
    char flame_time;
    char alpha_top;
    char trail_ndx;
    MobyInstance *pParent;
    float damageHp;
};

struct Part082 {
    Vec4 vel;
    float rot;
    int16_t timer;
    int16_t posttimer;
    char flags;
    uint8_t unk_19;
    uint8_t unk_1A;
    uint8_t unk_1B;
    struct MobyInstance *parent;
};

struct Part083 {
    Vec4 vel;
    float speed;
    float scale;
    int16_t lifetimeCounter;
    int16_t rot;
    float minZ;
};

struct Part084 {
    MobyInstance *parent;
    int16_t timer;
    int16_t period;
    float scale;
    int32_t alpha;
};

struct Part085 {
    Vec3 vel;
    float gravity;
    float scaleDelt;
    char padC;
    char rotSp;
    int16_t alphaDelt;
    float currAlpha;
    void *pFunc;
};

struct Part086_fixed {
    int32_t *frameColors;
    int16_t *frameScales;
    int16_t *frameTimes;
    int16_t numFrames;
    uint8_t unk_0E;
    uint8_t unk_0F;
    int32_t lifeSpan;
    float damping;
};

struct Part086 {
    Vec4 vel;
    struct Part086_fixed *fixed;
    int16_t currentFrame;
    uint8_t unk_16;
    uint8_t unk_17;
    int32_t rotSpeed;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part087 {
    MobyInstance *parent;
    int16_t timer;
    int16_t joint;
    int32_t color;
    int32_t pad;
};

struct Part089 {
    MobyInstance *pMoby;
    int32_t jointIdx;
    float pushOfs;
    char iUseNormal;
    char rotSp;
    char rotWithCam;
    char useSetAlpha;
    Vec4 posOfs;
};

struct Part090 {
    Vec4 vel;
};

struct Part091 {
    Vec4 vel;
    int32_t beginRGBA;
    int32_t endRGBA;
    int16_t lifeSpan;
    int16_t master;
    float maxScale;
};

struct Part092 {
    float initScale;
    float finalScale;
    int16_t initTime;
    char rotSpeed;
    char initAlpha;
    Vec3 vel;
    int32_t frameOfs;
    int16_t alphaSub;
    int16_t fastExpandFrames;
};

struct Part094 {
    Vec4 vel;
    float speed;
    float target;
    int16_t rot;
    int16_t pad;
    int32_t intPad;
};

struct Part096 {
    Vec4 vel;
    int32_t fadeTime;
    int32_t rotSpeed;
    float endSize;
    float grav;
};

struct Part097 {
    Vec3 vel;
    float gravity;
    float scaleDelt;
    char alphaDelt;
    char rotSp;
    int16_t padS;
    int32_t pad;
    void *pFunc;
};

struct Part098 {
    Vec3 vel;
    float gravity;
    float scaleDelta;
    char alphaDelta;
    char rotationDelta;
    int16_t padding1;
    int32_t alphaTexture;
    void *pUpdateFunction;
};

struct Part099 {
    Vec4 vel;
    MobyInstance *pMoby;
    int16_t fadeTime;
    int16_t rotSpeed;
    float endSize;
    float driftOsc;
};

struct Part100 {
    Vec4 vel;
    float height;
    int32_t rotSpeed;
    float gravity;
    Vec4 *refVel;
};

struct Part101 {
    struct Part101_Fixed *fixed;
    float radius;
    float theta;
    float angSpeed;
    float scaleInc;
    int16_t rotSpeed;
    uint8_t unk_16;
    uint8_t unk_17;
};

struct Part101_Fixed {
    Vec4 center;
    float thetaMax;
    uint8_t unk_14;
    uint8_t unk_15;
    uint8_t unk_16;
    uint8_t unk_17;
    uint8_t unk_18;
    uint8_t unk_19;
    uint8_t unk_1A;
    uint8_t unk_1B;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part102 {
    Vec4 vel;
    float estimatedGroundZ;
    int16_t fadeTime;
    int16_t rotSpeed;
    float endSize;
    float driftOsc;
};

struct Part104 {
    Vec4 vel;
    int32_t alpha;
    int32_t onTrain;
    int32_t pad[2];
};

struct Part105 {
    Vec3 vel;
    float gravity;
    float scaleDelt;
    char alphaDelt;
    char rotSp;
    int16_t padS;
    int32_t pad;
    void *pFunc;
};

struct Part106 {
    Vec3 devDir;
    int32_t endColor;
    char rotSpeed;
    char lifetime;
    char startAlpha;
    char state;
    float startScale;
    float endScale;
    float maxDev;
};

struct Part107 {
    Vec3 devDir;
    int32_t endColor;
    char rotSpeed;
    char lifetime;
    char startAlpha;
    char state;
    char maxHeight;
    char startSpeed;
    char endSpeed;
    char distTraveled;
    float startScale;
    float endScale;
};

struct Part108 {
    Vec3 devDir;
    char endShade_startAlpha;
    char rotSpeed_state;
    char lifetime;
    char maxDev;
    Vec3 perpDir;
    char startSpeed;
    char endSpeed;
    char startScale;
    char endScale;
};

struct Part109 {
    Vec4 vel;
    int32_t alpha;
    int32_t pad[3];
};

struct Part110 {
    Vec4 vel;
    int32_t startAlpha;
    int32_t startColor;
    int32_t lifeTime;
    int32_t pad;
};

struct Part112 {
    Vec3 vel;
    float gravity;
    float scaleDelt;
    char alphaDelt;
    char rotSp;
    int16_t padS;
    int32_t pad;
    void *pFunc;
};

struct Part114 {
    Vec4 vel;
    int32_t rgba1;
    int32_t rgba2;
    int16_t maxLife;
    char postEffect;
    char pad[5];
};

struct Part115 {
    int16_t startColor;
    int16_t endColor;
    int8_t spinNum;
    char startOffsetAng;
    char startRadius;
    char endRadius;
    int16_t travelDirx;
    int16_t travelDiry;
    int16_t travelDirz;
    uint16_t startScale;
    int16_t startingPosx;
    int16_t startingPosy;
    int16_t startingPosz;
    uint16_t endScale;
    int16_t perpDirx;
    int16_t perpDiry;
    int16_t perpDirz;
    uint16_t lifetimeMax;
};

struct Part115Init {
    Vec4 pos;
    Vec4 travelDir;
    char startR;
    char startG;
    char startB;
    char startA;
    char endR;
    char endG;
    char endB;
    char endA;
    int32_t lifeTime;
    float startSwirlRadius;
    float endSwirlRadius;
    float startScale;
    float endScale;
    float spinNum;
    int32_t blendMode;
    int16_t texMajor;
    int16_t texMinor;
    int16_t SpriteRotationSpeed;
    char startRot;
    char startOffsetAng;
    uint8_t unk_4C;
    uint8_t unk_4D;
    uint8_t unk_4E;
    uint8_t unk_4F;
};

struct Part116 {
    float speed;
    float baseWidth;
    float endScale;
    int16_t lifespan;
    int16_t pad;
};

struct Part118 {
    float speed;
    float baseWidth;
    float endScale;
    int16_t lifespan;
    int16_t pad;
};

struct Part119 {
    float speed;
    float baseWidth;
    float endScale;
    int16_t lifespan;
    int16_t pad;
};

struct Part121 {
    Vec4 vel;
    MobyInstance *pMoby;
    int16_t fadeTime;
    int16_t rotSpeed;
    float endSize;
    float driftOsc;
};

struct Part122 {
    MobyInstance *pMoby;
    float initScale;
    float finalScale;
    int16_t fadeTime;
    int16_t lifeTime;
    float pushOfs;
    char jointIndex;
    char rotSpeed;
    char startAlpha;
    char pushAxis;
    int32_t pad[2];
};

struct Part123 {
    Vec4 vel;
    int16_t timer;
    int16_t initTimer;
    uint8_t stage;
    uint8_t shootTime;
    uint8_t expandTime;
    uint8_t fadeTime;
    float maxSize;
    uint8_t unk_1C;
    uint8_t unk_1D;
    uint8_t unk_1E;
    uint8_t unk_1F;
};

struct Part124 {
    Vec4 vel;
    MobyInstance *pMoby;
    float scaleStart;
    float scaleEnd;
    char alphaStart;
    char damageHp;
    char respawnProb;
    char pad;
};

struct Part125 {
    float scaleDelta;
    int32_t initRGBA;
    int32_t finalRGBA;
    float invTime;
};

struct Part126 {
    Vec4 vel;
    float invTime;
    float zHeight;
    float fpad;
    char stage;
    char emitDust;
    char cpad[2];
};

struct Part127 {
    Vec4 vel;
    float scaleDelt;
    char rotSp;
    char padc;
    int16_t grav;
    int32_t startRGBA;
    int32_t endRGBA;
};

struct Part128 {
    Vec4 vel;
    float invTime;
    float zHeight;
    float fpad;
    char stage;
    char emitDust;
    char cpad[2];
};

// RaC1-specific layouts without a verified named DL equivalent.

struct PartLineMotion {
    Vec4 origin;
    Vec4 velocity;
};

struct PartSpinMotion {
    Vec4 velocity;
    char rotationStep;
};

struct PartRotationMotion {
    char unk_00[0x18];
    char rotationStep;
};

struct PartFollowFade {
    int16_t fadeStep; // alpha removed each frame
    int16_t mode;     // 1 = frozen, 2 = follows pMoby
    MobyInstance *pMoby;
    char unk_08[8];
    Vec4 offset; // offset from pMoby
};

enum PartSplittingFlags {
    PART_SPLIT_REVERSE_ROTATION = 1,
    PART_SPLIT_FADING = 8,
    PART_SPLIT_NO_MOMENTUM = 0x40,
    PART_SPLIT_CHILD = 0x80
};

enum {
    PART_TEXTURE_SPLITTING = 12,
    PART_SPLIT_COLLISION_NO_DAMAGE = 4,
    PART_SPLIT_DAMAGE_FLAGS = 0x10001
};

enum PartBranchingFlags {
    PART_BRANCH_FADING = 1,
    PART_BRANCH_BOOST = 2,
    PART_BRANCH_GRAVITY = 4,
    PART_BRANCH_LONG_FADE = 8
};

enum { PART_DRIFT_COLLISION_FLAGS = 0x12 };

enum { PART_COLOR_DECAY_COLLISION_FLAGS = 2 };

enum PartDebrisKind {
    PART_DEBRIS_SPAWN_ON_LANDING = 1,
    PART_DEBRIS_UPWARD_ACCELERATING = 3
};

enum PartLinkedFlags {
    PART_LINK_FIXED = 1,
    PART_LINK_FADING = 2
};

enum PartTweenEmitterPhase {
    PART_TWEEN_INITIAL = 0,
    PART_TWEEN_EMITTING = 1,
    PART_TWEEN_EMITTED = 2
};

enum { PART_TEXTURE_TWEEN_EMITTER = 58 };

// Retail tests grounded/type with a packed 64-bit load beginning at ground.
#define PART_LINK_BLOCKED_MASK 0x1FFFF00000000LL

struct PartInstance {
    char i_class;
    char type;
    char tex;
    char gs_alpha;
    int32_t rgba;
    char rot;
    char draw_dist;
    int16_t timer;
    float scale;
    Vec4 pos;
    // Original fixed-size storage; the particle class selects its effect struct.
    int32_t update[8];
};
// Texture slot of each particle class, indexed by the iClass passed to CreatePart.
extern uint8_t *PartClassTexs[];

// Per-class texture-selection records and the packed palette/texture descriptors (DL names).
struct PartTex {
    int32_t pal;
    int32_t tex;
};

extern uint8_t PartClassData[];
extern int32_t PartTexCnt;
extern PartTex PartTexs[];

void SpawnPart_006(Part006Deltas *deltas, Vec4 *position, int32_t lifetime, uint8_t kind, uint8_t textureClass, uint8_t blendOverride, float velocityX, float velocityY, float velocityZ, float scale, float rotation, float red, float green, float blue, float alpha);
PartInstance *SpawnPart_034(Vec4 *position, Vec3 *velocity, float idealScale, float waterHeight);
PartInstance *SpawnPart_002(Vec4 *position, Vec4 *initialVelocity, Vec4 *finalVelocity, int32_t initialColor, int32_t finalColor, int32_t shootFrames, int32_t slowFrames, int32_t fadeFrames, int32_t textureFlags);
PartInstance *SpawnPart_060(Vec4 *position, Vec4 *velocity, int32_t color, uint8_t lifetime, uint8_t rotation, int32_t mode, float scale);
PartInstance *SpawnPart_023(Vec4 *position, int32_t spinRate, Vec4 *velocity, float jitterScale, float minScaleMultiplier, float maxScaleMultiplier, float scale, int32_t color);
PartInstance *SpawnPart_053(Vec4 *position, int32_t lifetime, int32_t color, int32_t mode, int32_t rotationSpeed, Vec3 *velocity, float initialScale, float finalScale, float gravity);
PartInstance *SpawnPart_072(Vec4 *position, Vec4 *velocity, int32_t type, float velocityW);
PartInstance *SpawnPart_078(Vec4 *position, int32_t lifetime, int32_t color, int32_t mode, int32_t rotationSpeed, Vec3 *velocity, MobyInstance *target, float initialScale, float finalScale);
PartInstance *SpawnPart_044(Vec4 *position, Vec4 *velocity, int32_t lifetime, int32_t alpha, int32_t color, int32_t rotationSpeed, float scale, float scaleSpeed, float damping, float gravity, float positionW);
PartInstance *CreatePart(int32_t iClass);
PartInstance *CreatePartEx(int32_t iClass, int32_t flags);
PartInstance *SpawnPart_012(Vec4 *position, Vec4 *velocity, uint8_t flags, float travelDistance);
void SpawnPart_028(Vec4 *position, Mtx4 *basis, float velocityScale);
void DeletePart(PartInstance *part);

void UpdatePart_017(PartInstance *part);

void UpdatePart_033(PartInstance *part);

void UpdatePart_041(PartInstance *part);

void UpdatePart_063(PartInstance *part);
void UpdatePart_064(PartInstance *particle);

extern uint32_t PartFloorBurstRandomLimit;
// Original unreferenced small-data constants retained for the overlay layout.
extern const uint32_t PartLiteralSignedMask;
extern const uint32_t PartLiteralByteMask;
extern const float PartLiteralHalf;
extern const float PartLiteralZero;
extern const uint32_t PartLiteralNine;

PartInstance *SpawnPart_015(Vec4 *pos, Vec4 *vel, int32_t beginRGBA, int32_t endRGBA, float maxScale, int32_t numFrames, int32_t master, int32_t useTex, int32_t useGsAlpha);
PartInstance *SpawnPart_045(Vec4 *position, float *waterHeight, int32_t color, float scale, float scaleStep);
PartInstance *SpawnPart_046(Vec4 *position, Vec4 *velocity, int32_t surfaceHeight, float scale, float speed);
void SpawnPart_035(Vec4 *position, Vec4 *velocity, int32_t type, int32_t timer);

void SpawnPart_004(Vec4 *position, Vec4 *velocity, int32_t beginColor, int32_t endColor, int32_t lifetime, int32_t startScale, int32_t maxScale, int32_t additive);
PartInstance *SpawnPart_013(Vec4 *position, int32_t rotationSpeed, int32_t color, float spread, float minScale, float maxScale, float zSpeed, float initialScale);
PartInstance *SpawnPart_055(float width, float length, MobyInstance *parent, int32_t joint, int32_t color, int32_t endColor);
void SpawnPart_019(Vec4 *position, Vec4 *velocity);
PartInstance *SpawnPart_041(Vec4 *position, MobyInstance *parent, float scale, int32_t texture, int32_t color, uint8_t drawFlags, int16_t lifetime, uint8_t blend);
void SpawnPart_018(Vec4 *position, Mtx3 *rotation);
PartInstance *SpawnPart_064(Vec4 *position, Vec4 *velocity, float scale, int32_t lifetime, float height, int32_t beginColor, float gravity, int32_t endColor, int32_t additive);
PartInstance *SpawnPart_074(MobyInstance *parent, Vec4 *position, Vec3 *velocity, Part074_fixed *fixed, int32_t additive);
void SpawnPart_008(Vec4 *position, Vec4 *velocity, int32_t startColor, int32_t endColor, int32_t lifetime, float scale);

void UpdatePart_019(PartInstance *part);

void UpdatePart_056(PartInstance *part);

void UpdatePart_059(PartInstance *part);

void UpdatePart_070(PartInstance *part);
void UpdatePart_071(PartInstance *particle);

void UpdatePart_072(PartInstance *part);

PartInstance *SpawnPart_040(Vec4 *position, Vec4 *velocity, uint8_t flags, MobyInstance *owner);
void UpdatePart_040(PartInstance *particle);
PartInstance *SpawnPart_042(Vec4 *position, Vec4 *velocity, uint8_t flags, MobyInstance *owner);
void UpdatePart_042(PartInstance *particle);

// RaC1 places randomVelSpeed last; DL places it before generationCount.
void SpawnPart_011(Vec4 *pos, Vec4 *vel, int32_t beginRGBA, int32_t endRGBA, float maxScale, int32_t numFrames, int32_t totalTime, int32_t generationCount, int32_t state, float randomVelSpeed);
void UpdatePart_011(PartInstance *particle);

void UpdatePart_003(PartInstance *particle);

void UpdatePart_025(PartInstance *particle);

PartInstance *SpawnPart_016(Vec4 *position, Vec4 *velocity, int32_t startColor, int32_t endColor, float scale, int32_t lifetime, int32_t kind);
void UpdatePart_016(PartInstance *particle);

void UpdatePart_030(PartInstance *particle);

void UpdatePart_020(PartInstance *particle);

extern PartInstance *PartInstances;
PartInstance *SpawnPart_058(Vec4 *position, uint8_t phase, uint8_t tweenFrames, uint8_t emitFrames, uint8_t emitCount, uint8_t lifetime, MobyInstance *parent, float damageScale, float speedScale);
void UpdatePart_058(PartInstance *particle);

PartInstance *SpawnPart_067(MobyInstance *parent, Vec4 *position, int32_t lifetime, float orbit, float wobble, int32_t type, int32_t color, Vec4 *offset);
void UpdatePart_067(PartInstance *particle);

extern Vec4 ParticleProximityAxis __attribute__((section(".data")));
extern float PartProximityCorrectionLength;
extern const uint32_t PartLiteralReservedZero;
extern const uint32_t PartLiteralSeventySix;
void UpdatePart_078(PartInstance *particle);

enum { PART_WATER_FADE_FRAMES = 14 };
void UpdatePart_034(PartInstance *particle);

enum { PART_TEXTURE_ATTACHMENT_PULSE = 29, PART_ATTACHMENT_FRAME_MASK = 0xF };
void UpdatePart_029(PartInstance *particle);

void UpdatePart_065(PartInstance *particle);

enum { PART_TEXTURE_JOINT_PULSE = 61 };
void UpdatePart_061(PartInstance *particle);

enum PartPulsePhase { PART_PULSE_FADE_IN = 0, PART_PULSE_FADE_OUT = 1, PART_PULSE_CUSTOM_FADE_OUT = 2, PART_PULSE_CUSTOM_FADE_IN = 3 };
void UpdatePart_023(PartInstance *particle);

extern int32_t PartSpinInitialColorSource;
extern int32_t PartSpinInitialColorTarget;
extern int32_t PartSpinFinalColorSource;
extern int32_t PartSpinFinalColorTarget;
extern float PartSpinInitialScale;
extern float PartSpinFinalScale;
extern int32_t PartSpinMinLifetime;
extern int32_t PartSpinMaxLifetime;
extern int32_t PartSpinAlternateInitialColorSource;
extern int32_t PartSpinAlternateInitialColorTarget;
extern int32_t PartSpinAlternateFinalColorSource;
extern int32_t PartSpinAlternateFinalColorTarget;
extern float PartSpinAlternateInitialScale;
extern float PartSpinAlternateFinalScale;
extern int32_t PartSpinAlternateMinLifetime;
extern int32_t PartSpinAlternateMaxLifetime;
extern float PartSpinDeceleration;
extern float PartSpinVerticalSpeed;
extern const uint32_t PartSpinLiteral00;
extern float PartBeamFirstOffsetScale;
extern float PartBeamSecondOffsetScale;
extern const uint32_t PartSpinLiteral03;
extern float PartAnimatedOffsetScale;
extern int32_t PartAnimatedOffsetColor;
extern float PartAnimatedOffsetDistance;
extern uint8_t PartAnimatedOffsetRotationStep;
extern float PartHeightCullScaleRate;
extern const uint32_t PartSpinLiteral09;
extern const uint32_t PartSpinLiteral10;
extern const uint32_t PartSpinLiteral11;
extern const uint32_t PartSpinLiteral12;
extern const uint32_t PartSpinLiteral13;
extern uint8_t PartSpinSizeBoost[];
enum PartSpinFlags { PART_SPIN_ALTERNATE_SCALE = 1, PART_SPIN_SIZE_BOOST = 4 };
void UpdatePart_012(PartInstance *particle);

void UpdatePart_002(PartInstance *particle);

void UpdatePart_028(PartInstance *particle);

void UpdatePart_053(PartInstance *particle);

enum PartBallisticMode { PART_BALLISTIC_NO_CONTACT = 0, PART_BALLISTIC_LINE_CONTACT = 1, PART_BALLISTIC_WATER_CONTACT = 3 };
PartInstance *SpawnPart_066(Vec4 *position, int32_t color, float scale, float height);
void UpdatePart_035(PartInstance *particle);

void UpdatePart_015(PartInstance *particle);

PartInstance *SpawnPart_021(Vec4 *position, Vec4 *velocity, int32_t beginRGBA, int32_t endRGBA, float maxScale, int32_t lifetime, int32_t master);
void UpdatePart_021(PartInstance *particle);

void UpdatePart_043(PartInstance *particle);

void UpdatePart_032(PartInstance *particle);

extern Vec4 PartGridDrift __attribute__((section(".data")));
extern float PartGridMinimumGround;
extern float PartGridClearance;
void UpdatePart_073(PartInstance *particle);

void UpdatePart_074(PartInstance *particle);

void UpdatePart_060(PartInstance *particle);

void UpdatePart_031(PartInstance *particle);

void UpdatePart_044(PartInstance *particle);

void UpdatePart_018(PartInstance *particle);

extern int32_t PartGrayscaleFadeFrames;
void UpdatePart_009(PartInstance *particle);

void UpdatePart_045(PartInstance *particle);

void UpdatePart_010(PartInstance *particle);

void UpdatePart_055(PartInstance *particle);

void UpdatePart_036(PartInstance *particle);

void UpdatePart_080(PartInstance *particle);

void UpdatePart_013(PartInstance *particle);

void UpdatePart_079(PartInstance *particle);

void UpdatePart_026(PartInstance *particle);

void UpdatePart_038(PartInstance *particle);

void UpdatePart_068(PartInstance *particle);

enum { PART_TEXTURE_ANIMATED_FADE = 8 };
void UpdatePart_008(PartInstance *particle);

void UpdatePart_046(PartInstance *particle);

void UpdatePart_024(PartInstance *particle);

void UpdatePart_075(PartInstance *particle);

void UpdatePart_014(PartInstance *particle);

void UpdatePart_037(PartInstance *particle);

void UpdatePart_004(PartInstance *particle);

void UpdatePart_001(PartInstance *particle);

void UpdatePart_051(PartInstance *particle);

enum { PART_TEXTURE_ANIMATED_OFFSET = 39 };
void UpdatePart_039(PartInstance *particle);

void UpdatePart_057(PartInstance *particle);

void UpdatePart_049(PartInstance *particle);

enum { PART_TEXTURE_HEIGHT_CULLED = 50 };
void UpdatePart_050(PartInstance *particle);

void UpdatePart_069(PartInstance *particle);

void UpdatePart_000(PartInstance *particle);

extern int32_t PartUpdateStash[2];
extern const uint32_t PartRetainedSmallDataWords[2];
extern float PartLiteralFifteen;

void UpdatePart_054(PartInstance *particle);

void SpawnPart_001(Vec4 *position, int32_t alpha);

PartInstance *SpawnPart_023(Vec4 *position, float jitterScale, float minScaleMultiplier, float maxScaleMultiplier, int32_t spinRate, Vec4 *velocity, float scale, int32_t color);

#endif
