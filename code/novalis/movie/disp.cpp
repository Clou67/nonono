#include "stdint.h"
#include "common.h"
#include "movie.h"

// The vblank handler reads and updates these display flags.
extern volatile int32_t movieDisplayActive;
extern volatile int32_t movieVblankCount;

INCLUDE_ASM("code/_generated/novalis/nonmatchings/movie/disp", setImageTag);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/movie/disp", vblankHandler);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/movie/disp", handler_endimage);

void startDisplay(int32_t waitEven)
{
    while (sceGsSyncV(0) == waitEven) {
    }

    movieDisplayActive = 1;
    movieVblankCount = 0;
}

void endDisplay(void)
{
    movieDisplayActive = 0;
}
