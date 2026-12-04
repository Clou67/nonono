#include "stdint.h"
#include "common.h"
#include "vuchain.h"
#include "moby.h"
#include "loaders.h"
#include "initlevel.h"
#include "part.h"
#include "sky.h"
#include "tfrag.h"
#include "framebuf.h"
#include "sce.h"
#include "gameglobals.h"
#include "pad.h"
#include "respawn.h"
#include "libc.h"
#include "debug.h"
#include "viewcontext.h"
#include "camera.h"
#include "hero.h"
#include "help.h"
#include "lights.h"
#include "shrub.h"
#include "tie.h"
#include "sound.h"
#include "mobyutil.h"
#include "fastfunc.h"
#include "music.h"
#include "sound.h"
#include "wad.h"
#include "draw.h"
#include "hud.h"
#include "npc.h"
#include "stash.h"
#include "initlevel.h"
#include "mathfunc_inline.h"
#include "gsregs.h"
#include "sce.h"
#include "fastfunc.h"

void LoadByteGrid(int32_t *grid)
{
    byteGridStride = *grid++;
    byteGridRows = *grid++;
    byteGridMin = *(float *)grid++;
    byteGridMax = *(float *)grid++;
    byteGridData = (uint8_t *)grid;
}

extern int32_t EffectTableCnt;
extern int32_t *EffectTableEntries;
extern int32_t *EffectTableOffsets;

// Fixes up the level's effect table: 0x20-byte entries, then one offset per entry to
// its data, whose second word is also an offset. Both become pointers.
void RelocEffectTable(int32_t *table)
{
    int32_t offsetIndex, entryIndex;
    int32_t count;

    count = *table;
    table += 4;
    EffectTableEntries = table;
    table = (int32_t *)((char *)table + (count << 5));
    EffectTableCnt = count;
    EffectTableOffsets = table;
    for (offsetIndex = 0; offsetIndex < EffectTableCnt; offsetIndex++)
        *(int32_t *)((int32_t)EffectTableOffsets + offsetIndex * 4) += (int32_t)EffectTableOffsets;

    for (entryIndex = 0; entryIndex < EffectTableCnt; entryIndex++)
        *(int32_t *)(*(int32_t *)((int32_t)EffectTableOffsets + entryIndex * 4) + 4) += (int32_t)EffectTableOffsets;
}

int32_t FastLog2(int32_t value);

// Uploads a pif (clut and every mip level) at the GS texture allocation cursor and
// writes its TEX0, TEX1 and MIPTBP1 register values.
int32_t ParseGsRamTextures(PifHeader *pif, uint64_t *gsRegisters)
{
    PifParser parsed;
    sceGsLoadImage packet;
    int32_t level;
    int32_t size;
    uint64_t tex0;   // GS TEX0
    uint64_t mip;    // GS MIPTBP1
    uint64_t clut;
    uint64_t lod;    // GS TEX1 mip count

    FastMemSet(&parsed, 0, sizeof(parsed));

    switch (pif->texFormat) {
    case PIF_PSMCT32:
    case PIF_PSMCT16:
        parsed.pClut = 0;
        parsed.cSize = 0;
        break;

    case PIF_PSMT8:
    case PIF_PSMT4:
        parsed.pClut = pif + 1;
        if (pif->texFormat == PIF_PSMT4) {
            if (pif->clutFormat == 0)
                parsed.cSize = 0x40;
            else
                parsed.cSize = 0x20;
        }

        else {
            if (pif->clutFormat == 0)
                parsed.cSize = 0x400;
            else
                parsed.cSize = 0x200;
        }
        break;
    }

    parsed.uLog = FastLog2(pif->uSize);
    parsed.vLog = FastLog2(pif->vSize);
    parsed.pTex[0] = (char *)(pif + 1) + parsed.cSize;

    switch (pif->texFormat) {
    case PIF_PSMCT32:
        parsed.tSize[0] = pif->uSize * pif->vSize * 4;
        break;

    case PIF_PSMCT16:
        parsed.tSize[0] = pif->uSize * pif->vSize * 2;
        break;

    case PIF_PSMT8:
        parsed.tSize[0] = pif->uSize * pif->vSize;
        break;

    case PIF_PSMT4:
        parsed.tSize[0] = (pif->uSize * pif->vSize) >> 1;
        break;
    }

    if (pif->texFormat == PIF_PSMT8 || pif->texFormat == PIF_PSMT4) {
        parsed.cPos = GSloc >> 8;
        if (pif->texFormat == PIF_PSMT4) {
            GSloc += 0x100;
            sceGsSetDefLoadImage(&packet, parsed.cPos, 1, pif->clutFormat, 0, 0, 8, 2);
        }

        else {
            GSloc += parsed.cSize;
            sceGsSetDefLoadImage(&packet, parsed.cPos, 1, pif->clutFormat, 0, 0, 16, 16);
        }

        FlushCache(0);
        sceGsExecLoadImage(&packet, (u_long128 *)parsed.pClut);
        sceGsSyncPath(0, 0);
    }

    for (level = 1; level < pif->mipLevels; level++) {
        parsed.tSize[level] = parsed.tSize[level - 1] >> 2;
        parsed.pTex[level] = (char *)parsed.pTex[level - 1] + parsed.tSize[level - 1];
    }

    for (level = 0; level < pif->mipLevels; level++) {
        parsed.tbw[level] = pif->uSize >> (level + 6);
        if (parsed.tbw[level] <= 0)
            parsed.tbw[level] = 1;

        parsed.tPos[level] = GSloc >> 8;
        sceGsSetDefLoadImage(&packet, parsed.tPos[level], parsed.tbw[level], pif->texFormat, 0, 0, pif->uSize >> level, pif->vSize >> level);
        FlushCache(0);
        sceGsExecLoadImage(&packet, (u_long128 *)parsed.pTex[level]);
        sceGsSyncPath(0, 0);

        size = parsed.tSize[0] >> (level * 2);
        if (size <= 0xFF)
            size = 0x100;

        GSloc += size;
    }

    tex0 = (uint64_t)parsed.tPos[0];
    tex0 |= (uint64_t)parsed.tbw[0] << 14;
    tex0 |= (uint64_t)pif->texFormat << 20;
    tex0 |= (uint64_t)parsed.uLog << 26;
    tex0 |= (uint64_t)parsed.vLog << 30;
    clut = (uint64_t)parsed.cPos << 37;
    clut |= (uint64_t)1 << 34;
    tex0 |= clut;
    tex0 |= (uint64_t)pif->clutFormat << 51;
    tex0 |= (uint64_t)1 << 63;
    gsRegisters[0] = tex0;

    mip = (uint64_t)parsed.tPos[1];
    mip |= (uint64_t)parsed.tbw[1] << 14;
    mip |= (uint64_t)parsed.tPos[2] << 20;
    mip |= (uint64_t)parsed.tbw[2] << 34;
    lod = (uint64_t)(pif->mipLevels - 1) << 2;
    mip |= (uint64_t)parsed.tPos[3] << 40;
    mip |= (uint64_t)parsed.tbw[3] << 54;
    gsRegisters[1] = lod | 0xFFA0000000E0ULL;
    gsRegisters[2] = mip;
    return -1;
}

TEXT_PADDING(0x27BD0060, 0x00000000);

// Relocates the per-class texture-selection records and packs the GS palette/texture descriptors.
void ParseParticleTexs(int32_t *header, int32_t gsBase, int32_t *texDefs, int32_t count)
{
    int32_t classCount = header[0];
    int32_t dataOffset = header[2];
    int32_t dataSize = header[3];
    int32_t *texOffset = header + 4;

    for (int32_t index = 0; index < classCount; index++, texOffset++) {
        if (*texOffset == 0)
            PartClassTexs[index] = PartClassData;

        else
            PartClassTexs[index] = (uint8_t *)(*texOffset - (dataOffset - (int32_t)PartClassData));
    }

    FastMemCopy32(PartClassData, (char *)header + dataOffset, dataSize);

    for (PartTexCnt = 0; PartTexCnt < count; PartTexCnt++) {
        int32_t paletteAddress = gsBase + *texDefs++;
        int32_t paletteDescriptor = *texDefs++;
        int32_t textureAddress = gsBase + *texDefs++;
        int32_t textureDimension = *texDefs++;

        PartTexs[PartTexCnt].pal = (paletteAddress << 4) + paletteDescriptor;
        PartTexs[PartTexCnt].tex = (textureAddress << 4) + FastLog2(textureDimension);
    }
}

// Each texture definition is {clut address, texture address, width, height}.
void ParseEffectTexs(int32_t *texDefs, int32_t texCnt)
{
    for (EffectTexCnt = 0; EffectTexCnt < texCnt; EffectTexCnt++) {
        int32_t clutAddr = *texDefs++;
        int32_t texAddr = *texDefs++;
        int32_t width = *texDefs++;
        int32_t height = *texDefs++;

        EffectTexs[EffectTexCnt].palOfs = clutAddr >> 4;
        EffectTexs[EffectTexCnt].texOfs = texAddr >> 4;
        EffectTexs[EffectTexCnt].uLog = FastLog2(width);
        EffectTexs[EffectTexCnt].vLog = FastLog2(height);
        EffectTexs[EffectTexCnt].tex0 = 0;
    }
}

// Relocates the level's sky file in place. Its texture definitions are rewritten as sky_tex.
void ParseSky(char *data)
{
    SKY *sky = (SKY *)data;

    Sky = sky;
    sky->clear_screen = 1;
    sky->tex_defs = (sky_tex *)((char *)sky->tex_defs + (int32_t)sky);
    sky->tex_data = (char *)sky->tex_data + (int32_t)sky;
    sky->fx_list = sky->fx_list + (int32_t)sky;

    if (sky->sprites)
        sky->sprites = (sky_sprite *)((char *)sky->sprites + (int32_t)sky);

    int32_t *texDef = (int32_t *)Sky->tex_defs;

    for (int32_t tex = 0; tex < Sky->tex_cnt; tex++) {
        int32_t clutAddr = *texDef++;
        int32_t texAddr = *texDef++;
        int32_t width = *texDef++;
        int32_t height = *texDef++;

        Sky->tex_defs[tex].pal_ofs = clutAddr >> 4;
        Sky->tex_defs[tex].tex_ofs = texAddr >> 4;
        Sky->tex_defs[tex].u_log = FastLog2(width);
        Sky->tex_defs[tex].v_log = FastLog2(height);
        Sky->tex_defs[tex].tex0 = 0;
    }

    for (int32_t shellIndex = 0; shellIndex < Sky->shell_cnt; shellIndex++) {
        Sky->shells[shellIndex] = (sky_shell *)((char *)Sky->shells[shellIndex] + (int32_t)sky);

        sky_shell *shell = Sky->shells[shellIndex];

        for (int32_t cluster = 0; cluster < shell->cluster_cnt; cluster++)
            shell->clusters[cluster].data = (char *)shell->clusters[cluster].data + (int32_t)sky;
    }
}

// Texture definitions of the spaceship pack's two moby classes (their clut and image blocks
// are filled in at load) and the texture remap both use. They start loaders.cpp's small data.
TextureDef ShipTexDefA = { 0, 0x100, 0x100, 4, 0, 0, 0 };
TextureDef ShipTexDefB = { 0, 0x80, 0x80, 1, 0, 0, 0 };
uint8_t ShipTexRefs[16] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

// The spaceship pack: offsets of its two moby classes and their textures.
struct SpaceshipPack {
    int32_t mobyA;
    int32_t texturesA;
    int32_t mobyB;
    int32_t texturesB;
};

#define SHIP_TEXTURE_A_SIZE 0x14000
#define SHIP_TEXTURE_B_SIZE 0x4000
#define SHIP_TEXTURE_IMAGE 0x430        // the image follows the 0x30-byte header and the 256-colour clut

extern int32_t SpaceshipOClassesB[];
// Retail reads GSmemBase here as the word after GSmemZbuf, which keeps the delay-slot loads
// off $gp.
extern int32_t GSmemZbuf __attribute__((section(".sdata")));
#define GSmemAfterZbuf ((&GSmemZbuf)[1])
extern int32_t SpaceEnvRefresh;
extern int32_t SpaceEnvWasActive;
extern int32_t SpaceEnvTimer;
extern int32_t MobyTextureCount;     // moby texture count
extern int32_t MobyTexLocs[];
extern TextureDef MobyTexDefs[];

// Copies the current spaceship's pack out of its WAD buffer, uploads its two images and
// cluts to the GS blocks the level header reserved, and registers its two moby classes.
// Returns the end of the pack's textures.
char *ParseMobyPack(char *pack, LevelCoreHeader *header)
{
    sceGsLoadImage image;
    int32_t upload = 0;
    int32_t mobyA;
    int32_t texturesAOffset;
    int32_t mobyB;
    int32_t texturesBOffset;
    char *texturesA;
    char *destination;
    char *source;
    char *packStart;
    int32_t texIndex;
    int32_t nextTexIndex;

    FastMemCopy16(pack, LevelLoad.spaceships, bootAssets.spaceships[bootSpaceTransitionState.shipVariant + 1].length << 11);
    mobyA = ((SpaceshipPack *)pack)->mobyA;
    texturesAOffset = ((SpaceshipPack *)pack)->texturesA;
    texturesA = pack + texturesAOffset;
    mobyB = ((SpaceshipPack *)pack)->mobyB;
    texturesBOffset = ((SpaceshipPack *)pack)->texturesB;
    do {
        if (upload == 0) {
            sceGsSetDefLoadImage(&image, (GSmemAfterZbuf + header->shipGsRam[0]) >> 8, 1, GS_PSMT8, 0, 0, 64, 64);
            destination = pack + texturesAOffset;
            source = texturesA + 0x14430;
        } else if (upload == 1) {
            sceGsSetDefLoadImage(&image, (GSmemAfterZbuf + header->shipGsRam[1]) >> 8, 1, GS_PSMT8, 0, 0, 32, 32);
            destination = pack + texturesAOffset;
            source = texturesA + 0x15430;
        } else if (upload == 2) {
            sceGsSetDefLoadImage(&image, (GSmemAfterZbuf + header->shipGsRam[2]) >> 8, 1, GS_PSMCT32, 0, 0, 16, 16);
            source = texturesA + 0x30;
            destination = pack + texturesAOffset;
        } else {
            sceGsSetDefLoadImage(&image, (GSmemAfterZbuf + header->shipGsRam[3]) >> 8, 1, GS_PSMCT32, 0, 0, 16, 16);
            destination = pack + texturesAOffset;
            source = pack + texturesBOffset + 0x30;
        }
        FlushCache(0);
        upload++;
        sceGsExecLoadImage(&image, (u_long128 *)source);
        sceGsSyncPath(0, 0);
    } while (upload < 4);

    // The images are packed down over the pack's texture area.
    packStart = pack;
    pack = destination;
    ShipTexDefA.clut = header->shipGsRam[2] >> 8;
    texIndex = MobyTextureCount;
    ShipTexDefA.mip1 = header->shipGsRam[0] >> 8;
    ShipTexDefA.mip2 = header->shipGsRam[1] >> 8;
    CopyVec4Inline((Vec4 *)&MobyTexDefs[texIndex], (Vec4 *)&ShipTexDefA);
    MobyTexLocs[texIndex] = (int32_t)pack - 0x80000000;
    FastMemCopy16(pack, packStart + texturesAOffset + SHIP_TEXTURE_IMAGE, SHIP_TEXTURE_A_SIZE);
    pack += SHIP_TEXTURE_A_SIZE;
    ShipTexRefs[0] = MobyTextureCount;
    if ((uint8_t)MobyClassLookup[SpaceshipOClasses[bootSpaceTransitionState.shipVariant]] == 0xFF)
        ParseMoby(packStart + mobyA, (int16_t *)(&ShipTexDefA - MobyTextureCount), (char *)ShipTexRefs, SpaceshipOClasses[bootSpaceTransitionState.shipVariant]);

    nextTexIndex = MobyTextureCount + 1;
    ShipTexDefB.clut = header->shipGsRam[3] >> 8;
    MobyTextureCount = nextTexIndex;
    CopyVec4Inline((Vec4 *)&MobyTexDefs[nextTexIndex], (Vec4 *)&ShipTexDefB);
    MobyTexLocs[nextTexIndex] = (int32_t)pack + 0x70000000;
    FastMemCopy16(pack, packStart + texturesBOffset + SHIP_TEXTURE_IMAGE, SHIP_TEXTURE_B_SIZE);
    pack += SHIP_TEXTURE_B_SIZE;
    ShipTexRefs[0] = MobyTextureCount;
    if ((uint8_t)MobyClassLookup[SpaceshipOClassesB[bootSpaceTransitionState.shipVariant]] == 0xFF)
        ParseMoby(packStart + mobyB, (int16_t *)(&ShipTexDefB - MobyTextureCount), (char *)ShipTexRefs, SpaceshipOClassesB[bootSpaceTransitionState.shipVariant]);

    SpaceEnvRefresh = 1;
    SpaceEnvWasActive = 1;
    MobyTextureCount = MobyTextureCount + 1;
    SpaceEnvTimer = 0;
    return pack;
}

