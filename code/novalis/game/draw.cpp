#include "common.h"
#include "font.h"
#include "framebuf.h"
#include "draw.h"
#include "hero.h"
#include "fastfunc.h"
#include "viewcontext.h"
#include "mathfunc_inline.h"
#include "tfrag.h"
#include "sce.h"
#include "gameglobals.h"
#include "lights.h"
#include "update.h"
#include "help.h"
#include "hud.h"
#include "camera.h"
#include "loaders.h"
#include "vuchain.h"
#include "shrub.h"
#include "tie.h"
#include "map.h"
#include "sky.h"
#include "freeze.h"
#include "mathfunc_inline.h"
#include "tfrag.h"

void ResetFrameBufferForCutscene(void)
{
    CutscenePlaying = 1;
    VifChainFlags = 0;
    DMAC_VIF1_Disable();
    sceDmaReset(1);
    DmaInit();
    sceGsResetGraph(0, 1, videoModePal ? 3 : 2, 0);
    resetVif1Gif();
    VU1_initChain();
    int savedBase = GSbase;
    vu1_bufPtr.bytes = 0;
    SetPalMode();
    GSbase = savedBase;
    VU1_initChain();
    DMAC_VIF1_Enable();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", ComposeCameraMatrix);

extern unsigned char g_UnderwaterFogR;
extern unsigned char g_UnderwaterFogG;
extern unsigned char g_UnderwaterFogB;
extern float g_UnderwaterFogNearDist;
extern float g_UnderwaterFogFarDist;
extern float g_UnderwaterFogNearIntensity;
extern float g_UnderwaterFogFarIntensity;
extern int DrawSdata15F458;

void UpdateFog(void)
{
    if (GameCamera.camUnderWater != 0)
    {
        VC.fogR = g_UnderwaterFogR;
        VC.fogG = g_UnderwaterFogG;
        VC.fogB = g_UnderwaterFogB;
        VC.fogNearDist = g_UnderwaterFogNearDist;
        VC.fogFarDist = g_UnderwaterFogFarDist;
        VC.fogNearIntensity = g_UnderwaterFogNearIntensity;
        VC.fogFarIntensity = g_UnderwaterFogFarIntensity;
        PartClipDist = 0x40000;
    }
    else
    {
        VC.fogR = level_FogR;
        VC.fogG = level_FogG;
        VC.fogB = level_FogB;
        VC.fogNearDist = level_FogNearDist;
        VC.fogFarDist = level_FogFarDist;
        VC.fogNearIntensity = level_FogNearIntensity;
        VC.fogFarIntensity = level_FogFarIntensity;
        PartClipDist = 0x1F4000;
    }

    UpdateViewContext();
    DrawSdata15F458 = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", ParseOcclGrid);

unsigned char *GetOcclGridFromPair(int x0, int y0, int z0, int x1, int y1, int z1, float fraction)
{
    unsigned char *grid;
    int x, y, z;
    if (fraction < 0.5f) {
        grid = ParseOcclGrid(x0, y0, z0);
        if (grid)
            return grid;
        x=x1; y=y1; z=z1;
    } else {
        grid = ParseOcclGrid(x1, y1, z1);
        if (grid)
            return grid;
        x=x0; y=y0; z=z0;
    }
    return ParseOcclGrid(x,y,z);
}

extern int OcclInvalidGrid;
extern unsigned char *OcclPrevGrid;
extern unsigned char OcclVisibilityMerged[];
extern float *OcclOct;
extern int OcclMode;
void FastMemOr16(void *destination, void *a, void *b, int size);

void BuildOcclVisibility(void)
{
    float scale = 0.25f;
    int x, y, z;
    unsigned char *vis;
    unsigned char *occlGridX, *occlGridY, *occlGridZ;
    float *oct;
    int sideX, sideY, sideZ;

    x = FastFloatToInt(GameCamera.position.x * scale);
    y = FastFloatToInt(GameCamera.position.y * scale);
    z = FastFloatToInt(GameCamera.position.z * scale);
    vis = ParseOcclGrid(x, y, z);
    if (vis != 0) {
        OcclInvalidGrid = 0;
        FastMemCopy16(OcclVisibility, vis, 0x80);
        OcclPrevGrid = vis;
    } else {
        OcclInvalidGrid = 1;
        if (OcclMode == 0) {
            occlGridX = GetOcclGridFromPair(x - 1, y, z, x + 1, y, z, GameCamera.position.x * scale - FastIntToFloat(x));
            occlGridY = GetOcclGridFromPair(x, y - 1, z, x, y + 1, z, GameCamera.position.y * scale - FastIntToFloat(y));
            occlGridZ = GetOcclGridFromPair(x, y, z - 1, x, y, z + 1, GameCamera.position.z * scale - FastIntToFloat(z));
            if (occlGridX != 0 || occlGridY != 0 || occlGridZ != 0) {
                FastMemSetZero(OcclVisibilityMerged, 0x80);
                if (occlGridX != 0)
                    FastMemOr16(OcclVisibilityMerged, OcclVisibilityMerged, occlGridX, 0x80);
                if (occlGridY != 0)
                    FastMemOr16(OcclVisibilityMerged, OcclVisibilityMerged, occlGridY, 0x80);
                if (occlGridZ != 0)
                    FastMemOr16(OcclVisibilityMerged, OcclVisibilityMerged, occlGridZ, 0x80);
                vis = OcclVisibilityMerged;
                OcclPrevGrid = vis;
                FastMemCopy16(OcclVisibility, vis, 0x80);
            }
        }
        if (vis == 0) {
            switch (OcclMode) {
            case 0:
                if (CameraPositionFrozen[0] == 0 && OcclPrevGrid != 0) {
                    FastMemCopy16(OcclVisibility, OcclPrevGrid, 0x80);
                } else {
                    FastMemSet(OcclVisibility, -1, 0x80);
                }
                break;
            case 1:
                FastMemSet(OcclVisibility, -1, 0x80);
                break;
            case 2:
                oct = OcclOct;
                if (oct != 0) {
                    sideX = 0.0f < GameCamera.position.x - oct[0];
                    sideY = 0.0f < GameCamera.position.y - oct[1];
                    sideZ = 0.0f < GameCamera.position.z - oct[2];
                    FastMemCopy16(OcclVisibility, (unsigned char *)oct + ((sideZ + sideY * 2 + sideX * 4) * 0x80 + 0x10), 0x80);
                } else if (CameraPositionFrozen[0] == 0 && OcclPrevGrid != 0) {
                    FastMemCopy16(OcclVisibility, OcclPrevGrid, 0x80);
                } else {
                    FastMemSet(OcclVisibility, -1, 0x80);
                }
                break;
            }
        }
    }
    OcclVisibility[0x7F] |= 0x80;
}

void UpdateOcclusion(void)
{
    if (!DrawDebug.occlMode)
        FastMemSet(OcclVisibility, -1, 0x80);

    else if (DrawDebug.occlMode == 2)
        BuildOcclVisibility();
}

void InitViewContext(void)
{
    short width = aaBuff.drawW;
    int halfWidth = width >> 1;
    short height = aaBuff.drawH;
    int halfHeight = height >> 1;

    Scrn.paramX = width;
    Scrn.paramY = height;
    Scrn.halfX = halfWidth;
    Scrn.halfY = halfHeight;
    Scrn.minX = (0x800 - halfWidth) << 4;
    Scrn.minY = (0x800 - halfHeight) << 4;
    Scrn.maxX = (halfWidth + 0x800) << 4;
    Scrn.maxY = (halfHeight + 0x800) << 4;

    VC.nearClip = 32.0f;
    VC.farClip = 745472.0f;
    VC.xratio = 0.63f;

    VC.xpix = FastIntToFloat(width) * 0.5f;
    VC.ypix = FastIntToFloat(aaBuff.drawH) * 0.5f;

    VC.xclip = VC.xpix * 4.0f;
    VC.yclip = VC.ypix * 4.0f;

    VC.fogNearDist = 0.0f;
    VC.fogFarDist = 524288.0f;
    VC.fogNearIntensity = 255.0f;
    VC.fogFarIntensity = 0.0f;
}

// Rebuilds everything in VC that follows from the screen size, the view angle, the clip planes and the fog,
// and the copies of it that the renderers and VU1 programs read.
void UpdateViewContext(void)
{
    float zscale;
    float zoffset;
    float xclipRadpad;
    float yclipRadpad;
    float fogRange;
    float fogSpan;
    float fogMult;
    float nearClip;
    float projNearClip;
    float farClip;
    float fog0;
    float projFog0;
    float xratio;
    float yratio;
    float xpix;
    float ypix;
    int nearBits;
    int farBits;
    int fogBits;

    zscale = -8388080.0f;
    zoffset = 8388112.0f;
    if (videoModePal) {
        VC.yratio = VC.xratio * 0.756f;
    } else {
        VC.yratio = VC.xratio * 0.775f;
    }
    VC.xclipratio = VC.xclip / VC.xpix;
    VC.yclipratio = VC.yclip / VC.ypix;
    VC.xradpad = 1.0f / FastAngleSinF(FastArcTan(1.0f, VC.xratio));
    VC.yradpad = 1.0f / FastAngleSinF(FastArcTan(1.0f, VC.yratio));
    xclipRadpad = 1.0f / FastAngleSinF(FastArcTan(1.0f, VC.xratio * VC.xclipratio));
    yclipRadpad = 1.0f / FastAngleSinF(FastArcTan(1.0f, VC.yratio * VC.yclipratio));
    xclipRadpad /= VC.xradpad;
    yclipRadpad /= VC.yradpad;
    VC.sphereCheckA.z = 1.0f / VC.xclipratio;
    VC.sphereCheckA.w = 1.0f / VC.yclipratio;
    VC.sphereCheckB.x = VC.xradpad;
    VC.sphereCheckB.y = VC.yradpad;
    VC.sphereCheckC.x = VC.farClip;
    VC.sphereCheckA.x = VC.xclipratio;
    VC.sphereCheckA.y = VC.yclipratio;
    nearClip = VC.nearClip;
    VC.sphereCheckC.y = nearClip;
    VC.sphereCheckB.z = (xclipRadpad + yclipRadpad) * 0.5f;
    CopyVec4Inline(&FastFrustum[4], (Vec4 *)&VC.xratio);
    CopyVec4Inline(&FastFrustum[5], &VC.sphereCheckA);
    CopyVec4Inline(&FastFrustum[6], &VC.sphereCheckB);
    CopyVec4Inline(&FastFrustum[7], &VC.sphereCheckC);

    farBits = *(int *)&VC.fogFarIntensity;
    nearBits = *(int *)&VC.fogNearIntensity;
    fogRange = VC.fogFarDist - VC.fogNearDist;
    fogSpan = VC.fogFarIntensity - VC.fogNearIntensity;
    fog0 = fogSpan * nearClip / fogRange;
    fogMult = fogSpan / (fogRange * 0.0009765625f);
    VC.fog1 = (VC.fogNearIntensity * VC.fogFarDist - VC.fogFarIntensity * VC.fogNearDist) / fogRange;
    VC.fogMult = fogMult;
    VC.fogAdd = VC.fogNearIntensity - VC.fogNearDist * 0.0009765625f * fogMult;
    VC.fog0 = fog0;
    RenderConsts1 = fog0;
    stripvif_head[12] = fog0;
    watertile_blockvif_head[12] = fog0;
    fogBits = *(int *)&VC.fog0;
    tfrag_setup_consts.fog0 = fogBits;
    tfrag_setup_consts.fogFarIntensity = farBits;
    tfrag_setup_consts.fogNearIntensity = nearBits;
    shrub_setup_consts.fog0 = fogBits;
    shrub_near_setup_consts.fog0 = fogBits;
    shrub_setup_consts.fogFarIntensity = farBits;
    shrub_setup_consts.fogNearIntensity = nearBits;
    shrub_near_setup_consts.fogFarIntensity = farBits;
    shrub_near_setup_consts.fogNearIntensity = nearBits;
    shrub_setup_consts.max = 0x437EFFFF;
    shrub_near_setup_consts.max = 0x437EFFFF;
    SetTfragDists();

    projNearClip = VC.nearClip;
    farClip = VC.farClip;
    xratio = VC.xratio;
    yratio = VC.yratio;
    xpix = VC.xpix;
    ypix = VC.ypix;
    projFog0 = VC.fog0;
    part_constants[0] = 0.5f / 210000.0f;
    part_constants[1] = -0.5f / 210000.0f;
    part_constants[2] = 0.5f;
    part_constants[3] = xpix / (xratio * 210000.0f);
    VC.fMtx.v0.x = xpix / (xratio * projNearClip);
    VC.fMtx.v0.y = 0.0f;
    VC.fMtx.v0.z = 0.0f;
    VC.fMtx.v0.w = 0.0f;
    VC.fMtx.v1.x = 0.0f;
    VC.fMtx.v1.y = ypix / (yratio * projNearClip);
    VC.fMtx.v1.z = 0.0f;
    VC.fMtx.v1.w = 0.0f;
    VC.fMtx.v2.x = 0.0f;
    VC.fMtx.v2.y = 0.0f;
    VC.fMtx.v2.z = (farClip + projNearClip) / (projNearClip * (farClip - projNearClip)) * zscale;
    VC.fMtx.v2.w = 1.0f / projNearClip * projFog0;
    VC.fMtx.v3.x = 0.0f;
    VC.fMtx.v3.y = 0.0f;
    VC.fMtx.v3.z = -2.0f * projNearClip * farClip / (projNearClip * (farClip - projNearClip)) * zscale;
    VC.fMtx.v3.w = 0.0f;
    FastMemCopy32(&VC.nfMtx, &VC.fMtx, sizeof(Mtx4));
    VC.nfMtx.v2.w = 1.0f / VC.nearClip;
    FastMemCopy32(&VC.hMtx, &VC.nfMtx, sizeof(Mtx4));
    VC.hMtx.v0.x /= VC.xclip;
    VC.hMtx.v1.y /= VC.yclip;
    VC.hMtx.v2.z /= zscale;
    VC.hMtx.v3.z /= zscale;
    VC.hmgScale.x = 1.0f / VC.xclip;
    VC.hmgScale.y = 1.0f / VC.yclip;
    VC.hmgScale.z = 1.0f / zscale;
    VC.hmgScale.w = 1.0f / VC.fog0;
    VC.ihmgScale.x = VC.xclip;
    VC.ihmgScale.y = VC.yclip;
    VC.ihmgScale.z = zscale;
    VC.ihmgScale.w = VC.fog0;
    VC.unSquish.x = VC.xclip / VC.fMtx.v0.x;
    VC.unSquish.y = VC.yclip / VC.fMtx.v1.y;
    VC.unSquish.z = zscale / VC.fMtx.v2.z;
    VC.unSquish.w = VC.fog0;
    VC.hvdf.x = 2048.0f;
    VC.hvdf.y = 2048.0f;
    VC.hvdf.z = zoffset;
    VC.hvdf.w = VC.fog1;
    VC.guard.x = VC.xclip / VC.xpix;
    VC.guard.y = VC.yclip / VC.ypix;
    VC.guard.z = 1.0f;
    VC.guard.w = 1.0f;

    VC.headerBase[0][0] = *(int *)&VC.fogFarIntensity;
    VC.headerBase[0][1] = 0x103E4000;
    VC.headerBase[0][2] = 0xE;
    VC.headerBase[0][3] = 0;
    ZeroVec4Inline((Vec4 *)VC.headerBase[1]);

    VC.headerTex[0] = *(int *)&VC.fog0;
    VC.headerTex[1] = 0x303E4000;
    VC.headerTex[2] = 0x412;
    VC.headerTex[3] = 0x303EC000;
    VC.headerTexNoFog[0] = *(int *)&VC.fog0;
    VC.headerTexNoFog[1] = 0x302E4000;
    VC.headerTexNoFog[2] = 0x412;
    VC.headerTexNoFog[3] = 0x302EC000;
    VC.headerGr[0] = *(int *)&VC.fog0;
    VC.headerGr[1] = 0x20364000;
    VC.headerGr[2] = 0x41;
    VC.headerGr[3] = 0;
    VC.headerGrNoFog[0] = *(int *)&VC.fog0;
    VC.headerGrNoFog[1] = 0x20264000;
    VC.headerGrNoFog[2] = 0x41;
    VC.headerGrNoFog[3] = 0;
    CopyVec4Inline((Vec4 *)VC.headerBase[1], (Vec4 *)VC.headerTex);
    CopyVec4Inline((Vec4 *)VC.headerBase[2], &VC.guard);
    CopyVec4Inline((Vec4 *)VC.headerBase[3], &VC.hmgScale);
    CopyVec4Inline((Vec4 *)VC.headerBase[4], &VC.ihmgScale);
    CopyVec4Inline((Vec4 *)VC.headerBase[5], &VC.hvdf);
    CopyVec4Inline(&ViewConstsA[0], &VC.hvdf);
    CopyVec4Inline(&ViewConstsA[1], &VC.ihmgScale);
    CopyVec4Inline(&ViewConstsA[2], &VC.guard);
    CopyVec4Inline(&tfrag_setup_consts.hvdf, &VC.hvdf);
    CopyVec4Inline(&tfrag_setup_consts.hmgScale, &VC.hmgScale);
    CopyVec4Inline(&tfrag_setup_consts.ihmgScale, &VC.ihmgScale);
    tfrag_setup_consts.guardX = *(int *)&VC.guard.x;
    tfrag_setup_consts.guardY = *(int *)&VC.guard.y;
    CopyVec4Inline(&shrub_near_setup_consts.ihmgScale, &VC.ihmgScale);
    CopyVec4Inline(&shrub_near_setup_consts.hvdf, &VC.hvdf);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", SetUserViewContext);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", SetPalMode);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", ResetDrawGlobals);

void SetupFogColorGsReg(void)
{
    VU1_CHAIN_WORD(0) = DMA_TAG_REF | 0x13;
    VU1_CHAIN_WORD(4) = (unsigned int)resetGsRegsFixed;
    VU1_CHAIN_WORD(8) = 0;
    VU1_CHAIN_WORD(12) = VIF_DIRECT | 0x13;

    vu1_bufPtr.bytes += 16;

    VU1_CHAIN_WORD(0) = DMA_TAG_REF | 11;
    VU1_CHAIN_WORD(4) = (unsigned int)vu1GsRegsFont;
    VU1_CHAIN_WORD(8) = 0;
    VU1_CHAIN_WORD(12) = VIF_DIRECT | 11;

    vu1_bufPtr.bytes += 16;

    VU1_addGSregister(GS_REG_FOGCOL, VC.fogR | ((long)VC.fogG << 8) | ((long)VC.fogB << 16));
}

void ResetGsRegistersPr(void)
{
    GS_BGCOLOR = 0;
    GS_PMODE = 0xffa1;
    GS_SMODE2 = gsDisplaySettings.smode2;
    GS_DISPFB1 = gsDisplaySettings.dispfb;
    GS_DISPFB2 = gsDisplaySettings.dispfb;
    GS_DISPLAY1 = gsDisplaySettings.display;
    GS_DISPLAY2 = gsDisplaySettings.display;
    GS_EXTWRITE = 0;
}


extern float g_SceneFlash;
extern int OcclMode;
extern int PreDrawCnt;
extern int PostPreDrawCnt;
extern int MobyFnListCnt;
extern int PostDrawCnt;
extern int mobyVu1State;
extern unsigned char g_UnderwaterTintR;
extern unsigned char g_UnderwaterTintG;
extern unsigned char g_UnderwaterTintB;
extern unsigned char g_UnderwaterTintA;
extern unsigned char g_SubtitlesOn;


void ComposeCameraMatrix(void);
void CleanAnimationCache(void);
void UpdateOcclusion(void);
void SetupFogColorGsReg(void);
void ExecutePreDraws(void);
void ExecutePostPreDraws(void);
void ExecuteRegisteredMobyFuncs(void);
void ExecutePostDraws(void);
void DrawLameShadows(void);
void DrawWorldEffectsPass(void);
void DrawMobys(void);
void Camera_DrawReticule(void);
void PartProc(void);
void ImpactSprite_Draw(void);
void TargetCrosshairDraw(void);
void DrawGameplayHud(void);
void UpdateLetterBox(void);
void DrawSubtitles(void);
void SetScreenClearColorPacket(int r, int g, int b, int a);
void DrawScreenEffect(void);
void DrawScreenInsertEffect(ScreenInsertEffect *effect);
void LightTfrags(void *sprStash);
void LightShrubs(void *sprStash);
void PatchMobyGifs(void);
void UpdateFog(void);

// draw.cpp's small data, in retail order. The variables DefaultDraw reads through $gp are defined
// before it; the rest come after it, since retail reaches those with lui.
int DrawSdata15F2F0 = 0;
int DrawSdata15F2F4 = 0;
int DrawSdata15F2F8 = 0;
int DrawSdata15F2FC = 0;
int DrawSdata15F300 = 0;
int DrawSdata15F304 = 0;
float WorldEffectDepthBias = 0.0f;
int ScreenColorEffectEnabled = 0;
ScreenColorEffect *ScreenColorEffectNow = &ScreenColorEffectDefault;
int DrawSdata15F314 = 0;
ScreenColorEffect *volatile ScreenColorEffectLevel = 0;
int DrawSdata15F31C = 0;
int DrawSdata15F320 = 0;
int DrawSdata15F324 = 0;
int DrawSdata15F328 = 0;
int DrawSdata15F32C = 0;
ScreenInsertEffect g_ScreenInsertEffect = { 0, 0, 0 };

// Draws the frame: the sky, the tfrags, ties, shrubs and mobys, the effects, the HUD and the screen
// overlays, then lights and patches the next frame's packets while VU1 works through this one.
void DefaultDraw(void)
{
    int clearColor; // never set: retail passes whatever is in $a0

    if (Sky == 0 || Sky->clear_screen != 0 || !(RenderFlags & RENDER_SKY) || drawConfig.sky == 0 || DrawDebug.forceClear != 0) {
        ClearDrawBufferLarge(clearColor);
    }
    ComposeCameraMatrix();
    CleanAnimationCache();
    UpdateOcclusion();
    SetupFogColorGsReg();
    mobyVu1State = -1;
    printf_stub2("render setup", 15);
    printf_stub3("render setup", 15);

    if (Sky != 0 && (RenderFlags & RENDER_SKY)) {
        if (drawConfig.sky) {
            InitSky();
        }
        printf_stub3("sky draw", 14);
        printf_stub2("sky draw", 14);
    }

    if (RenderFlags & RENDER_TFRAGS) {
        DrawTfrag();
    }
    Vif1ChainCmd(VIF_CHAIN_STAGE_1);

    if (RenderFlags & RENDER_TIES) {
        if (videoModePal) {
            DrawTiesEx();
        } else {
            DrawTie();
        }
    }
    Vif1ChainCmd(VIF_CHAIN_STAGE_2);

    if (drawConfig.pre_draws && PreDrawCnt) {
        VU1_gsRegsEffects();
        FlipAndExploreTimersVU1(1);
        ExecutePreDraws();
        FinalizeVU1FramePacketChain();
        VU1_gsRegsNormal();
    }
    printf_stub2("pre effects", 6);
    printf_stub3("pre effects", 6);

    if (RenderFlags & RENDER_SHRUBS) {
        DrawShrub();
    }
    Vif1ChainCmd(VIF_CHAIN_STAGE_3);

    if (drawConfig.screen_overlays && g_ScreenInsertEffect.enabled) {
        DrawScreenInsertEffect(&g_ScreenInsertEffect);
    }
    if (RenderFlags & RENDER_EFFECTS) {
        FlipAndExploreTimersVU1(1);
        DrawWorldEffectsPass();
        FinalizeVU1FramePacketChain();
    }
    if (drawConfig.pre_draws && PostPreDrawCnt) {
        VU1_gsRegsEffects();
        FlipAndExploreTimersVU1(1);
        ExecutePostPreDraws();
        FinalizeVU1FramePacketChain();
        VU1_gsRegsNormal();
    }

    if (RenderFlags & RENDER_MOBYS) {
        DrawMobys();
    }
    Vif1ChainCmd(VIF_CHAIN_STAGE_4);
    FlipAndExploreTimersVU1(0);

    if ((RenderFlags & RENDER_EFFECTS) && drawConfig.moby_vu1_data && mobyVu1State != 6) {
        VU1_addDataRef(MobyVU1Data, MobyVu1HeaderData.qwc);
        mobyVu1State = 6;
    }
    printf_stub3("vu effects", 4);
    printf_stub2("vu effects", 4);

    if (RenderFlags & RENDER_EFFECTS) {
        VU1_gsRegsEffects();
        if (drawConfig.pre_draws) {
            if (MobyFnListCnt) {
                ExecuteRegisteredMobyFuncs();
            }
            VU1_addGSregister(0x42, 0x8000000048);
            Camera_DrawReticule();
            VU1_gsRegsEffects();
            DrawLameShadows();
        }
        printf_stub2("moby effects", 6);
        printf_stub3("moby effects", 6);

        if (drawConfig.particles) {
            VU1_addGSregister(8, 5);
            VU1_gsRegsEffects();
            FlushCache(0);
            PartProc();
            mobyVu1State = 8;
        }
        printf_stub2("part draw", 8);
        printf_stub3("part draw", 8);

        if (drawConfig.post_draws) {
            if (PostDrawCnt) {
                VU1_gsRegsEffects();
                ExecutePostDraws();
            }
            if (gameMode == 0) {
                ImpactSprite_Draw();
            }
            VU1_addGSregister(0x42, 0x8000000044);
            TargetCrosshairDraw();
        }
        printf_stub2("post effects", 6);
        printf_stub3("post effects", 6);
    }

    if (drawConfig.aa_blur) {
        AA_BlurPass();
    }
    printf_stub3("aa blur", 15);
    VU1_gsRegsEffects();

    if (RenderFlags & RENDER_DEBUG) {
        update_stub();
    }
    if ((RenderFlags & RENDER_HUD) && drawConfig.hud) {
        DrawGameplayHud();
        Help_Draw();
        UpdateLetterBox();
    }
    if (gameMode == 2 && g_SubtitlesOn) {
        DrawSubtitles();
    }
    printf_stub3("hud", 14);
    printf_stub2("hud", 14);
    FinalizeVU1FramePacketChain();

    if (RenderFlags & RENDER_SCREEN_OVERLAYS) {
        if (drawConfig.screen_overlays) {
            VU1_addGSregister(0x42, 0x8000000044);
            if (GameCamera.camUnderWater) {
                SetScreenClearColorPacket(g_UnderwaterTintR, g_UnderwaterTintG, g_UnderwaterTintB, g_UnderwaterTintA);
            }
            if (screenFade > 0.0f) {
                if (screenFade > 1.0f) {
                    screenFade = 1.0f;
                }
                SetScreenClearColorPacket(0, 0, 0, FastFloatToInt(screenFade * 128.0f));
            }
            if (g_SceneFlash > 0.0f) {
                if (g_SceneFlash > 1.0f) {
                    g_SceneFlash = 1.0f;
                }
                SetScreenClearColorPacket(255, 255, 255, FastFloatToInt(g_SceneFlash * 128.0f));
            }
            if (ScreenColorEffectEnabled && ScreenColorEffectNow) {
                DrawScreenEffect();
            }
        }
        printf_stub3("screen overlays", 10);
    }

    // Light and patch next frame's packets while VU1 draws this one.
    VU0_loadMicroProgram(LightVU0Program);
    FlushCache(0);
    PerfLoad = FastIntToFloat(*T1_COUNT) / (videoModePal ? 11520.0f : 9600.0f);

    VU1_syncChain(2);
    printf_stub2("", 17);
    if (RenderFlags & RENDER_TFRAGS) {
        if (drawConfig.tfrag) {
            LightTfrags(TfragSprStash);
            PatchTfragGifs();
        }
        printf_stub2("tfrag patch-light", 2);
    }

    VU1_syncChain(4);
    printf_stub2("", 17);
    if (RenderFlags & RENDER_TIES) {
        if (drawConfig.tie) {
            if (videoModePal) {
                RefreshTieLights();
                UpdateTieTextures();
            } else {
                LightTies(TieSprStash);
                PatchTieGifs();
            }
        }
        printf_stub2("tie patch-light", 5);
    }

    VU1_syncChain(8);
    printf_stub2("", 17);
    if (RenderFlags & RENDER_SHRUBS) {
        if (drawConfig.shrub) {
            LightShrubs(ShrubSprStash);
            PatchShrubGifs();
        }
        printf_stub2("shrub patch-light", 7);
    }

    VU1_syncChain(0x10);
    printf_stub2("", 17);
    if (RenderFlags & RENDER_MOBYS) {
        if (drawConfig.mobys) {
            PatchMobyGifs();
        }
        printf_stub2("moby patch", 3);
    }

    UpdateFog();
    OcclMode = 0;
}




void SetupDefaultDraw(void)
{
    if (!CutscenePlaying && !Hero.outOfBounds) {
        RenderFlags = (RENDER_SKY | RENDER_TFRAGS | RENDER_TIES | RENDER_SHRUBS | RENDER_MOBYS | RENDER_EFFECTS | RENDER_SCREEN_OVERLAYS | RENDER_HUD | RENDER_DEBUG);
        if (gameMode == GAME_MODE_PAUSE)
            RenderFlags = (RENDER_SKY | RENDER_TFRAGS | RENDER_TIES | RENDER_SHRUBS | RENDER_MOBYS | RENDER_EFFECTS | RENDER_SCREEN_OVERLAYS);
        DefaultDraw();
    }
}

extern int CutscenePlaying;
void DefaultDraw(void);

void SetupDefaultDrawMovie(int black)
{
    if (!CutscenePlaying) {
        ClearDrawBufferLarge(black);
        RenderFlags = RENDER_SKY | RENDER_TFRAGS | RENDER_TIES | RENDER_SHRUBS | RENDER_MOBYS | RENDER_EFFECTS | RENDER_SCREEN_OVERLAYS;
        DefaultDraw();
    }
}

void FrontEnd_DrawMenu(int mode);

void SetupDefaultDrawFreeze(void)
{
    if (CutscenePlaying)
        return;

    if (GetLastFreezeDialogType() == 0) {
        ((void (*)(void))ClearDrawBufferLarge)(); // retail passes no argument
        RenderFlags = RENDER_SKY | RENDER_TFRAGS | RENDER_TIES | RENDER_SHRUBS | RENDER_MOBYS | RENDER_EFFECTS | RENDER_SCREEN_OVERLAYS | RENDER_HUD | RENDER_DEBUG;
        DefaultDraw();
    }

    else if (GetLastFreezeDialogType() == 3)
        FrontEnd_DrawMenu(1);

    SetScreenClearColorPacket(0, 0, 0, 0x40);
    DrawDialogText();
}

extern int CutscenePlaying;

void CallDrawOverlayIfNoCutscene(void)
{
    if (!CutscenePlaying)
        FrontEnd_DrawMenu(0);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", DrawFrameEnd);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", FlipAndExploreTimersVU1);

extern DmaTag *GifStartMarker;
extern DmaTag *GifEndMarker;

void FinalizeVU1FramePacketChain(void)
{
    GifEndMarker = vu1_bufPtr.tag++;

    VU1_CURSOR(GifStartMarker).tag->tag = DMA_TAG_NEXT;
    VU1_CURSOR(GifStartMarker).tag->addr = (unsigned int)vu1_bufPtr.tag;
    VU1_CURSOR(GifStartMarker).tag->vif0 = 0;
    VU1_CURSOR(GifStartMarker).tag->vif1 = 0;

    if (drawConfig.gif_texture_paging != 0) {
        BuildGifTextureDma();
        VU1_texFlush();
    }

    vu1_bufPtr.tag->tag = DMA_TAG_NEXT;
    vu1_bufPtr.tag->addr = (unsigned int)(VU1_CURSOR(GifStartMarker).tag + 1);
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = 0;
    vu1_bufPtr.tag++;

    VU1_CURSOR(GifEndMarker).tag->tag = DMA_TAG_NEXT;
    VU1_CURSOR(GifEndMarker).tag->addr = (unsigned int)vu1_bufPtr.tag;
    VU1_CURSOR(GifEndMarker).tag->vif0 = 0;
    VU1_CURSOR(GifEndMarker).tag->vif1 = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", FontSet);

extern int MobyFnListCnt;
extern DrawMobyCallback MobyFnList[];
extern MobyInstance *MobyFnListArgs[];

void RegisterMobyDraw(DrawMobyCallback draw, MobyInstance *moby)
{
    int slot = MobyFnListCnt;

    if (slot < DRAW_CALLBACK_LIMIT) {
        MobyFnList[slot] = draw;
        MobyFnListArgs[slot] = moby;
        MobyFnListCnt = slot + 1;
    }
}

void ExecuteRegisteredMobyFuncs(void)
{
    for (int callback = 0; callback < MobyFnListCnt; callback++)
        MobyFnList[callback](MobyFnListArgs[callback]);
}

void ExecutePreDraws(void)
{
    for (int callback = 0; callback < PreDrawCnt; callback++)
        PreDrawCallbacks[callback](PreDrawArgs[callback]);
}

void ExecutePostPreDraws(void)
{
    for (int callback = 0; callback < PostPreDrawCnt; callback++)
        PostPreDrawCallbacks[callback](PostPreDrawArgs[callback]);
}

extern int PostDrawCnt;
extern DrawMobyCallback PostDrawCallbacks[];
extern MobyInstance *PostDrawArgs[];

void RegisterPostDraw(DrawMobyCallback draw, MobyInstance *moby)
{
    int slot = PostDrawCnt;

    if (slot < DRAW_CALLBACK_LIMIT) {
        PostDrawCallbacks[slot] = draw;
        PostDrawArgs[slot] = moby;
        PostDrawCnt = slot + 1;
    }
}

void ExecutePostDraws(void)
{
    for (int callback = 0; callback < PostDrawCnt; callback++)
        PostDrawCallbacks[callback](PostDrawArgs[callback]);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", DrawLameShadows);

void FadeToBlack(int frames)
{
    int i;

    VU1_syncChain(1);
    sceGsSyncV(0);
    gsFrame++;
    VU1_initChain();

    for (i = frames - 1; i >= 0; i--) {
        PutDrawBufferLarge();
        ((void (*)(void))ClearDrawBufferLarge)(); // retail passes no argument
        SetScreenClearColorPacket(0, 0, 0, 0x80);
        PutDrawBufferSmall();
        VU1_addGSregister(GS_REG_RGBAQ, (unsigned long long)(0x80 - i * 0x80 / (i + 1)) << 24);

        vu1_bufPtr.tag->tag = DMA_TAG_REF | GIF_CLEAR_FRAME_BUF_QWC;
        vu1_bufPtr.tag->addr = (unsigned int)gif_clear_frame_buf;
        vu1_bufPtr.tag->vif0 = 0;
        vu1_bufPtr.tag->vif1 = VIF_DIRECT | GIF_CLEAR_FRAME_BUF_QWC;
        vu1_bufPtr.tag++;

        VU1_syncChain(1);
        sceGsSyncV(0);
        gsFrame++;
        VU1_sendChain();
        VU1_swapChain();
    }

    VU1_syncChain(1);
    sceGsSyncV(0);
    gsFrame++;
    VU1_initChain();
    PutDrawBufferLarge();
    ((void (*)(void))ClearDrawBufferLarge)(); // retail passes no argument
}

void Draw_FlushAndPresent(void *destination)
{
    VU1_syncChain(1);
    sceGsSyncV(0);
    gsFrame++;
    VU1_initChain();
    StashGSMem(destination, GSmemDraw, Scrn.paramY << 11);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", DrawSubtitles);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", UpdateLetterBox);

void DrawScreenEffect(void)
{
    int line = 0;
    short height = aaBuff.drawH;
    unsigned long alpha = ScreenColorEffectNow->alpha;
    if (alpha != 0)
        VU1_addGSregister(0x42, alpha & 0xFF000000FFUL);

    unsigned int color = ScreenColorEffectNow->color;
    if (color & 0xFF000000)
        DrawRectOverlay(0, height, 0, aaBuff.drawW, color);

    if (height > 0) {
        unsigned long mask = 0xFF000000FFUL;
        do {
            unsigned long firstAlpha = ScreenColorEffectNow->stripes[0].alpha;
            if (firstAlpha != 0)
                VU1_addGSregister(0x42, firstAlpha & mask);

            unsigned int firstColor = ScreenColorEffectNow->stripes[0].color;
            if (firstColor & 0xFF000000)
                DrawRectOverlay(line,
                                line + ScreenColorEffectNow->stripes[0].height < height - 1 ? line + ScreenColorEffectNow->stripes[0].height : height - 1,
                                0,
                                aaBuff.drawW,
                                firstColor);

            line += ScreenColorEffectNow->stripes[0].height;
            unsigned long secondAlpha = ScreenColorEffectNow->stripes[1].alpha;
            if (secondAlpha != 0)
                VU1_addGSregister(0x42, secondAlpha & mask);

            unsigned int secondColor = ScreenColorEffectNow->stripes[1].color;
            if (secondColor & 0xFF000000)
                DrawRectOverlay(line,
                                line + ScreenColorEffectNow->stripes[1].height < height - 1 ? line + ScreenColorEffectNow->stripes[1].height : height - 1,
                                0,
                                aaBuff.drawW,
                                secondColor);

            line += ScreenColorEffectNow->stripes[1].height;
        } while (line < height);
    }
}

void DrawScreenInsertEffect(ScreenInsertEffect *effect)
{
    if (effect->alpha)
        VU1_addGSregister(0x42, effect->alpha & 0xFF000000FFUL);

    if (effect->color & 0xFF000000) {
        VU1_addGSregister(0x4E, (GSmemZbuf >> 13) | 0x01000000 | (0x8000UL << 17));
        DrawRectOverlay(0, aaBuff.drawH, 0, aaBuff.drawW, effect->color);
        VU1_addGSregister(0x4E, (GSmemZbuf >> 13) | 0x01000000);
    }

    if (effect->alpha)
        VU1_addGSregister(0x42, (0x8000UL << 24) | 0x44);
}

void SetScreenClearColorPacket(int red, int green, int blue, int alpha)
{
    VU1_addGSregister(1, (unsigned long)red | ((unsigned long)green << 8) | ((unsigned long)blue << 16) | ((unsigned long)alpha << 24));
    VU1_CHAIN_WORD(0) = 0x30000014;
    VU1_CHAIN_WORD(4) = (unsigned int)gif_clear_screen;
    VU1_CHAIN_WORD(8) = 0;
    VU1_CHAIN_WORD(12) = 0x50000014;
    vu1_bufPtr.words += 4;
}

void DrawRectOverlay(int top, int bottom, int left, int right, unsigned long color)
{
    vu1_bufPtr.words[0] = DMA_TAG_CNT | 5;
    vu1_bufPtr.words[1] = 0;
    vu1_bufPtr.words[2] = 0;
    vu1_bufPtr.words[3] = VIF_DIRECT | 5;
    {
        unsigned int *packet = vu1_bufPtr.words;
        vu1_bufPtr.words = packet + 4;
        CopyVec4Inline((Vec4 *)vu1_bufPtr.words, (Vec4 *)DrawOverlayStateTag);
        *(short *)(packet + 4) = 0x8001;
    }
    {
        unsigned int *packet = vu1_bufPtr.words;
        long *payload;
        vu1_bufPtr.words = packet + 4;
        payload = (long *)vu1_bufPtr.words;
        payload[0] = 0x144;
        payload[1] = color;
    }
    {
        unsigned int *packet = vu1_bufPtr.words;
        vu1_bufPtr.words = packet + 4;
        CopyVec4Inline((Vec4 *)vu1_bufPtr.words, (Vec4 *)DrawOverlayVertexTag);
        *(short *)(packet + 4) = 0x8004;
    }
    {
        unsigned int *packet = vu1_bufPtr.words;
        long *payload;
        vu1_bufPtr.words = packet + 4;
        payload = (long *)vu1_bufPtr.words;
        payload[0] = (left * 16 + Scrn.minX - 8) | ((long)(top * 16 + Scrn.minY - 8) << 16) | ((long)0xFFFFF0 << 32);
        payload[1] = (right * 16 + Scrn.minX - 8) | ((long)(top * 16 + Scrn.minY - 8) << 16) | ((long)0xFFFFF0 << 32);
        payload[2] = (left * 16 + Scrn.minX - 8) | ((long)(bottom * 16 + Scrn.minY - 8) << 16) | ((long)0xFFFFF0 << 32);
        payload[3] = (right * 16 + Scrn.minX - 8) | ((long)(bottom * 16 + Scrn.minY - 8) << 16) | ((long)0xFFFFF0 << 32);
    }
    vu1_bufPtr.words = (unsigned int *)((char *)vu1_bufPtr.words + 0x20);
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", func_0021BE88);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", DrawSprite);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", DrawSpriteF);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", DrawSpriteFont);

void Sprite_DrawRotated(float centerX, float centerY, float quadWidth, float quadHeight, float angle, int textureWidth, int textureHeight, long textureTex0, long zAndFog, int color, unsigned char flipU, unsigned char flipV, float pivotU, float pivotV)
{
    Vec4 verticalEdge;
    Vec4 horizontalEdge;
    Vec4 center;
    Vec4 temporary;
    Vec4 topLeft;
    Vec4 topRight;
    Vec4 bottomLeft;
    Vec4 bottomRight;
    DmaTag *tag;
    unsigned long *packetWords;
    int textureLeft;
    int textureRight;
    int textureTop;
    int textureBottom;
    float inversePivotU;
    float inversePivotV;

    if (flipU != 0) {
        textureLeft = ((unsigned int)textureWidth << 4);
        textureRight = 0x10;
    } else {
        textureRight = ((unsigned int)textureWidth << 4);
        textureLeft = 0x10;
    }
    if (flipV != 0) {
        textureTop = ((unsigned int)textureHeight << 20);
        textureBottom = 0x100000;
    } else {
        textureBottom = ((unsigned int)textureHeight << 20);
        textureTop = 0x100000;
    }
    center.x = centerX;
    center.y = centerY;
    inversePivotV = 1.0f - pivotV;
    verticalEdge.x = quadHeight * FastAngleCosF(angle);
    verticalEdge.y = quadHeight * FastAngleSinF(angle);
    horizontalEdge.x = quadWidth * FastAngleSinF(angle);
    horizontalEdge.y = -quadWidth * FastAngleCosF(angle);
    inversePivotU = 1.0f - pivotU;
    FastVec3Scale(&temporary, &verticalEdge, inversePivotV);
    FastVec3Add(&topLeft, &center, &temporary);
    FastVec3Scale(&temporary, &horizontalEdge, inversePivotU);
    FastSubVec3(&topLeft, &topLeft, &temporary);
    FastVec3Scale(&temporary, &verticalEdge, inversePivotV);
    FastVec3Add(&topRight, &center, &temporary);
    FastVec3Scale(&temporary, &horizontalEdge, pivotU);
    FastVec3Add(&topRight, &topRight, &temporary);
    FastVec3Scale(&temporary, &verticalEdge, pivotV);
    FastSubVec3(&bottomLeft, &center, &temporary);
    FastVec3Scale(&temporary, &horizontalEdge, inversePivotU);
    FastSubVec3(&bottomLeft, &bottomLeft, &temporary);
    FastVec3Scale(&temporary, &verticalEdge, pivotV);
    FastSubVec3(&bottomRight, &center, &temporary);
    FastVec3Scale(&temporary, &horizontalEdge, pivotU);
    FastVec3Add(&bottomRight, &bottomRight, &temporary);
    vu1_bufPtr.tag->tag = 0x10000007;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = 0x50000007;
    tag = vu1_bufPtr.tag;
    packetWords = (unsigned long *)(tag + 1);
    vu1_bufPtr.tag = tag + 1;
    packetWords[0] = 0xB400000000008001;
    packetWords[1] = 0x53535353106;
    packetWords[2] = textureTex0;
    packetWords[3] = 0x154;
    packetWords[4] = color;
    packetWords[5] = textureLeft | textureTop;
    packetWords[6] = (FastFloatToInt(topLeft.x * 16.0f) + Scrn.minX - 8) | ((unsigned long)(FastFloatToInt(topLeft.y * 16.0f) + Scrn.minY - 8) << 16) | ((unsigned long)zAndFog << 32);
    packetWords[7] = textureRight | textureTop;
    packetWords[8] = (FastFloatToInt(topRight.x * 16.0f) + Scrn.minX - 8) | ((unsigned long)(FastFloatToInt(topRight.y * 16.0f) + Scrn.minY - 8) << 16) | ((unsigned long)zAndFog << 32);
    packetWords[9] = textureLeft | textureBottom;
    packetWords[10] = (FastFloatToInt(bottomLeft.x * 16.0f) + Scrn.minX - 8) | ((unsigned long)(FastFloatToInt(bottomLeft.y * 16.0f) + Scrn.minY - 8) << 16) | ((unsigned long)zAndFog << 32);
    packetWords[11] = textureRight | textureBottom;
    packetWords[12] = (FastFloatToInt(bottomRight.x * 16.0f) + Scrn.minX - 8) | ((unsigned long)(FastFloatToInt(bottomRight.y * 16.0f) + Scrn.minY - 8) << 16) | ((unsigned long)zAndFog << 32);
    packetWords[13] = 0;
    vu1_bufPtr.tag = (DmaTag *)((unsigned char *)vu1_bufPtr.tag + 0x70);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", func_0021C950);

// Draws the darkened text box backdrop: the full rectangle and a stepped edge on both sides.
void DrawTextShadow(int top, int bottom, int left, int right, int alpha)
{
    int color = (alpha << 24) | 0x40404;

    int topIn = top + 1;
    int leftOut = left - 2;
    DrawRectOverlay(top, bottom, left, right, color);

    int topOut = top + 2;
    int bottomIn = bottom - 1;
    int leftTop = left - 3;
    DrawRectOverlay(topIn, bottomIn, leftOut, left, color);

    int bottomOut = bottom - 2;
    DrawRectOverlay(topOut, bottomOut, leftTop, leftOut, color);

    top += 4;
    bottom -= 4;
    DrawRectOverlay(top, bottom, left - 4, leftTop, color);

    int rightOut = right + 2;
    int rightTop = right + 3;
    DrawRectOverlay(topIn, bottomIn, right, rightOut, color);
    DrawRectOverlay(topOut, bottomOut, rightOut, rightTop, color);
    DrawRectOverlay(top, bottom, rightTop, right + 4, color);
}

void DrawRoundedRect(int top, int bottom, int left, int right, int color)
{
    int fill = (color & 0xFF000000) | 4;
    DrawRectOverlay(top, bottom, left, right, fill);
    DrawRectOverlay(top - 1, top + 1, left + 3, right + 5, color);
    DrawRectOverlay(top - 3, top - 5, left - 1, right - 3, color);
    DrawRectOverlay(top - 5, bottom - 3, left - 1, left + 1, color);
    DrawRectOverlay(top + 3, bottom + 1, left - 3, left - 5, color);
    DrawRectOverlay(bottom - 1, bottom + 1, left - 3, right - 3, color);
    DrawRectOverlay(bottom + 3, bottom + 5, left + 3, right + 1, color);
    DrawRectOverlay(top + 3, bottom + 3, right - 1, right + 1, color);
    DrawRectOverlay(top + 1, bottom - 3, right + 3, right + 5, color);
}

extern int FontColorsEnabled;

void EnableFontColors(void)
{
    FontColorsEnabled = 1;
}

void DisableFontColors(void)
{
    FontColorsEnabled = 0;
}



int FontLenWithTable(char *text, int length, unsigned char *metrics)
{
    const fontLetter *glyphs = (const fontLetter *)metrics;
    int total = 0;
    int index = 0;
    if (length != 0 && *(unsigned char *)text != 0) {
        unsigned char *cursor = (unsigned char *)text;
        do {
            int code = *cursor++;
            int spacing = glyphs[code].spacing;
            if (spacing)
                total += spacing;
            index++;
        } while (index != length && *cursor != 0);
    }
    return total;
}

int FontLenWithTable(char *text, int length, unsigned char *metrics);
extern unsigned char FontNormalMetrics[];

int FontLen(char *s, int len)
{
    return FontLenWithTable(s, len, FontNormalMetrics);
}

extern unsigned char FontSmallMetrics[];

int FontLenSmall(char *text, int length)
{
    return FontLenWithTable(text, length, FontSmallMetrics);
}

extern unsigned char FontLargeMetrics[];

int FontLenLarge(char *text, int length)
{
    return FontLenWithTable(text, length, FontLargeMetrics);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", FontPrint);

void FontPrint(int x, int y, unsigned long rgba, char *text, int length, unsigned long tex0, unsigned char *metrics);

void FontPrintMediumLeft(int x, int y, unsigned long rgba, char *text, int length)
{
    unsigned long tex0 = FontSet(FONT_MEDIUM);
    FontPrint(x, y, rgba, text, length, tex0, FontNormalMetrics);
}

void FontPrintSmallLeft(int x, int y, unsigned long rgba, char *text, int length)
{
    unsigned long tex0 = FontSet(FONT_SMALL);
    FontPrint(x, y, rgba, text, length, tex0, FontSmallMetrics);
}

void FontPrintLarge(int x, int y, unsigned long rgba, char *text, int length)
{
    unsigned long tex0 = FontSet(FONT_LARGE);
    FontPrint(x, y, rgba, text, length, tex0, FontLargeMetrics);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", FontPrintWindowLine);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", func_0021D3E0);

void FontPrintMediumRight(int x, int y, unsigned long rgba, char *text, int length)
{
    x -= (FontLen(text, length));
    unsigned long tex0 = FontSet(FONT_MEDIUM);

    FontPrint(x, y, rgba, text, length, tex0, FontNormalMetrics);
}

void FontPrintSmallRight(int x, int y, unsigned long rgba, char *text, int length)
{
    x -= (FontLenSmall(text, length));
    unsigned long tex0 = FontSet(FONT_SMALL);

    FontPrint(x, y, rgba, text, length, tex0, FontSmallMetrics);
}

void FontPrintLargeRight(int x, int y, unsigned long rgba, char *text, int length)
{
    x -= (FontLenLarge(text, length));
    unsigned long tex0 = FontSet(FONT_LARGE);

    FontPrint(x, y, rgba, text, length, tex0, FontLargeMetrics);
}

int FontPrintCenter(int xpos, int ypos, unsigned long rgba, char *s, int len)
{
    xpos -= (FontLen(s, len) >> 1);
    unsigned long tex0 = FontSet(FONT_MEDIUM);

    FontPrint(xpos, ypos, rgba, s, len, tex0, FontNormalMetrics);
    return xpos;
}

int FontPrintCenterSmall(int xpos, int ypos, unsigned long rgba, char *s, int len)
{
    xpos -= (FontLenSmall(s, len) >> 1);
    unsigned long tex0 = FontSet(FONT_SMALL);

    FontPrint(xpos, ypos, rgba, s, len, tex0, FontSmallMetrics);
    return xpos;
}

int FontPrintCenterLarge(int x, int y, unsigned long rgba, char *text, int length)
{
    x -= (FontLenLarge(text, length) >> 1);
    unsigned long tex0 = FontSet(FONT_LARGE);

    FontPrint(x, y, rgba, text, length, tex0, FontLargeMetrics);
    return x;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", FontPrintWrapped);

int FontPrintWrapped(int x, int y, unsigned long rgba, char *text, int length, int width, int spacing, unsigned long tex0, unsigned char *metrics);

int FontPrintWrappedSmall(int x, int y, unsigned long rgba, char *text, int length, int width, int spacing)
{
    unsigned long tex0 = FontSet(FONT_SMALL);
    return FontPrintWrapped(x, y, rgba, text, length, width, spacing, tex0, FontSmallMetrics);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", func_0021DB28);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", FontPrintWindow);

void FontPrintWindowMedium(FontWindow *window, unsigned long rgba, char *text, int length)
{
    unsigned long tex0 = FontSet(FONT_MEDIUM);
    FontPrintWindow(window, rgba, text, length, tex0, FontNormalMetrics);
}

void FontPrintWindowSmall(FontWindow *window, unsigned long rgba, char *s, int len)
{
    unsigned long tex0 = FontSet(FONT_SMALL);
    FontPrintWindow(window, rgba, s, len, tex0, FontSmallMetrics);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", func_0021E118);

void SetFontWindow(FontWindow *window, int winTop, int winBot, int winLeft, int winRight, int textX, int textY, int lineSpacing, int flags)
{
    window->win_top = winTop;
    window->win_bot = winBot;
    window->win_left = winLeft;
    window->win_right = winRight;
    window->text_x = textX;
    window->text_y = textY;
    window->line_spacing = lineSpacing;
    window->flags = flags;

    window->max_width = 0;
    window->max_height = 0;
    window->sub_pixel_x = 0;
    window->sub_pixel_y = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", DrawScreenCopyToVU1);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", SetupVU1WorldDraw);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", BeginAuxDrawMode);

void EndAuxDrawMode(void)
{
    PutDrawBufferLarge();
    InitViewContext();
    UpdateViewContext();
}

void DrawWorldEffectsPass(void)
{
    if (EffectTableCnt) {
        VU1_addGSregister(8, 5);
        VU1_addGSregister(0x14, 0x61);
        VU1_addGSregister(0x47, 0x513F1);
        VU1_addGSregister(0x4A, 1);
        FastDrawCulledSet();
        WorldEffectDepthBias = -0.04f;
        SetupVU1WorldDraw();
        FastDrawMesh_VU();
        WorldEffectDepthBias = 0.0f;
        VU1_addGSregister(0x4A, 0);
    }
}

void InitAlphaPal(void)
{
    for (int alpha = 0; alpha < 256; alpha++) {
        int slot = alpha & 0xe7;
        if (alpha & 8)
            slot |= 16;
        if (alpha & 16)
            slot |= 8;
        AlphaPalette[slot] = (alpha >> 1) << 24;
    }
}

void FontPrintCenterScaled(int x, int y, int alignment, float scale, float alpha, char *text)
{
    int width = FontLen(text, -1) * scale;
    int left = x;
    int right = left;
    switch (alignment) {
    case 0:
        left -= width >> 1;
        right = x + (width >> 1);
        break;

    case 1:
        left -= width;
        break;

    case -1:
        right = left + width;
        break;
    }

    Hud_DrawTextBoxFrame(left - 0x20, y - 0xE, right - left + 0x40, 0x1C, FastFloatToInt(scale * 112.0f));
    DisableFontColors();
    unsigned int shadow = (int)(alpha * 128.0f) << 24;
    int color = shadow + 0xE0E0E0;
    FontPrintMediumLeft(left + 1, y - 7, shadow, text, -1);
    FontPrintMediumLeft(left, y - 8, color, text, -1);
    EnableFontColors();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/draw", DrawTimedHelpMsg);

// The rest of draw.cpp's small data. Defined last so every function above reaches it the way retail
// does (lui, or $gp only where the compiler fills a delay slot).
int RenderFlags = 0;
int gsFrame = 0;
float screenFade = 0.0f;
float g_SceneFlash = 0.0f;
int DrawSdata15F404 = 0;
int DrawSdata15F408 = 0;
int DrawSdata15F40C = 0;
DmaTag *GifStartMarker = 0;
DmaTag *GifEndMarker = 0;
int GifLoadCnt = 0;
int EffectTexCnt = 0;
int EffectTextureData = 0;
int MobyFnListCnt = 0;
int PostDrawCnt = 0;
int PreDrawCnt = 0;
int PostPreDrawCnt = 0;
int LameShadowCount = 0;
int EffectTableCnt = 0;
int *EffectTableEntries = 0;
int *EffectTableOffsets = 0;
unsigned char level_FogR = 0;
unsigned char level_FogG = 0;
unsigned char level_FogB = 0;
float level_FogNearDist = 0.0f;
float level_FogFarDist = 0.0f;
float level_FogNearIntensity = 0.0f;
float level_FogFarIntensity = 0.0f;
int DrawSdata15F458 = 0;
int FontColorsEnabled = 0;
int DrawSdata15F460 = 0;
