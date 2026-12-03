#ifndef DRAW_H
#define DRAW_H

#include "moby.h"

struct GeometryQuad {
    Vec4 positions[4];
    unsigned int colors[4];
    float textureCoordinates[4][2];
    unsigned long long state[4];
};
void FastDrawQuadReal(GeometryQuad *quad, int flags, int mode);

extern int mobyVu1State;
void ComposeCameraMatrix(void);
void CleanAnimationCache(void);
void DrawMobys(void);
void SkySpace(void);
void PatchMobyGifs(void);
void SetScreenClearColorPacket(int red, int green, int blue, int alpha);

struct MobyInstance;
typedef void (*DrawMobyCallback)(MobyInstance *moby);

enum { DRAW_CALLBACK_LIMIT = 64 };

void DrawRoundedRect(int top, int bottom, int left, int right, int rgba);
void DrawTextShadow(int top, int bot, int left, int right, int alpha);
void DrawSprite(int sc_x, int sc_y, int sc_w, int sc_h, int tx_u, int tx_v, int tx_w, int tx_h, unsigned long rgba, unsigned long tex0);

// Starts and ends a VU1 frame packet chain.
void FlipAndExploreTimersVU1(int arg);
void FinalizeVU1FramePacketChain(void);

// Frame counter of the GS display.
extern int gsFrame;
// Nonzero when the console is running in PAL mode.
extern int videoModePal;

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

extern int RenderFlags;
void FadeToBlack(int frames);

// A world position projected to the GS: x and y in 1/16 pixels, depth scaled to the fog range.
struct ScreenPoint {
    float x;
    float y;
    float depth;
};

void ScreenPosFromWorldSpace(ScreenPoint *screen, Vec4 *world);
int vsync_callback(int count);

// Which scene layers are drawn, and whether their textures are paged into GS memory this frame.
enum { DRAW_CONFIG_ENABLE_COUNT = 20 };

struct DrawConfig {
    union {
        int enables[DRAW_CONFIG_ENABLE_COUNT];
        struct {
            int unk_00;
            int sky_texture_paging;
            int sky;
            int tfrag_texture_paging;
            int tfrag;
            int tie_texture_paging;
            int tie;
            int shrub_texture_paging;
            int shrub;
            int moby_texture_paging;
            int mobys;
            int gif_texture_paging;
            int moby_vu1_data;
            int pre_draws;
            int particles;
            int post_draws;
            int hud;
            int screen_overlays;
            int aa_blur;
        };
    };
};

extern DrawConfig drawConfig;

void InitViewContext(void);
void UpdateViewContext(void);

int FontLen(char *s, int len);

int FontLenSmall(char *text, int length);

int FontLenLarge(char *text, int length);

void EnableFontColors(void);

void DisableFontColors(void);

void CallDrawOverlayIfNoCutscene(void);

int FontLenWithTable(char *text, int length, unsigned char *metrics);

void EndAuxDrawMode(void);

void RegisterMobyDraw(DrawMobyCallback draw, MobyInstance *moby);

void RegisterPostDraw(DrawMobyCallback draw, MobyInstance *moby);

void STUB_00218990(void);

void ResetDebugEnables(void);

void SetupDefaultDrawMovie(int black);

void SetUserViewContext(int width, int height, float fov, float nearClip, float farClip, float fogNear, float fogFar);

void DefaultDraw(void);

void ResetLevelCounters(void);


// A full-screen colour wash; DrawScreenInsertEffect sets the alpha register from alpha and fills the screen.
struct ScreenInsertEffect {
    int enabled;
    unsigned int color;
    unsigned long alpha;
};

// A full-screen colour wash with two alternating stripes of horizontal lines drawn over it.
struct ScreenColorEffectStripe {
    int height;
    unsigned int color;
    unsigned long alpha;
};

struct ScreenColorEffect {
    int enabled;
    unsigned int color;
    unsigned long alpha;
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
void SetNtscPalTiming(int pal);

// The level's fog colour, distances and intensities, from the gameplay file.
extern unsigned char level_FogR;
extern unsigned char level_FogG;
extern unsigned char level_FogB;
extern float level_FogNearDist;
extern float level_FogFarDist;
extern float level_FogNearIntensity;
extern float level_FogFarIntensity;
// The occlusion grid of the level, if it has one.
extern char *OcclGrid;

void SetupFogColorGsReg(void);
void ResetGsRegistersPr(void);

void Sprite_DrawRotated(float center_x, float center_y, float quad_width, float quad_height, float angle, int texture_width, int texture_height, long texture_tex0, long z_and_fog, int color, unsigned char flip_u, unsigned char flip_v, float pivot_u, float pivot_v);

void DrawMobyListProc(MobyInstance *mobys, int count);

extern int MobyFnListCnt;
extern DrawMobyCallback MobyFnList[];
extern MobyInstance *MobyFnListArgs[];
void ExecuteRegisteredMobyFuncs(void);

extern int PreDrawCnt;
extern void (*PreDrawCallbacks[])(void *);
extern void *PreDrawArgs[];
void ExecutePreDraws(void);

extern int PostPreDrawCnt;
extern void (*PostPreDrawCallbacks[])(void *);
extern void *PostPreDrawArgs[];
void ExecutePostPreDraws(void);

extern int PostDrawCnt;
extern DrawMobyCallback PostDrawCallbacks[];
extern MobyInstance *PostDrawArgs[];
void ExecutePostDraws(void);

extern unsigned int AlphaPalette[];
void InitAlphaPal(void);

void Draw_FlushAndPresent(void *destination);

void SetupDefaultDraw(void);

void ResetGsRegistersPr(void);

// Debug switches for the draw loop.
struct DrawDebugState {
    int occlMode;
    char unk_04[0x14];
    int forceClear;
};

extern DrawDebugState DrawDebug;

extern unsigned char OcclVisibility[];
void BuildOcclVisibility(void);
void UpdateOcclusion(void);

void DmaInit(void);
void resetVif1Gif(void);
void SetPalMode(void);
extern int GSbase;

void DrawRectOverlay(int top, int bottom, int left, int right, unsigned long color);
void DrawScreenInsertEffect(ScreenInsertEffect *effect);

unsigned char *ParseOcclGrid(int x, int y, int z);
unsigned char *GetOcclGridFromPair(int x0, int y0, int z0, int x1, int y1, int z1, float fraction);

extern int EffectTableCnt;
extern float WorldEffectDepthBias;
void FastDrawCulledSet(void);
void SetupVU1WorldDraw(void);
void FastDrawMesh_VU(void);
void DrawWorldEffectsPass(void);

extern unsigned long DrawOverlayStateTag[];
extern unsigned long DrawOverlayVertexTag[];

#endif