void Hud_SetupBank(int32_t bank, void *data);
void Hud_UploadBankIcons(int32_t bank, char *staging, int32_t upload);

#define ALIGN_64(size) (((size) + 0x3F) & ~0x3FU)

// The HUD heap allocator takes the allocation's alignment and source location too (from a
// debug signature); the release function ignores them.
#define HUD_HEAP_ALLOC(size, line) \
    ((void *(*)(int32_t, int32_t, const char *, int32_t))HudHeap_Alloc)(size, 0, "loaders.cpp", line)

// Loads the level's HUD data: the header into the HUD heap, then its banks: bank 0 is
// decompressed into the second VU1 chain buffer, its icons uploaded and the bank sent to the
// IOP stash; bank 1 goes into the HUD heap; banks 2 to 4 are sent to the stash.
void LoadHudBanks(void)
{
    LevelWadHeader *wad = (LevelWadHeader *)levelRoot;
    HudBankHeader *header;
    void *bank1;
    int32_t bank;
    uint32_t size;
    uint32_t qwords;
    char *staging;
    uint32_t *bankSize;
    int32_t *wadBankSize;
    HudStateData *hud;
    MEMSLOTS *slots;

    bankSize = (uint32_t *)Hud.bankSizes;
    wadBankSize = &wad->hudBanks[0].size;
    for (bank = 0; bank < 5; bank++) {
        *bankSize++ = ALIGN_64(*wadBankSize);
        wadBankSize += 2;
    }

    size = ALIGN_64(wad->hudHeader.size);
    slots = &MemSlots;
    header = (HudBankHeader *)HUD_HEAP_ALLOC(size, 570);
    hud = &Hud;
    FastMemCopy16(header, (void *)(wad->hudHeader.offset + (int32_t)wad), size);
    hud->header = header;
    hud->icons = (HudIconTableEntry *)((char *)header + header->icons);
    staging = (char *)slots->vu1_chain[1] + 0x60000;
    hud->frameRefs = (HudFrameRef *)((char *)header + header->frameRefs);
    hud->palettePages = (HudTexPage *)((char *)header + header->palettePages);
    hud->imagePages = (HudTexPage *)((char *)header + header->imagePages);

    if (header->hasBank0) {
        qwords = ALIGN_64(wad->hudBanks[0].size) >> 4;
        LoadCompressedHudBank(0, staging);
        hud->header->bankStash[0] = Stash_SendData((void *)(wad->hudBanks[0].offset + (int32_t)wad), qwords, qwords, "hud bank 0");
        Hud_UploadBankIcons(0, staging, 1);
    }

    if (hud->header->bank1Size) {
        bank1 = HUD_HEAP_ALLOC(hud->header->bank1Size, 609);
        LoadCompressedHudBank(1, (char *)bank1);
        FlushCache(0);
        Hud_SetupBank(1, bank1);
    }

    if (hud->header->hasBank2) {
        uint32_t bank2Qwords = ALIGN_64(wad->hudBanks[2].size) >> 4;

        hud->header->bankStash[2] = Stash_SendData((void *)(wad->hudBanks[2].offset + (int32_t)wad), bank2Qwords, bank2Qwords, "hud bank 2");
    }

    if (hud->header->hasBank3) {
        uint32_t bank3Qwords = ALIGN_64(wad->hudBanks[3].size) >> 4;

        hud->header->bankStash[3] = Stash_SendData((void *)(wad->hudBanks[3].offset + (int32_t)wad), bank3Qwords, bank3Qwords, "hud bank 3");
    }

    if (hud->header->hasBank4) {
        uint32_t bank4Qwords = ALIGN_64(wad->hudBanks[4].size) >> 4;

        hud->header->bankStash[4] = Stash_SendData((void *)(wad->hudBanks[4].offset + (int32_t)wad), bank4Qwords, bank4Qwords, "hud bank 4");
    }
}

void LoadCompressedHudBank(int32_t bank, char *destination)
{
    char *aligned = (char *)((uint32_t)(destination + 15) & 0xFFFFFFF0);

    // The bank's offset is relative to the start of the level WAD buffer.
    if (aligned)
        WadDecompress((void *)(((LevelWadHeader *)levelRoot)->hudBanks[bank].offset + (int32_t)levelRoot), aligned);

    Hud.header->bankData[bank] = 0;
}

// Writes a class texture's TEX1, CLAMP, TEX0 and MIPTBP1 register words into a GIF packet
// (one per qword). Negative indices are the special textures, as in SetUpVisGifViewer.
void SetUpVisGif(uint64_t *gifRegs, int16_t *texDef, int32_t mipDist, int32_t filter, int32_t clampU, int32_t clampV, int32_t index)
{
    int32_t texWidth = texDef[TEXDEF_WIDTH] >> 6;
    int32_t mipWidth = texDef[TEXDEF_WIDTH] >> 7;

    if (texWidth <= 0)
        texWidth = 1;

    if (mipWidth <= 0)
        mipWidth = 1;

    int32_t uLog = FastLog2(texDef[TEXDEF_WIDTH]);
    int32_t vLog = FastLog2(texDef[TEXDEF_HEIGHT]);
    int32_t gsBlock = GSmemBase >> 8;
    int32_t mip2Block = texDef[TEXDEF_MIP2] + gsBlock;
    int32_t clutBlock = texDef[TEXDEF_CLUT] + gsBlock;
    int32_t mip1Block = texDef[TEXDEF_MIP1] + gsBlock;
    int32_t mipCount = texDef[TEXDEF_MIP_COUNT];

    if (index >= 0) {
        uint64_t filterBits = ((uint64_t)filter << 6) | 0x20;
        uint64_t tex1 = ((uint64_t)(mipCount - 1) << 2) | filterBits;

        tex1 |= (uint64_t)mipDist << 32;
        *gifRegs = tex1;
        gifRegs += 2;
        *gifRegs = clampU | ((uint64_t)clampV << 2) | ((uint64_t)index << 24);
        gifRegs += 2;

        uint64_t format = ((uint64_t)uLog << 26) | 0x1300000;
        uint64_t tex0 = (((uint64_t)texWidth << 14) | format) | ((uint64_t)vLog << 30);
        uint64_t tex0Clut = ((uint64_t)0x8000 << 19) | ((uint64_t)clutBlock << 37);
        uint64_t miptbp = ((uint64_t)mipWidth << 14) | ((uint64_t)mip1Block << 20);
        uint64_t miptbp2 = ((uint64_t)mip2Block << 40) | ((uint64_t)0x8000 << 19);

        miptbp |= miptbp2;
        tex0 |= tex0Clut;
        tex0 |= (uint64_t)-1 << 63;
        miptbp |= (uint64_t)0x8000 << 39;
        *gifRegs = tex0;
        gifRegs[2] = miptbp;
    }

    else if (index < -1) {
        uint64_t *special = VisGifSpecialTemplate;

        if (index == -3)
            special = VisGifSpecialTemplateAlt;

        *gifRegs = ((uint64_t)filter << 6) | 0x20 | ((uint64_t)mipDist << 32);
        gifRegs += 2;
        *gifRegs = 5;
        gifRegs += 2;
        *gifRegs = special[0];
        gifRegs[2] = special[2];
    }

    else {
        *gifRegs = ((uint64_t)filter << 6) | 0x20 | ((uint64_t)mipDist << 32);
        gifRegs += 2;
        *gifRegs = 5;
        gifRegs += 2;
        *gifRegs = ((((uint64_t)0x8000 << 29) | 0x9980) << 19) | 0x7FFB;
        gifRegs[2] = 0;
    }
}

// Writes a texture's TEX1 and CLAMP-style register words into a GIF packet (one per qword),
// then two words from its row of VisGifTemplates. A negative index is a special one:
// -2 and -3 use the fixed special rows, -1 a constant.
void SetUpVisGifViewer(uint64_t *gifRegs, int32_t mipDist, int32_t filter, int32_t clampU, int32_t clampV, int32_t index)
{
    uint64_t first = VisGifTemplates[index * 3];
    uint64_t mipLevels = VisGifTemplates[index * 3 + 1];
    uint64_t last = VisGifTemplates[index * 3 + 2];

    if (index >= 0) {
        uint64_t filterBits = ((uint64_t)filter << 6) | 0x20;

        *gifRegs = (mipLevels & 0x1C) | filterBits | ((uint64_t)mipDist << 32);
        gifRegs += 2;
        *gifRegs = clampU | ((uint64_t)clampV << 2) | ((uint64_t)index << 24);
        gifRegs += 2;
        *gifRegs = first;
        gifRegs[2] = last;
    }

    else if (index < -1) {
        uint64_t *special = VisGifSpecialTemplate;

        if (index == -3)
            special = VisGifSpecialTemplateAlt;

        uint64_t filterBits = (uint64_t)filter << 6;
        uint64_t lodBits = ((uint64_t)mipDist << 32) | 0x20;

        *gifRegs = filterBits | lodBits;
        gifRegs += 2;
        *gifRegs = 5;
        gifRegs += 2;
        *gifRegs = special[0];
        gifRegs[2] = special[2];
    }

    else {
        uint64_t filterBits = (uint64_t)filter << 6;
        uint64_t lodBits = ((uint64_t)mipDist << 32) | 0x20;

        *gifRegs = filterBits | lodBits;
        gifRegs += 2;
        *gifRegs = 5;
        gifRegs += 2;
        *gifRegs = 0x80000004CC007FFB;
        gifRegs[2] = 0;
    }
}

// Uploads the level's permanent textures into GS memory from GSmemBase on; GSloc and
// GSbase end up just past them.
void ParsePermGsRam(char *data, int32_t count, PermGsTexture *texture)
{
    sceGsLoadImage loadImage;

    GSbase = GSloc = GSmemBase;

    for (int32_t index = 0; index < count; index++, texture++) {
        char *image = data + texture->offset;
        int32_t size = texture->size;
        int32_t gsAddr = GSloc;
        int32_t width = size & 0xFFFF;
        int32_t height = size >> 16;

        if (texture->psm == GS_PSMT8) {
            int32_t bufferWidth = width >> 6;

            if (bufferWidth < 1)
                bufferWidth = 1;

            sceGsSetDefLoadImage(&loadImage, gsAddr >> 8, bufferWidth, GS_PSMT8, 0, 0, width, height);

            int32_t bytes = width * height;

            if (bytes < 0x100)
                bytes = 0x100;

            GSloc += bytes;
        }

        else if (texture->psm == GS_PSMCT16) {
            sceGsSetDefLoadImage(&loadImage, gsAddr >> 8, 1, GS_PSMCT16, 0, 0, 16, 16);
            GSloc += 0x200;
        }

        else if (texture->psm == GS_PSMCT32) {
            sceGsSetDefLoadImage(&loadImage, gsAddr >> 8, 1, GS_PSMCT32, 0, 0, 16, 16);
            GSloc += 0x400;
        }

        FlushCache(0);
        sceGsExecLoadImage(&loadImage, (u_long128 *)image);
        sceGsSyncPath(0, 0);
    }

    GSbase = GSloc;
}

void ParseMobySeq(MobyClass *mobyClass, int32_t animation)
{
    MobySeq *sequence = mobyClass->animations[animation];
    char *base = (char *)sequence;

    if (sequence->triggers)
        sequence->triggers = (int16_t *)(base + (int32_t)sequence->triggers);

    if (sequence->frameCount) {
        int32_t index = 0;
        MobySeqFrame **frame = sequence->frames;
        do {
            *frame = (MobySeqFrame *)(base + (int32_t)*frame);
            ++frame;
        } while (++index < sequence->frameCount);
    }
}

void SetUpVisGifViewer(uint64_t *gifRegs, int32_t mipDist, int32_t filter, int32_t clampU, int32_t clampV, int32_t index);

#define MOBY_GIF_STASH_END 0xFF

// Turns every offset in a loaded moby class into a pointer and sets up its texture gifs,
// remapping the class's texture indices through texRefs.
void ParseMobyClass(MobyClass *mobyClass, int16_t *texDefs, char *texRefs, int32_t oClass)
{
    char *base = (char *)mobyClass;
    int32_t packetCount = mobyClass->packetCount0 + mobyClass->packetCount1 + mobyClass->metalCount;
    uint8_t *texLookup;
    MobyPacket *packet;
    int32_t index;
    int32_t sequenceIndex;
    int32_t packetIndex;

    if (mobyClass->packets) {
        mobyClass->packets = (MobyPacket *)(base + (int32_t)mobyClass->packets);
        MobyPacket *relocated = mobyClass->packets;

        if (packetCount) {
            int32_t remaining = packetCount;
            do {
                remaining--;
                relocated->gifs = (MobyGifDef *)((char *)relocated->gifs + (int32_t)base);
                relocated->data = (char *)relocated->data + (int32_t)base;
                relocated++;
            } while (remaining);
        }
    }

    if (mobyClass->collision)
        mobyClass->collision = (MobyCollPrims *)(base + (int32_t)mobyClass->collision);

    if (mobyClass->skeleton)
        mobyClass->skeleton = base + (int32_t)mobyClass->skeleton;

    if (mobyClass->commonTranslations)
        mobyClass->commonTranslations = (Vec4 *)(base + (int32_t)mobyClass->commonTranslations);

    if (mobyClass->animationJoints) {
        int32_t jointCount;

        mobyClass->animationJoints = (MobyAnimationJoints *)(base + (int32_t)mobyClass->animationJoints);
        jointCount = mobyClass->animationJoints->count;
        // Word 0 of the table is the joint count; the joint pointers follow it.
        for (index = 0; index < jointCount; index++)
            ((int32_t *)mobyClass->animationJoints)[index + 1] += (int32_t)base;
    }

    if (mobyClass->gifUsage) {
        MobyGifUsage *usage;

        mobyClass->gifUsage = (MobyGifUsage *)(base + (int32_t)mobyClass->gifUsage);
        for (usage = mobyClass->gifUsage;; usage++) {
            uint8_t *stash = usage->stash;

            usage->draws = (MobyDraw *)((char *)usage->draws + (int32_t)base);
            if (*stash != MOBY_GIF_STASH_END) {
                do {
                    *stash = texRefs[*stash];
                    stash++;
                } while (*stash != MOBY_GIF_STASH_END);
            }

            if ((int32_t)usage->draws < 0)
                break;
        }
    }

    if (mobyClass->soundDefs)
        mobyClass->soundDefs = (SoundDef *)(base + (int32_t)mobyClass->soundDefs);

    for (sequenceIndex = 0; sequenceIndex < mobyClass->sequenceCount; sequenceIndex++) {
        if (mobyClass->animations[sequenceIndex]) {
            MobySeq *sequence = (MobySeq *)(base + (int32_t)mobyClass->animations[sequenceIndex]);
            int32_t frame;

            mobyClass->animations[sequenceIndex] = sequence;
            if (sequence->triggers)
                sequence->triggers = (int16_t *)(base + (int32_t)sequence->triggers);

            for (frame = 0; frame < sequence->frameCount; frame++)
                sequence->frames[frame] = (MobySeqFrame *)(base + (int32_t)sequence->frames[frame]);
        }
    }

    texLookup = (uint8_t *)&MobyTexLookup[(uint8_t)MobyClassLookup[oClass] * 16];
    CopyVec4Inline((Vec4 *)texLookup, (Vec4 *)texRefs);

    packet = mobyClass->packets;
    for (packetIndex = 0; packetIndex < packetCount; packetIndex++, packet++) {
        int32_t gifQuads = packet->counts >> 16;
        int32_t end = packet->counts & 0xFFFF;
        MobyGifDef *gif;
        int32_t quad;

        packet->counts = end;
        gif = (MobyGifDef *)((char *)packet->gifs + (end - gifQuads) * 16);
        for (quad = 0; quad < gifQuads; quad += 4) {
            int32_t texIndex = gif->texIndex;

            if (texIndex >= 0)
                texIndex = texLookup[texIndex];

            if (texDefs)
                SetUpVisGif((uint64_t *)gif, texDefs + texIndex * 8, gif->mipDist, gif->filter, gif->clampU, gif->clampV, texIndex);
            else
                SetUpVisGifViewer((uint64_t *)gif, gif->mipDist, gif->filter, gif->clampU, gif->clampV, texIndex);

            gif++;
        }
    }
}

