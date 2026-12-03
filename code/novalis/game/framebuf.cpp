#include "stdint.h"
#include "common.h"
#include "framebuf.h"

void SetupFS_AA_buffer(int32_t bx, int32_t by, int32_t sx, int32_t sy, int32_t ofx, int32_t ofy)
{
    qword *regs;

    pAAbuff = &aaBuff;
    aaBuff.drawW = bx;
    aaBuff.drawH = by;
    aaBuff.dispW = sx;
    aaBuff.dispH = sy;
    aaBuff.dispOfsX = ofx;
    aaBuff.dispOfsY = ofy;
    aaBuff.update_context = 0;
    aaBuff.dispPSM = 0;
    aaBuff.drawPSM = 0;
    aaBuff.auxPSM = 0;
    aaBuff.zPSM = 0x31;
    aaBuff.dispFBP = GSmemDisplay >> 13;
    aaBuff.drawFBP = GSmemDraw >> 13;
    aaBuff.zFBP = GSmemZbuf >> 13;

    sceGsSetDefDispEnv(&aaBuff.disp, 0, sx, sy, ofx, ofy);
    pAAbuff->disp.dispfb.FBP = aaBuff.dispFBP;

    sceGsSetDefDrawEnv(&pAAbuff->drawLarge, aaBuff.drawPSM, aaBuff.drawW, aaBuff.drawH, 3, aaBuff.zPSM);
    pAAbuff->drawLarge.frame1.FBP = aaBuff.drawFBP;
    *(uint64_t *)&pAAbuff->drawLarge.zbuf1 = SCE_GS_SET_ZBUF(aaBuff.zFBP, aaBuff.zPSM & 0xF, 0);
    *(u_long128 *)&pAAbuff->giftagDrawLarge = 0;
    pAAbuff->giftagDrawLarge.NLOOP = 8;
    pAAbuff->giftagDrawLarge.EOP = 1;
    pAAbuff->giftagDrawLarge.NREG = 1;
    pAAbuff->giftagDrawLarge.REGS0 = GIF_REG_AD;

    sceGsSetDefDrawEnv(&pAAbuff->drawSmall, aaBuff.dispPSM, aaBuff.dispW, aaBuff.dispH, 0, 0);
    pAAbuff->drawSmall.frame1.FBP = aaBuff.dispFBP;
    *(uint64_t *)&pAAbuff->drawSmall.zbuf1 = 1UL << 32;
    *(u_long128 *)&pAAbuff->giftagDrawSmall = 0;
    pAAbuff->giftagDrawSmall.NLOOP = 8;
    pAAbuff->giftagDrawSmall.EOP = 1;
    pAAbuff->giftagDrawSmall.NREG = 1;
    pAAbuff->giftagDrawSmall.REGS0 = GIF_REG_AD;

    regs = aaDisplayRegs;
    QWORD_LO(regs[0]) = 0x408B400000000001UL;
    QWORD_HI(regs[0]) = 0xEEEE;
    QWORD_LO(regs[1]) = 0x30000;
    QWORD_HI(regs[1]) = 0x47;
    QWORD_LO(regs[2]) = 5;
    QWORD_HI(regs[2]) = 8;
    QWORD_LO(regs[3]) = 0x100000261UL;
    QWORD_HI(regs[3]) = 0x14;
    QWORD_LO(regs[4]) = ((int64_t)pAAbuff->drawFBP << 5) | ((uint64_t)((pAAbuff->drawW >> 6) & 0x3F) << 14) | ((int64_t)pAAbuff->drawPSM << 20) | 0xEA8000000UL;
    QWORD_HI(regs[4]) = 6;
    QWORD_LO(regs[5]) = 0x4400000000008010UL;
    QWORD_HI(regs[5]) = 0x5353;

    uint64_t *displayStrip;
    int32_t column;

    for (column = 0, displayStrip = (uint64_t *)&regs[6]; column < 16; column++) {
        *displayStrip++ = column * pAAbuff->drawW;
        *displayStrip++ = (column * pAAbuff->dispW + (0x8000 - pAAbuff->dispW * 8)) | ((int64_t)(0x7FF8 - pAAbuff->dispH * 8) << 16);
        *displayStrip++ = (column + 1) * pAAbuff->drawW | ((int64_t)pAAbuff->drawH << 20);
        *displayStrip++ = ((column + 1) * pAAbuff->dispW + (0x8000 - pAAbuff->dispW * 8)) | ((int64_t)(pAAbuff->dispH * 8 + 0x7FF8) << 16);
    }

    QWORD_LO(regs[38]) = 0x4400000000008001UL;
    QWORD_HI(regs[38]) = 0x4410;
    QWORD_LO(regs[39]) = 0x181;
    QWORD_HI(regs[39]) = 0x80000000UL;
    QWORD_LO(regs[40]) = 0x6FF8 | ((int64_t)(0x7FF8 - pAAbuff->dispH * 8) << 16);
    QWORD_HI(regs[40]) = 0x6FF8 | ((int64_t)(pAAbuff->dispH * 8 + 0x7FF8) << 16);

    regs = aaMovieDisplayRegs;
    QWORD_LO(regs[0]) = 0x308B400000000001UL;
    QWORD_HI(regs[0]) = 0xEEE;
    QWORD_LO(regs[1]) = 0x30000;
    QWORD_HI(regs[1]) = 0x47;
    QWORD_LO(regs[2]) = 0x100000261UL;
    QWORD_HI(regs[2]) = 0x14;
    QWORD_LO(regs[3]) = ((int64_t)pAAbuff->drawFBP << 5) | ((uint64_t)((pAAbuff->drawW >> 6) & 0x3F) << 14) | ((int64_t)pAAbuff->drawPSM << 20) | 0xEA8000000UL;
    QWORD_HI(regs[3]) = 6;
    QWORD_LO(regs[4]) = 0x4400000000008010UL;
    QWORD_HI(regs[4]) = 0x5353;

    uint64_t *movieStrip = (uint64_t *)&regs[5];

    for (int32_t column = 0; column < 16; column++) {
        *movieStrip++ = column * pAAbuff->drawW;
        *movieStrip++ = (column * 0x200 + 0x6FF8) | ((int64_t)(0x7FF8 - pAAbuff->dispH * 8) << 16);
        *movieStrip++ = (column + 1) * pAAbuff->drawW | 0x1A000000;
        *movieStrip++ = ((column + 1) * 0x200 + 0x6FF8) | ((int64_t)(pAAbuff->dispH * 8 + 0x7FF8) << 16);
    }

    regs = aaBlurRegs;
    QWORD_LO(regs[0]) = 0x408B400000000001UL;
    QWORD_HI(regs[0]) = 0xEEEE;
    QWORD_LO(regs[1]) = 0x30000;
    QWORD_HI(regs[1]) = 0x47;
    QWORD_LO(regs[2]) = 5;
    QWORD_HI(regs[2]) = 8;
    QWORD_LO(regs[3]) = 0x100000261UL;
    QWORD_HI(regs[3]) = 0x14;
    QWORD_LO(regs[4]) = ((int64_t)pAAbuff->drawFBP << 5) | ((uint64_t)((pAAbuff->drawW >> 6) & 0x3F) << 14) | ((int64_t)pAAbuff->drawPSM << 20) | 0xEA8000000UL;
    QWORD_HI(regs[4]) = 6;
    QWORD_LO(regs[5]) = 0x4400000000008010UL;
    QWORD_HI(regs[5]) = 0x5353;

    uint64_t *blurStrip = (uint64_t *)&regs[6];

    for (int32_t column = 0; column < 16; column++) {
        *blurStrip++ = column * 0x200;
        *blurStrip++ = (column * 0x200 + 0x7000) | ((int64_t)(0x8000 - pAAbuff->drawH * 8) << 16);
        *blurStrip++ = ((column + 1) * 0x200) | ((int64_t)pAAbuff->drawH << 20);
        *blurStrip++ = ((column + 1) * 0x200 + 0x7000) | ((int64_t)(pAAbuff->drawH * 8 + 0x7FF0) << 16);
    }

    regs = aaClearRegs;
    QWORD_LO(regs[0]) = 0x1000000000000001UL;
    QWORD_HI(regs[0]) = 0xE;
    QWORD_LO(regs[1]) = 0x30000;
    QWORD_HI(regs[1]) = 0x47;
    QWORD_LO(regs[2]) = 0x2400000000008001UL;
    QWORD_HI(regs[2]) = 0x10;
    QWORD_LO(regs[3]) = 0x106;
    QWORD_HI(regs[3]) = 0x80008000UL;
    QWORD_LO(regs[4]) = 0x2400000000008010UL;
    QWORD_HI(regs[4]) = 0x44;

    uint64_t *clearStrip = (uint64_t *)&regs[5];

    for (int32_t column = 0; column < 16; column++) {
        *clearStrip++ = (column * 0x200 + 0x6FF8) | ((int64_t)(0x7FF8 - pAAbuff->drawH * 8) << 16);
        *clearStrip++ = ((column + 1) * 0x200 + 0x6FF8) | ((int64_t)(pAAbuff->drawH * 8 + 0x7FF8) << 16);
    }

    regs = gif_clear_screen;
    uint64_t *screenStrip = (uint64_t *)&regs[4];

    for (int32_t column = 0; column < 16; column++) {
        *screenStrip++ = (column * 0x200 + 0x6FF8) | ((int64_t)(0x7FF8 - pAAbuff->drawH * 8) << 16);
        *screenStrip++ = ((column + 1) * 0x200 + 0x6FF8) | ((int64_t)(pAAbuff->drawH * 8 + 0x7FF8) << 16);
    }

    regs = gif_clear_frame_buf;
    uint64_t *frameStrip = (uint64_t *)&regs[4];

    for (int32_t column = 0; column < 16; column++) {
        *frameStrip++ = (column * 0x200 + 0x6FF8) | ((int64_t)(0x7FF8 - pAAbuff->dispH * 8) << 16);
        *frameStrip++ = ((column + 1) * 0x200 + 0x6FF8) | ((int64_t)(pAAbuff->dispH * 8 + 0x7FF8) << 16);
    }
}

