#include "stdint.h"
#include "common.h"
#include "initlevel.h"
#include "draw.h"
#include "fastfunc.h"
#include "framebuf.h"
#include "hero.h"
#include "memcard.h"
#include "mobyutil.h"
#include "music.h"
#include "vendor.h"
#include "vuchain.h"
#include "sce.h"

#define COLL_JOINT_CACHE_EMPTY 0x87654321

// Game time added for each level load.
#define LEVEL_LOAD_ELAPSED_TIME 180

void InitLevel(void)
{
    music_RegisterBankCB();
    VU1_setBufSizeByLevel();
    InitMemSlots();

    GSloc = GSmemBase;
    GSbase = GSmemBase;

    FastMemSet(CollJointCacheKeys, COLL_JOINT_CACHE_EMPTY, COLL_JOINT_CACHE_KEYS_SIZE);
    FastMemSet(MobyClassLookup, -1, sizeof(MobyClassLookup));
    FastMemSet(MobyTexLookup, -1, sizeof(MobyTexLookup));
    FastMemSet(MobyMipDists, 0, sizeof(MobyMipDists));
    FastMemSet(TieClassLookup, -1, sizeof(TieClassLookup));
    FastMemSet(TieTexLookup, -1, sizeof(TieTexLookup));
    FastMemSet(TieMipDists, 0, sizeof(TieMipDists));
    FastMemSet(ShrubClassLookup, -1, sizeof(ShrubClassLookup));
    FastMemSet(ShrubTexLookup, -1, sizeof(ShrubTexLookup));
    FastMemSet(ShrubMipDists, 0, sizeof(ShrubMipDists));

    InitViewContext();
    UpdateViewContext();
    VU1_initChain();
    ResetParticles();
    DMAC_VIF1_Enable();

    UnlockPurchasableItems();
    if (Level != 0) {
        MB_UnlockLevel(Level);
    }

    ElapsedTime += LEVEL_LOAD_ELAPSED_TIME;
}

void UnlockPurchasableItems(void)
{
    int32_t index;
    int32_t item;
    int32_t level;

    // Levels past the last story level start with every item.
    if (Level >= LEVEL_COUNT) {
        int32_t itemId;

        for (itemId = 0; itemId < TOTAL_GADGETS; itemId++) {
            UnlockableItems[itemId] = 1;
            ObtainedItems[itemId] = 1;
        }

        PurchasableVendorItems[0] = VENDOR_ITEM_AMMO | GADGET_BOMB_GLOVE;
        PurchasableVendorItems[1] = VENDOR_ITEM_AMMO | GADGET_PYROCITOR;
        PurchasableVendorItems[2] = VENDOR_ITEM_AMMO | GADGET_BOLT_GUN;
        PurchasableVendorItems[3] = VENDOR_ITEM_AMMO | GADGET_GLOVE_OF_DOOM;
        PurchasableVendorItems[4] = VENDOR_ITEM_AMMO | GADGET_MINE_GLOVE;
        PurchasableVendorItems[5] = VENDOR_ITEM_AMMO | GADGET_TAUNTER;
        PurchasableVendorItems[6] = VENDOR_ITEM_AMMO | GADGET_DEVASTATOR;
        PurchasableVendorItems[7] = VENDOR_ITEM_AMMO | GADGET_WALLOPER;
        PurchasableVendorItems[8] = VENDOR_ITEM_AMMO | GADGET_VISIBOMB_GUN;
        PurchasableVendorItems[9] = VENDOR_ITEM_AMMO | GADGET_INFLATO_RATCHET;
        PurchasableVendorItems[10] = VENDOR_ITEM_AMMO | GADGET_DEFENSE_DROIDS;
        PurchasableVendorItems[11] = VENDOR_ITEM_AMMO | GADGET_TESLA_CLAW;

        QuickSelectItems[0] = GADGET_BOLT_GUN;
        QuickSelectItems[1] = GADGET_GRAPPLING_HOOK;
        QuickSelectItems[2] = GADGET_VISIBOMB_GUN;
        QuickSelectItems[3] = GADGET_DEVASTATOR;
        QuickSelectItems[4] = GADGET_MINE_GLOVE;
        QuickSelectItems[5] = GADGET_BOMB_GLOVE;
        QuickSelectItems[6] = GADGET_PYROCITOR;
        QuickSelectItems[7] = GADGET_TESLA_CLAW;
        return;
    }

    // The bomb glove is always owned once a level is reached.
    if (!UnlockableItems[GADGET_BOMB_GLOVE]) {
        MB_UnlockItem(GADGET_BOMB_GLOVE, 1);
        PurchasableVendorItems[0] = VENDOR_ITEM_AMMO | GADGET_BOMB_GLOVE;
        EquippedItems[0] = GADGET_BOMB_GLOVE;
    }

    // Drop vendor entries no level has unlocked yet.
    for (index = 0; index < VENDOR_ITEM_COUNT; index++) {
        if (PurchasableVendorItems[index] == VENDOR_ITEM_NONE) {
            continue;
        }

        item = PurchasableVendorItems[index] & VENDOR_ITEM_ID_MASK;
        if (item == GADGET_BOMB_GLOVE) {
            continue;
        }

        for (level = 0; level < LEVEL_COUNT && LevelVendorItems[level] != item; level++) {
        }

        if (level == LEVEL_COUNT || item == 0) {
            PurchasableVendorItems[index] = VENDOR_ITEM_NONE;
        }
    }

    AddToUnlockedList(Level);
}

void AddToUnlockedList(int32_t level)
{
    int32_t item;
    int32_t index;

    item = LevelVendorItems[level];
    if (item == 0) {
        return;
    }

    for (index = 0; (PurchasableVendorItems[index] & VENDOR_ITEM_ID_MASK) != item && PurchasableVendorItems[index] != VENDOR_ITEM_NONE; index++) {
    }

    if (PurchasableVendorItems[index] == VENDOR_ITEM_NONE) {
        PurchasableVendorItems[index] = item;
    }
}

TEXT_PADDING(0x27BD0090, 0x00000000);

int32_t LoadIopModuleFromEE(void *source, int32_t size)
{
    SifDmaTransfer transfer;
    int32_t status;
    int32_t loaded = 1;
    void *iopBuffer = sceSifAllocIopHeap(size);
    int32_t dmaId;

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
    int32_t base = (int32_t)(LevelProgramEnd + 0x3FFF) & 0xFFFFC000;
    int32_t chainSize = vu1_bufSize;
    int32_t secondChain = base + chainSize;
    int32_t hud = secondChain + chainSize;
    int32_t gadgets = hud + 0x64000;
    int32_t level = gadgets + 0x30000;
    MemSlots.base = (void *)base;
    MemSlots.levelBase = (uint8_t *)level;
    MemSlots.levelData = (uint8_t *)level;
    MemSlots.movieBuffer = (uint8_t *)0x07000000;
    MemSlots.streamBuffer = (uint8_t *)0x07100000;
    MemSlots.vu1_chain[0] = (uint8_t *)base;
    MemSlots.vu1_chain[1] = (uint8_t *)secondChain;
    MemSlots.hudHeap = (uint8_t *)hud;
    MemSlots.gadgetBuffer = (uint8_t *)gadgets;
    MemSlots.scratchBuffer = (uint8_t *)0x07200000;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/init", InitOnce);
