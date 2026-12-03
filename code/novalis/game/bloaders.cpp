#include "common.h"
#include "fastfunc.h"
#include "framebuf.h"
#include "loaders.h"
#include "music.h"
#include "sce.h"
#include "wad.h"

extern unsigned char debugFontBuffer[] __attribute__((section(".data")));
extern unsigned long long debugFontPifHeader;

int FastLog2(int value);

void LoadPifAsPSMT8H(PifHeader *pPif, unsigned long long *gsRegs, int texLoc, int palLoc)
{
    PifParser parser;
    sceGsLoadImage image;

    FastMemSet(&parser, 0, sizeof(parser));
    parser.pClut = (unsigned char *)(pPif + 1);

    if (pPif->clutFormat == 0)
        parser.cSize = 0x400;

    else
        parser.cSize = 0x200;

    parser.uLog = FastLog2(pPif->uSize);
    parser.vLog = FastLog2(pPif->vSize);

    parser.pTex[0] = (unsigned char *)(pPif + 1) + parser.cSize;
    parser.tSize[0] = pPif->uSize * pPif->vSize;

    sceGsSetDefLoadImage(&image, palLoc >> 8, 1, (short)pPif->clutFormat, 0, 0, 16, 16);
    FlushCache(0);
    sceGsExecLoadImage(&image, (u_long128 *)parser.pClut);
    sceGsSyncPath(0, 0);

    parser.tbw[0] = pPif->uSize >> 6;

    if (parser.tbw[0] <= 0)
        parser.tbw[0] = 1;

    parser.tPos[0] = texLoc >> 8;

    sceGsSetDefLoadImage(&image, parser.tPos[0], parser.tbw[0], 0x1B, 0, 0, (short)pPif->uSize, (short)pPif->vSize);
    FlushCache(0);
    sceGsExecLoadImage(&image, (u_long128 *)parser.pTex[0]);
    sceGsSyncPath(0, 0);

    gsRegs[0] = (unsigned long long)parser.tPos[0] | ((unsigned long long)parser.tbw[0] << 14) | ((unsigned long long)27 << 20) | ((unsigned long long)parser.uLog << 26) | ((unsigned long long)parser.vLog << 30) | ((unsigned long long)1 << 34) | ((unsigned long long)(palLoc >> 8) << 37) | ((unsigned long long)pPif->clutFormat << 51) | ((unsigned long long)1 << 63);

    gsRegs[1] = 1;
    gsRegs[2] = 0;
}

void LoadDebugFont(void)
{
    unsigned char regs[0x18];

    music_LoadFileSync(debugFontBuffer, bootAssets.debugFont.offset, bootAssets.debugFont.length);
    LoadPifAsPSMT8H((PifHeader *)debugFontBuffer, (unsigned long long *)regs, GSmemZbuf + 0xC0000, 0x3FFC00);
    debugFontPifHeader = *(unsigned long long *)regs;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/bloaders", func_0020CC70);
