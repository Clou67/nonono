#include "common.h"

#include "hero.h"
#include "mobyutil.h"
#include "fastfunc.h"
void UpdateMoby_607(MobyInstance *moby)
{
    if (Hero.state == 8 && moby->animationId != 6)
        MB_transAnim(moby, 6, 0, FastScaleRoundInt(10));
}
