#include "stdint.h"
#include "common.h"

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1225", FUN_00309a68);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1225", FUN_00309bf8);

#include "draw.h"
#include "mobyupdate.h"
void UpdateMoby_1225(MobyInstance *moby)
{
    int32_t distance = 255;
    moby->drawDistance = distance;
    moby->updateDistance = distance;
    RegisterMobyDraw(FUN_00309bf8, moby);
}
