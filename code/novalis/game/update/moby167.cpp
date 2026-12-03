#include "common.h"
#include "mobyutil.h"
#include "mobyupdate.h"

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby167", FUN_002c98b8);

MobyInstance *ThrusterPack_SpawnFlame(MobyInstance *parent)
{
    MobyInstance *moby = CreateMoby(167);
    if (moby) {
        ThrusterFlameVars *vars = (ThrusterFlameVars *)moby->pVar;
        vars->parent = parent;
        vars->emissionTimer = 0;
        vars->lifetime = 0;
        vars->phase = 0;
        moby->updateDistance = 255;
        moby->drawDistance = 126;
        moby->drawn = 0;
        moby->state = 0;
    }
    return moby;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby167", UpdateMoby_167);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby167", func_002CA308);
