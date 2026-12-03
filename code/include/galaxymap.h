#ifndef GALAXYMAP_H
#define GALAXYMAP_H

#include "stdint.h"

// Places the two buffers a save is read into at the end of the VU1 chain memory; fails if the save is too big.
int32_t GetSaveBuffers(uint32_t size, void **first, void **second);

// Level select map. DrawGalaxyMap draws the planet map of the level select screen.
struct LevelMapMarker {
    int32_t x;
    int32_t y;
    int32_t labelOffsetX;
    int32_t labelOffsetY;
};

struct LevelSelectText {
    int32_t descriptionText;
    int32_t labelText;
    int32_t unk8;
};

extern LevelSelectText LevelSelectTexts[];
extern LevelMapMarker LevelMapMarkers[];
extern uint8_t g_SeenPlanets[];
extern uint8_t g_MiscLevelFlags[] __attribute__((section(".data")));
extern int32_t GalacticMap[];

extern int32_t MediumFontHeight;
void DrawGalaxyMap(int32_t left, int32_t right, int32_t top, int32_t bottom);

#endif
