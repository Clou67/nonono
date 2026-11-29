#ifndef SUBVARS_H
#define SUBVARS_H

#include "moby.h"

// When a moby has MobyModeBit HAS_SPECIAL_VARS, its pVar points at a SubVars: a table of pointers to
// shared variable blocks (DL's SubVars, which has 17 slots; RaC1 has the first 8, 0x20 bytes). Slot
// order and block sizes match DL's. Only the blocks confirmed from the code are typed; the rest stay
// untyped pointers.
struct TargetVars {                 // 0x40 bytes. Names marked "?" are guesses from how the code uses them.
    float hitPoints;                // 0x00 ? DL hitPoints is the first field and UpdateMoby_185/454 read it as a float
    short kind;                     // 0x04 ? movers use a shorter duration when it is 1
    unsigned char unk_06[2];
    unsigned char damageClass;      // 0x08 ? DL has attackDamage[6] at 0x08-0x0D; MB_HandleDamage and UpdateMoby_157/186 read bytes at 0x08/0x0A
    unsigned char unk_09;
    unsigned char targetRadiusIn8ths; // 0x0A ? radius of the target in 1/8 units
    unsigned char unk_0B[3];
    unsigned char state;            // 0x0E ? movers set it from 1 to 2, or delete the moby
    unsigned char unk_0F;
    float targetHeight;             // 0x10 height of the target point above the moby
    short lastDamageType;           // 0x14 ? -1 when nothing hit it
    short lastHitId;                // 0x16 ? set to -1 alongside lastDamageType
    MobyInstance *mobyThatHurtMeLast; // 0x18 ? DL's name; a moby pointer a mover measures distance to
    short hitCooldown;              // 0x1C ? timer run through FastDecTimer
    unsigned short flags;           // 0x1E bit 0x8 is tested by Hero_GetGroundInfo, bit 0x80 is set by moby 1042
    Vec4 velocity;                  // 0x20 inherited by spawned bolts
    unsigned char unk_30[8];
    unsigned char lookAtMeDist;     // 0x38 the hero looks at it when closer than this
    unsigned char lookAtMePriority; // 0x39 the highest priority in range wins
    unsigned char lookAtMeZOfsIn8ths; // 0x3A height of the look-at point, in 1/8 units
    unsigned char unk_3B;
    unsigned char lookAtMeExpression; // 0x3C passed to Hero_GetOverlayAnimId
    unsigned char unk_3D[3];
};

// Follow state for a moby riding a platform (DL's TrackVars).
struct TrackVars {                  // 0x40 bytes
    Vec4 rot;                       // 0x00
    Vec4 disp;                      // 0x10
    Vec4 oldTrackRot;               // 0x20
    void *oldMtx;                   // 0x30 DL: mtx3 *
    int pad2[2];                    // 0x34
    int flags;                      // 0x3C bits 2 and 4 are tested by Hero_MoveWithPlatform, bit 4 by MB_PlatformLocalToWorld
};

struct ReactVars {                  // 0x60 bytes; DL's is 0x80, so the layout differs
    unsigned char unk_00[0x2E];
    unsigned char modeFlag;         // 0x2E ? func_0026F868 sets it to 1 when the damage mode is 4, else 0
    unsigned char unk_2F[0x31];
};

// Movement tuning shared by the scripted movers (names from Deadlocked's MoveVars).
struct MoveVars {
    int collRadius;       // 0x00
    float kneeHeight;     // 0x04
    float maxStepDown;    // 0x08
    float maxStepUp;      // 0x0C
    float realSpeed;      // 0x10
    float turnSpeed;      // 0x14
    float vertVel;        // 0x18
    float accel;          // 0x1C
    float deccel;         // 0x20
    float maxSpeed;       // 0x24
    float heading;        // 0x28
    float distThresh;     // 0x2C
    float zDepth;         // 0x30
    char unk_34[4];
    int flags;            // 0x38
    float turnAccel;      // 0x3C
    float turnDeccel;     // 0x40
    float turnLimit;      // 0x44
    int moveTimer;        // 0x48
    float moveHeading;    // 0x4C
};

// ? The fragment spawners in moby 27 and moby 270 copy these three bytes onto a spawned part with
// SetColorOfMoby_Part, so the block seems to hold a color override. DL's slot 0x0C is BogeyVars.
struct TintVars {                   // 0x10 bytes
    unsigned char unk_00[4];
    unsigned char red;              // 0x04
    unsigned char green;            // 0x05
    unsigned char blue;             // 0x06
    unsigned char unk_07[9];
};

struct SubVars {
    TargetVars *tVars;              // 0x00
    void *unk_04;                   // 0x04 DL: nVars
    TrackVars *trVars;              // 0x08
    TintVars *tintVars;             // 0x0C ? DL: bVars
    ReactVars *rVars;               // 0x10
    void *unk_14;                   // 0x14 DL: scVars
    MoveVars *mVars;                // 0x18 the 0x50 byte block the scripted movers share
    void *unk_1C;                   // 0x1C DL: m2Vars
};

#endif