// Gives a level moby class the next mClass slot, then relocates it (a null class only gets its functions).
void ParseMoby(char *classData, int16_t *texDefs, char *texRefs, int32_t oClass)
{
    MobyClass *mobyClass = (MobyClass *)classData;

    MobyClassLookup[oClass] = MobyClassIndex;
    MobyOClasses[MobyClassIndex] = oClass;
    MobyClasses[MobyClassIndex] = mobyClass;

    if (mobyClass == 0) {
        SetupMobyFunctions(oClass);
        MobyClassIndex++;
        return;
    }

    MobyMipDists[MobyClassIndex] = mobyClass->mipDistance;
    SetupMobyFunctions(oClass);
    MobyClassIndex++;
    ParseMobyClass(mobyClass, texDefs, texRefs, oClass);
}

// A class draw's GS register block as stored in the level file and filled in by the loader
// (the same memory as TieDraw / ShrubDraw): TEX0, TEX1, MIPTBP1 and CLAMP, one per qword.
// Before loading, TEX1 holds the mip distance and filter and CLAMP the wrap modes.
union GsRegWord {
    uint64_t d;
    int32_t w[2];
};

struct ClassDrawRegs {
    GsRegWord tex0;         // 0x00
    int64_t pad08;
    GsRegWord tex1;         // 0x10
    int64_t pad18;
    GsRegWord miptbp1;      // 0x20
    int64_t pad28;
    GsRegWord clamp;        // 0x30
    int64_t pad38;
    uint64_t end;      // 0x40
    int64_t pad48;
};

extern int16_t TieClassOClasses[TIE_CLASS_MAX];

// Registers a tie class: relocates its packets and draws and builds each draw's GS texture
// registers, from the level texture (or, with no textures, from the special templates).
void ParseTieClass(char *classData, TextureDef *texDefs, char *texRefs, int32_t oClass)
{
    TieClass *tieClass = (TieClass *)classData;
    int32_t slot;
    int32_t mipDist;
    int32_t packet;
    int32_t draw;
    int32_t vertNorms;
    ClassDrawRegs *draws;
    ClassDrawRegs *regs;
    uint8_t *classTexRefs;
    int32_t tex;
    int32_t mipDistance;
    int32_t material;
    int32_t filter;
    int32_t clampU;
    int32_t clampV;
    int32_t vLog;
    int32_t width;
    int32_t gsBlock;
    int32_t mip2;
    int32_t mip1;
    int32_t mipCount;
    int32_t template3;
    int32_t entry;
    uint64_t tex1;
    uint64_t clamp;
    uint64_t templateTex1;
    uint64_t templateTex0;
    uint64_t templateMip;
    TextureDef *texDef;

    TieClassOClasses[TieClassIndex] = oClass;
    TieClassLookup[oClass] = TieClassIndex;
    TieClasses[TieClassIndex] = tieClass;
    tieClass->class_slot = TieClassIndex;
    mipDist = FastFloatToInt(tieClass->mip_dist * 1024.0f);
    slot = TieClassIndex;
    TieClassIndex = slot + 1;
    TieMipDists[slot] = mipDist;

    tieClass->instances = 0;
    tieClass->instance_cnt = 0;

    for (packet = 0; packet < 3; packet++) {
        if (tieClass->packets[packet] != 0) {
            tieClass->packets[packet] = (TiePacket *)((int32_t)tieClass->packets[packet] + (int32_t)tieClass);
            for (entry = 0; entry < tieClass->packet_cnt[packet]; entry++)
                tieClass->packets[packet][entry].offset += (int32_t)tieClass->packets[packet];
        }
    }

    vertNorms = tieClass->vert_norms + (int32_t)tieClass;
    draws = (ClassDrawRegs *)((int32_t)tieClass->draws + (int32_t)tieClass);
    tieClass->vert_norms = vertNorms;
    tieClass->draws = (TieDraw *)draws;

    classTexRefs = (uint8_t *)&TieTexLookup[(uint8_t)TieClassLookup[oClass]];
    CopyVec4Inline((Vec4 *)classTexRefs, (Vec4 *)texRefs);

    for (draw = 0, regs = draws; draw < tieClass->draw_cnt; draw++, regs++) {
        mipDistance = regs->tex1.w[0];
        material = classTexRefs[draw];
        filter = regs->tex1.w[1];
        clampU = regs->clamp.w[0];
        clampV = regs->clamp.w[1];

        if (texDefs != 0) {
            int32_t texWidth;
            int32_t mipWidth;
            int32_t uLog;
            uint64_t tex0;
            uint64_t miptbp1;

            texDef = &texDefs[material];
            width = (uint16_t)texDef->width << 16;
            texWidth = width >> 22;
            mipWidth = width >> 23;
            if (texWidth <= 0)
                texWidth = 1;

            if (mipWidth <= 0)
                mipWidth = 1;

            uLog = FastLog2(width >> 16);
            vLog = FastLog2(texDef->height);
            gsBlock = GSmemBase >> 8;
            mip2 = texDef->mip2 + gsBlock;
            mip1 = texDef->mip1 + gsBlock;
            width = texDef->clut + gsBlock;
            mipCount = texDef->mipCount;

            // The signed/unsigned casts keep the compiler from regrouping the ORs, as in retail.
            tex0 = (int64_t)((uint64_t)(((int64_t)texWidth << 14) | ((int64_t)GS_PSMT8 << 20) | ((int64_t)uLog << 26)) | ((uint64_t)vLog << 30) | ((uint64_t)1 << 34) | ((uint64_t)width << 37)) | ((int64_t)4 << 61);
            tex1 = (int64_t)(((uint64_t)(mipCount - 1) << 2) | ((uint64_t)1 << 5) | ((uint64_t)filter << 6)) | ((int64_t)mipDistance << 32);
            miptbp1 = (int64_t)(((uint64_t)mipWidth << 14) | ((uint64_t)mip1 << 20) | ((uint64_t)1 << 34) | ((uint64_t)mip2 << 40)) | ((int64_t)1 << 54);
            clamp = (uint64_t)clampU | ((uint64_t)clampV << 2) | ((uint64_t)material << 24);

            regs->tex0.d = tex0;
            regs->tex1.d = tex1;
            regs->miptbp1.d = miptbp1;
            regs->clamp.d = clamp;
            regs->end = 0;
        } else {
            uint64_t filterBits;
            uint64_t tex1Word;
            uint64_t clampWord;

            templateTex0 = VisGifTemplates[material * 3];
            template3 = material * 3;
            templateTex1 = VisGifTemplates[template3 + 1];
            templateMip = VisGifTemplates[template3 + 2];
            filterBits = ((uint64_t)filter << 6) | 0x20;
            tex1Word = (templateTex1 & 0x1C) | filterBits | ((uint64_t)mipDistance << 32);
            clampWord = (uint64_t)clampU | ((uint64_t)clampV << 2) | ((uint64_t)material << 24);
            regs->tex0.d = templateTex0;
            regs->tex1.d = tex1Word;
            regs->miptbp1.d = templateMip;
            regs->clamp.d = clampWord;
            regs->end = 0;
        }
    }
}

// A shrub draw's GS register block (the same memory as ShrubDraw): TEX1, CLAMP, MIPTBP1
// and TEX0, one per qword. Before loading, TEX1 holds the mip distance and filter and
// CLAMP the wrap modes; the material index sits in the MIPTBP1 slot.
struct ShrubDrawRegs {
    GsRegWord tex1;         // 0x00
    int64_t pad08;
    GsRegWord clamp;        // 0x10
    int64_t pad18;
    GsRegWord miptbp1;      // 0x20
    int64_t pad28;
    GsRegWord tex0;         // 0x30
    int64_t pad38;
};

// The texture of a shrub class's billboard.
struct BillboardTexDef {
    int16_t width;
    int16_t height;
    int16_t mipCount;
    int16_t clut;
    int16_t tex;
    int16_t mip1;
    int16_t mip2;
    int16_t mip3;
};

extern int16_t ShrubClassOClasses[];
extern int32_t ShrubClassIndex;

// Registers a shrub class: relocates its packets, builds its billboard's GS texture
// registers and each draw's, from the level textures (or the special templates).
void ParseShrubClass(char *classData, TextureDef *texDefs, char *texRefs, BillboardTexDef *billboardTex, int32_t oClass)
{
    ShrubClass *shrubClass = (ShrubClass *)classData;
    int32_t packet;
    int32_t index;
    int32_t mipDist;
    uint8_t *classTexRefs;
    ShrubBillboard *packedBillboard;
    ShrubBillboard *billboard;
    ShrubDrawList *list;
    ShrubDrawRegs *regs;

    ShrubClassLookup[oClass] = ShrubClassIndex;
    ShrubClassOClasses[ShrubClassIndex] = oClass;
    ShrubClasses[ShrubClassIndex] = shrubClass;
    shrubClass->s_class = ShrubClassIndex;
    mipDist = FastFloatToInt(shrubClass->mip_dist * 1024.0f);
    ShrubMipDists[ShrubClassIndex] = mipDist;
    ShrubClassIndex++;
    shrubClass->instances = 0;
    shrubClass->instance_cnt = 0;

    if (shrubClass->palette != 0)
        shrubClass->palette = (int32_t *)((int32_t)shrubClass->palette + (int32_t)shrubClass);

    for (packet = 0; packet < shrubClass->packet_cnt; packet++)
        shrubClass->packets[packet].data = (void *)((int32_t)shrubClass->packets[packet].data + (int32_t)shrubClass);

    packedBillboard = shrubClass->billboard;
    if (packedBillboard != 0) {
        int32_t mipDistance;
        int32_t filter;

        billboard = (ShrubBillboard *)((int32_t)packedBillboard + (int32_t)shrubClass);
        shrubClass->billboard = billboard;
        mipDistance = ((GsRegWord *)billboard->tex_1)->w[0];
        filter = ((GsRegWord *)billboard->tex_1)->w[1];
        if (billboardTex != 0) {
            int32_t widths[4];
            int32_t uLog;
            int32_t vLog;
            int32_t gsBlock;
            uint64_t miptbp1;
            int32_t width;
            int32_t level;
            int32_t mipCount;
            int32_t clut;
            int32_t tex;
            int32_t mip1;
            int32_t mip2;
            int32_t mip3;

            width = billboardTex->width;
            for (level = 0; level < 4; level++) {
                widths[level] = width >> (level + 6);
                if (widths[level] <= 0)
                    widths[level] = 1;
            }

            uLog = FastLog2(billboardTex->width);
            vLog = FastLog2(billboardTex->height);
            mipCount = billboardTex->mipCount;
            clut = billboardTex->clut;
            gsBlock = GSmemBase >> 8;
            tex = billboardTex->tex + gsBlock;
            mip1 = billboardTex->mip1 + gsBlock;
            mip2 = billboardTex->mip2 + gsBlock;
            mip3 = billboardTex->mip3 + gsBlock;

            // The signed/unsigned casts keep the compiler from regrouping the ORs, as in retail.
            billboard->tex_1[0] = (int64_t)(((uint64_t)(mipCount - 1) << 2) | ((uint64_t)1 << 5) | ((uint64_t)filter << 6)) | ((int64_t)mipDistance << 32);
            billboard->tex_0[0] = (int64_t)((uint64_t)((int64_t)tex | ((int64_t)widths[0] << 14) | ((int64_t)GS_PSMT8 << 20) | ((int64_t)uLog << 26)) | ((uint64_t)vLog << 30) | ((uint64_t)1 << 34) | ((uint64_t)(clut + gsBlock) << 37)) | ((int64_t)4 << 61);
            miptbp1 = (uint64_t)mip1 | ((uint64_t)widths[1] << 14);
            miptbp1 |= (uint64_t)mip2 << 20;
            miptbp1 |= (uint64_t)widths[2] << 34;
            miptbp1 |= (uint64_t)mip3 << 40;
            miptbp1 |= (uint64_t)widths[3] << 54;
            billboard->mip_1[0] = miptbp1;
        } else {
            int32_t templateIndex;
            int32_t template3;
            uint64_t templateTex0;
            uint64_t templateTex1;
            uint64_t templateMip;
            uint64_t filterBits;
            uint64_t tex1;

            // The last template.
            for (templateIndex = 0; VisGifTemplates[(templateIndex + 1) * 3] != 0; templateIndex++) {
            }

            templateTex0 = VisGifTemplates[templateIndex * 3];
            template3 = templateIndex * 3;
            templateTex1 = VisGifTemplates[template3 + 1];
            templateMip = VisGifTemplates[template3 + 2];
            filterBits = ((uint64_t)filter << 6) | 0x20;
            tex1 = (templateTex1 & 0x1C) | filterBits | ((uint64_t)mipDistance << 32);
            billboard->tex_0[0] = templateTex0;
            billboard->mip_1[0] = templateMip;
            billboard->tex_1[0] = tex1;
            // Retail reloads billboardTex->width below rather than reusing it; clearing the
            // pointer here keeps that.
            billboardTex = 0;
        }
    }

    classTexRefs = (uint8_t *)&ShrubTexLookup[ShrubClassLookup[oClass]];
    CopyVec4Inline((Vec4 *)classTexRefs, (Vec4 *)texRefs);

    for (packet = 0; packet < shrubClass->packet_cnt; packet++) {
        list = (ShrubDrawList *)shrubClass->packets[packet].data + 1;
        regs = (ShrubDrawRegs *)((char *)list + list->skip_qwords * 16 + 0x10);
        for (index = 0; index < list->draw_cnt; index++) {
            int32_t material;
            int32_t clampU;
            int32_t filter;
            int32_t mipDistance;
            int32_t clampV;

            material = classTexRefs[regs->miptbp1.w[0]];
            mipDistance = regs->tex1.w[0];
            filter = regs->tex1.w[1];
            clampU = regs->clamp.w[0];
            clampV = regs->clamp.w[1];
            if (texDefs != 0) {
                TextureDef *texDef;
                int32_t width;
                int32_t texWidth;
                int32_t mipWidth;
                int32_t uLog;
                int32_t vLog;
                int32_t gsBlock;
                int32_t mip2;
                int32_t mip1;
                int32_t mipCount;
                uint64_t tex0;
                uint64_t tex1;
                uint64_t miptbp1;
                uint64_t clamp;

                texDef = &texDefs[material];
                width = (uint16_t)texDef->width << 16;
                texWidth = width >> 22;
                mipWidth = width >> 23;
                if (texWidth <= 0)
                    texWidth = 1;

                if (mipWidth <= 0)
                    mipWidth = 1;

                uLog = FastLog2(width >> 16);
                vLog = FastLog2(texDef->height);
                gsBlock = GSmemBase >> 8;
                mipCount = texDef->mipCount;
                width = texDef->clut + gsBlock;
                mip1 = texDef->mip1 + gsBlock;
                mip2 = texDef->mip2 + gsBlock;
                tex1 = (int64_t)(((uint64_t)(mipCount - 1) << 2) | ((uint64_t)1 << 5) | ((uint64_t)filter << 6)) | ((int64_t)mipDistance << 32);
                clamp = (uint64_t)clampU | ((uint64_t)clampV << 2) | ((uint64_t)material << 24);
                miptbp1 = (int64_t)(((uint64_t)mipWidth << 14) | ((uint64_t)mip1 << 20) | ((uint64_t)1 << 34) | ((uint64_t)mip2 << 40)) | ((int64_t)1 << 54);
                tex0 = (int64_t)((uint64_t)(((int64_t)texWidth << 14) | ((int64_t)GS_PSMT8 << 20) | ((int64_t)uLog << 26)) | ((uint64_t)vLog << 30) | ((uint64_t)1 << 34) | ((uint64_t)width << 37)) | ((int64_t)4 << 61);
                regs->tex1.d = tex1;
                regs->clamp.d = clamp;
                regs->miptbp1.d = miptbp1;
                regs->tex0.d = tex0;
            } else {
                int32_t template3;
                uint64_t templateTex0;
                uint64_t templateTex1;
                uint64_t templateMip;
                uint64_t filterBits;
                uint64_t tex1;
                uint64_t clamp;

                templateTex0 = VisGifTemplates[material * 3];
                template3 = material * 3;
                templateTex1 = VisGifTemplates[template3 + 1];
                templateMip = VisGifTemplates[template3 + 2];
                filterBits = ((uint64_t)filter << 6) | 0x20;
                tex1 = (templateTex1 & 0x1C) | filterBits | ((uint64_t)mipDistance << 32);
                clamp = (uint64_t)clampU | ((uint64_t)clampV << 2) | ((uint64_t)material << 24);
                regs->tex1.d = tex1;
                regs->clamp.d = clamp;
                regs->miptbp1.d = templateMip;
                regs->tex0.d = templateTex0;
            }
            regs++;
        }
    }
}

