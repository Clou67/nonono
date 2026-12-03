#include "stdint.h"
#include <stddef.h>

#include "common.h"
#include "draw.h"
#include "fastfunc.h"
#include "framebuf.h"
#include "gameglobals.h"
#include "gsregs.h"
#include "initlevel.h"
#include "mathfunc_inline.h"
#include "moby.h"
#include "sce.h"
#include "sky.h"
#include "vuchain.h"

struct SkyGifPageMarker {
    DmaTag *tag;
};

extern SkyGifPageMarker sky_gif_page_markerA;
extern SkyGifPageMarker sky_gif_page_markerB;
extern int32_t GifLoadCnt;
extern uint32_t skyTexturedSetup[];
extern uint32_t skyGouraudSetup[];

uint8_t *g_SkyVuBufferAddrs[2] = {
    (uint8_t *)0x70000000,
    (uint8_t *)0x70001000
};
int32_t g_SkyVuBuffer = 0;

// Sky packet data that nothing reads any more; kept for the data layout.
uint64_t SkyUnusedQword0 = 0;
uint64_t SkyUnusedGifTag = 0x8000000401300000;
uint64_t SkyUnusedQword1 = 0;
uint32_t SkyUnusedColors0[4] = { 0x00386070, 0x00386070, 0x00386070, 0 };
uint32_t SkyUnusedColors1[4] = { 0x802020F0, 0x8020F0F0, 0x80F02080, 0x8020F020 };

void FastEulerToMtx2(Mtx4 *matrix, Vec4 *angles);
void BuildGifTextureDma(void);
void SprDmaToSpr_Start(void *source, int32_t quadwords, void *destination);
void SprDmaToSpr_Wait(void);

void SkyLevelNone(void)
{
    FastMtx4Identity(&outMatrix.v0.x);

    for (int32_t shellIndex = 0; shellIndex < Sky->shell_cnt; shellIndex++)
        SkyDrawShell(shellIndex);
}

void SkyLevel_01(void)
{
    const float pi = 3.14159265358979323846f;
    const int32_t slowRotationPeriod = 0x40000;
    const int32_t mediumRotationPeriod = 0x20000;
    const int32_t fastRotationPeriod = 0x10000;
    Vec4 rotation;

    Sky->clear_screen = 0;
    ClearVec4Inline(&rotation);

    for (int32_t shellIndex = 0; shellIndex < Sky->shell_cnt; shellIndex++) {
        switch (shellIndex) {
        case 2:
            rotation.z = (worldUpdateTime & (slowRotationPeriod - 1)) * (2.0f * pi / slowRotationPeriod) - pi;
            FastEulerToMtx2(&outMatrix, &rotation);
            break;

        case 3:
            rotation.z = (worldUpdateTime & (mediumRotationPeriod - 1)) * (2.0f * pi / mediumRotationPeriod) - pi;
            FastEulerToMtx2(&outMatrix, &rotation);
            break;

        case 4:
            rotation.z = (worldUpdateTime & (fastRotationPeriod - 1)) * (2.0f * pi / fastRotationPeriod) - pi;
            FastEulerToMtx2(&outMatrix, &rotation);
            break;

        default:
            FastMtx4Identity(&outMatrix.v0.x);
            break;
        }

        SkyDrawShell(shellIndex);
    }
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/skyfunc", func_0029EF90);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/skyfunc", func_0029F258);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/skyfunc", SkySpace);

void SetupSkyGifPaging(void)
{
    sky_gif_page_markerA.tag = vu1_bufPtr.tag++;
    printf_stub3("sky texs", 1);

    GSloc = GSbase;
    GifLoadCnt = 0;

    for (int32_t textureIndex = 0; textureIndex < Sky->tex_cnt; textureIndex++)
        Sky->tex_defs[textureIndex].tex0 = 0;
}

