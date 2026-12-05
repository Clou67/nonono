#ifndef SPACE_H
#define SPACE_H

#include "stdint.h"

enum SpaceShipVariant {
    SPACE_SHIP_INITIAL = 0,
    SPACE_SHIP_BATALIA = 1,
    SPACE_SHIP_OLTANIS = 2
};

enum SpacePlateUpload {
    SPACE_PLATE_SHARED_CLUT,
    SPACE_PLATE_SHARED_TEXTURE,
    SPACE_PLATE_FIRST_CLUT,
    SPACE_PLATE_FIRST_TEXTURE,
    SPACE_PLATE_LAST_CLUT,
    SPACE_PLATE_LAST_TEXTURE,
    SPACE_PLATE_UPLOAD_COUNT
};

// TEX0 low fields: PSMT8, with TBW/TW for 64x64 or 512x64 images.
enum {
    SPACE_PLATE_SHARED_TEX0_LOW = 0x19304000,
    SPACE_PLATE_IMAGE_TEX0_LOW = 0x25320000
};

#define SPACE_PLATE_TEX0_HIGH ((6ULL << 30) | (1ULL << 34)) // TH=6, TCC=RGBA
#define SPACE_PLATE_TEX0_CLD (4ULL << 61)

// Serialized space WAD header; offsets are relative to the header or its data block.
struct SpaceWadHeader {
    int32_t permTexData;    /* 0x00 */
    int32_t dataOffset;     /* 0x04 */
    int32_t permTexCount;   /* 0x08 */
    int32_t permTexDefs;    /* 0x0C */
    int32_t mobyCount;      /* 0x10 */
    int32_t mobys;          /* 0x14 */
    int32_t mobyTexCount;   /* 0x18 */
    int32_t mobyTexDefs;    /* 0x1C */
    int32_t partTexCount;   /* 0x20 */
    int32_t partTexDefs;    /* 0x24 */
    int32_t effectTexCount; /* 0x28 */
    int32_t effectTexDefs;  /* 0x2C */
    int32_t mobyTexData;
    int32_t partTexData;
    int32_t textureData;
    int32_t partTexHeaders;
    int32_t specialTextureBase;
    int32_t specialClutBase;
    int32_t sky; /* 0x48 */
    int32_t planetTextures;
    int32_t scenes[5]; /* 0x50 */
    int32_t sound;     /* 0x64 */
};

struct SpaceMobyEntry {
    int32_t offset;
    int32_t oClass;
    int32_t unk_08[2];
    uint8_t textureRefs[0x10];
};

struct QuadCornerIndex {
    int16_t vertexIndex;
    int16_t normalIndex;
};
struct IndexedQuad {
    QuadCornerIndex corners[4];
};

struct Vec4;
extern Vec4 SpaceEnvNormals0[];
extern Vec4 SpaceEnvNormals1[];
extern Vec4 SpaceEnvNormals2[];
extern Vec4 SpaceEnvNormals3[];
extern Vec4 SpaceEnvPositions0[];
extern Vec4 SpaceEnvPositions1[];
extern Vec4 SpaceEnvPositions2[];
extern Vec4 SpaceEnvPositions3[];
extern IndexedQuad SpaceEnvQuads0[];
extern IndexedQuad SpaceEnvQuads1[];
extern IndexedQuad SpaceEnvQuads2[];
extern IndexedQuad SpaceEnvQuads3[];
extern Vec4 SpaceEnvTransformedPositions[];
extern float SpaceEnvUVs[][2];
extern float SpaceEnvSavedUVs[][2];
extern int32_t SpaceEnvRefresh;
extern int32_t SpaceEnvWasActive;
extern int32_t SpaceEnvTimer;
extern int32_t SpaceTransitionSequenceFrames[3];
extern int32_t SpaceVariantEffectQuadCounts[3];
extern float SpaceWarpTrailWidths[3];
extern int32_t SpaceEnvColors[4];
extern int32_t SpaceEnvVertexCounts[4];
extern int32_t SpaceEnvQuadCounts[4];
extern Vec4 *SpaceEnvNormals[4];
extern Vec4 *SpaceEnvPositions[4];
extern IndexedQuad *SpaceEnvQuads[4];

struct DirectionalLight;
extern Vec4 SpaceQuadBase;
extern Vec4 SpaceQuadOffset;
extern Vec4 SpaceQuadStep;
// Texture coordinates, corner offsets and per level scales of the quad strip.
extern float SpaceQuadStripUVs[8];
extern Vec4 SpaceQuadStripCorners[4];
extern float SpaceQuadStripScales[19];
extern uint64_t SpacePlanetTex0;
extern uint64_t SpacePlanetTextTex0;
extern DirectionalLight SpaceDefaultDirectionalLight;
// Scene workspaces reset before streaming a new cutscene.
extern uint8_t SceneScratchA[];
extern uint8_t SceneScratchB[];

void space_PlayCutscene(int32_t cutscene);
void TransitionDraw_Space(void);
void Space_DrawQuadStrip(void);
void Space_DrawHelper(int32_t alpha);

void UpdateSpace(void);
void space_DefaultDraw(void);
void SpaceTransition_LoadWad(void);
void LoadSpacePlate(int32_t language, int32_t firstImage, int32_t lastImage, uint64_t *sharedTexture,
                    uint64_t *firstTexture, uint64_t *lastTexture);
void SpacePlate_DrawQuad(int32_t screenX, int32_t screenY, int32_t width, int32_t height, uint64_t color,
                         uint64_t texture, float minU, float maxU, float minV, float maxV);
void PlaySpacePlate(int32_t language, int32_t firstImage, int32_t lastImage, int32_t frames, int32_t wait);
void DisplayLoadingScreen(int32_t screen);
void DoSpaceTransition(void);

void Space_DisableShip(void);

void Space_EnableShip(void);

void Space_StartTakeoffCutscene(void);

void Space_DrawHelper(int32_t alpha);

extern uint64_t SpacePlateGifTag[];
union SpacePlateUV {
    struct { float u; float v; } coordinates;
    int64_t packed;
};



extern Vec4 ShipSparkPositions[3][6];
void Space_SpawnShipParticles(MobyInstance *pMoby, float zVelocity);

#endif
