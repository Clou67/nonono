#ifndef FASTFUNC_H
#define FASTFUNC_H

#include "stdint.h"

struct Vec4;
void FastQuatToEuler(Vec4 *out, float angle, int32_t axis);
struct Vec3;
struct Mtx4;
struct Mtx3;
struct BSphere;

// Stops in the debugger; used when a save is bigger than its buffer.
void FastTrap(void);
int32_t FastScaleRoundInt(int32_t value);
float FastScaleBySpeed(float value);
void FastMulVec3(Vec4 *out, Vec4 *first, Vec4 *second);
int32_t FastAbsI(int32_t value);
int32_t FastTweenColor(int32_t from, int32_t to, float fraction);
int32_t FastFloatToInt(float value);
// Splits value into whole and fractional parts; returns the fraction.
float FastFrac(float *whole, float value);
float FastIntToFloat(int32_t value);
float FastAngleCosF(float angle);
float FastAngleSinF(float angle);
float FastAddRots(float angle, float delta);
float FastSubRots(float first, float second);
float FastWrapRot(float angle);
float FastArcTan(float x, float y);
float FastDiffRots(float first, float second);
float FastVec3DistLen(Vec4 *from, Vec4 *to);
float FastVec3Dist(Vec4 *first, Vec4 *second);
// Nonzero when the sphere (w is its radius) overlaps the bounding sphere.
int32_t FastVec3AddSubLen(Vec4 *sphere, BSphere *bounds);
void FastScaleVec4(Vec4 *out, Vec4 *in, float scale);
// Counts a timer down to zero; returns nonzero once it has run out.
int32_t FastDecTimer(int32_t &timer);
int32_t FastDecTimer(int16_t &timer);
int32_t FastDecTimer(uint8_t &timer);
float FastAbsF(float value);
void FastVecUnitW(Vec4 *vector);
float FastFSqrt(float value);
void FastVec3Add(Vec4 *out, Vec4 *first, Vec4 *second);
void FastVecLerp(Vec4 *out, Vec4 *first, Vec4 *second, float amount);
float FastVec3Length(float *vec);
float FastVec3Dot(Vec4 *first, Vec4 *second);
void FastMemCopy32(void *destination, void *source, int32_t size);
// Writes the scaled xyz of in to out.
void FastVec3Scale(Vec4 *out, Vec4 *in, float scale);
void FastMtx4Identity(float *matrix);
void FastMtx3x4Copy(Mtx4 *destination, Mtx4 *source);
void FastMtxTransform(Mtx4 *left, Mtx4 *right, Mtx4 *result);
void FastMemSet(void *destination, int32_t value, int32_t size);
int32_t FastCharScan(char *buffer, int32_t size, int32_t length, uint8_t *mask);
float FastVec3Length2(Vec4 *vector);
float FastMaxF(float first, float second);
float FastMinF(float first, float second);
// Rotates vector by the 3x3 part of matrix.
void FastVecMtx3Mult(Vec4 *out, Vec4 *vector, Mtx4 *matrix);
void FastVecMtx3Mult(Vec4 *out, Vec4 *vector, Mtx3 *matrix);
// DMAs quadwords from the scratchpad at spr_address into main memory.
void FastFromSpr(void *destination, int32_t spr_address, int32_t quadwords);

void FastSubVec3(Vec4 *out, Vec4 *first, Vec4 *second);
void FastVecZero(Vec4 *vector);
void FastVecDivScalar(Vec4 *out, Vec4 *vector, float divisor);
// Scales a joint position from the scratchpad into a working vector.
void ScaleJointPosition(Vec4 *out, Vec4 *joint, float scale);
void FastVec3Normalize(Vec4 *out, Vec4 *vector, float length);
void FastVec3RSqrtScale(Vec4 *out, Vec4 *vector, float length);
void FastVec4ScaleLength(Vec4 *out, Vec4 *vector, float maximum);
int32_t FastBsphereCheck(Vec4 *sphere, float radius);
void FastVec3NormalizeFrom(Vec4 *out, Vec4 *vector, Vec4 *normal);

void FastTransformVec4(Vec4 *out, Vec4 *vector, Mtx4 *matrix);
void FastEulerToMtx(Mtx4 *matrix, Vec4 *rotation);
void FastEulerToMtx1(Mtx4 *matrix, Vec4 *rotation);
void FastEulerToMtx2(Mtx4 *matrix, Vec4 *rotation);

void FastVec3Cross(Vec4 *out, Vec4 *first, Vec4 *second);

void FastVec3Add(Vec4 *out, Vec4 *first, Vec3 *second);

// Alternate assembly entry points update the second argument; the first is unused.
void FastVecScaleSelf(Vec4 *unused, Vec4 *vector, float scale);
void FastVecAddSelf(Vec4 *unused, Vec4 *vector, Vec4 *add);

float FastArcSin(float value);
void FastQuaternionToMtx4Identity(Vec4 *quat, Mtx4 *matrix);

void FastMtx3Transpose(Mtx4 *out, Mtx4 *matrix);

void FastMtx4Copy(Mtx4 *out, Mtx4 *matrix);

float FastClampFloat(float value, float minimum, float maximum);

void FastVectorFromPackedChars(Vec4 *vector, uint32_t packed);

void FastQuaternionLerp(Vec4 *out, Vec4 *from, Vec4 *to, float fraction);
void FastQuaternionToMtx4(Vec4 *quaternion, Mtx4 *matrix);

uint32_t FastVectorToPackedChars(Vec4 *vector);

uint64_t FastVecMultAndPack(Vec4 *vector, float scale);

void FastEulerToMtx(Mtx3 *matrix, Vec4 *rotation);
void FastMtx3Mult(Mtx4 *out, Mtx3 *left, Mtx4 *right);

extern Vec4 ZeroVector;

#endif
