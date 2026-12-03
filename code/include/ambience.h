#ifndef AMBIENCE_H
#define AMBIENCE_H

#include "stdint.h"

struct AmbienceState {
    float baseRotation;
    float rotation;
    float rotationStep;
    int16_t state;
    int16_t phase;
    float baseStrength;
    float strength;
    float strengthStep;
    int16_t duration;
    int16_t timer;
};

extern AmbienceState WindState;

#endif
