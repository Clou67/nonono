#ifndef LOADERS_H
#define LOADERS_H

#include "stdint.h"

#include "moby.h"
#include "env.h"
#include "mobyutil.h"

struct MobyClass;

// Texture file header; the clut and the mip levels follow it.
struct PifHeader {
    int32_t pifID;
    int32_t fileSize;
    int32_t uSize;
    int32_t vSize;
    int32_t texFormat;
    int32_t clutFormat;
    int32_t clutOrder;
    int32_t mipLevels;
};

// Where each part of a pif goes while it is uploaded.
struct PifParser {
    void* pClut;
    void* pTex[4];
    int32_t cSize;
    int32_t tSize[4];
    int32_t cPos;
    int32_t tPos[4];
    int32_t tbw[4];
    int32_t uLog;
    int32_t vLog;
};

enum { SPACE_PLATE_SHARED_IMAGE_INDEX = -1, SPACE_PLATE_IMAGE_BASE = 2 };

struct SpacePlateArchive {
    // Variable-length PIF offset table; the shared image uses image index -1.
    int32_t recordOffsets[1];
};

// Each plate is a PSMT8 PIF with a 256-entry, 32-bit palette.
struct SpacePlatePif {
    PifHeader header;
    uint32_t palette[256];
    uint8_t texels[0];
};

enum PifFormat {
    PIF_PSMCT32 = 0x00,
    PIF_PSMCT16 = 0x02,
    PIF_PSMT8 = 0x13,
    PIF_PSMT4 = 0x14,
};

int32_t ParseGsRamTextures(PifHeader *pif, uint64_t *gsRegisters);
struct WadEntry;

// The level WAD buffer starts with a table of offsets from its start to each part.
enum {
    LEVEL_WAD_SOUND_BANK = 0      // word 0; see LevelWadHeader for the rest
};

// Points at the level WAD buffer at the top of RAM.
extern int32_t *levelRoot;

struct LevelWadHudBank {
    int32_t offset;
    int32_t size;
};

// The start of the level WAD buffer seen as a struct.
struct LevelWadHeader {
    int32_t soundBank;                    // 0x00
    char unk_04[0x1C];
    LevelWadHudBank hudHeader;        // 0x20
    LevelWadHudBank hudBanks[6];      // 0x28
};

// End of the space the level WAD buffer is placed below.
extern char LevelWadBufferEnd[];

// The level's byte grid: stride * rows bytes mapping 0..255 onto min..max.
extern int32_t byteGridStride;
extern int32_t byteGridRows;
extern float byteGridMin;
extern float byteGridMax;
extern uint8_t *byteGridData;

// Hero-only collision cell (the camera passes through it).
struct HeroCollCell {
    int16_t bsphereX;
    int16_t bsphereY;
    int16_t bsphereZ;
    int16_t bsphereRad;
    int16_t triCount;
    int16_t vertCount;
    char *data;               // 0x0C: offset from the header, relocated by ParseColl
};

struct HeroCollHeader {
    int32_t cellCount;
    int32_t pad[3];
    HeroCollCell cells[1];
};

extern HeroCollHeader *HeroCollision;

extern char CollMobyJointCache[];

// A texture in GS memory; TEX0 is built when it is first drawn.
struct EffectTex {
    uint64_t tex0;           // 0x00
    uint16_t texOfs;        // 0x08
    uint16_t palOfs;        // 0x0A
    uint16_t uLog;          // 0x0C
    uint16_t vLog;          // 0x0E
};

extern int32_t EffectTexCnt;
extern EffectTex EffectTexs[];

int32_t FastLog2(int32_t value);
void ParseParticleTexs(int32_t *header, int32_t gsBase, int32_t *texDefs, int32_t count);
void ParseEffectTexs(int32_t *tex_defs, int32_t tex_cnt);
void ParseSky(char *data);

