#include "common.h"

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1007", FUN_002ba748);

#include "mobyutil.h"
#include "mathfunc_inline.h"
MobyInstance *SpawnMoby_1007(Vec4 *position)
{
    MobyInstance *moby = CreateMoby(1007);
    if (moby) {
        moby->updateDistance = 255;
        moby->modeBits |= DISABLED | UNK_40;
        CopyVec4Inline(&moby->pos, position);
        PostUpdateMoby(moby);
    }
    return moby;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1007", UpdateMoby_1007);
