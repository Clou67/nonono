#include "stdint.h"
#include "common.h"
#include "vtbl.h"

int32_t Sucking(MobyInstance *moby)
{
    return 0;
}

int32_t Sucked(MobyInstance *moby)
{
    return 0;
}

int32_t Blown(MobyInstance *moby, int32_t damageKind, int32_t flags, float amount)
{
    return 0;
}

int32_t AbortSuck(MobyInstance *moby)
{
    return 0;
}

void DeleteMoby(MobyInstance *moby);

void DeleteMoby_Thunk(MobyInstance *moby)
{
    DeleteMoby(moby);
}

int32_t FUN_003040f8(MobyInstance *moby)
{
    return 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00304100);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", MB_Sucking);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00304390);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_003044a0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00304690);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00304798);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_003051a8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00305260);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00306158);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00306510);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00306528);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_003067d0);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00307850);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_003078b8);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", FUN_00307a50);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/update/moby1042", UpdateMoby_1042);