// Shared level texture tables.
struct TextureDef;
extern int32_t MobyTextureCount;
extern int32_t MobyTexLocs[];
extern TextureDef MobyTexDefs[];
extern int32_t EffectTextureData;

// Per-template GS register words used when building class GIF packets (3 words per row).
extern uint64_t VisGifTemplates[];
extern uint64_t VisGifSpecialTemplate[3];
extern uint64_t VisGifSpecialTemplateAlt[3];

// A level texture's definition: where its image is, then its size and GS blocks.
struct TextureDef {
    int32_t offset;                 // 0x00: from the texture data
    uint16_t width;       // 0x04
    int16_t height;               // 0x06
    int16_t mipCount;             // 0x08
    int16_t clut;                 // 0x0A
    int16_t mip1;                 // 0x0C
    int16_t mip2;                 // 0x0E
};

// The level core data's header: counts, and offsets from the header (or, for the data
// itself, from MemSlots.levelBase).
struct LevelCoreHeader {
    int32_t permTexCnt;             // 0x00
    int32_t permTexs;               // 0x04
    int32_t tfrags;                 // 0x08: data
    int32_t occlusion;              // 0x0C: data
    int32_t sky;                    // 0x10: data
    int32_t collision;              // 0x14: data
    int32_t mobyClassCnt;           // 0x18
    int32_t mobyClasses;            // 0x1C: 0x20-byte entries
    int32_t tieClassCnt;            // 0x20
    int32_t tieClasses;             // 0x24: 0x20-byte entries
    int32_t shrubClassCnt;          // 0x28
    int32_t shrubClasses;           // 0x2C: 0x30-byte entries
    int32_t tfragTexCnt;            // 0x30
    int32_t tfragTexs;              // 0x34
    int32_t mobyTexCnt;             // 0x38
    int32_t mobyTexs;               // 0x3C
    int32_t tieTexCnt;              // 0x40
    int32_t tieTexs;                // 0x44
    int32_t shrubTexCnt;            // 0x48
    int32_t shrubTexs;              // 0x4C
    int32_t partTexCnt;             // 0x50
    int32_t partTexs;               // 0x54
    int32_t fxTexCnt;               // 0x58
    int32_t fxTexs;                 // 0x5C
    int32_t texData;                // 0x60: data
    int32_t partTexData;            // 0x64: data
    int32_t fxTexData;              // 0x68: data
    int32_t partTexDefs;            // 0x6C
    int32_t sounds;                 // 0x70
    int32_t unk_74;
    int32_t ratchetSeqs;            // 0x78
    int32_t unk_7C;
    int32_t mobyRefCnt;             // 0x80
    int32_t mobyRefs;               // 0x84: 0x10-byte entries
    int32_t unk_88[2];
    int32_t tex128;                 // 0x90: GS blocks of the shared 128x128 texture and its clut
    int32_t clut128;                // 0x94
    int32_t tex64;                  // 0x98
    int32_t clut64;                 // 0x9C
    int32_t effectTable;            // 0xA0: data
    int32_t byteGrid;               // 0xA4: data
    int32_t occlOct;                // 0xA8: data
    int32_t shipGsRam[4];           // 0xAC: GS blocks of the spaceship pack (ParseMobyPack)
    int32_t unk_BC;
    int32_t tex128B;                // 0xC0: a second shared 128x128 texture and its clut
    int32_t clut128B;               // 0xC4
};

// Start of the sound bank archive; the bank itself sits bankOffset bytes in.
struct SoundBankWad {
    int32_t unk_0[2];
    int32_t bankOffset;
};

// State of the level file load (one small-data object).
struct LevelLoadState {
    uint16_t stage;
    int16_t hold;               // set while the level must not swap sound banks yet
    SoundBankWad *soundBank;  // IOP sound bank archive
    char *gameplay;           // IOP gameplay archive
    char *spaceships;         // IOP spaceship archive
};

extern LevelLoadState LevelLoad;

