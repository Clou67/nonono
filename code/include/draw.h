#ifndef DRAW_H
#define DRAW_H

#include "stdint.h"

#include "moby.h"

struct GeometryQuad {
    Vec4 positions[4];
    uint32_t colors[4];
    float textureCoordinates[4][2];
    uint64_t state[4];
};
void FastDrawQuadReal(GeometryQuad *quad, int32_t flags, int32_t mode);

extern int32_t mobyVu1State;
void ComposeCameraMatrix(void);
void CleanAnimationCache(void);
void DrawMobys(void);
void SkySpace(void);
void PatchMobyGifs(void);
void SetScreenClearColorPacket(int32_t red, int32_t green, int32_t blue, int32_t alpha);

struct MobyInstance;
typedef void (*DrawMobyCallback)(MobyInstance *moby);

enum { DRAW_CALLBACK_LIMIT = 64 };

void DrawRoundedRect(int32_t top, int32_t bottom, int32_t left, int32_t right, int32_t rgba);
void DrawTextShadow(int32_t top, int32_t bot, int32_t left, int32_t right, int32_t alpha);
void DrawSprite(int32_t sc_x, int32_t sc_y, int32_t sc_w, int32_t sc_h, int32_t tx_u, int32_t tx_v, int32_t tx_w, int32_t tx_h, uint64_t rgba, uint64_t tex0);

// Starts and ends a VU1 frame packet chain.
void FlipAndExploreTimersVU1(int32_t arg);
void FinalizeVU1FramePacketChain(void);

// Frame counter of the GS display.
extern int32_t gsFrame;
// Nonzero when the console is running in PAL mode.
extern int32_t videoModePal;

extern float screenFade;

// What the frame draws (RenderFlags).
enum RenderFlag {
    RENDER_SKY = 0x1,
    RENDER_TFRAGS = 0x2,
    RENDER_TIES = 0x4,
    RENDER_SHRUBS = 0x8,
    RENDER_MOBYS = 0x10,
    // World effects, moby effects and particles. The PS3 build calls this bit Ocean.
    RENDER_EFFECTS = 0x20,
    RENDER_SCREEN_OVERLAYS = 0x40,
    RENDER_HUD = 0x80,
    RENDER_DEBUG = 0x10000,
};

extern int32_t RenderFlags;
void FadeToBlack(int32_t frames);

// A world position projected to the GS: x and y in 1/16 pixels, depth scaled to the fog range.
struct ScreenPoint {
    float x;
    float y;
    float depth;
};

void ScreenPosFromWorldSpace(ScreenPoint *screen, Vec4 *world);
int32_t vsync_callback(int32_t count);

// Which scene layers are drawn, and whether their textures are paged into GS memory this frame.
enum { DRAW_CONFIG_ENABLE_COUNT = 20 };

struct DrawConfig {
    union {
        int32_t enables[DRAW_CONFIG_ENABLE_COUNT];
        struct {
            int32_t unk_00;
            int32_t sky_texture_paging;
            int32_t sky;
            int32_t tfrag_texture_paging;
            int32_t tfrag;
            int32_t tie_texture_paging;
            int32_t tie;
            int32_t shrub_texture_paging;
            int32_t shrub;
            int32_t moby_texture_paging;
            int32_t mobys;
            int32_t gif_texture_paging;
            int32_t moby_vu1_data;
            int32_t pre_draws;
            int32_t particles;
            int32_t post_draws;
            int32_t hud;
            int32_t screen_overlays;
            int32_t aa_blur;
        };
    };
};

extern DrawConfig drawConfig;

void InitViewContext(void);
void UpdateViewContext(void);

int32_t FontLen(char *s, int32_t len);

int32_t FontLenSmall(char *text, int32_t length);

int32_t FontLenLarge(char *text, int32_t length);

void EnableFontColors(void);

void DisableFontColors(void);

void CallDrawOverlayIfNoCutscene(void);

int32_t FontLenWithTable(char *text, int32_t length, uint8_t *metrics);

void EndAuxDrawMode(void);

void RegisterMobyDraw(DrawMobyCallback draw, MobyInstance *moby);

void RegisterPostDraw(DrawMobyCallback draw, MobyInstance *moby);

void STUB_00218990(void);

void ResetDebugEnables(void);

void SetupDefaultDrawMovie(int32_t black);