void SetBackgroundColor(int32_t r, int32_t g, int32_t b)
{
    QWORD_HI(aaClearRegs[AA_CLEAR_REGS_RGBAQ]) = (int64_t)r | ((int64_t)g << 8) | ((int64_t)b << 16) | 0x80000000L;
}

void PutDispBuffer(void)
{
    sceGsPutDispEnv(&pAAbuff->disp);
}

void PutDrawBufferLarge(void)
{
    if (vu1_bufPtr.bytes != 0) {
        VU1_CHAIN_WORD(0) = DMA_TAG_REF | AA_DRAW_ENV_QWC;
        VU1_CHAIN_WORD(4) = (uint32_t)&pAAbuff->giftagDrawLarge & EE_PHYSICAL_ADDRESS_MASK;
        VU1_CHAIN_WORD(8) = 0;
        VU1_CHAIN_WORD(12) = VIF_DIRECT | AA_DRAW_ENV_QWC;

        vu1_bufPtr.bytes += 16;
    } else {
        sceGsPutDrawEnv(&pAAbuff->giftagDrawLarge);
    }
}

void ClearDrawBufferLarge(int32_t black)
{
    if (vu1_bufPtr.bytes != 0) {
        VU1_CHAIN_WORD(0) = DMA_TAG_REF | AA_CLEAR_REGS_QWC;
        VU1_CHAIN_WORD(4) = (uint32_t)aaClearRegs;
        VU1_CHAIN_WORD(8) = 0;
        VU1_CHAIN_WORD(12) = VIF_DIRECT | AA_CLEAR_REGS_QWC;

        vu1_bufPtr.bytes += 16;
    }
}