void ParseMoby(char *classData, int16_t *texDefs, char *texRefs, int32_t oClass);

// A class texture definition (8 shorts).
enum {
    TEXDEF_WIDTH = 2,
    TEXDEF_HEIGHT = 3,
    TEXDEF_MIP_COUNT = 4,
    TEXDEF_CLUT = 5,
    TEXDEF_MIP1 = 6,
    TEXDEF_MIP2 = 7
};

#define GS_PSMCT32 0x00
#define GS_PSMCT16 0x02
#define GS_PSMT8 0x13

// One permanent texture in the level data: its format, size and where its pixels are.
struct PermGsTexture {
    int32_t psm;        // 0x00
    int32_t size;       // 0x04: width | height << 16
    int32_t unk_08;
    int32_t offset;     // 0x0C: from the data start
};

void ParsePermGsRam(char *data, int32_t count, PermGsTexture *texture);

void SetUpVisGif(uint64_t *gifRegs, int16_t *texDef, int32_t mipDist, int32_t filter, int32_t clampU, int32_t clampV, int32_t index);
void SetUpVisGifViewer(uint64_t *gifRegs, int32_t mipDist, int32_t filter, int32_t clampU, int32_t clampV, int32_t index);

void LoadByteGrid(int32_t *grid);
void ParseColl(char *data);
void LoadCompressedHudBank(int32_t bank, char *destination);
int32_t SetupLevelWadBuffer(void);
int32_t WadDecompress(void *source, void *destination);

void STUB_RET_255950(void *data, int32_t count);

void ParseMobyClass(MobyClass *mobyClass, int16_t *texDefs, char *texRefs, int32_t oClass);
int32_t LoadLevelFiles(void);

void ParseMobySeq(MobyClass *mobyClass, int32_t animation);

void ParseWeaponSceneChunk(int32_t chunk);

void ParseSpaceSceneChunk(int32_t chunk_id);

#define SCENE_MAX_CHUNKS 70
#define SCENE_HEADER_SIZE 0x800

// One camera frame of a scene (title screen and ship cutscenes).
struct SceneCameraFrame {
    union {
        Vec4 position;
        struct {
            float x;
            float y;
            float z;
            uint8_t flags[4]; // 0x0C copied to GameCamera; the first byte holds the key
        };
    };
    float rotX;                     // 0x10
    float rotY;
    float rotZ;
    float xratio;                   // 0x1C the ship cutscenes set the view's xratio from it
};

struct SceneSubtitle {
    int16_t startFrame;
    int16_t endFrame;
    int16_t textOffsets[6];
};

// State of the npc scene (cutscene) being streamed in.
struct SceneLoadState {
    char unk_00[0x10];
    Vec4 position; // 0x10
    Vec4 rotation; // 0x20
    int32_t sceneId;                    // 0x30
    int32_t sceneFrame;                 // 0x34 frames since the scene began
    int32_t cameraFrame;                // 0x38
    int32_t chunk;                      // 0x3C
    int16_t numFrames;
    char unk_42[2];
    int16_t mobyCount;
    int16_t request; // 0x46
    int16_t speechFrame;
    char unk_4A[2];
    void *subtitles;
    char unk_50[4];
    SceneCameraFrame *cameraFrames; // 0x54
    uint8_t *decodedChunk;    // 0x58
    uint8_t *buffer;          // 0x5C
    uint8_t *chunks[SCENE_MAX_CHUNKS]; // 0x60
    MobyInstance *mobys[1]; // 0x178
};

// Table at the start of a loaded scene file: where each chunk sits, counted
// from the end of the 0x800-byte header. A zero length ends the table.
struct SceneChunkEntry {
    int32_t offset;
    int32_t length;
};

extern SceneLoadState SceneLoad;

int32_t PreLoadNpcChunk(int32_t chunk_id);
void LoadWeaponCutscene(int32_t weapon);
void LoadSpaceScene(int32_t scene, int32_t fadeFrames);
void ParseNpcChunk(void);