// Relocates the level's tfrags and sets up the GS registers of each of their textures.
void ParseTfrag(char *data, int16_t *texDefs)
{
    TfragHeader *header = (TfragHeader *)data;
    float lodDist;
    char *base;

    float *headerLodDist = &header->lodDist;  // read through a pointer, as retail

    TfragsCnt = header->count;
    lodDist = *headerLodDist;
    TfragDists[0] = lodDist * 6.0f;
    TfragDists[1] = lodDist * 4.0f;
    TfragDists[2] = lodDist + lodDist;
    SetTfragDists();

    base = data + header->tfragOffset;
    Tfrags = (Tfrag *)base;

    int32_t count = TfragsCnt;

    for (int32_t index = 0; index < count; index++)
        ((Tfrag *)base)[index].data = base + (int32_t)((Tfrag *)base)[index].data;

    for (int32_t tfragIndex = 0; tfragIndex < TfragsCnt; tfragIndex++) {
        for (int32_t gifIndex = 0; gifIndex < Tfrags[tfragIndex].gifCount; gifIndex++) {
            uint64_t *gifRegs = (uint64_t *)(Tfrags[tfragIndex].data + Tfrags[tfragIndex].gifOffset + gifIndex * sizeof(TfragGifDef));
            int32_t texIndex = ((TfragGifDef *)gifRegs)->texIndex;
            int32_t mipDist = ((TfragGifDef *)gifRegs)->mipDist;
            int32_t filter = ((TfragGifDef *)gifRegs)->filter;
            int32_t clampU = ((TfragGifDef *)gifRegs)->clampU;
            int32_t clampV = ((TfragGifDef *)gifRegs)->clampV;
            int16_t *texDef = texDefs + texIndex * 8;
            int32_t texWidth = texDef[TEXDEF_WIDTH] >> 6;
            int32_t mipWidth = texDef[TEXDEF_WIDTH] >> 7;
            int32_t uLog;
            int32_t vLog;
            int32_t gsBlock;
            uint64_t tex0, tex1, clamp, miptbp1;

            if (texWidth <= 0)
                texWidth = 1;

            if (mipWidth <= 0)
                mipWidth = 1;

            uLog = FastLog2(texDef[TEXDEF_WIDTH]);
            vLog = FastLog2(texDef[TEXDEF_HEIGHT]);
            gsBlock = GSmemBase >> 8;
            tex0 = SCE_GS_SET_TEX0(0, texWidth, GS_PSMT8, uLog, vLog, 1, 0, texDef[TEXDEF_CLUT] + gsBlock, 0, 0, 0, 4);
            tex1 = SCE_GS_SET_TEX1(0, texDef[TEXDEF_MIP_COUNT] - 1, 1, filter, 0, 0, (uint32_t)mipDist);
            clamp = (uint64_t)clampU | ((uint64_t)clampV << 2) | ((uint64_t)texIndex << 24);
            miptbp1 = SCE_GS_SET_MIPTBP1(0, mipWidth, texDef[TEXDEF_MIP1] + gsBlock, 1, texDef[TEXDEF_MIP2] + gsBlock, 1);

            *gifRegs = tex0;
            gifRegs += 2;
            *gifRegs = tex1;
            gifRegs += 2;
            *gifRegs = clamp;
            gifRegs += 2;
            *gifRegs = miptbp1;
            gifRegs[2] = 0;
        }
    }
}

void ParseColl(char *data)
{
    int32_t *offsets = (int32_t *)data;

    if (offsets[0])
        CollOutput.grid = data + offsets[0];

    if (offsets[1]) {
        HeroCollision = (HeroCollHeader *)(data + offsets[1]);
        for (int32_t cell = 0; cell < HeroCollision->cellCount; cell++)
            HeroCollision->cells[cell].data = (char *)HeroCollision + (int32_t)HeroCollision->cells[cell].data;
    }
}

// One moby class's memory use, for the debug listing.
struct MobyClassSize {
    float oClass;
    float size;     // KB
};

// Prints the level's moby classes by memory use, largest first.
void PrintMobyMemory(int32_t *classRecord, int32_t count)
{
    MobyClassSize classes[512];
    int32_t classIndex;
    int32_t sortIndex;
    int32_t printIndex;
    int32_t sorted;

    for (classIndex = 0; classIndex < count; classIndex++, classRecord += 8) {
        classes[classIndex].oClass = (float)classRecord[1];
        if (classRecord[0] == 0) {
            classes[classIndex].size = 0;
        } else {
            // A class's data runs up to the next class's (or the one after it).
            if (classRecord[8] != 0)
                classes[classIndex].size = FastIntToFloat(classRecord[8] - classRecord[0]) * (1.0f / 1024.0f);
            else
                classes[classIndex].size = FastIntToFloat(classRecord[0x10] - classRecord[0]) * (1.0f / 1024.0f);

            classes[classIndex + 1].oClass = -1.0f;
            classes[classIndex + 1].size = 0;
        }
    }

    do {
        sorted = 1;
        for (sortIndex = 0; sortIndex < count; sortIndex++) {
            if (classes[sortIndex].size < classes[sortIndex + 1].size) {
                float oClass = classes[sortIndex].oClass;
                float size = classes[sortIndex].size;

                sorted = 0;
                classes[sortIndex].oClass = classes[sortIndex + 1].oClass;
                classes[sortIndex].size = classes[sortIndex + 1].size;
                classes[sortIndex + 1].oClass = oClass;
                classes[sortIndex + 1].size = size;
            }
        }
    } while (!sorted);

    for (printIndex = 0; printIndex < count; printIndex++) {
        int32_t oClass = FastFloatToInt(classes[printIndex].oClass);

        printf_stub("moby %d:      %.1fK\n", oClass, classes[printIndex].size);
    }
}

void STUB_RET_255950(void *data, int32_t count)
{
}