void PutDrawBufferSmall(void)
{
    VU1_CHAIN_WORD(0) = DMA_TAG_REF | AA_DRAW_ENV_QWC;
    VU1_CHAIN_WORD(4) = (uint32_t)&pAAbuff->giftagDrawSmall & EE_PHYSICAL_ADDRESS_MASK;
    VU1_CHAIN_WORD(8) = 0;
    VU1_CHAIN_WORD(12) = VIF_DIRECT | AA_DRAW_ENV_QWC;

    vu1_bufPtr.bytes += 16;
}

void SetMovieDrawSmallVIFChain(int32_t widthLog2, int32_t heightLog2, int32_t gsAddress)
{
    int32_t bufferWidthLog2 = widthLog2 - 6;
    int64_t *gifTag;
    sceGsDrawEnv1 *drawEnv;
    int64_t *clearSprite;

    if (bufferWidthLog2 <= 0) {
        bufferWidthLog2 = 1;
    }

    aaBuff.auxFBP = gsAddress >> 13;
    aaBuff.auxW = 1 << widthLog2;
    aaBuff.auxH = 1 << heightLog2;
    AuxBufferTex0 = (uint64_t)(gsAddress >> 8) | ((uint64_t)(1 << bufferWidthLog2) << 14) | ((uint64_t)widthLog2 << 26) | ((uint64_t)heightLog2 << 30) | (1UL << 34);

    FastMemSetZero(vu1_bufPtr.words, 0xF0);

    vu1_bufPtr.words[0] = DMA_TAG_CNT | 0xE;
    vu1_bufPtr.words[1] = 0;
    vu1_bufPtr.words[2] = 0;
    vu1_bufPtr.words[3] = VIF_DIRECT | 0xE;
    vu1_bufPtr.words += 4;

    gifTag = (int64_t *)vu1_bufPtr.words;
    gifTag[0] = 0x1000000000000008L;
    gifTag[1] = GIF_REG_AD;
    vu1_bufPtr.words += 4;

    drawEnv = (sceGsDrawEnv1 *)vu1_bufPtr.words;
    sceGsSetDefDrawEnv(drawEnv, aaBuff.auxPSM, aaBuff.auxW, aaBuff.auxH, 3, 0);
    drawEnv->frame1.FBP = aaBuff.auxFBP;
    *(uint64_t *)&drawEnv->zbuf1 = SCE_GS_SET_ZBUF(aaBuff.zFBP, aaBuff.zPSM & 0xF, 0);
    vu1_bufPtr.words += sizeof(sceGsDrawEnv1) / 4;

    clearSprite = (int64_t *)vu1_bufPtr.words;
    clearSprite[0] = 0x1000000000000001L;
    clearSprite[1] = GIF_REG_AD;
    clearSprite[2] = 0x30003;
    clearSprite[3] = 0x47;
    clearSprite[4] = 0x4400000000008001L;
    clearSprite[5] = 0x4410;
    clearSprite[6] = 0x106;
    clearSprite[7] = 0;
    clearSprite[8] = (int64_t)(0x8000 - aaBuff.auxW * 8) | ((int64_t)(0x8000 - aaBuff.auxH * 8) << 16);
    clearSprite[9] = (int64_t)(aaBuff.auxW * 8 + 0x8000) | ((int64_t)(aaBuff.auxH * 8 + 0x7FF0) << 16);
    vu1_bufPtr.words += 0x14;
}