struct MobyInstance;
struct Vec4;

// Offsets from the start of the gameplay file to its sections (PS3 names). A section starts
// with its count, padded to 16 bytes, unless noted.
// Fixed 0x48-byte settings record at GameplayHeader::settings.
// Archive vectors are word-aligned here, unlike runtime Vec4 fields.
struct GameplaySettings {
    int32_t backgroundR;
    int32_t backgroundG;
    int32_t backgroundB;
    int32_t fogR;
    int32_t fogG;
    int32_t fogB;
    float fogNearDist;
    float fogFarDist;
    float fogNearIntensity;
    float fogFarIntensity;
    float deathHeight;
    float shipSpawn[4]; // 0x2C
    int32_t shipSplinePath; // 0x3C
    int32_t shipCameraStartCuboid;
    int32_t shipCameraEndCuboid;
};

struct GameplayHeader {
    int32_t settings;               // 0x00 background, fog and ship settings
    int32_t directionalLights;      // 0x04
    int32_t cameras;                // 0x08
    int32_t sounds;                 // 0x0C
    int32_t help[9];                // 0x10 per language
    int32_t ties;                   // 0x34
    int32_t unk_38;
    int32_t shrubs;                 // 0x3C
    int32_t unk_40;
    int32_t mobys;                  // 0x44
    int32_t mobyGroups;             // 0x48
    int32_t sharedData;             // 0x4C
    int32_t mobyLinks;              // 0x50
    int32_t pvarTable;              // 0x54
    int32_t pvarData;               // 0x58
    int32_t pvarPointers;           // 0x5C
    int32_t cuboids;                // 0x60
    int32_t spheres;                // 0x64
    int32_t cylinders;              // 0x68
    int32_t pills;                  // 0x6C
    int32_t splines;                // 0x70
    int32_t grindPaths;             // 0x74
    int32_t pointLightGrid;         // 0x78
    int32_t pointLights;            // 0x7C
    int32_t blenders;               // 0x80
    int32_t camCollGrid;            // 0x84
    int32_t envSamples;             // 0x88
    int32_t occlusion;              // 0x8C
};

// A pVar block in the gameplay file; offset becomes its address once copied.
struct PvarEntry {
    int32_t offset;
    int32_t size;
};

// A camera placed in the level.
struct ImportCamera {
    float pos[3];
    int32_t type;
    float rot[3];
    // An index into the pVar table until the level is loaded.
    int32_t pVar;
};

// A rail the hero can grind on: a bounding sphere, then its points.
struct GrindPath {
    float bSphere[4];
    char *data;
    int32_t unk14;
    char unk18[8];
};

// A colour blend region (PS3 Blender); its two light indices default to 11.
// A lighting/fog blend volume (field names from the PS3 project).
struct Blender {
    Mtx4 invMatrix;                 // 0x00
    uint32_t ambientA;          // 0x40: RGBA
    uint32_t ambientB;          // 0x44: RGBA
    int32_t dLightA;                    // 0x48: directional light index (BLENDER_LIGHT_DEFAULT if none)
    int32_t dLightB;                    // 0x4C
    uint32_t flags;             // 0x50
    uint32_t fogColor1;         // 0x54: RGBA
    uint32_t fogColor2;         // 0x58: RGBA
    float fogNearDist1;             // 0x5C
    float fogNearIntensity1;        // 0x60
    float fogFarDist1;              // 0x64
    float fogFarIntensity1;         // 0x68
    float fogNearDist2;             // 0x6C
    float fogNearIntensity2;        // 0x70
    float fogFarDist2;              // 0x74
    float fogFarIntensity2;         // 0x78
    int32_t unk;                        // 0x7C
};

#define BLENDER_LIGHT_DEFAULT 11
#define MAX_DIRECTIONAL_LIGHTS 12

