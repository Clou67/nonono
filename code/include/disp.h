#ifndef DISP_H
#define DISP_H

#include "stdint.h"

void startDisplay(int32_t wait);
void endDisplay(void);
int32_t vblankHandler(int32_t cause);
int32_t handler_endimage(int32_t channel);

#endif
