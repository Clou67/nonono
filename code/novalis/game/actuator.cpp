#include "stdint.h"
#include "common.h"
#include "fastfunc.h"

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/actuator", func_0020C600);

struct ActuatorWave {
    int16_t type;          // 0 = unused, 1 = square, 2 = triangle, 3 = ramp up, 4 = ramp down, 5 = sine
    uint8_t side;  // which motor (0 or 1) the wave drives
    uint8_t scale; // nonzero: scales the other waves on this motor instead of adding to them
    int16_t delay;
    int16_t lifeSpan;
    int16_t timer;
    int16_t on;
    int16_t off;
    uint8_t power;
    uint8_t minpower;
};

extern ActuatorWave ActuatorWaves[];

int32_t actuator_CalcPower(int32_t *out)
{
    // Rows: summed scale waves, scale wave counts, output wave counts.
    int32_t scratch[3][4];
    int32_t *outputCount;
    int32_t *scaleCount;
    int32_t active;
    int32_t index;

    active = 0;
    scaleCount = scratch[1];
    outputCount = scratch[2];

    for (index = 0; index < 2; index++) {
        out[index] = 0;
        scratch[0][index] = 0;
        scratch[1][index] = 0;
        scratch[2][index] = 0;
    }

    for (index = 0; index < 8; index++) {
        ActuatorWave *wave;
        int32_t phase;
        int32_t value;
        uint16_t duration;

        if (ActuatorWaves[index].type == 0)
            continue;

        wave = &ActuatorWaves[index];
        active++;
        duration = ActuatorWaves[index].lifeSpan;
        ActuatorWaves[index].lifeSpan = duration - 1;

        if ((int16_t)duration <= 0)
            wave->type = 0;

        if (ActuatorWaves[index].delay != 0) {
            ActuatorWaves[index].delay = ActuatorWaves[index].delay - 1;
            continue;
        }

        value = 0;
        ActuatorWaves[index].timer++;
        phase = wave->timer % (wave->on + wave->off);

        switch (wave->type) {
        case 0:
            break;

        case 1:
            if (phase < wave->on)
                value = wave->power + wave->minpower;

            else
                value = wave->minpower;
            break;

        case 2:
            if (phase < wave->on)
                value = (wave->power * phase) / wave->on;

            else
                value = (wave->power * (wave->off + wave->on - phase)) / wave->off;

            value = value + wave->minpower;
            break;

        case 3:
            if (phase < wave->on)
                value = (wave->power * phase) / wave->on + wave->minpower;
            break;

        case 4:
            if (phase >= wave->on)
                value = (wave->power * (wave->off + wave->on - phase)) / wave->off + wave->minpower;
            break;

        case 5: {
            float angle;
            float amplitude;

            if (phase < wave->off)
                angle = FastIntToFloat(phase) * 3.1415927f / FastIntToFloat(wave->off);

            else
                angle = 3.1415927f - FastIntToFloat(phase - wave->off) * 3.1415927f / FastIntToFloat(wave->on);

            angle = FastAngleSinF(angle);
            amplitude = FastIntToFloat(wave->power);
            value = FastFloatToInt((angle * amplitude + amplitude) * 0.5f) + wave->minpower;

            if (value >= 256)
                value = 255;
            break;
        }
        }

        if (wave->scale != 0) {
            int32_t *count;

            scratch[0][wave->side] = scratch[0][wave->side] + value;
            count = scaleCount + wave->side;
            *count = *count + 1;
        }

        else {
            int32_t *count;

            out[wave->side] = out[wave->side] + value;
            count = outputCount + wave->side;
            *count = *count + 1;
        }
    }

    for (index = 0; index < 2; index++) {
        if (outputCount[index] != 0)
            out[index] = out[index] / outputCount[index];

        if (scaleCount[index] != 0) {
            scratch[0][index] = scratch[0][index] / scaleCount[index];
            out[index] = (out[index] * scratch[0][index]) / 255;
        }
    }

    return active;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/actuator", func_0020CA20);