void DoSkyGifPaging(void)
{
    // The first link jumps to the optional upload packets.
    sky_gif_page_markerB.tag = vu1_bufPtr.tag++;
    sky_gif_page_markerA.tag->tag = DMA_TAG_NEXT;
    sky_gif_page_markerA.tag->addr = (uint32_t)vu1_bufPtr.tag;
    sky_gif_page_markerA.tag->vif0 = 0;
    sky_gif_page_markerA.tag->vif1 = 0;

    if (drawConfig.sky_texture_paging != 0) {
        BuildGifTextureDma();
        VU1_texFlush();
    }

    // Return from the uploads to the sky packets after the opening marker.
    DmaTag *pageLink = vu1_bufPtr.tag;
    pageLink->tag = DMA_TAG_NEXT;
    vu1_bufPtr.tag->addr = (uint32_t)(sky_gif_page_markerA.tag + 1);
    vu1_bufPtr.tag->vif0 = 0;
    vu1_bufPtr.tag->vif1 = 0;

    // The bypass link rejoins the chain after this return link.
    vu1_bufPtr.tag++;
    sky_gif_page_markerB.tag->tag = DMA_TAG_NEXT;
    sky_gif_page_markerB.tag->addr = (uint32_t)vu1_bufPtr.tag;
    sky_gif_page_markerB.tag->vif0 = 0;
    sky_gif_page_markerB.tag->vif1 = 0;

    gsTextureAllocation.cursor = gsTextureAllocation.start;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/skyfunc", func_0029F660);

void SkyDrawShell(int32_t ishell)
{
    if (ishell < Sky->shell_cnt) {
        sky_shell *shell = Sky->shells[ishell];

        if (shell->gouraud)
            SkyDrawShellGouraud(shell);

        else
            SkyDrawShellTextured(shell);
    }
}

void SkyDrawShellTextured(sky_shell *shell)
{
    const int32_t setupQuadwords = 7;
    void *const transformed = (void *)0x70002000;
    uint8_t visible[shell->cluster_cnt];

    if (!shell->cluster_cnt)
        return;

    SkyBsphereCheck(shell->clusters, shell->cluster_cnt, visible);

    vu1_bufPtr.tag->tag = DMA_TAG_REF | setupQuadwords;
    vu1_bufPtr.tag->addr = (uint32_t)skyTexturedSetup;
    vu1_bufPtr.tag->vif0 = 0;
    *(int32_t *)(vu1_bufPtr.bytes + offsetof(DmaTag, vif1)) = VIF_DIRECT | setupQuadwords;
    vu1_bufPtr.words += 4;

    // Queue the first visible cluster before entering the double-buffered loop.
    g_SkyVuBuffer = 1 - g_SkyVuBuffer;

    if (visible[0] == 1)
        SprDmaToSpr_Start(shell->clusters[0].data, shell->clusters[0].data_size >> 4, g_SkyVuBufferAddrs[g_SkyVuBuffer]);

    for (int32_t clusterIndex = 0; clusterIndex < shell->cluster_cnt; clusterIndex++) {
        if (visible[clusterIndex] == 1)
            SprDmaToSpr_Wait();

        g_SkyVuBuffer = 1 - g_SkyVuBuffer;
        int32_t nextIndex = clusterIndex + 1;
        if (nextIndex < shell->cluster_cnt && visible[nextIndex] == 1) {
            SprDmaToSpr_Start(shell->clusters[nextIndex].data, shell->clusters[nextIndex].data_size >> 4, g_SkyVuBufferAddrs[g_SkyVuBuffer]);
        }

        if (visible[clusterIndex] == 1) {
            uint8_t *buffer = g_SkyVuBufferAddrs[1 - g_SkyVuBuffer];
            int32_t vertexOffset = shell->clusters[clusterIndex].vert_ofs;
            uint8_t *triangles = buffer + shell->clusters[clusterIndex].tri_ofs;
            uint8_t *texcoords = buffer + shell->clusters[clusterIndex].st_ofs;

            if (SkyProcessVerts(buffer + vertexOffset, transformed, shell->clusters[clusterIndex].vert_cnt) == 0)
                SkyDrawClusterTextured(shell->clusters[clusterIndex].tri_cnt, triangles, texcoords, transformed);
        }
    }
}

void SkyDrawShellGouraud(sky_shell *shell)
{
    const int32_t setupQuadwords = 7;
    void *const transformed = (void *)0x70002000;
    uint8_t visible[shell->cluster_cnt];

    if (!shell->cluster_cnt)
        return;

    SkyBsphereCheck(shell->clusters, shell->cluster_cnt, visible);

    vu1_bufPtr.tag->tag = DMA_TAG_REF | setupQuadwords;
    vu1_bufPtr.tag->addr = (uint32_t)skyGouraudSetup;
    vu1_bufPtr.tag->vif0 = 0;
    *(int32_t *)(vu1_bufPtr.bytes + offsetof(DmaTag, vif1)) = VIF_DIRECT | setupQuadwords;
    vu1_bufPtr.words += 4;

    // Queue the first visible cluster before entering the double-buffered loop.
    g_SkyVuBuffer = 1 - g_SkyVuBuffer;

    if (visible[0] == 1)
        SprDmaToSpr_Start(shell->clusters[0].data, shell->clusters[0].data_size >> 4, g_SkyVuBufferAddrs[g_SkyVuBuffer]);

    for (int32_t clusterIndex = 0; clusterIndex < shell->cluster_cnt; clusterIndex++) {
        if (visible[clusterIndex] == 1)
            SprDmaToSpr_Wait();

        g_SkyVuBuffer = 1 - g_SkyVuBuffer;
        int32_t nextIndex = clusterIndex + 1;
        if (nextIndex < shell->cluster_cnt && visible[nextIndex] == 1) {
            SprDmaToSpr_Start(shell->clusters[nextIndex].data, shell->clusters[nextIndex].data_size >> 4, g_SkyVuBufferAddrs[g_SkyVuBuffer]);
        }

        if (visible[clusterIndex] == 1) {
            uint8_t *buffer = g_SkyVuBufferAddrs[1 - g_SkyVuBuffer];
            int32_t vertexOffset = shell->clusters[clusterIndex].vert_ofs;
            uint8_t *triangles = buffer + shell->clusters[clusterIndex].tri_ofs;
            uint8_t *colors = buffer + shell->clusters[clusterIndex].st_ofs;

            if (SkyProcessVerts(buffer + vertexOffset, transformed, shell->clusters[clusterIndex].vert_cnt) == 0)
                SkyDrawClusterGouraud(shell->clusters[clusterIndex].tri_cnt, triangles, colors, transformed);
        }
    }

    VU1_addGSregister(GS_REG_TEST_1, GS_TEST_ATE | GS_TEST_ATST_GEQUAL | GS_TEST_AREF(0x80) | GS_TEST_AFAIL_FB_ONLY | GS_TEST_ZTE | GS_TEST_ZTST_ALWAYS);
    VU1_addGSregister(GS_REG_ZBUF_1, SCE_GS_SET_ZBUF(GSmemZbuf >> 13, 1, 1));
}
