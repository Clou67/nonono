#ifndef SUBVARS_H
#define SUBVARS_H

#include "moby.h"

// When a moby has MobyModeBit HAS_SPECIAL_VARS, its pVar points at a SubVars: a table of pointers to
// shared variable blocks (DL's SubVars, which has 17 slots; RaC1 has the first 8, 0x20 bytes). The
// slot order and sizes match DL's, and the block layouts differ from DL's where noted.
struct TargetVars {                 // 0x40 bytes
    unsigned char unk_00[0x10];
    float zOfs;                     // 0x10 height of the target point above the moby
    unsigned char unk_14[0xC];
    Vec4 velocity;                  // 0x20 inherited by spawned bolts
    unsigned char unk_30[0x10];
};

struct NpcVars {                    // 0x04 bytes
    int unk_00;
};

// Follow state for a moby riding a platform (DL's TrackVars).
struct TrackVars {                  // 0x40 bytes
    Vec4 rot;                       // 0x00
    Vec4 disp;                      // 0x10
    Vec4 oldTrackRot;               // 0x20
    void *oldMtx;                   // 0x30 DL: mtx3 *
    int pad2[2];                    // 0x34
    int flags;                      // 0x3C bit 4 is tested by MB_PlatformLocalToWorld
};

struct BogeyVars {                  // 0x10 bytes
    int unk_00[4];
};

struct ReactVars {                  // 0x60 bytes; DL's is 0x80, so the layout differs
    int unk_00[0x18];
};

struct ScriptVars {                 // 0xB0 bytes
    int unk_00[0x2C];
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

struct MoveVars2 {                  // 0x04 bytes
    int unk_00;
};

struct SubVars {
    TargetVars *tVars;              // 0x00
    NpcVars *nVars;                 // 0x04
    TrackVars *trVars;              // 0x08
    BogeyVars *bVars;               // 0x0C
    ReactVars *rVars;               // 0x10
    ScriptVars *scVars;             // 0x14
    MoveVars *mVars;                // 0x18 the 0x50 byte block the scripted movers share
    MoveVars2 *m2Vars;              // 0x1C
};

#endif