// A shrub instance's transform; the w of its rows hold its colour, its averaged vertex
// colour, its packed scale and its class scale.
struct ShrubMatrix {
    union {
        Mtx4 mtx;
        struct {
            float right[3];
            int32_t color;
            float forward[3];
            int32_t averageColor;
            float up[3];
            // Side and up scales in 4.12 fixed point.
            int32_t packedScale;
            float position[3];
            float scale;
        };
    };
};

// Where the shrub vertex colours are kept for the renderer.
struct ShrubColorBufferInfo {
    int32_t unk0;
    uint8_t *colors;
    char unk08[0x78];
};

// Scratchpad lists of the objects to light, ended by 0xFFFF.
#define SPR_LIGHT_LIST 0x70000000
#define SPR_TFRAG_LIGHT_LIST 0x70003000

// Moby spawn flags in the gameplay file.
enum MobySpawnFlag {
    MOBYSPAWN_LEVEL_FLAG = 1,
    MOBYSPAWN_NO_LEVEL_FLAG = 2,
    MOBYSPAWN_IF_LEVEL = 4,
    MOBYSPAWN_IF_CHECKPOINT = 8,
    MOBYSPAWN_MAP_SLOT = 0x10
};

#define MAPSLOT_NONE 0xFE
#define MAPSLOT_UNSET 0xFF
#define MOBY_GROUP_END 0x8000
#define OCCL_NONE 0x7F80

// The gameplay file as read from the disc, before it is unpacked.
extern char *levelBuffers[2];
#define gameplayFile levelBuffers[1]

extern ImportCamera *ImportCameras;
extern int32_t ImportCameraCnt;
extern float HeroDeathHeight;
extern int32_t BlenderCnt;
extern char BlenderInfo[];
extern Blender Blenders[];
extern char *CamCollGrid;
extern char *PointLightGrid;
extern char *PointLightRecords;
extern int32_t PointLightRecordCnt;
extern GrindPath *GrindPaths;
extern int32_t GrindPathCnt;
extern char *Pills;
extern int32_t PillCnt;
extern int32_t CuboidCnt;
extern int32_t SphereCnt;
extern int32_t CylinderCnt;
extern int32_t SplineCnt;
// The spline points; Splines point into it.
extern char *SplineData;
struct MobyPath;
extern MobyPath *Splines[];

extern int32_t ShrubCnt;
extern ShrubMatrix *ShrubMatrices;
// 24 RGBA vertex colours per shrub.
extern uint8_t *ShrubVertexColors;
extern ShrubColorBufferInfo ShrubColorBuffer;
extern float ShrubDrawDist;
extern float TfragDrawDist;

// Per mission, 0xFF once its level flag is set (PS3 g_CheckpointLevelFlags).
extern uint8_t CheckpointLevelFlags[16];
// Per moby uid, set when the checkpoint removed it.
extern uint8_t CheckpointObjState[];
// Maps a moby record of the gameplay file to its instance, -1 when it did not spawn.
extern int16_t MobyIndexRemap[];
extern int16_t *MobyGroupEntries[];
extern int32_t MobyDrawDist;
// One more than the last moby group in use.
extern int32_t MobySdata15FFF4;
extern char *mobyVars;
extern MobyInstance *MobyInstancePermEnd;
extern MobyInstance *MobyInstanceEnd;
extern char MobyGrids[];
extern char MobyGridAlloc[];

// Set when the level places the player's ship itself; the ship's class per variant.
extern int32_t SpaceshipPreplaced;
extern int32_t SpaceshipOClasses[];

// Lists cleared for each level (their use is not known yet).
extern int16_t MobyIdListA[];
extern int16_t MobyIdListB[];
extern int16_t MobyIdListC[];
extern int32_t LevelSdata15F63C;

struct PartInstance;
extern PartInstance *PartInstances;
extern int32_t PartIndexTop;
extern int32_t PartIndexNext;
extern int32_t PartActiveCnt;
extern int32_t PartClipDist;
extern char PartAlloc[];