void SetUserViewContext(int32_t width, int32_t height, float fov, float nearClip, float farClip, float fogNear, float fogFar);

void DefaultDraw(void);

void ResetLevelCounters(void);


// A full-screen colour wash; DrawScreenInsertEffect sets the alpha register from alpha and fills the screen.
struct ScreenInsertEffect {
    int32_t enabled;
    uint32_t color;
    uint64_t alpha;
};

// A full-screen colour wash with two alternating stripes of horizontal lines drawn over it.
struct ScreenColorEffectStripe {
    int32_t height;
    uint32_t color;
    uint64_t alpha;
};

struct ScreenColorEffect {
    int32_t enabled;
    uint32_t color;
    uint64_t alpha;
    ScreenColorEffectStripe stripes[2];
};

// The colour washes the level starts with (space levels get their own).
extern ScreenColorEffect ScreenColorEffectDefault __attribute__((section(".data")));
extern ScreenColorEffect ScreenColorEffectSpace __attribute__((section(".data")));
extern ScreenColorEffect *ScreenColorEffectNow;
extern ScreenColorEffect *volatile ScreenColorEffectLevel;

void ResetDrawGlobals(void);
void UpdateFog(void);
// 1 switches the frame timing to PAL, 0 to NTSC.
void SetNtscPalTiming(int32_t pal);

// The level's fog colour, distances and intensities, from the gameplay file.
extern uint8_t level_FogR;
extern uint8_t level_FogG;
extern uint8_t level_FogB;
extern float level_FogNearDist;
extern float level_FogFarDist;
extern float level_FogNearIntensity;
extern float level_FogFarIntensity;
// The occlusion grid of the level, if it has one.
extern char *OcclGrid;

void SetupFogColorGsReg(void);
void ResetGsRegistersPr(void);

void Sprite_DrawRotated(float center_x, float center_y, float quad_width, float quad_height, float angle, int32_t texture_width, int32_t texture_height, int64_t texture_tex0, int64_t z_and_fog, int32_t color, uint8_t flip_u, uint8_t flip_v, float pivot_u, float pivot_v);

void DrawMobyListProc(MobyInstance *mobys, int32_t count);

extern int32_t MobyFnListCnt;
extern DrawMobyCallback MobyFnList[];
extern MobyInstance *MobyFnListArgs[];
void ExecuteRegisteredMobyFuncs(void);

extern int32_t PreDrawCnt;
extern void (*PreDrawCallbacks[])(void *);
extern void *PreDrawArgs[];
void ExecutePreDraws(void);

extern int32_t PostPreDrawCnt;
extern void (*PostPreDrawCallbacks[])(void *);
extern void *PostPreDrawArgs[];
void ExecutePostPreDraws(void);

extern int32_t PostDrawCnt;
extern DrawMobyCallback PostDrawCallbacks[];
extern MobyInstance *PostDrawArgs[];
void ExecutePostDraws(void);

extern uint32_t AlphaPalette[];
void InitAlphaPal(void);

void Draw_FlushAndPresent(void *destination);

void SetupDefaultDraw(void);

void ResetGsRegistersPr(void);

// Debug switches for the draw loop.
struct DrawDebugState {
    int32_t occlMode;
    char unk_04[0x14];
    int32_t forceClear;
};

extern DrawDebugState DrawDebug;

extern uint8_t OcclVisibility[];
void BuildOcclVisibility(void);
void UpdateOcclusion(void);

void DmaInit(void);
void resetVif1Gif(void);
void SetPalMode(void);
extern int32_t GSbase;

void DrawRectOverlay(int32_t top, int32_t bottom, int32_t left, int32_t right, uint64_t color);
void DrawScreenInsertEffect(ScreenInsertEffect *effect);

uint8_t *ParseOcclGrid(int32_t x, int32_t y, int32_t z);
uint8_t *GetOcclGridFromPair(int32_t x0, int32_t y0, int32_t z0, int32_t x1, int32_t y1, int32_t z1, float fraction);

extern int32_t EffectTableCnt;
extern float WorldEffectDepthBias;
void FastDrawCulledSet(void);
void SetupVU1WorldDraw(void);
void FastDrawMesh_VU(void);
void DrawWorldEffectsPass(void);

extern uint64_t DrawOverlayStateTag[];
extern uint64_t DrawOverlayVertexTag[];

extern Vec4 GlowQuadPositions[4];

void DrawSubtitles(void);

#endif