// Builds the level's objects from its gameplay file. Unless reload is set, the file is read
// from the disc first; then it is unpacked into the memory slot's level data and every
// section is copied to its runtime buffer, starting at that memory. Returns the memory left
// after the particles.
char *ResetLevelData(int32_t reload)
{
    GameplayHeader *header = (GameplayHeader *)MemSlots.vu1_chain[0];
    char *mem = (char *)MemSlots.levelData;
    float *shipSpawn;
    int16_t *mobyIndexRemap = MobyIndexRemap;
    // The level in the moby loop, then a group's offset and end flag in the group loop.
    int32_t levelOrGroup;

    if (reload == 0) {
        if (videoModePal)
            music_LoadFileSync(mem, bootAssets.gameplayPal.offset, bootAssets.gameplayPal.length);

        else
            music_LoadFileSync(mem, bootAssets.gameplayNtsc.offset, bootAssets.gameplayNtsc.length);

        gameplayFile = mem;
    }

    FlushCache(0);
    WadDecompress(gameplayFile, header);
    FlushCache(0);

    FastMemSet(&Hero, 0, 0x2310);
    FastMemSet(&GameCamera, 0, 0x3A0);
    FastMemSet(AnimLayerPool, 0, 0x180);
    srand(1234);

    if (videoModePal) {
        if (transStepScale == 1.0f)
            SetNtscPalTiming(1);
    }

    else if (transStepScale != 1.0f) {
        SetNtscPalTiming(0);
    }

    CollOutput.jointCache = CollMobyJointCache;
    CollOutput.jointCacheKeys = CollJointCacheKeys;
    CollOutput.jointCacheNext = 0;
    CollOutput.collCount = 0;
    CollOutput.damageNext = 0;
    FastMemSetZero(MobyGrids, 0x10000);
    FastMemSetZero(MobyGridAlloc, 0x60);

    {
        // GameplaySettings is decoded as words here; the float entries keep their stored bits.
        int32_t *settings = (int32_t *)((char *)header + header->settings);
        int32_t *shipSettings;

        VC.backR = *settings++;
        VC.backG = *settings++;
        VC.backB = *settings++;
        level_FogR = *settings++;
        level_FogG = *settings++;
        level_FogB = *settings++;
        shipSpawn = (float *)(settings + 5);
        shipSettings = settings + 9;
        level_FogNearDist = *(float *)settings;
        level_FogFarDist = *(float *)(settings + 1);
        level_FogNearIntensity = *(float *)(settings + 2);
        level_FogFarIntensity = *(float *)(settings + 3);
        HeroDeathHeight = *(float *)(settings + 4);
        settings += 12;
        bootSpaceTransitionState.shipSplinePath = shipSettings[0];
        bootSpaceTransitionState.shipCameraStartCuboid = shipSettings[1];
        bootSpaceTransitionState.shipCameraEndCuboid = shipSettings[2];
    }

    UpdateFog();
    TfragDrawDist = 512000.0f;
    TieDrawDist = 720.0f;
    ShrubDrawDist = 500.0f;
    MobyDrawDist = 500;
    PartClipDist = 0x1F4000;
    SetBackgroundColor(VC.backR, VC.backG, VC.backB);
    VU0_loadMicroProgram(LightVU0Program);

    FastMemSetZero(PointLights, 0x100);
    FastMemSetZero(PointLightData, 0x180);
    FastMemSetZero(DirectionalLights, 0x400);

    {
        char *section = (char *)header + header->directionalLights;
        int32_t lightCount = *(int32_t *)section;

        section += 0x10;
        if (lightCount >= MAX_DIRECTIONAL_LIGHTS) {
            printf_stub("!!!! Too many directional lights !!!! - Lighting will look bogus as a penalty.\n");
            lightCount = MAX_DIRECTIONAL_LIGHTS;
        }

        if (lightCount != 0)
            FastMemCopy32(DirectionalLights, section, lightCount << 6);
    }

    if (header->blenders != 0) {
        char *section = (char *)header + header->blenders;

        BlenderCnt = *(int32_t *)section;
        section += 0x10;
        if (BlenderCnt != 0) {
            FastMemCopy32(BlenderInfo, section, BlenderCnt << 4);
            FastMemCopy32(Blenders, section + (BlenderCnt << 4), BlenderCnt << 7);

            for (int32_t index = 0; index < BlenderCnt; index++) {
                Blender *blender = &Blenders[index];

                if (blender->dLightA < 0)
                    blender->dLightA = BLENDER_LIGHT_DEFAULT;

                if (blender->dLightB < 0)
                    blender->dLightB = BLENDER_LIGHT_DEFAULT;
            }
        }
    }

    else {
        BlenderCnt = 0;
    }

    for (int32_t index = 0; index < TfragsCnt; index++)
        Tfrags[index].point_lights = 0xFFFF;

    {
        int32_t index = 0;

        while (index < TfragsCnt) {
            uint16_t *list = (uint16_t *)SPR_TFRAG_LIGHT_LIST;

            for (int32_t count = 0; count < 0x3FF && index < TfragsCnt; count++) {
                *list = index;
                list++;
                index++;
            }

            *list = 0xFFFF;
            LightTfrags((void *)SPR_TFRAG_LIGHT_LIST);
        }
    }

    if (header->help[0] != 0) {
        char *messages = (char *)header + header->help[gameLanguage];
        int32_t size;

        Help.num_message = *(int32_t *)messages;
        messages += 4;
        size = *(int32_t *)messages;
        messages += 4;
        HelpMsgs = (HelpMsg *)mem;
        size += 3;
        size &= ~3;
        size -= 8;
        FastMemCopy32(mem, messages, size);

        // The text offsets count from the start of the help section.
        for (int32_t index = 0; index < Help.num_message; index++) {
            int32_t delta = (int32_t)HelpMsgs - 8;

            HelpMsgs[index].text += delta;
        }

        mem = (char *)(((uint32_t)mem + size + 0x3F) & 0xFFFFFFC0);
    }

    {
        char *record = (char *)header + header->ties;
        int32_t count = *(int32_t *)record;
        int32_t index;
        int32_t lastClass;

        TieInstances = (TieInstance *)mem;
        record += 0x10;
        TieCnt = count;
        mem += count << 5;
        if (count != 0)
            FastMemSet(TieInstances, 0, count << 5);

        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        TieMatrices = (TieMatrix *)mem;
        mem += TieCnt * 0x1C0;
        if (TieCnt != 0)
            FastMemSet(TieMatrices, 0, TieCnt * 0x1C0);

        lastClass = -1;
        TieInstanceEnd = TieInstances + TieCnt;

        for (index = 0; index < TieCnt; index++) {
            TieInstance *tie = TieInstances + index;
            TieMatrix *matrix = TieMatrices + index;
            int32_t occlusionId;
            float scale;

            tie->tieClass = TieClassLookup[*(int32_t *)record];
            if (tie->tieClass != lastClass) {
                TieClasses[tie->tieClass]->instances = tie;
                TieClasses[tie->tieClass]->instance_cnt = 0;
                lastClass = tie->tieClass;
            }

            TieClasses[tie->tieClass]->instance_cnt++;
            tie->matrix = matrix;
            tie->drawDist = (float)*(int32_t *)(record + 4);
            tie->point_lights = 0xFFFF;
            tie->dir_lights_upd = 0;
            tie->dirLights = 0;
            occlusionId = *(int32_t *)(record + 0xC);
            CopyVec4Inline(&matrix->mtx.v0, (Vec4 *)(record + 0x10));
            CopyVec4Inline(&matrix->mtx.v1, (Vec4 *)(record + 0x20));
            CopyVec4Inline(&matrix->mtx.v2, (Vec4 *)(record + 0x30));
            CopyVec4Inline(&matrix->mtx.v3, (Vec4 *)(record + 0x40));
            tie->occlIndex = occlusionId;
            record += 0x50;

            matrix->mtx.v3.w = TieClasses[tie->tieClass]->scale;
            FastVecMtx3Mult((Vec4 *)tie, (Vec4 *)&TieClasses[tie->tieClass]->bsphere, &matrix->mtx);
            scale = FastVec3Length2(&matrix->mtx.v0);
            scale = FastMaxF(scale, FastVec3Length2(&matrix->mtx.v1));
            tie->bSphere.rad = TieClasses[tie->tieClass]->bsphere.rad * FastMaxF(scale, FastVec3Length2(&matrix->mtx.v2));
            FastScaleVec4((Vec4 *)tie, (Vec4 *)tie, matrix->mtx.v3.w);
            FastVec3Add((Vec4 *)tie, (Vec4 *)tie, &matrix->mtx.v3);

            TieMatrices[index].mtx.v0.w = 1.0f / FastVec3Length2(&TieMatrices[index].mtx.v0);
            TieMatrices[index].mtx.v1.w = 1.0f / FastVec3Length2(&TieMatrices[index].mtx.v1);
            TieMatrices[index].mtx.v2.w = 1.0f / FastVec3Length2(&TieMatrices[index].mtx.v2);

            FastMemCopy32(matrix->colors, record, 0x80);
            record += 0x80;
            tie->dirLights = *(uint16_t *)record;
            record += 0x10;
        }
    }

    {
        uint16_t *list = (uint16_t *)SPR_LIGHT_LIST;

        for (int32_t index = 0; index < TieCnt; index++)
            *list++ = index;

        *list = 0xFFFF;
        LightTies((void *)SPR_LIGHT_LIST);
    }

    {
        char *record = (char *)header + header->shrubs;
        int32_t count = *(int32_t *)record;
        int32_t lastClass;
        int32_t index;

        ShrubInstances = (ShrubInstance *)mem;
        record += 0x10;
        ShrubCnt = count;
        mem += count << 5;
        if (count != 0)
            FastMemSet(ShrubInstances, 0, count << 5);

        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        ShrubMatrices = (ShrubMatrix *)mem;
        mem += ShrubCnt << 6;
        if (ShrubCnt != 0)
            FastMemSet(ShrubMatrices, 0, ShrubCnt << 6);

        ShrubVertexColors = (uint8_t *)mem;
        mem += ShrubCnt * 0x60;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (ShrubCnt != 0)
            FastMemSet(ShrubVertexColors, 0, ShrubCnt * 0x60);

        lastClass = -1;
        ShrubColorBuffer.colors = ShrubVertexColors;
        ShrubInstanceEnd = ShrubInstances + ShrubCnt;

        for (index = 0; index < ShrubCnt; index++) {
            ShrubInstance *shrub = ShrubInstances + index;
            ShrubMatrix *matrix = ShrubMatrices + index;
            int32_t shrubClass = ShrubClassLookup[*(int32_t *)record];
            float scale;

            shrub->s_class = shrubClass;
            if (shrubClass != lastClass) {
                lastClass = shrubClass;
                ShrubClasses[shrubClass]->instances = shrub;
                ShrubClasses[shrubClass]->instance_cnt = 0;
            }

            ShrubClasses[shrubClass]->instance_cnt++;
            shrub->index = index;
            shrub->draw_dist = *(float *)(record + 4);
            if (shrub->draw_dist < 16.0f)
                shrub->draw_dist = 16.0f;

            shrub->dir_lights_upd = 0;
            shrub->point_lights = 0xFFFF;

            if (ShrubClasses[shrubClass]->billboard != 0) {
                float billboardDist;

                shrub->bboard_dist = FastFloatToInt(ShrubClasses[shrubClass]->billboard->fade_dist);
                billboardDist = FastIntToFloat(shrub->bboard_dist) + 24.0f;
                if (shrub->draw_dist < billboardDist)
                    shrub->draw_dist = billboardDist;
            }

            CopyVec4Inline(&matrix->mtx.v0, (Vec4 *)(record + 0x10));
            CopyVec4Inline(&matrix->mtx.v1, (Vec4 *)(record + 0x20));
            CopyVec4Inline(&matrix->mtx.v2, (Vec4 *)(record + 0x30));
            CopyVec4Inline(&matrix->mtx.v3, (Vec4 *)(record + 0x40));
            record += 0x50;

            matrix->mtx.v3.w = ShrubClasses[shrubClass]->scale;

            {
                float sideScale = (FastVec3Length2(&matrix->mtx.v0) + FastVec3Length2(&matrix->mtx.v1)) * 0.5f;
                float upScale = FastVec3Length2(&matrix->mtx.v2);
                int32_t fixedSide = FastFloatToInt(sideScale * 4096.0f);
                int32_t fixedUp = FastFloatToInt(upScale * 4096.0f);

                if (fixedUp > 0x10000)
                    fixedUp = 0x10000;

                if (fixedSide > 0x10000)
                    fixedSide = 0x10000;

                matrix->packedScale = fixedSide | (fixedUp << 16);
            }

            {
                int32_t red;
                int32_t green;
                int32_t blue;

                red = *(int32_t *)record;
                record += 4;
                green = *(int32_t *)record;
                record += 4;
                blue = *(int32_t *)record;
                record += 8;
                green = (green << 8) | 0x80000000;
                matrix->color = (blue << 16) | green | red;
            }

            shrub->dir_lights = *(uint16_t *)record;
            record += 0x10;

            FastVecMtx3Mult((Vec4 *)shrub, (Vec4 *)ShrubClasses[shrubClass], &matrix->mtx);
            scale = FastVec3Length2(&matrix->mtx.v0);
            scale = FastMaxF(scale, FastVec3Length2(&matrix->mtx.v1));
            shrub->bSphere.rad = ShrubClasses[shrubClass]->bSphere.rad * FastMaxF(scale, FastVec3Length2(&matrix->mtx.v2));
            FastScaleVec4((Vec4 *)shrub, (Vec4 *)shrub, matrix->mtx.v3.w);
            FastVec3Add((Vec4 *)shrub, (Vec4 *)shrub, &matrix->mtx.v3);
        }
    }

    {
        uint16_t *list = (uint16_t *)SPR_LIGHT_LIST;

        for (int32_t index = 0; index < ShrubCnt; index++)
            *list++ = index;

        *list = 0xFFFF;
        LightShrubs((void *)SPR_LIGHT_LIST);
    }

    // Each shrub's colour is the average of its 24 vertex colours.
    for (int32_t index = 0; index < ShrubCnt; index++) {
        uint8_t *color = ShrubVertexColors + index * 0x60;
        int32_t red = 0;
        int32_t green = 0;
        int32_t blue = 0;
        int32_t count = 24;

        for (int32_t vertex = 0; vertex < count; vertex++) {
            red += color[0];
            green += color[1];
            blue += color[2];
            color += 4;
        }

        green /= count;
        blue /= count;
        red /= count;
        // 0x1C is ShrubMatrix::averageColor; written through a byte offset because indexing the struct array changes the addressing.
        *(int32_t *)((char *)ShrubMatrices + index * sizeof(ShrubMatrix) + 0x1C) = (blue << 16) | (green << 8) | red;
    }

    if (header->cameras != 0) {
        char *record = (char *)header + header->cameras;
        int32_t count = *(int32_t *)record;

        ImportCameras = (ImportCamera *)mem;
        record += 0x10;
        ImportCameraCnt = count;
        mem += count << 5;
        if (count != 0)
            FastMemSet(ImportCameras, 0, count << 5);

        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);

        for (int32_t index = 0; index < ImportCameraCnt; index++) {
            ImportCameras[index].type = *(int32_t *)record;
            record += 4;
            ImportCameras[index].pos[0] = ((float *)record)[0];
            ImportCameras[index].pos[1] = ((float *)record)[1];
            ImportCameras[index].pos[2] = ((float *)record)[2];
            record += 0xC;
            ImportCameras[index].rot[0] = ((float *)record)[0];
            ImportCameras[index].rot[1] = ((float *)record)[1];
            ImportCameras[index].rot[2] = ((float *)record)[2];
            record += 0xC;
            ImportCameras[index].pVar = *(int32_t *)record;
            record += 4;
        }
    }

    if (header->sounds != 0) {
        char *record = (char *)header + header->sounds;
        int32_t count = *(int32_t *)record;

        record += 0x10;
        audioState.soundInstanceCnt = count;
        if (count != 0) {
            int32_t size = count * 0x90;
            int32_t index;

            audioState.soundInstances = (SoundInstance *)mem;
            mem += size;
            mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
            FastMemSet(audioState.soundInstances, 0, size);

            for (index = 0; index < audioState.soundInstanceCnt; index++) {
                SoundInstance *sound = audioState.soundInstances + index;

                FastMemCopy32(sound, record, 0x90);
                record += 0x90;
                sound_SetupAmbientFunctions(sound);
            }
        }

        else {
            audioState.soundInstances = 0;
        }
    }

    {
        char *record = (char *)header + header->mobys;
        int32_t extraMobys;
        int32_t spawned = 0;
        int32_t recordCnt;
        char *nextRecord;
        int32_t index;

        recordCnt = *(int32_t *)record;
        record += 4;
        extraMobys = *(int32_t *)record;
        record += 0xC;
        MobyInstances = (MobyInstance *)mem;
        FastMemSet(mem, 0, (recordCnt + extraMobys) << 8);

        for (index = 0; index < recordCnt; index++) {
            int32_t levelFlagIdx;
            int32_t flags;
            int32_t uid;
            int32_t bolts;
            int32_t boltsAlt;
            int32_t boltsBase;
            int32_t boltsAdjusted;
            uint8_t mapSlot = MAPSLOT_NONE;
            int32_t skip = 0;

            nextRecord = record + ((*(int32_t *)record >> 2) << 2);
            record += 4;
            levelFlagIdx = *(int32_t *)record;
            record += 4;
            flags = *(int32_t *)record;
            record += 4;
            uid = *(int32_t *)record;
            record += 4;
            bolts = *(int32_t *)record;
            record += 4;
            boltsAlt = *(int32_t *)record;
            record += 4;
            boltsBase = bolts;
            boltsAdjusted = boltsBase;

            if (flags != 0) {
                levelOrGroup = Level;
                if (flags & MOBYSPAWN_MAP_SLOT)
                    mapSlot = FindOrAssignBoltSourceSlot(levelOrGroup, uid);

                else
                    mapSlot = MAPSLOT_UNSET;

                if (CheckpointObjState[uid] != 0) {
                    skip = 1;
                }

                else if (flags & (MOBYSPAWN_LEVEL_FLAG | MOBYSPAWN_NO_LEVEL_FLAG)) {
                    if (CheckpointLevelFlags[levelFlagIdx] == 0xFF) {
                        if (flags & MOBYSPAWN_NO_LEVEL_FLAG) {
                            boltsBase = boltsAlt;
                            if ((CheckpointBits[uid >> 5] >> (uid & 0x1F)) & 1)
                                boltsAdjusted = (boltsBase + 1) / 2;

                            else
                                boltsAdjusted = boltsBase;
                        }

                        else {
                            skip = 1;
                        }
                    }

                    else {
                        if (flags & MOBYSPAWN_LEVEL_FLAG) {
                            if ((LevelCheckpointBits[Level][uid >> 5] >> (uid & 0x1F)) & 1)
                                boltsAdjusted = (bolts + 1) / 2;
                        }

                        else {
                            skip = 1;
                        }
                    }
                }

                else if (flags & MOBYSPAWN_IF_CHECKPOINT) {
                    if ((CheckpointBits[uid >> 5] >> (uid & 0x1F)) & 1)
                        skip = 1;
                }

                else if ((flags & (MOBYSPAWN_IF_CHECKPOINT | MOBYSPAWN_IF_LEVEL)) == MOBYSPAWN_IF_LEVEL) {
                    if ((LevelCheckpointBits[Level][uid >> 5] >> (uid & 0x1F)) & 1)
                        skip = 1;
                }
            }

            if (skip) {
                mobyIndexRemap[index] = -1;
            }

            else {
                MobyInstance *moby;
                int32_t onGround;
                float groundOffset;
                int32_t pVar;
                int32_t red;
                int32_t green;
                int32_t blue;
                int32_t light;

                {
                    int16_t *slot = mobyIndexRemap + index;

                    *slot = spawned;
                }
                moby = MobyInstances + spawned;
                InitMobyInstance(moby, *(int32_t *)record);
                record += 4;
                moby->boltSourceSlot = mapSlot;
                moby->uid = uid;
                moby->levelFlagIdx = levelFlagIdx;
                moby->bolts = boltsAdjusted;
                moby->baseBolts = boltsBase;
                if (moby->pClass != 0)
                    moby->scale = moby->pClass->scale * *(float *)record;

                record += 4;
                moby->drawDistance = *(uint16_t *)record;
                record += 4;
                moby->updateDistance = *(uint8_t *)record;
                record += 0xC;
                moby->pos.x = ((float *)record)[0];
                moby->pos.y = ((float *)record)[1];
                moby->pos.z = ((float *)record)[2];
                record += 0xC;
                moby->rotation.x = ((float *)record)[0];
                moby->rotation.y = ((float *)record)[1];
                moby->rotation.z = ((float *)record)[2];
                record += 0xC;
                moby->group = *(uint8_t *)record;
                record += 4;
                onGround = *(int32_t *)record;
                record += 4;
                groundOffset = *(float *)record;
                record += 4;

                if (onGround != 0) {
                    float ground = MB_CollLineDown(&moby->pos, 0.5f, 0);

                    if (0.0f < ground)
                        moby->pos.z = ground + groundOffset;
                }

                record += 4;
                pVar = *(int32_t *)record;
                moby->occlIndex = OCCL_NONE;
                record += 4;
                moby->pVar = (void *)pVar;
                if (*(int32_t *)record == 0)
                    moby->occlIndex = 0;

                record += 4;
                if (moby->pClass != 0)
                    moby->pClass->modeBits |= *(uint16_t *)record;

                moby->modeBits |= *(uint16_t *)record;
                record += 4;
                if (moby->pClass != 0)
                    PostUpdateMoby(moby);

                red = *(int32_t *)record;
                record += 4;
                green = *(int32_t *)record;
                record += 4;
                blue = *(int32_t *)record;
                record += 4;
                light = *(int32_t *)record;
                record += 4;
                moby->colorManipulator = (blue << 16) + (green << 8) + red;
                SetMobyLights(moby, moby->colorManipulator, 0, 0, 0);
                moby->color = light;
                if (*(int32_t *)record != -1)
                    Map_RegisterLevelObject(moby, *(int32_t *)record);

                spawned++;
            }

            record = nextRecord;
        }

        MobyInstancePermEnd = MobyInstances + spawned;
        MobyInstancePermEnd->state = 0xFF;
        mem += (spawned + extraMobys) << 8;
        mobyVars = mem;
        mem += extraMobys << 7;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        MobyInstanceEnd = (MobyInstance *)((int32_t)MobyInstances + ((spawned + extraMobys) << 8) - 0x100);
    }

    if (header->pvarData != 0) {
        char *pvarData = (char *)header + header->pvarData;
        PvarEntry *pvarTable = (PvarEntry *)((char *)header + header->pvarTable);
        MobyInstance *moby;

        for (int32_t index = 0; index < ImportCameraCnt; index++) {
            int32_t entry = ImportCameras[index].pVar;

            if (entry < 0) {
                ImportCameras[index].pVar = 0;
            }

            else {
                int32_t size = pvarTable[entry].size;
                char *source = pvarData + pvarTable[entry].offset;

                ImportCameras[index].pVar = (int32_t)mem;
                FastMemCopy16(mem, source, size);
                pvarTable[entry].offset = (int32_t)mem;
                mem += size;
            }
        }

        for (int32_t index = 0; index < audioState.soundInstanceCnt; index++) {
            int32_t entry = (int32_t)audioState.soundInstances[index].pVar;

            if (entry < 0) {
                audioState.soundInstances[index].pVar = 0;
            }

            else {
                int32_t size = pvarTable[entry].size;
                char *source = pvarData + pvarTable[entry].offset;

                audioState.soundInstances[index].pVar = mem;
                FastMemCopy16(mem, source, size);
                pvarTable[entry].offset = (int32_t)mem;
                mem += size;
            }
        }

        for (moby = MobyInstances; moby != MobyInstancePermEnd; moby++) {
            int32_t entry = (int32_t)moby->pVar;

            if (entry < 0) {
                moby->pVar = 0;
            }

            else {
                int32_t size = pvarTable[entry].size;
                char *source = pvarData + pvarTable[entry].offset;

                moby->pVar = mem;
                FastMemCopy16(mem, source, size);
                pvarTable[entry].offset = (int32_t)mem;
                mem += size;
            }
        }

        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
    }

    if (header->mobyLinks != 0) {
        int32_t *link = (int32_t *)((char *)header + header->mobyLinks);
        PvarEntry *pvarTable = (PvarEntry *)((char *)header + header->pvarTable);

        while (link[0] >= 0) {
            int32_t pVar = pvarTable[link[0]].offset;
            int32_t fieldOffset = link[1];

            if (pVar >= (int32_t)header) {
                int32_t *field = (int32_t *)(pVar + fieldOffset);

                if (*field >= 0)
                    *field = mobyIndexRemap[*field];
            }

            link += 2;
        }
    }

    if (header->pvarPointers != 0) {
        int32_t *fix = (int32_t *)((char *)header + header->pvarPointers);
        PvarEntry *pvarTable = (PvarEntry *)((char *)header + header->pvarTable);

        while (fix[0] >= 0) {
            int32_t pVar = pvarTable[fix[0]].offset;
            int32_t fieldOffset = fix[1];

            if (pVar >= (int32_t)header) {
                int32_t *field = (int32_t *)(pVar + fieldOffset);

                *field += pVar;
            }

            fix += 2;
        }
    }

    if (header->mobyGroups != 0) {
        char *section = (char *)header + header->mobyGroups;
        char *groups = mem;
        int32_t *offsets;
        int32_t groupCnt;
        int32_t size;

        groupCnt = *(int32_t *)section;
        section += 4;
        size = *(int32_t *)section;
        offsets = (int32_t *)(section + 0xC);
        mem += size;
        section = (char *)offsets + (groupCnt << 2);
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (size != 0)
            FastMemCopy16(groups, section, size);

        FastMemSet(MobyGroupEntries, 0, 0x1C0);

        for (int32_t index = 0; index < groupCnt; index++, offsets++) {
            levelOrGroup = *offsets;
            if (levelOrGroup >= 0) {
                int32_t entry = (int32_t)(groups + levelOrGroup);
                uint16_t *source;
                int16_t *out;

                MobyGroupEntries[index] = (int16_t *)entry;
                source = (uint16_t *)entry;
                out = (int16_t *)source;
                MobySdata15FFF4 = index + 1;

                do {
                    int32_t groupWord = *source;
                    int16_t moby;

                    levelOrGroup = *(int16_t *)source;
                    entry = (groupWord & 0x7FFF) << 1;
                    entry += (int32_t)mobyIndexRemap;
                    levelOrGroup &= MOBY_GROUP_END;
                    moby = *(int16_t *)entry;
                    if (moby >= 0)
                        *out++ = moby;

                    if (levelOrGroup) {
                        if ((int32_t)MobyGroupEntries[index] < (int32_t)out)
                            out[-1] |= MOBY_GROUP_END;

                        else
                            MobyGroupEntries[index] = 0;

                        break;
                    }

                    source++;
                } while (!levelOrGroup);
            }
        }
    }

    if (header->sharedData != 0) {
        char *section = (char *)header + header->sharedData;
        char *shared = mem;
        PvarEntry *pvarTable;
        int32_t size;
        int32_t fixCnt;

        size = *(int32_t *)section;
        section += 4;
        fixCnt = *(int32_t *)section;
        section += 0xC;
        mem += size;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (size != 0)
            FastMemCopy16(shared, section, size);

        section += size;
        pvarTable = (PvarEntry *)((char *)header + header->pvarTable);

        for (int32_t index = 0; index < fixCnt; index++) {
            int32_t word = *(int32_t *)section;
            int32_t fieldOffset = word >> 16;
            int32_t pVar = pvarTable[word & 0xFFFF].offset;

            if (pVar >= (int32_t)header)
                *(int32_t *)(pVar + fieldOffset) = (int32_t)(shared + *(int32_t *)(section + 4));

            section += 8;
        }
    }

    if (header->splines != 0) {
        char *section = (char *)header + header->splines;
        char *source;
        int32_t size;

        SplineCnt = *(int32_t *)section;
        source = section + *(int32_t *)(section + 4);
        size = *(int32_t *)(section + 8);
        SplineData = mem;
        mem += size;
        section += 0x10;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (size != 0)
            FastMemCopy16(SplineData, source, size);

        for (int32_t index = 0; index < SplineCnt; index++) {
            Splines[index] = (MobyPath *)(SplineData + *(int32_t *)section);
            section += 4;
        }
    }

    if (header->grindPaths != 0) {
        char *section = (char *)header + header->grindPaths;
        char *source;
        char *data;
        int32_t count;
        int32_t size;
        int32_t index;

        count = *(int32_t *)section;
        GrindPathCnt = count;
        source = section + *(int32_t *)(section + 4);
        size = *(int32_t *)(section + 8);
        GrindPaths = (GrindPath *)mem;
        mem += count << 5;
        section += 0x10;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);

        if (count > 0) {
            GrindPath *path = GrindPaths;

            index = count;
            do {
                CopyVec4Inline((Vec4 *)&path->bSphere, (Vec4 *)section);
                section += 0x10;
                path->unk14 = *(int32_t *)section;
                section += 0x10;
                path++;
            } while (--index != 0);
        }

        data = mem;
        mem += size;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (size != 0)
            FastMemCopy16(data, source, size);

        for (index = 0; index < GrindPathCnt; index++) {
            GrindPaths[index].data = data + *(int32_t *)section;
            section += 4;
        }
    }

    if (header->pills != 0) {
        char *section = (char *)header + header->pills;
        int32_t count = *(int32_t *)section;

        Pills = mem;
        PillCnt = count;
        section += 0x10;
        mem += count * 0x90;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (count != 0)
            FastMemSet(Pills, 0, count * 0x90);

        for (int32_t index = 0; index < PillCnt; index++) {
            FastMemCopy32(Pills + index * 0x90, section, 0x90);
            section += 0x80;
        }
    }

    if (header->cuboids != 0) {
        char *section = (char *)header + header->cuboids;
        int32_t count = *(int32_t *)section;

        CuboidVolumes = (Cuboid *)mem;
        section += 0x10;
        CuboidCnt = count;
        mem += count << 7;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (count != 0)
            FastMemSet(CuboidVolumes, 0, count << 7);

        for (int32_t index = 0; index < CuboidCnt; index++) {
            FastMemCopy32(CuboidVolumes + index, section, 0x80);
            section += 0x80;
        }
    }

    if (header->spheres != 0) {
        char *section = (char *)header + header->spheres;
        int32_t count = *(int32_t *)section;

        SphereVolumes = (Sphere *)mem;
        section += 0x10;
        SphereCnt = count;
        mem += count << 7;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (count != 0)
            FastMemSet(SphereVolumes, 0, count << 7);

        for (int32_t index = 0; index < SphereCnt; index++) {
            FastMemCopy32(SphereVolumes + index, section, 0x80);
            section += 0x80;
        }
    }

    if (header->cylinders != 0) {
        char *section = (char *)header + header->cylinders;
        int32_t count = *(int32_t *)section;

        CylinderVolumes = (Cylinder *)mem;
        section += 0x10;
        CylinderCnt = count;
        mem += count << 7;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (count != 0)
            FastMemSet(CylinderVolumes, 0, count << 7);

        for (int32_t index = 0; index < CylinderCnt; index++) {
            FastMemCopy32(CylinderVolumes + index, section, 0x80);
            section += 0x80;
        }
    }

    if (header->camCollGrid != 0) {
        char *section = (char *)header + header->camCollGrid;
        int32_t size = *(int32_t *)section;

        CamCollGrid = mem;
        section += 0x10;
        size += 0x4000;
        mem += size;
        FastMemCopy32(CamCollGrid, section, size);
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
    }

    if (header->pointLightGrid != 0) {
        char *section = (char *)header + header->pointLightGrid;
        int32_t size = *(int32_t *)section;

        PointLightGrid = mem;
        section += 0x10;
        size += 0x4000;
        mem += size;
        FastMemCopy32(PointLightGrid, section, size);
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
    }

    if (header->pointLights != 0) {
        char *section = (char *)header + header->pointLights;
        int32_t count = *(int32_t *)section;

        PointLightRecords = mem;
        section += 0x10;
        PointLightRecordCnt = count;
        mem += count << 5;
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (count != 0)
            FastMemCopy32(PointLightRecords, section, count << 5);
    }

    if (header->envSamples != 0) {
        char *section = (char *)header + header->envSamples;
        int32_t count = *(int32_t *)section;

        EnvSamples = (EnvSample *)mem;
        EnvSampleCnt = count;
        section += 0x10;
        mem += count * sizeof(EnvSample);
        mem = (char *)(((uint32_t)mem + 0x3F) & 0xFFFFFFC0);
        if (count != 0)
            FastMemCopy32(EnvSamples, section, count * sizeof(EnvSample));
    }

    PartInstances = (PartInstance *)mem;
    mem += 0x20000;
    PartIndexTop = -1;
    PartIndexNext = 0;
    PartActiveCnt = 0;
    FastMemSetZero(PartAlloc, 0x200);

    bootSpaceTransitionState.spaceship = 0;
    if (0.0f < shipSpawn[0]) {
        MobyInstance *moby;

        if (Level == LEVEL_GEMLIK && bootSpaceTransitionState.shipVariant == SHIP_VARIANT_GEMLIK) {
            if (SpaceshipPreplaced != 0) {
                for (moby = MobyInstances; moby->state != MOBY_LIST_END; moby++) {
                    if ((int16_t)moby->oClass == SpaceshipOClasses[bootSpaceTransitionState.shipVariant]) {
                        SetupSpaceShipVars(moby);
                        MB_SetAnimationNoBlend(moby, 1, 0);
                        break;
                    }
                }
            }
        }

        if (bootSpaceTransitionState.spaceship == 0) {
            float spawnRotation;

            moby = CreateMoby(SpaceshipOClasses[bootSpaceTransitionState.shipVariant]);
            moby->pos.x = shipSpawn[0];
            moby->pos.y = shipSpawn[1];
            moby->pos.z = shipSpawn[2];
            spawnRotation = shipSpawn[3];
            moby->pUpdate = UpdateMoby_Spaceship;
            moby->drawDistance = 0xFF;
            moby->rotation.z = spawnRotation;
            moby->updateDistance = 16;
            moby->modeBits &= ~NO_UPDATE;
            MB_SetAnimationNoBlend(moby, 1, 0);
            PostUpdateMoby(moby);
            bootSpaceTransitionState.spaceship = moby;
            Map_RegisterLevelObject(moby, 0);
        }
    }

    if (OcclGrid != 0 && header->occlusion != 0) {
        int32_t *mapping = (int32_t *)((char *)header + header->occlusion);
        int32_t *section = mapping;
        int32_t tfragMappingCnt;
        int32_t tieMappingCnt;
        int32_t mobyMappingCnt;
        int32_t tfragsStale = 1;
        int32_t tiesStale;

        tfragMappingCnt = mapping[0];
        tieMappingCnt = mapping[1];
        mobyMappingCnt = mapping[2];
        mapping += 4;

        if (TfragsCnt == tfragMappingCnt) {
            tfragsStale = 0;
            for (int32_t index = 0; index < tfragMappingCnt; index++) {
                if (Tfrags[index].occlId != mapping[1])
                    tfragsStale = 1;

                mapping += 2;
            }
        }

        else {
            mapping += tfragMappingCnt * 2;
        }

        tiesStale = 1;
        if (TieInstanceEnd - TieInstances == tieMappingCnt) {
            tiesStale = 0;
            for (int32_t index = 0; index < tieMappingCnt; index++) {
                int32_t occlId = (uint16_t)mapping[1];

                if (TieInstances[index].occlIndex != occlId)
                    tiesStale = 1;

                mapping += 2;
            }
        }

        else {
            mapping += tieMappingCnt * 2;
        }

        {
            MobyInstance *moby;
            int32_t stale = 0;
            int32_t missing = 0;
            int32_t occluded = 0;

            for (moby = MobyInstances; moby->state != MOBY_LIST_END; moby++) {
                if (moby->occlIndex != OCCL_NONE) {
                    int32_t uid = (int16_t)moby->uid;
                    int32_t entry;

                    occluded++;
                    for (entry = 0; entry < mobyMappingCnt; entry++) {
                        if (mapping[entry * 2 + 1] == uid)
                            break;
                    }

                    if (entry == mobyMappingCnt) {
                        moby->occlIndex = OCCL_NONE;
                        stale = 1;
                        missing++;
                    }

                    else {
                        int32_t bit = mapping[entry * 2];

                        moby->occlIndex = ((bit >> 3) << 8) | (1 << (bit & 7));
                    }
                }
            }

            if (stale)
                printf_stub("***\nocclusion out of date on mobys (%d / %d)\n***\n", missing, occluded);
        }

        if (tfragsStale) {
            printf_stub("***\nocclusion out of date on tfrag\n***\n");
            for (int32_t index = 0; index < TfragsCnt; index++)
                Tfrags[index].occlIndex = OCCL_NONE;
        }

        else {
            mapping = section + 4;
            for (int32_t index = 0; index < tfragMappingCnt; index++) {
                int32_t bit = mapping[0];

                Tfrags[index].occlIndex = ((bit >> 3) << 8) | (1 << (bit & 7));
                mapping += 2;
            }
        }

        if (tiesStale) {
            TieInstance *tie;
            int32_t missing = 0;
            int32_t occluded = 0;

            mapping = &section[tfragMappingCnt * 2 + 4];
            for (tie = TieInstances; tie != TieInstanceEnd; tie++) {
                int32_t occlId = tie->occlIndex;
                int32_t entry;

                occluded++;
                for (entry = 0; entry < tieMappingCnt; entry++) {
                    if (mapping[entry * 2 + 1] == occlId)
                        break;
                }

                if (entry == tieMappingCnt) {
                    tie->occlIndex = OCCL_NONE;
                    missing++;
                }

                else {
                    int32_t bit = mapping[entry * 2];

                    tie->occlIndex = ((bit >> 3) << 8) | (1 << (bit & 7));
                }
            }

            printf_stub("***\nocclusion out of date on ties (%d / %d)\n***\n", missing, occluded);
        }

        else {
            mapping = &section[tfragMappingCnt * 2 + 4];
            for (int32_t index = 0; index < tieMappingCnt; index++) {
                int32_t bit = mapping[0];

                TieInstances[index].occlIndex = ((bit >> 3) << 8) | (1 << (bit & 7));
                mapping += 2;
            }
        }

        Debug.occlusionMode = 2;
    }

    else {
        MobyInstance *moby;
        TieInstance *tie;

        printf_stub("***\nno occlusion\n***\n");
        for (moby = MobyInstances; moby != MobyInstanceEnd; moby++)
            moby->occlIndex = OCCL_NONE;

        for (tie = TieInstances; tie != TieInstanceEnd; tie++)
            tie->occlIndex = OCCL_NONE;

        for (int32_t index = 0; index < TfragsCnt; index++)
            Tfrags[index].occlIndex = OCCL_NONE;

        Debug.occlusionMode = 0;
    }

    ResetDrawGlobals();
    Hero_ResetHero();
    Hero_InitStuff();
    Camera_init();
    UpdateCameras();
    InitPadRing();
    EnableFontColors();

    MobyIdListA[0] = 0;
    MobyIdListB[0] = 0;
    MobyIdListC[0] = 0;
    worldUpdateTime = 0;
    LevelSdata15F63C = 0;
    if (bootSpaceTransitionState.spaceship != 0)
        bootSpaceTransitionState.spaceship->lights = Hero.moby->lights;

    switch (Level) {
    case 2:
    case 5:
    case 6:
    case 7:
    case 8:
    case 10:
        ScreenColorEffectLevel = &ScreenColorEffectSpace;
        break;

    default:
        ScreenColorEffectLevel = &ScreenColorEffectDefault;
        break;
    }

    ScreenColorEffectNow = ScreenColorEffectLevel;
    return mem;
}