// The space transition and player's ship state kept in the core.
struct SpaceTransitionState {
    MobyInstance *spaceship;        // 0x00
    char unk_04[4];
    MobyInstance *o2Mask;           // 0x08 the O2 mask moby on the hero in a ship cutscene
    char unk_0C[4];
    MobyInstance *riderRatchet;     // 0x10 Ratchet riding the flying ship
    MobyInstance *riderClank;       // 0x14
    char unk_18[8];
    int32_t cutscene;                   // 0x20 SpaceCutscene
    int16_t timer;                    // 0x24 frames into the current space cutscene
    int16_t shipVariant;              // 0x26
    int16_t skip;                     // 0x28
    int16_t storyTrip;                // 0x2A
    int16_t arrivalPending;           // 0x2C
    char unk_2E[2];
    int32_t shipSplinePath;             // 0x30
    int32_t shipCameraStartCuboid;      // 0x34
    int32_t shipCameraEndCuboid;        // 0x38
    float flightParam;              // 0x3C position along the flight spline
    float flightSpeed;              // 0x40
    float flightSegLen;             // 0x44
    float cameraBlend;              // 0x48 0..1 between the start and end camera cuboids
    float cameraBlendSpeed;         // 0x4C
    int32_t trailHead;                  // 0x50
    int32_t trailLen;                   // 0x54 points in use
    int32_t loadingScreen;              // 0x58
    int32_t loadingCount;               // 0x5C
    Vec4 arrivalPos;                // 0x60 where the hero is put after a landing cutscene
    Vec4 arrivalRot;                // 0x70
    Vec4 liftFrom;                  // 0x80 the ship as it starts to lift off
    Vec4 liftTo;                    // 0x90 the flight spline's first point
    Vec4 liftFromRot;               // 0xA0
    float unk_B0;
    float liftPitch;                // 0xB4
    float liftYaw;                  // 0xB8
    float unk_BC;
    Vec4 trails[2][32];             // 0xC0 the two engine trails' points, a ring from trailHead
};

extern SpaceTransitionState bootSpaceTransitionState;

#define LEVEL_GEMLIK 13
#define SHIP_VARIANT_GEMLIK 2

char *ResetLevelData(int32_t reload);


struct GadgetModelEntry {
    char unk_00[8];
    int32_t slot;                   // 0x08: hero item slot the item is held in
    int32_t holdJoint;            // 0x0C: source hero joint for the held model
    int32_t oClass;                 // 0x10
    int32_t secondOClass;           // 0x14: class of the item's second moby
    int32_t animationCount;         // 0x18
    char unk_1C[8];
    int32_t animation;              // 0x24
    int32_t readyAnimation;         // 0x28: the animation the arms play while the item is ready
    int32_t crouchReadyAnimation; // 0x2C
    int32_t weaponUp; // 0x30
    char unk_34[4];
    uint16_t icon;        // 0x38
    int16_t previewOClass;        // 0x3A: the moby the pause menu shows for the item, -1 for none
    char unk_3C[4];
    int16_t weaponNameText;       // 0x40
    char unk_42[2];
    int16_t weaponDescriptionText; // 0x44
    int16_t nameText;             // 0x46: help string of the item's name
    int16_t goldNameText;         // 0x48: name of the gold version
    char unk_4A[2];
};

struct GoldWeaponGif {
    char unk_00[0x20];
    uint64_t tex0;         // 0x20
    uint64_t tex0Register;
    uint64_t miptbp1;      // 0x30
    uint64_t miptbp1Register;
};

int32_t ReadFileEntryWithRetry(int32_t entry);

extern GadgetModelEntry Gadgets[];
extern int32_t MobyRefBuffer;

void LoadMobyModel(int32_t oClass, int32_t slot);

uint64_t QueuePifLoad(PifHeader *pif);

#endif