void AA_BlurPass(void)
{
    VU1_CHAIN_WORD(0) = DMA_TAG_REF | AA_BLUR_REGS_QWC;
    VU1_CHAIN_WORD(4) = (uint32_t)aaBlurRegs;
    VU1_CHAIN_WORD(8) = 0;
    VU1_CHAIN_WORD(12) = VIF_DIRECT | AA_BLUR_REGS_QWC;

    vu1_bufPtr.bytes += 16;
}

void AA_DisplayPass(int32_t opaque)
{
    VU1_CHAIN_WORD(0) = DMA_TAG_REF | AA_DISPLAY_REGS_QWC;
    VU1_CHAIN_WORD(4) = (uint32_t)aaDisplayRegs;
    VU1_CHAIN_WORD(8) = 0;
    VU1_CHAIN_WORD(12) = VIF_DIRECT | AA_DISPLAY_REGS_QWC;

    vu1_bufPtr.bytes += 16;
}

void DrawLineList(int32_t width, int32_t height)
{
    DmaTag *tag;
    uint64_t *packet;
    uint64_t *corner;
    int32_t columns;
    int32_t column;
    int32_t zero;
    int32_t left;
    int32_t right;
    uint64_t top;
    uint64_t bottom;

    columns = width / 32;

    VU1_addGSregister(GS_REG_ALPHA_1, 0x800000004AUL);

    vu1_bufPtr.tag->tag = DMA_TAG_CNT | (columns + 5);
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | (columns + 5);

    tag = vu1_bufPtr.tag;
    packet = (uint64_t *)(tag + 1);
    vu1_bufPtr.tag = tag + 1;

    zero = 0;
    packet[zero] = 0x1000000000000001UL;
    packet[1] = GIF_REG_AD;
    packet[2] = 0x32003;
    packet[3] = 0x47;
    packet[4] = 0x2400000000000001UL;
    packet[5] = 0x10;
    packet[6] = 0x146;
    packet[7] = 0x80008080UL;
    packet[8] = (uint64_t)(columns | 0x8000) | 0x2400000000000000UL;
    packet[9] = 0x44;

    column = zero;

    if (columns > zero) {
        top = (int64_t)(0x8000 - height * 8) << 16;
        left = -(width * 8) + 0x8000;
        corner = &packet[10];
        right = -(width * 8) + 0x8200;
        bottom = (int64_t)(height * 8 + 0x7FF0) << 16;

        do {
            *corner++ = left | top;
            *corner++ = right | bottom;
            right += 0x200;
            left += 0x200;
            column++;
        } while (column < columns);
    }

    vu1_bufPtr.bytes += columns * 16 + 0x50;
}