int32_t SetupLevelWadBuffer(void)
{
    // The level WAD goes at the top of RAM, page aligned and with room for its header.
    int32_t size = (bootAssets.frontbin.length * 0x800 + 0x1057) & 0xFFFFF000;

    levelRoot = (int32_t *)((int32_t)(LevelWadBufferEnd - size) & ~0xF);

    // The sound bank is read in right after the 0x60-byte header.
    levelRoot[LEVEL_WAD_SOUND_BANK] = 0x60;
    music_LoadBankFromEE((char *)levelRoot + levelRoot[LEVEL_WAD_SOUND_BANK], bootAssets.frontbin.offset, bootAssets.frontbin.length);

    return 1;
}


#define SECTOR_SHIFT 11
#define ROUND_UP_4K(bytes) (((bytes) + 0xFFF) & 0xFFFFF000)

// How long a stalled read may run before the drive is slowed down and the read retried.
#define CD_STALL_FRAMES 720

enum LevelLoadStage {
    LOAD_STAGE_SOUND_BANK_READ,
    LOAD_STAGE_SPACESHIP_READ,
    LOAD_STAGE_GAMEPLAY_READ,
    LOAD_STAGE_STOP_SOUNDS,
    LOAD_STAGE_UNLOAD_BANK,
    LOAD_STAGE_RESOLVE_UNLOAD,
    LOAD_STAGE_LOAD_BANK,
    LOAD_STAGE_RESOLVE_BANK,
};

// Top of the IOP memory the level streams its archives into, working downwards.
extern char IopLevelTop[];
extern int16_t SpaceshipVariant[];
extern int32_t cdStallFrames;
extern int32_t cdSlowedDown;
extern int32_t cdSpindleControl;
extern uint32_t levelSoundBank;
extern int32_t videoModePal;

int32_t music_LoadBankFromEE(void *destination, int32_t sector, int32_t sectors);
void sound_LoadBankCB(uint32_t bank, uint64_t userData);

