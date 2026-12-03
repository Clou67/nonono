#ifndef FRAMEBUF_H
#define FRAMEBUF_H

#include "stdint.h"

#include "gsregs.h"

#include "sce.h"
#include "vuchain.h"

// Full-screen anti-aliasing buffer: display and draw environments plus the sizes they were built from (DL fsAABuff).
struct fsAABuff {
    sceGsDispEnv disp;
    sceGifTag giftagDrawLarge;
    sceGsDrawEnv1 drawLarge;
    sceGifTag giftagDrawSmall;
    sceGsDrawEnv1 drawSmall;
    int16_t drawW;
    int16_t drawH;
    int16_t drawPSM;
    int16_t drawFBP;
    int16_t dispW;
    int16_t dispH;
    int16_t dispPSM;
    int16_t dispFBP;
    int16_t auxW;
    int16_t auxH;
    int16_t auxPSM;
    int16_t auxFBP;
    int16_t dispOfsX;
    int16_t dispOfsY;
    int16_t zPSM;
    int16_t zFBP;
    int32_t update_context;
};

// GS memory addresses. DL keeps these in a GSMEM struct, but RC1 addresses
// each one as a separate global.
extern int32_t GSmemDisplay;
extern int32_t GSmemDraw;
extern int32_t GSmemZbuf;
// Start of free GS memory after the frame and depth buffers.
extern int32_t GSmemBase;
extern fsAABuff aaBuff;
extern fsAABuff *pAAbuff;

// One 128-bit DMA/GIF quadword, as DL types it.
typedef int32_t qword[4];

// The low and high 64-bit halves of a quadword.
#define QWORD_LO(q) (*(uint64_t *)&(q)[0])
#define QWORD_HI(q) (*(uint64_t *)&(q)[2])

// GIF packets for the AA passes (qword counts are in the DMA tags that send them).
extern qword aaBlurRegs[];
extern qword aaDisplayRegs[];
extern qword aaMovieDisplayRegs[];
extern qword aaClearRegs[];
extern qword gif_clear_screen[];
extern qword gif_clear_frame_buf[];

#define AA_BLUR_REGS_QWC 0x26
#define AA_DISPLAY_REGS_QWC 0x29
#define AA_CLEAR_REGS_QWC 0x15
#define GIF_CLEAR_FRAME_BUF_QWC 0x14
#define AA_DRAW_ENV_QWC 9

// Quadword of the clear packet holding the RGBAQ register (data in the high half).
#define AA_CLEAR_REGS_RGBAQ 3

#define EE_PHYSICAL_ADDRESS_MASK 0x0FFFFFFF

#define VIF_FLUSHA 0x13000000

// TEX0 for the aux render target set up by SetMovieDrawSmallVIFChain.
extern uint64_t AuxBufferTex0;

void FastMemSetZero(void *destination, int32_t size);

void SetupFS_AA_buffer(int32_t bx, int32_t by, int32_t sx, int32_t sy, int32_t ofx, int32_t ofy);
void DrawLineList(int32_t width, int32_t height);
void SetBackgroundColor(int32_t r, int32_t g, int32_t b);
void PutDispBuffer(void);
void PutDrawBufferLarge(void);
void ClearDrawBufferLarge(int32_t black);
void PutDrawBufferSmall(void);
void AA_BlurPass(void);
void AA_DisplayPass(int32_t opaque);
void SetMovieDrawSmallVIFChain(int32_t widthLog2, int32_t heightLog2, int32_t gsAddress);
void DrawFilledRectGS(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t width, int32_t height, uint32_t color);

#endif
