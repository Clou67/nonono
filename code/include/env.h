#ifndef ENV_H
#define ENV_H

#include "stdint.h"

#include "moby.h"

// RaC1 environment-sample record, copied from the level archive in 0x30-byte units.
struct EnvSample {
    Vec4 pos;
    int32_t colorR;
    int32_t colorG;
    int32_t colorB;
    int32_t lights;
    int32_t reverbDepth;
    uint8_t reverbType;
    uint8_t reverbDelay;
    uint8_t reverbFeedback;
    uint8_t hasReverb;
    int32_t musicTrack;
    int32_t unk_2C;
};

extern EnvSample *EnvSamples;
extern int32_t EnvSampleCnt;

#endif