// One step of streaming the level's IOP files (sound bank, spaceship and gameplay
// archives) and swapping in the new sound bank. Returns 1 once everything is loaded.
int32_t LoadLevelFiles(void)
{
    int32_t ship = SpaceshipVariant[0] + 1;
    int32_t bytes;
    int32_t sector;
    int32_t sectors;
    char *gameplayBuffer;
    char *spaceshipBuffer;
    char *soundBankBuffer;

    if (sceCdSync(1) != 0) {
        cdStallFrames++;

        if (cdSpindleControl == 1 && cdStallFrames > CD_STALL_FRAMES) {
            int32_t retryStage;

            cdSlowedDown = cdSpindleControl;
            retryStage = LevelLoad.stage - 1;
            cdSpindleControl = 0;
            if ((uint16_t)retryStage < 3)
                LevelLoad.stage = retryStage;

            sceCdBreak();
        }
        return 0;
    }

    if (sceCdGetError() != 0 && cdSlowedDown == 0) {
        int32_t retryStage;

        cdSlowedDown = 1;
        retryStage = LevelLoad.stage - 1;
        cdSpindleControl = 0;
        if ((uint16_t)retryStage < 3)
            LevelLoad.stage = retryStage;
    }

    switch ((int16_t)LevelLoad.stage) {
    case LOAD_STAGE_SOUND_BANK_READ:
        if (videoModePal)
            bytes = ROUND_UP_4K(bootAssets.gameplayPal.length << SECTOR_SHIFT);
        else
            bytes = ROUND_UP_4K(bootAssets.gameplayNtsc.length << SECTOR_SHIFT);

        gameplayBuffer = IopLevelTop - bytes;
        bytes = ROUND_UP_4K(bootAssets.spaceships[ship].length << SECTOR_SHIFT);
        spaceshipBuffer = gameplayBuffer - bytes;
        sectors = bootAssets.soundBank.length;
        bytes = ROUND_UP_4K(sectors << SECTOR_SHIFT);
        soundBankBuffer = spaceshipBuffer - bytes;
        sector = bootAssets.soundBank.offset;

        LevelLoad.spaceships = spaceshipBuffer;
        LevelLoad.gameplay = gameplayBuffer;
        LevelLoad.soundBank = (SoundBankWad *)soundBankBuffer;

        music_LoadBankFromEE(soundBankBuffer, sector, sectors);
        LevelLoad.stage++;
        break;

    case LOAD_STAGE_SPACESHIP_READ:
        music_LoadBankFromEE(LevelLoad.spaceships, bootAssets.spaceships[ship].offset, bootAssets.spaceships[ship].length);
        LevelLoad.stage++;
        break;

    case LOAD_STAGE_GAMEPLAY_READ:
        if (videoModePal)
            music_LoadBankFromEE(LevelLoad.gameplay, bootAssets.gameplayPal.offset, bootAssets.gameplayPal.length);
        else
            music_LoadBankFromEE(LevelLoad.gameplay, bootAssets.gameplayNtsc.offset, bootAssets.gameplayNtsc.length);

        LevelLoad.stage++;
        break;

    case LOAD_STAGE_STOP_SOUNDS:
        if (LevelLoad.hold)
            return 0;

        snd_StopAllSounds();

        if (levelSoundBank != 0)
            LevelLoad.stage++;
        else
            LevelLoad.stage = LOAD_STAGE_LOAD_BANK;
        break;

    case LOAD_STAGE_UNLOAD_BANK:
        if (snd_FlushSoundCommands())
            return 0;

        snd_UnloadBank(levelSoundBank);
        levelSoundBank = 0;
        LevelLoad.stage++;
        break;

    case LOAD_STAGE_RESOLVE_UNLOAD:
        if (snd_FlushSoundCommands())
            return 0;

        snd_ResolveBankXREFS();
        LevelLoad.stage++;
        break;

    case LOAD_STAGE_LOAD_BANK:
        if (snd_FlushSoundCommands())
            return 0;

        levelSoundBank = 0xFFFFFFFF;
        snd_BankLoadFromEE_CB((char *)(LevelLoad.soundBank->bankOffset + (int32_t)LevelLoad.soundBank), sound_LoadBankCB, (uint32_t)&levelSoundBank);
        LevelLoad.stage++;
        break;

    case LOAD_STAGE_RESOLVE_BANK:
        if (snd_FlushSoundCommands())
            return 0;

        if (levelSoundBank == 0xFFFFFFFF)
            return 0;

        snd_ResolveBankXREFS();
        return 1;
    }

    return 0;
}


// Retail clears the hint's next time with an unaligned store.
struct UnalignedHintTime {
    char unk0[0x10];
    int32_t nextTime __attribute__((packed, aligned(1)));
};


// The core header's sound table: spans of 4-byte sound references (offset from the
// table, count), the level's own first, then one per moby class.
struct SoundSpan {
    int16_t offset;
    int16_t count;
};

#define LEVEL_TEXTURE_REF(texDef, texData) \
    ((texData) + (texDef).offset + (FastLog2((texDef).width) << 28))
#define KILOBYTES(bytes) (FastIntToFloat((int32_t)(bytes)) * (1.0f / 1024.0f))
#define MEGABYTES(bytes) (FastIntToFloat((int32_t)(bytes)) * (1.0f / 1048576.0f))
#define OS_MEMORY_SIZE 0x100000

extern int32_t MobyRefCurrent;      // the moby reference last loaded, -1 for none
extern uint64_t VisGifSpecialTemplate3[3];
extern int32_t DrawSdata15F40C;     // the level's texture data
extern int32_t EffectTextureData;     // the level's effect texture data
extern uint8_t occlCharTable[][16];
extern int32_t TfragTexCnt;
extern int32_t TfragTexLocs[];
extern int32_t MobyTextureCount;     // moby texture count
extern int32_t MobyTexLocs[];
extern char MemoryMapNewline[];
extern char *OcclOct;
extern int32_t EffectTableCnt;
extern int32_t *EffectTableEntries;
extern int32_t *EffectTableOffsets;
extern int32_t TieTexCnt;
extern int32_t ShrubTexCnt;
extern int32_t TieTexLocs[];
extern int32_t ShrubTexLocs[];
extern TextureDef MobyTexDefs[];
extern int32_t savedLevelSoundBank;
extern int32_t MobyRefCnt;
extern int32_t MobyRefOClasses[];
extern char *MobyRefData[];
extern int32_t MobyRefUnk[];
extern u_long128 MobyRefTexRefs[];
extern int16_t MobyRefSounds[][16];
extern SoundDef *LevelSounds;
extern int32_t LevelSoundCnt;
extern char LevelProgramEnd[];
extern int32_t LevelUnkVars[16];

void ParseTieClass(char *classData, TextureDef *texDefs, char *texRefs, int32_t oClass);
void UpdateMobysInitial(void);

// Loads the level: (on a full load) its core data, textures, classes, sounds and spaceship,
// then its gameplay objects. keep restores the checkpoint state instead of clearing it.
int32_t InitLevelFromWad(int32_t full, int32_t keep)
{
    MEMSLOTS *slots = &MemSlots;
    LevelCoreHeader *header = (LevelCoreHeader *)slots->vu1_chain[0];
    int32_t *levelFile = (int32_t *)LevelLoad.soundBank;  // the level WAD
    char *base;
    int32_t used;
    char *soundRefs;
    char *mem;
    char *end;
    SoundSpan *span;
    TextureDef *mobyTexDefs;
    TextureDef *tfragTexDefs;
    TextureDef *tieTexDefs;
    TextureDef *shrubTexDefs;
    char *soundTable;
    int32_t entryIndex;
    int32_t refIndex;
    int32_t soundCnt;
    int32_t soundIndex;
    int32_t tfragTex, mobyTex, tieTex, shrubTex;
    int32_t mobyRef;
    char *seqOffset;
    int32_t seq;
    char *mobyRefEntry;
    int32_t var;
    int32_t classIndex;
    int32_t sound;
    char *classEntry;

    if (full)
        LoadHudBanks();

    base = (char *)slots->levelBase;
    if (full) {
        FastMemCopy16(header, (char *)(levelFile[4] + (int32_t)levelFile), levelFile[5]);
        DrawSdata15F40C = 0;
        FastMemCopy32(CheckpointLevelFlags, occlCharTable[Level], 0x10);
        ParsePermGsRam((char *)(levelFile[6] + (int32_t)levelFile), header->permTexCnt, (PermGsTexture *)((char *)header + header->permTexs));
        savedLevelSoundBank = levelSoundBank;
        FlushCache(0);
        used = WadDecompress((char *)(levelFile[0x14] + (int32_t)levelFile), base);
        DrawSdata15F40C = (int32_t)(base + header->texData);

        VisGifSpecialTemplate[0] = SCE_GS_SET_TEX0((GSmemBase + header->tex128) >> 8, 2, GS_PSMT8, 7, 7, 1, 0, (GSmemBase + header->clut128) >> 8, 0, 0, 0, 4);
        VisGifSpecialTemplate[1] = 0x0000FFA0000000E0;
        VisGifSpecialTemplate[2] = 0x0040000400004000;
        VisGifSpecialTemplateAlt[0] = SCE_GS_SET_TEX0((GSmemBase + header->tex64) >> 8, 1, GS_PSMT8, 6, 6, 1, 0, (GSmemBase + header->clut64) >> 8, 0, 0, 0, 4);
        VisGifSpecialTemplateAlt[1] = 0x0000FFA0000000E0;
        VisGifSpecialTemplateAlt[2] = 0x0040000400004000;
        VisGifSpecialTemplate3[0] = SCE_GS_SET_TEX0((GSmemBase + header->tex128B) >> 8, 2, GS_PSMT8, 7, 7, 1, 0, (GSmemBase + header->clut128B) >> 8, 0, 0, 0, 4);
        VisGifSpecialTemplate3[1] = 0x0000FFA0000000E0;
        VisGifSpecialTemplate3[2] = 0x0040000400004000;

        tfragTexDefs = (TextureDef *)((char *)header + header->tfragTexs);
        TfragTexCnt = header->tfragTexCnt;
        for (tfragTex = 0; tfragTex < TfragTexCnt; tfragTex++)
            TfragTexLocs[tfragTex] = LEVEL_TEXTURE_REF(tfragTexDefs[tfragTex], DrawSdata15F40C);

        mobyTexDefs = (TextureDef *)((char *)header + header->mobyTexs);
        MobyTextureCount = header->mobyTexCnt;
        for (mobyTex = 0; mobyTex < MobyTextureCount; mobyTex++)
            MobyTexLocs[mobyTex] = LEVEL_TEXTURE_REF(mobyTexDefs[mobyTex], DrawSdata15F40C);

        FastMemCopy16(MobyTexDefs, mobyTexDefs, MobyTextureCount * 16);

        tieTexDefs = (TextureDef *)((char *)header + header->tieTexs);
        TieTexCnt = header->tieTexCnt;
        for (tieTex = 0; tieTex < TieTexCnt; tieTex++)
            TieTexLocs[tieTex] = LEVEL_TEXTURE_REF(tieTexDefs[tieTex], DrawSdata15F40C);

        shrubTexDefs = (TextureDef *)((char *)header + header->shrubTexs);
        ShrubTexCnt = header->shrubTexCnt;
        for (shrubTex = 0; shrubTex < ShrubTexCnt; shrubTex++)
            ShrubTexLocs[shrubTex] = LEVEL_TEXTURE_REF(shrubTexDefs[shrubTex], DrawSdata15F40C);

        ParseTfrag(base + header->tfrags, (int16_t *)((char *)header + header->tfragTexs));
        if (header->occlusion)
            OcclGrid = base + header->occlusion;
        else
            OcclGrid = 0;

        if (header->sky)
            ParseSky(base + header->sky);
        else
            Sky = 0;

        ParseColl(base + header->collision);

        for (entryIndex = 0, classEntry = (char *)header + header->mobyClasses; entryIndex < header->mobyClassCnt; entryIndex++, classEntry += 0x20)
            ParseMoby(*(int32_t *)classEntry ? base + *(int32_t *)classEntry : 0, (int16_t *)((char *)header + header->mobyTexs), classEntry + 0x10, *(int32_t *)(classEntry + 4));

        PrintMobyMemory((int32_t *)((char *)header + header->mobyClasses), header->mobyClasses);

        // Ratchet's animations, shared by every level.
        for (seq = 0, seqOffset = (char *)header + header->ratchetSeqs; seq < MobyClasses[0]->sequenceCount; seq++, seqOffset += 4) {
            if (*(int32_t *)seqOffset) {
                MobyClasses[0]->animations[seq] = (MobySeq *)(base + *(int32_t *)seqOffset);
                ParseMobySeq(MobyClasses[0], seq);
            }
        }

        MobyRefCurrent = -1;
        mobyRefEntry = (char *)header + header->mobyRefs;
        MobyRefBuffer = 0;
        MobyRefCnt = header->mobyRefCnt;
        for (mobyRef = 0; mobyRef < header->mobyRefCnt; mobyRef++, mobyRefEntry += 0x10) {
            MobyRefOClasses[mobyRef] = *(int32_t *)(mobyRefEntry + 4);
            MobyRefData[mobyRef] = base + *(int32_t *)mobyRefEntry;
            MobyRefUnk[mobyRef] = *(int32_t *)(mobyRefEntry + 8);
            {
                int32_t texRefsOffset = (uint8_t)MobyClassLookup[*(int32_t *)(mobyRefEntry + 4)] * 32 + 0x10;

                CopyVec4Inline((Vec4 *)&MobyRefTexRefs[mobyRef], (Vec4 *)((char *)header + header->mobyClasses + texRefsOffset));
            }
        }

        for (entryIndex = 0, classEntry = (char *)header + header->tieClasses; entryIndex < header->tieClassCnt; entryIndex++, classEntry += 0x20)
            ParseTieClass(base + *(int32_t *)classEntry, (TextureDef *)((char *)header + header->tieTexs), classEntry + 0x10, *(int32_t *)(classEntry + 4));

        STUB_RET_255950((char *)header + header->tieClasses, header->tieClassCnt);

        for (entryIndex = 0, classEntry = (char *)header + header->shrubClasses; entryIndex < header->shrubClassCnt; entryIndex++, classEntry += 0x30)
            ParseShrubClass(base + *(int32_t *)classEntry, (TextureDef *)((char *)header + header->shrubTexs), classEntry + 0x10, (BillboardTexDef *)(classEntry + 0x20), *(int32_t *)(classEntry + 4));

        EffectTextureData = (int32_t)(base + header->fxTexData);
        ParseEffectTexs((int32_t *)((char *)header + header->fxTexs), header->fxTexCnt);

        if (header->effectTable) {
            RelocEffectTable((int32_t *)(base + header->effectTable));
        } else {
            EffectTableCnt = 0;
            EffectTableEntries = 0;
            EffectTableOffsets = 0;
        }

        if (header->byteGrid) {
            LoadByteGrid((int32_t *)(base + header->byteGrid));
        } else {
            byteGridStride = 0;
            byteGridRows = 0;
            byteGridMax = 0;
            byteGridMin = 0;
            byteGridData = 0;
        }

        if (header->occlOct)
            OcclOct = base + header->occlOct;
        else
            OcclOct = 0;

        {
            char *partTexData = base + header->partTexData;
            char *partTexDefs = (char *)header + header->partTexs;

            ParseParticleTexs((int32_t *)((char *)header + header->partTexDefs), (int32_t)partTexData, (int32_t *)partTexDefs, header->partTexCnt);
        }

        // The level's sounds, then each moby class's.
        soundTable = (char *)header + header->sounds;
        span = (SoundSpan *)soundTable;
        mem = (char *)((uint32_t)(base + used + 0x3F) & ~0x3F);
        soundCnt = span->count;
        LevelSounds = (SoundDef *)mem;
        LevelSoundCnt = soundCnt;
        FastMemCopy32(mem, soundTable + span->offset, soundCnt * 32);
        span++;
        mem += soundCnt * 32;
        soundRefs = soundTable + span->offset;
        for (sound = 0; sound < LevelSoundCnt; sound++) {
            if (LevelSounds[sound].index >= span->count) {
                printf_stub("internal level sound mismatch\n");
                LevelSounds[sound].index = -1;
            } else {
                LevelSounds[sound].index = *(uint16_t *)(soundRefs + LevelSounds[sound].index * 4);
            }
            LevelSounds[sound].bank_index = levelSoundBank;
        }

        end = mem + 0x3F;
        span++;
        for (classIndex = 0; classIndex < MobyClassIndex; classIndex++, span++) {
            MobyClass *mobyClass = MobyClasses[classIndex];

            if (mobyClass == 0) {
                for (refIndex = 0; refIndex < MobyRefCnt; refIndex++)
                    if (MobyRefOClasses[refIndex] == MobyOClasses[classIndex])
                        break;

                if (refIndex < MobyRefCnt) {
                    FastMemSet(MobyRefSounds[refIndex], -1, 0x20);
                    soundRefs = soundTable + span->offset;
                    for (soundIndex = 0; soundIndex < span->count && soundIndex < 15; soundIndex++, soundRefs += 4)
                        MobyRefSounds[refIndex][soundIndex] = *(uint16_t *)soundRefs;
                }
            } else {
                if (span->count != mobyClass->soundCount)
                    printf_stub("internal moby sound mismatch on moby %d\n", MobyOClasses[classIndex]);

                soundRefs = soundTable + span->offset;
                for (soundIndex = 0; soundIndex < MobyClasses[classIndex]->soundCount; soundIndex++, soundRefs += 4) {
                    MobyClasses[classIndex]->soundDefs[soundIndex].index = *(uint16_t *)soundRefs;
                    MobyClasses[classIndex]->soundDefs[soundIndex].bank_index = levelSoundBank;
                }
            }
        }

        MemSlots.levelData = (uint8_t *)ParseMobyPack((char *)((uint32_t)end & ~0x3F), header);
    }

    MemSlots.levelEnd = (uint8_t *)ResetLevelData(full);

    if (full) {
        char *codeEnd;

        printf_stub("\n*** MEMORY MAP ***\n\n");
        printf_stub("os:             %.1fK\n", KILOBYTES(OS_MEMORY_SIZE));
        codeEnd = LevelProgramEnd;
        printf_stub("code mem:       %.1fK\n", KILOBYTES(codeEnd - OS_MEMORY_SIZE));
        printf_stub("dead space:     %.1fK\n", KILOBYTES((char *)MemSlots.base - codeEnd));
        printf_stub("vu chain bufs:  %.1fK\n", KILOBYTES(MemSlots.hudHeap - (uint8_t *)MemSlots.base));
        printf_stub("hud:            %.1fK\n", KILOBYTES(MemSlots.gadgetBuffer - MemSlots.hudHeap));
        printf_stub("gadget buffer:  %.1fK\n", KILOBYTES(MemSlots.levelBase - MemSlots.gadgetBuffer));
        if (OcclGrid != 0)
            printf_stub("tfrag geom:     %.1fK\n", KILOBYTES((uint8_t *)OcclGrid - MemSlots.levelBase));
        else if (Sky != 0)
            printf_stub("tfrag geom:     %.1fK\n", KILOBYTES((uint8_t *)Sky - MemSlots.levelBase));
        else
            printf_stub("tfrag geom:     unknown\n");

        if (OcclGrid != 0) {
            if (Sky != 0)
                printf_stub("occlusion:      %.1fK\n", KILOBYTES((int32_t)Sky - (int32_t)OcclGrid));
            else
                printf_stub("occlusion:      %.1fK\n", KILOBYTES(CollOutput.grid - (char *)OcclGrid));
        }

        if (header->sky)
            printf_stub("sky:            %.1fK\n", KILOBYTES(CollOutput.grid - (char *)Sky));

        printf_stub("collision:      %.1fK\n", KILOBYTES(DrawSdata15F40C - (int32_t)CollOutput.grid));
        printf_stub("shared vram:    %.1fK\n", KILOBYTES((PartTexs[0].tex >> 4) - DrawSdata15F40C));
        printf_stub("particle vram:  %.1fK\n", KILOBYTES(EffectTextureData - (PartTexs[0].tex >> 4)));
        printf_stub("effects vram:   %.1fK\n", KILOBYTES((char *)MobyClasses[0] - (char *)EffectTextureData));
        printf_stub("mobys:          %.1fK\n", KILOBYTES((char *)TieClasses[0] - (char *)MobyClasses[0]));
        if (header->shrubClassCnt)
            printf_stub("ties:           %.1fK\n", KILOBYTES((char *)ShrubClasses[0] - (char *)TieClasses[0]));
        else
            printf_stub("ties:           %.1fK\n", KILOBYTES((char *)TieInstances - (char *)TieClasses[0]));

        if (header->shrubClassCnt)
            printf_stub("shrubs:         %.1fK\n", KILOBYTES((char *)MobyClasses[0]->animations[0] - (char *)ShrubClasses[0]));

        printf_stub("ratchett seqs:  %.1fK\n", KILOBYTES((char *)TieInstances - (char *)MobyClasses[0]->animations[0]));
        printf_stub("tie insts:      %.1fK\n", KILOBYTES((char *)ShrubInstances - (char *)TieInstances));
        printf_stub("shrub insts:    %.1fK\n", KILOBYTES((char *)MobyInstances - (char *)ShrubInstances));
        printf_stub("moby insts:     %.1fK\n", KILOBYTES((char *)mobyVars - (char *)MobyInstances));
        printf_stub("moby pvars:     %.1fK\n", KILOBYTES((char *)SplineData - (char *)mobyVars));
        printf_stub("paths:          %.1fK\n", KILOBYTES((char *)PartInstances - (char *)SplineData));
        printf_stub("part insts:     %.1fK\n", 128.0);
        printf_stub(MemoryMapNewline);
        printf_stub("end of mem:     %.1fM\n", MEGABYTES((int32_t)PartInstances + 0x20000));
        printf_stub(MemoryMapNewline);
        {
            uint8_t *start = (uint8_t *)MemSlots.base - 0x2D0000;

            printf_stub("estimated mem:  %.1fM\n", MEGABYTES(MemSlots.levelEnd - start));
        }
        printf_stub(MemoryMapNewline);
    }

    if (keep) {
        RestoreCheckpoint();
    } else {
        ClearCheckpointData();
        for (var = 15; var >= 0; var--)
            LevelUnkVars[var] = 0;
    }

    ((UnalignedHintTime *)&ActiveHint)->nextTime = 0;
    UpdateMobysInitial();
    worldUpdateTime++;
    return 0;
}

