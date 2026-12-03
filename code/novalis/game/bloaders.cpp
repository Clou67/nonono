#include "stdint.h"
#include "common.h"
#include "fastfunc.h"
#include "framebuf.h"
#include "loaders.h"
#include "music.h"
#include "sce.h"
#include "wad.h"

extern uint8_t debugFontBuffer[] __attribute__((section(".data")));
extern uint64_t debugFontPifHeader;

int32_t FastLog2(int32_t value);

void LoadPifAsPSMT8H(PifHeader *pPif, uint64_t *gsRegs, int32_t texLoc, int32_t palLoc)
{
    PifParser parser;
    sceGsLoadImage image;

    FastMemSet(&parser, 0, sizeof(parser));
    parser.pClut = (uint8_t *)(pPif + 1);

    if (pPif->clutFormat == 0)
        parser.cSize = 0x400;

    else
        parser.cSize = 0x200;

    parser.uLog = FastLog2(pPif->uSize);
    parser.vLog = FastLog2(pPif->vSize);

    parser.pTex[0] = (uint8_t *)(pPif + 1) + parser.cSize;
    parser.tSize[0] = pPif->uSize * pPif->vSize;

    sceGsSetDefLoadImage(&image, palLoc >> 8, 1, (int16_t)pPif->clutFormat, 0, 0, 16, 16);
    FlushCache(0);
    sceGsExecLoadImage(&image, (u_long128 *)parser.pClut);
    sceGsSyncPath(0, 0);

    parser.tbw[0] = pPif->uSize >> 6;

    if (parser.tbw[0] <= 0)
        parser.tbw[0] = 1;

    parser.tPos[0] = texLoc >> 8;

    sceGsSetDefLoadImage(&image, parser.tPos[0], parser.tbw[0], 0x1B, 0, 0, (int16_t)pPif->uSize, (int16_t)pPif->vSize);
    FlushCache(0);
    sceGsExecLoadImage(&image, (u_long128 *)parser.pTex[0]);
    sceGsSyncPath(0, 0);

    gsRegs[0] = (uint64_t)parser.tPos[0] | ((uint64_t)parser.tbw[0] << 14) | ((uint64_t)27 << 20) | ((uint64_t)parser.uLog << 26) | ((uint64_t)parser.vLog << 30) | ((uint64_t)1 << 34) | ((uint64_t)(palLoc >> 8) << 37) | ((uint64_t)pPif->clutFormat << 51) | ((uint64_t)1 << 63);

    gsRegs[1] = 1;
    gsRegs[2] = 0;
}

void LoadDebugFont(void)
{
    uint8_t regs[0x18];

    music_LoadFileSync(debugFontBuffer, bootAssets.debugFont.offset, bootAssets.debugFont.length);
    LoadPifAsPSMT8H((PifHeader *)debugFontBuffer, (uint64_t *)regs, GSmemZbuf + 0xC0000, 0x3FFC00);
    debugFontPifHeader = *(uint64_t *)regs;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/bloaders", func_0020CC70);
