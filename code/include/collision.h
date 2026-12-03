#ifndef COLLISION_H
#define COLLISION_H

#include "stdint.h"

struct Vec4;
struct MobyInstance;
struct COLL_DAM_IN;

int32_t CollLine(Vec4 *start, Vec4 *end, int32_t flags, MobyInstance *ignore, COLL_DAM_IN *damage);

#endif
