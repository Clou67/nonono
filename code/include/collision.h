#ifndef COLLISION_H
#define COLLISION_H

struct Vec4;
struct MobyInstance;
struct COLL_DAM_IN;

int CollLine(Vec4 *start, Vec4 *end, int flags, MobyInstance *ignore, COLL_DAM_IN *damage);

#endif
