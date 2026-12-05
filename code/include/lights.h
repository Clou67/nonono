#ifndef LIGHTS_H
#define LIGHTS_H

#include "stdint.h"

#include "moby.h"
#include "shrub.h"
#include "tfrag.h"
#include "tie.h"

#define MAX_POINT_LIGHTS 8
#define POINT_LIGHT_LIST_LENGTH 512

// DL debug type; the RaC1 light template has the same 0x50-byte layout.
struct M639_paramInit {
    Vec4 offset; // 0x00
    uint8_t backlight; // 0x10
    uint8_t r_start;
    uint8_t r_peak;
    uint8_t r_min;
    uint8_t r_inc;
    uint8_t r_dec;
    uint8_t g_start;
    uint8_t g_peak;
    uint8_t g_min;
    uint8_t g_inc;
    uint8_t g_dec;
    uint8_t b_start;
    uint8_t b_peak;
    uint8_t b_min;
    uint8_t b_inc;
    uint8_t b_dec;
    float radius_start; // 0x20
    float radius_peak;
    float radius_min;
    float radius_inc;
    float radius_dec;
    int32_t lifetime; // 0x34
    uint32_t flags;
    uint8_t drawDist; // 0x3C
    uint8_t r_sustain;
    uint8_t g_sustain;
    uint8_t b_sustain;
    int16_t r_duty_cycle; // 0x40
    int16_t g_duty_cycle;
    int16_t b_duty_cycle;
    int16_t radius_duty_cycle;
    uint8_t radius_sustain; // 0x48
    uint8_t delay;
    uint8_t pad2[2];
    int32_t pad3;
};

struct ExplosionColorPalette {
    int32_t colors[6];
};

extern const ExplosionColorPalette ExplosionStartColors;
extern const ExplosionColorPalette ExplosionEndColors;
extern M639_paramInit DefaultExplosionFlash;
extern M639_paramInit AlternateExplosionFlash;
extern M639_paramInit SparkExplosionFlash;
MobyInstance *SpawnMoby_639(M639_paramInit *params, Vec4 *pos, MobyInstance *parent, Vec4 *offset);

// One point light: its colour (w is the backlight) and position (w is the radius).
struct PointLight {
    Vec4 color;
    Vec4 pos;
};

// What a point light is attached to: ranges into list of tie, tfrag and shrub indices.
struct PL_Data {
    int16_t tie_offset;
    int16_t tie_count;
    int16_t shrub_offset;
    int16_t shrub_count;
    int16_t tfrag_offset;
    int16_t tfrag_count;
    int16_t *list;
    int32_t state;
    int32_t pad[3];
    // Light position the lists were last built at.
    Vec4 update_pos;
};

struct DirectionalLight {
    Vec4 color1;
    Vec4 direction1;
    Vec4 color2;
    Vec4 direction2;
};

extern PointLight PointLights[MAX_POINT_LIGHTS];
extern PL_Data PointLightData[MAX_POINT_LIGHTS];
extern int16_t PointLightLists[MAX_POINT_LIGHTS][POINT_LIGHT_LIST_LENGTH];
extern DirectionalLight DirectionalLights[16];

// Fraction of the frame budget in use; no new point lights are made above 0.8.
extern float PerfLoad;

void STUB_RET_2525f0(void);
// Packed colour 0xBBGGRR, 0x80 = 1.0.
int32_t CreatePointLightRGB(Vec4 &pos, float radius, float backlight, int32_t rgb);
int32_t CreatePointLight(Vec4 &pos, float radius, float backlight, float r, float g, float b);
void DeletePointLight(int32_t index);
void UpdatePointLights(void);
// Builds the light's lists of the ties, tfrags and shrubs it touches.
void AttachPointLight(int32_t light);
void RefreshPointLight(int32_t light);
void DetachPointLight(int32_t index);

#endif