// loaders.cpp's small data, in retail order. Defined after the functions above so they reach it
// with lui, as retail does.

// InitLevelFromWad's memory map line break.
char MemoryMapNewline[] = "\n";

// Per mission, 0xFF once its level flag is set (ResetLevelData).
uint8_t CheckpointLevelFlags[16] = { 0 };

int32_t byteGridStride = 0;
int32_t byteGridRows = 0;
float byteGridMin = 0;
float byteGridMax = 0;
uint8_t *byteGridData = 0;

// Starts streaming a chunk of the current npc scene from the disc into the scene buffer.
int32_t PreLoadNpcChunk(int32_t chunkId)
{
    uint8_t *buffer = SceneLoad.buffer;
    int32_t sector;
    int32_t length;

    if (videoModePal) {
        length = bootAssets.scenes[SceneLoad.sceneId].palChunkSectors[chunkId + 1] - bootAssets.scenes[SceneLoad.sceneId].palChunkSectors[chunkId];
        sector = bootAssets.scenes[SceneLoad.sceneId].palChunkSectors[chunkId];
    }

    else {
        length = bootAssets.scenes[SceneLoad.sceneId].chunkSectors[chunkId + 1] - bootAssets.scenes[SceneLoad.sceneId].chunkSectors[chunkId];
        sector = bootAssets.scenes[SceneLoad.sceneId].chunkSectors[chunkId];
    }

    if (length > 0) {
        music_LoadFile(buffer, sector, length);
        music_Sync(0);
    }

    return 1;
}

struct NpcChunk {
    int32_t numFrames;
    int32_t subtitles;
    int32_t speechFrame;
    int32_t mobyCount;
    int32_t cameraFrames;
    int32_t actors[1];
};

struct NpcActor {
    int32_t oClass;
    int32_t unk_04;
    int32_t unk_08;
    int32_t vars;
    MobySeq sequence;
};

void ParseNpcChunk(void)
{
    FlushCache(0);
    WadDecompress(SceneLoad.buffer, SceneLoad.decodedChunk);
    FlushCache(0);

    uint8_t *base = SceneLoad.decodedChunk;
    NpcChunk *chunk = (NpcChunk *)base;
    int32_t *actors = chunk->actors;

    SceneLoad.cameraFrame = 0;
    SceneLoad.numFrames = chunk->numFrames;
    int32_t subtitleOffset = chunk->subtitles;
    SceneLoad.speechFrame = chunk->speechFrame;
    SceneLoad.mobyCount = chunk->mobyCount;
    SceneLoad.cameraFrames = (SceneCameraFrame *)(base + chunk->cameraFrames);

    if (subtitleOffset < 0x400)
        SceneLoad.subtitles = 0;
    else
        SceneLoad.subtitles = base + subtitleOffset;

    for (int32_t actorIndex = 0; actorIndex < SceneLoad.mobyCount; actorIndex++) {
        MobySeq *sequence = (MobySeq *)(base + *actors++);
        int32_t oClass = *(int32_t *)sequence;
        sequence = (MobySeq *)&((NpcActor *)sequence)->vars;
        uint8_t *vars = base + *(int32_t *)sequence;
        sequence = (MobySeq *)((int32_t *)sequence + 1);

        if (gameMode == GAME_MODE_SPACE && actorIndex == 0 && oClass == 0x215)
            oClass = SpaceshipOClasses[bootSpaceTransitionState.shipVariant];

        MobyInstance *moby = SceneLoad.mobys[actorIndex];
        if (moby == 0) {
            moby = CreateMoby(oClass);
            int32_t animation = moby->pClass->sequenceCount;
            moby->pClass->sequenceCount = animation + 1;
            moby->updateId = animation;
            moby->modeBits |= NO_UPDATE | NO_POST_UPDATE;
            moby->animationId = animation;
            moby->drawDistance = 0x1FF;
            moby->lodTransition = 0xFF;
            moby->collision = 0;

            if (Hero.moby == 0)
                moby->lights = (((uint64_t)0xE0E0 << 16) | 0xE000) << 22;
            else
                moby->lights = Hero.moby->lights;

            if (moby->pClass->metalCount != 0)
                moby->metal = 0x18;

            SceneLoad.mobys[actorIndex] = moby;
        }

        moby->pVar = vars;
        moby->pClass->animations[moby->updateId] = sequence;
        for (int32_t frame = 0; frame < sequence->frameCount; frame++)
            sequence->frames[frame] = (MobySeqFrame *)((uint8_t *)sequence + (int32_t)sequence->frames[frame]);
    }
}

// Points SceneLoad.chunks at each chunk of the scene file just loaded into the scene buffer.
static inline void SetSceneChunks(void)
{
    SceneChunkEntry *entry = (SceneChunkEntry *)SceneLoad.buffer;
    int32_t chunk;

    for (chunk = 0; chunk < SCENE_MAX_CHUNKS && entry->length != 0; chunk++, entry++)
        SceneLoad.chunks[chunk] = SceneLoad.buffer + (entry->offset + SCENE_HEADER_SIZE);
}

void LoadWeaponCutscene(int32_t weapon)
{
    if (!videoModePal)
        music_LoadFile(SceneLoad.buffer, bootAssets.weaponScenes[weapon].offset, bootAssets.weaponScenes[weapon].length);

    else
        music_LoadFile(SceneLoad.buffer, bootAssets.palWeaponScenes[weapon].offset, bootAssets.palWeaponScenes[weapon].length);

    music_Sync(0);
    FadeToBlack(4);
    music_Sync(1);

    SetSceneChunks();
}

void ParseWeaponSceneChunk(int32_t chunk)
{
    SceneLoad.buffer = SceneLoad.chunks[chunk];
    ParseNpcChunk();
    SceneLoad.buffer = MemSlots.vu1_chain[1] + vu1_bufSize;
}

void LoadSpaceScene(int32_t scene, int32_t fadeFrames)
{
    if (!videoModePal)
        music_LoadFile(SceneLoad.buffer, bootAssets.spaceScenes[scene].offset, bootAssets.spaceScenes[scene].length);

    else
        music_LoadFile(SceneLoad.buffer, bootAssets.palSpaceScenes[scene].offset, bootAssets.palSpaceScenes[scene].length);

    if (fadeFrames) {
        music_Sync(0);
        FadeToBlack(fadeFrames);
    }

    music_Sync(1);

    SetSceneChunks();
}

void ParseSpaceSceneChunk(int32_t chunkId)
{
    SceneLoad.buffer = SceneLoad.chunks[chunkId];
    ParseNpcChunk();
    SceneLoad.buffer = MemSlots.vu1_chain[1] + vu1_bufSize;
}

extern GadgetModelEntry Gadgets[37];

void LoadMobyModel(int32_t oClass, int32_t slot)
{
    if (MobyRefCurrent >= 0 && MobyRefOClasses[MobyRefCurrent] == oClass)
        return;

    for (MobyRefCurrent = 0; MobyRefCurrent < MobyRefCnt; MobyRefCurrent++)
        if (MobyRefOClasses[MobyRefCurrent] == oClass)
            break;

    if (slot == -1)
        slot = MobyRefBuffer == 0;

    MobyRefBuffer = slot;
    MobyClass *mobyClass = (MobyClass *)(MemSlots.gadgetBuffer + slot * 0x18000);

    FlushCache(0);
    WadDecompress(MobyRefData[MobyRefCurrent], mobyClass);
    FlushCache(0);

    int32_t classIndex = (uint8_t)MobyClassLookup[oClass];
    MobyClasses[classIndex] = mobyClass;
    MobyMipDists[classIndex] = mobyClass->mipDistance;
    ParseMobyClass(mobyClass, (int16_t *)MobyTexDefs, (char *)&MobyRefTexRefs[MobyRefCurrent], oClass);

    int32_t bank = savedLevelSoundBank;
    for (int32_t sound = 0; sound < 16; sound++) {
        int32_t soundId = MobyRefSounds[MobyRefCurrent][sound];
        if (soundId >= 0) {
            MobyClasses[classIndex]->soundDefs[sound].index = soundId;
            MobyClasses[classIndex]->soundDefs[sound].bank_index = bank;
        }
    }

    for (int32_t gadget = 0; gadget < 37; gadget++) {
        if (Gadgets[gadget].oClass == oClass) {
            if (GoldWeaponFlags[gadget] != 0) {
                MobyClass *loaded = MobyClasses[classIndex];
                if (loaded->metalCount != 0) {
                    MobyPacket *packet = loaded->packets + loaded->unk_07;
                    GoldWeaponGif *gif = (GoldWeaponGif *)((char *)packet->gifs + (packet->counts - 4) * 16);
                    gif->tex0 = VisGifSpecialTemplate3[0];
                    gif->miptbp1 = VisGifSpecialTemplate3[2];
                }
            }
            break;
        }
    }
}



#define PIF_LOAD_QUEUE_SIZE 64

// One queued clut + texture upload to GS memory.
struct PifLoad {
    char *clut;             // 0x00
    int16_t clutFormat;       // 0x04
    int16_t clutBlock;        // 0x06
    char *tex;              // 0x08
    uint8_t uLog;     // 0x0C
    uint8_t vLog;     // 0x0D
    int16_t texBlock;         // 0x0E
};

extern int32_t GifLoadCnt;
extern PifLoad GifLoads[];

uint64_t QueuePifLoad(PifHeader *pPif)
{
    PifParser parser;

    parser.pClut = pPif + 1;
    parser.cSize = 0x400;
    parser.uLog = FastLog2(pPif->uSize);
    parser.vLog = FastLog2(pPif->vSize);

    parser.pTex[0] = (char *)(pPif + 1) + parser.cSize;
    int32_t address = GSloc;
    int32_t clutBlock = address >> 8;
    address += 0x400;
    int32_t textureBlock = address >> 8;
    GSloc = address + (1 << (parser.uLog + parser.vLog));

    int32_t tbw = parser.uLog - 6;
    if (tbw < 0)
        tbw = 0;
    tbw = 1 << tbw;

    GsTex0 textureRegister;
    textureRegister.bits = (uint64_t)textureBlock | ((uint64_t)tbw << 14) | ((uint64_t)GS_PSMT8 << 20) | ((uint64_t)parser.uLog << 26);
    textureRegister.bits = textureRegister.bits | ((uint64_t)parser.vLog << 30) | ((uint64_t)1 << 34) | ((uint64_t)clutBlock << 37);
    uint64_t tex0 = textureRegister.bits | ((uint64_t)4 << 61);

    if (GifLoadCnt < PIF_LOAD_QUEUE_SIZE) {
        GifLoads[GifLoadCnt].clut = (char *)parser.pClut;
        GifLoads[GifLoadCnt].clutBlock = clutBlock;
        GifLoads[GifLoadCnt].clutFormat = 0;
        GifLoads[GifLoadCnt].tex = (char *)parser.pTex[0];
        GifLoads[GifLoadCnt].uLog = parser.uLog;
        GifLoads[GifLoadCnt].vLog = parser.vLog;
        GifLoads[GifLoadCnt].texBlock = textureBlock;
        GifLoadCnt++;
    }
    return tex0;
}



// Queues an 8-bit texture and its clut for upload and returns the TEX0 register value that
// will address it.
uint64_t QueuePifLoad(int32_t uLog, int32_t vLog, char *clut, char *tex, int32_t clutAddr, int32_t texAddr)
{
    int32_t tbw = uLog - 6;
    uint64_t tex0;

    if (tbw < 0)
        tbw = 0;
    tbw = 1 << tbw;

    tex0 = SCE_GS_SET_TEX0(texAddr >> 8, tbw, GS_PSMT8, uLog, vLog, 1, 0, clutAddr >> 8, 0, 0, 0, 4);

    if (GifLoadCnt < PIF_LOAD_QUEUE_SIZE) {
        GifLoads[GifLoadCnt].clut = clut;
        GifLoads[GifLoadCnt].clutBlock = clutAddr >> 8;
        GifLoads[GifLoadCnt].clutFormat = 0;
        GifLoads[GifLoadCnt].tex = tex;
        GifLoads[GifLoadCnt].uLog = uLog;
        GifLoads[GifLoadCnt].vLog = vLog;
        GifLoads[GifLoadCnt].texBlock = texAddr >> 8;
        GifLoadCnt++;
    }

    return tex0;
}

// Debug-build paths of the NPC scene files; nothing in the release code reads them.
extern const char NpcScenePath[] = "host0:z:/i5/levels/level%d/npcs/scene_%d/scene.dat";
extern const char NpcScenePathPal[] = "host0:z:/i5/levels/level%d/npcs/scene_%d/scenep.dat";
