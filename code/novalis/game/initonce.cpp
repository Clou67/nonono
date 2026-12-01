#include "common.h"
#include "sce.h"
#include "vuchain.h"

int LoadIopModuleFromEE(void *source, int size)
{
    SifDmaTransfer transfer;
    int status;
    int loaded = 1;
    void *iopBuffer = sceSifAllocIopHeap(size);
    int dmaId;

    transfer.source = source;
    transfer.destination = iopBuffer;
    transfer.size = size;
    transfer.attributes = 0;

    dmaId = sceSifSetDma(&transfer, 1);

    if (dmaId != 0) {
        for (;;) {
            if (sceSifDmaStat(dmaId) < 0)
                break;
        }

        status = sceSifLoadModuleBuffer(iopBuffer, 0, 0);

        if (status < 0)
            loaded = 0;

        sceSifFreeIopHeap(iopBuffer);
    }

    return loaded;
}

void InitMemSlots(void)
{
    int base = (int)(LevelProgramEnd + 0x3FFF) & 0xFFFFC000;
    int chainSize = vu1_bufSize;
    int secondChain = base + chainSize;
    int hud = secondChain + chainSize;
    int gadgets = hud + 0x64000;
    int level = gadgets + 0x30000;
    MemSlots.base = (void *)base;
    MemSlots.levelBase = (unsigned char *)level;
    MemSlots.levelData = (unsigned char *)level;
    MemSlots.movieBuffer = (unsigned char *)0x07000000;
    MemSlots.streamBuffer = (unsigned char *)0x07100000;
    MemSlots.vu1_chain[0] = (unsigned char *)base;
    MemSlots.vu1_chain[1] = (unsigned char *)secondChain;
    MemSlots.hudHeap = (unsigned char *)hud;
    MemSlots.gadgetBuffer = (unsigned char *)gadgets;
    MemSlots.scratchBuffer = (unsigned char *)0x07200000;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/initonce", InitOnce);
