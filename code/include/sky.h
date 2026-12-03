#ifndef SKY_H
#define SKY_H

#include "stdint.h"

#include "moby.h"
struct sky_sprite;

struct sky_tex {
    uint64_t tex0;
    uint16_t tex_ofs;
    uint16_t pal_ofs;
    int16_t u_log;
    int16_t v_log;
};

struct sky_cluster {
    Vec4 bsphere;
    void *data;
    int16_t vert_cnt;
    int16_t tri_cnt;
    int16_t vert_ofs;
    int16_t st_ofs;  // Colour data for Gouraud shells.
    int16_t tri_ofs;
    int16_t data_size;
};

// Novalis uses full words for the cluster count and Gouraud flag.
struct sky_shell {
    int32_t cluster_cnt;
    int32_t gouraud;
    int32_t unk_08[2];
    sky_cluster clusters[0];
};

struct SKY {
    int32_t pad;
    int16_t clear_screen;
    int16_t shell_cnt;
    int16_t sprite_cnt;
    int16_t sprite_max;
    int16_t tex_cnt;
    int16_t fx_cnt;
    sky_tex *tex_defs;
    void *tex_data;
    char *fx_list;
    sky_sprite *sprites;
    sky_shell *shells[8];
};

extern SKY *Sky;
extern Mtx4 outMatrix;

void SkyDrawShell(int32_t ishell);
void SkyDrawShellTextured(sky_shell *shell);
void SkyDrawShellGouraud(sky_shell *shell);

void SkyBsphereCheck(sky_cluster *clusters, int32_t cluster_count, uint8_t *visible);
int32_t SkyProcessVerts(void *source, void *destination, int32_t vertex_count);
void SkyDrawClusterTextured(int32_t triangle_count, void *triangles, void *texcoords, void *vertices);
void SkyDrawClusterGouraud(int32_t triangle_count, void *triangles, void *colors, void *vertices);

void SetupSkyGifPaging(void);
void DoSkyGifPaging(void);

// Per-level sky setup.
void SkyLevelNone(void);
void SkyLevel_01(void);

void InitSky(void);

#endif