void DrawFilledRectGS(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t width, int32_t height, uint32_t color)
{
    DmaTag *tag;
    uint64_t *packet;
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;

    VU1_addVIFcode(VIF_FLUSHA);
    VU1_addGSregister(GS_REG_ALPHA_1, 0x64);

    vu1_bufPtr.tag->tag = DMA_TAG_CNT | 6;
    vu1_bufPtr.tag->addr = 0;
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = VIF_DIRECT | 6;

    top = y0 << 4;
    bottom = y1 << 4;
    left = x0 << 4;
    right = x1 << 4;

    bottom += 0x8000;
    top += 0x8000;
    right += 0x8000;
    left += 0x8000;

    bottom -= height << 3;
    top -= height << 3;
    right -= width << 3;
    left -= width << 3;

    tag = vu1_bufPtr.tag;
    packet = (uint64_t *)(tag + 1);
    vu1_bufPtr.tag = tag + 1;

    packet[0] = 0x1000000000000001UL;
    packet[1] = GIF_REG_AD;
    packet[2] = 0x33003;
    packet[3] = 0x47;
    packet[4] = 0x2400000000000001UL;
    packet[5] = 0x10;
    packet[6] = 0x106;
    packet[7] = color;
    packet[8] = 0x2400000000008001UL;
    packet[9] = 0x44;
    packet[10] = left | ((uint64_t)top << 16);
    packet[11] = right | ((uint64_t)bottom << 16);
    vu1_bufPtr.bytes += 0x60;

    VU1_addGSregister(GS_REG_ALPHA_1, 0x8000000044UL);
    VU1_addVIFcode(VIF_FLUSHA);
}
