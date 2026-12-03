#ifndef SCE_H
#define SCE_H

#include "stdint.h"

// Saved IPU input/output DMA state (Sony SDK / DL debug layout).
struct sceIpuDmaEnv {
    uint32_t d4madr;
    uint32_t d4tadr;
    uint32_t d4qwc;
    uint32_t d4chcr;
    uint32_t d3madr;
    uint32_t d3qwc;
    uint32_t d3chcr;
    uint32_t ipubp;
    uint32_t ipuctrl;
};

// Sony SDK (libdma, libgraph, kernel). These libraries are C, so they keep C linkage.

struct ReadBuf;
struct sceMpeg;
struct sceMpegCbData;

struct sceMpegCbDataStr {
    int32_t type;
    int32_t channel;
    uint8_t *data;
    int32_t length;
    int64_t pts;
    int64_t dts;
};

struct sceMpegCbDataTimeStamp {
    int32_t type;
    int64_t pts;
    int64_t dts;
};

struct sceMpegCbDataError {
    int32_t type;
    char *message;
};

struct tD_CHCR {
    uint32_t DIR : 1;
    uint32_t p0 : 1;
    uint32_t MOD : 2;
    uint32_t ASP : 2;
    uint32_t TTE : 1;
    uint32_t TIE : 1;
    uint32_t STR : 1;
    uint32_t p1 : 7;
    uint32_t TAG : 16;
};

struct sceDmaTag;

// DMA channel register image; the reserved words preserve the 16-byte register stride.
struct sceDmaChan {
    union {
        uint32_t chcr;
        tD_CHCR chcrFields;
    };
    uint32_t p0[3];
    void *madr;
    uint32_t p1[3];
    uint32_t qwc;
    uint32_t p2[3];
    sceDmaTag *tadr;
    uint32_t p3[3];
    void *as0;
    uint32_t p4[3];
    void *as1;
    uint32_t p5[3];
    uint32_t p6[4];
    uint32_t p7[4];
    void *sadr;
    uint32_t p8[3];
};

// GS image readback packet built by libgraph (112 bytes).
struct sceGsStoreImage {
    uint64_t data[14];
};

// libgraph register images (Sony libgraph.h layouts).
typedef uint32_t u_long128 __attribute__((mode(TI)));

struct SifRpcClient {
    void *packet;
    uint32_t packetId;
    int32_t threadId;
    uint32_t mode;
    uint32_t command;
    void *buffer;
    void *callbackBuffer;
    void (*callback)(void *);
    void *callbackData;
    void *server;
};

struct SifDmaTransfer {
    void *source;
    void *destination;
    int32_t size;
    int32_t attributes;
};

struct sceCdRMode {
    uint8_t trycount;
    uint8_t spindlctrl;
    uint8_t datapattern;
    uint8_t pad;
};

struct sceCdCLOCK {
    uint8_t stat;
    uint8_t second;
    uint8_t minute;
    uint8_t hour;
    uint8_t pad;
    uint8_t day;
    uint8_t month;
    uint8_t year;
};

struct sceGsZbuf {
    uint64_t ZBP : 9;
    uint64_t pad09 : 15;
    uint64_t PSM : 4;
    uint64_t pad28 : 4;
    uint64_t ZMSK : 1;
    uint64_t pad33 : 31;
};

struct sceGsFrame {
    uint64_t FBP : 9;
    uint64_t pad09 : 7;
    uint64_t FBW : 6;
    uint64_t pad22 : 2;
    uint64_t PSM : 6;
    uint64_t pad30 : 2;
    uint64_t FBMSK : 32;
};

struct sceGsDispfb {
    uint64_t FBP : 9;
    uint64_t FBW : 6;
    uint64_t PSM : 5;
    uint64_t pad20 : 12;
    uint64_t DBX : 11;
    uint64_t DBY : 11;
    uint64_t pad54 : 10;
};

struct sceGsDispEnv {
    uint64_t pmode;
    uint64_t smode2;
    sceGsDispfb dispfb;
    uint64_t display;
    uint64_t bgcolor;
};

struct sceGsDrawEnv1 {
    sceGsFrame frame1;
    uint64_t frame1addr;
    sceGsZbuf zbuf1;
    uint64_t zbuf1addr;
    uint64_t xyoffset1;
    uint64_t xyoffset1addr;
    uint64_t scissor1;
    uint64_t scissor1addr;
    uint64_t prmodecont;
    uint64_t prmodecontaddr;
    uint64_t colclamp;
    uint64_t colclampaddr;
    uint64_t dthe;
    uint64_t dtheaddr;
    uint64_t test1;
    uint64_t test1addr;
};

struct sceGifTag {
    uint64_t NLOOP : 15;
    uint64_t EOP : 1;
    uint64_t pad16 : 16;
    uint64_t id : 14;
    uint64_t PRE : 1;
    uint64_t PRIM : 11;
    uint64_t FLG : 2;
    uint64_t NREG : 4;
    uint64_t REGS0 : 4;
    uint64_t REGS1 : 4;
    uint64_t REGS2 : 4;
    uint64_t REGS3 : 4;
    uint64_t REGS4 : 4;
    uint64_t REGS5 : 4;
    uint64_t REGS6 : 4;
    uint64_t REGS7 : 4;
    uint64_t REGS8 : 4;
    uint64_t REGS9 : 4;
    uint64_t REGS10 : 4;
    uint64_t REGS11 : 4;
    uint64_t REGS12 : 4;
    uint64_t REGS13 : 4;
    uint64_t REGS14 : 4;
    uint64_t REGS15 : 4;
} __attribute__((aligned(16)));

struct sceGsBitbltbuf {
    uint64_t SBP : 14;
    uint64_t pad14 : 2;
    uint64_t SBW : 6;
    uint64_t pad22 : 2;
    uint64_t SPSM : 6;
    uint64_t pad30 : 2;
    uint64_t DBP : 14;
    uint64_t pad46 : 2;
    uint64_t DBW : 6;
    uint64_t pad54 : 2;
    uint64_t DPSM : 6;
    uint64_t pad62 : 2;
};

struct sceGsTrxpos {
    uint64_t SSAX : 11;
    uint64_t pad11 : 5;
    uint64_t SSAY : 11;
    uint64_t pad27 : 5;
    uint64_t DSAX : 11;
    uint64_t pad43 : 5;
    uint64_t DSAY : 11;
    uint64_t DIR : 2;
    uint64_t pad61 : 3;
};

struct sceGsTrxreg {
    uint64_t RRW : 12;
    uint64_t pad12 : 20;
    uint64_t RRH : 12;
    uint64_t pad44 : 20;
};

struct sceGsTrxdir {
    uint64_t XDR : 2;
    uint64_t pad02 : 62;
};

// GS image upload packet built by libgraph (96 bytes).
struct sceGsLoadImage {
    sceGifTag giftag0;
    sceGsBitbltbuf bitbltbuf;
    int64_t bitbltbufaddr;
    sceGsTrxpos trxpos;
    int64_t trxposaddr;
    sceGsTrxreg trxreg;
    int64_t trxregaddr;
    sceGsTrxdir trxdir;
    int64_t trxdiraddr;
    sceGifTag giftag1;
} __attribute__((aligned(16)));

// Sony libgraph.h register value builder.
#define SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) \
    ((uint64_t)(tbp) | ((uint64_t)(tbw) << 14) | ((uint64_t)(psm) << 20) | \
     ((uint64_t)(tw) << 26) | ((uint64_t)(th) << 30) | ((uint64_t)(tcc) << 34) | \
     ((uint64_t)(tfx) << 35) | ((uint64_t)(cbp) << 37) | ((uint64_t)(cpsm) << 51) | \
     ((uint64_t)(csm) << 55) | ((uint64_t)(csa) << 56) | ((uint64_t)(cld) << 61))
#define SCE_GS_SET_TEX1(lcm, mxl, mmag, mmin, mtba, l, k) \
    ((uint64_t)(lcm) | ((uint64_t)(mxl) << 2) | ((uint64_t)(mmag) << 5) | \
     ((uint64_t)(mmin) << 6) | ((uint64_t)(mtba) << 9) | ((uint64_t)(l) << 19) | \
     ((uint64_t)(k) << 32))
#define SCE_GS_SET_MIPTBP1(tbp1, tbw1, tbp2, tbw2, tbp3, tbw3) \
    ((uint64_t)(tbp1) | ((uint64_t)(tbw1) << 14) | ((uint64_t)(tbp2) << 20) | \
     ((uint64_t)(tbw2) << 34) | ((uint64_t)(tbp3) << 40) | ((uint64_t)(tbw3) << 54))
#define SCE_GS_SET_ZBUF(zbp, psm, zmsk) ((uint64_t)(zbp) | ((uint64_t)(psm) << 24) | ((uint64_t)(zmsk) << 32))

struct EeSemaParam {
    int32_t count;
    int32_t maxCount;
    int32_t initialCount;
    int32_t waitThreads;
    uint32_t attributes;
    uint32_t option;
};

extern "C" {
void sceVu0Normalize(float *out, float *in);
int32_t CreateSema(EeSemaParam *parameters);
int32_t DeleteSema(int32_t semaphore);
int32_t SignalSema(int32_t semaphore);
int32_t WaitSema(int32_t semaphore);
int32_t sceMpegIsEnd(sceMpeg *mpeg);
int32_t sceMpegGetPicture(sceMpeg *mpeg, struct VoData *frame, int32_t stride);
int32_t sceMpegReset(sceMpeg *mpeg);
int32_t sceMpegCreate(sceMpeg *mpeg, uint8_t *work, int32_t workSize);
int32_t sceMpegAddCallback(sceMpeg *mpeg, int32_t type, int32_t (*callback)(sceMpeg *, sceMpegCbData *, void *), void *argument);
uint32_t videoDecIsDecoderEmpty(sceMpeg *mpeg);
int32_t videoDecRelease(sceMpeg *mpeg);
int32_t sceMpegAddStrCallback(sceMpeg *mpeg, int32_t type, int32_t channel, int32_t (*callback)(sceMpeg *, sceMpegCbData *, void *), void *argument);
void sceSifInitRpc(int32_t mode);
int32_t sceSifBindRpc(SifRpcClient *client, int32_t server, int32_t mode);
int32_t sceSifCheckStatRpc(SifRpcClient *client);
int32_t sceSifCallRpc(SifRpcClient *client, int32_t command, int32_t mode, void *send, int32_t sendSize,
                  void *receive, int32_t receiveSize, void (*callback)(void *), void *callbackData);
int32_t sceCdRead(uint32_t sector, uint32_t sectors, void *destination, sceCdRMode *mode);
int32_t sceCdSync(int32_t mode);
int32_t sceCdGetError(void);
int32_t sceCdBreak(void);
int32_t sceCdReadClock(sceCdCLOCK *clock);
int32_t sceScfGetLocalTimefromRTC(sceCdCLOCK *clock);
void FlushCache(int32_t operation);
int32_t sceSifSetDma(SifDmaTransfer *transfer, int32_t count);
void *sceSifAllocIopHeap(uint32_t size);
int32_t sceSifFreeIopHeap(void *address);
int32_t sceSifLoadModuleBuffer(void *address, int32_t argLength, const char *args);
int32_t sceSifDmaStat(int32_t id);
int32_t DIntr(void);
int32_t EIntr(void);
int32_t TerminateThread(int32_t thread);
int32_t DeleteThread(int32_t thread);
int32_t DisableIntc(int32_t cause);
int32_t RemoveIntcHandler(int32_t cause, int32_t handler);
int32_t RotateThreadReadyQueue(int32_t priority);
int32_t GetThreadId(void);
int32_t ChangeThreadPriority(int32_t thread, int32_t priority);

sceDmaChan *sceDmaGetChan(int32_t channel);
void sceDmaSend(sceDmaChan *channel, void *tag);

int32_t sceGsExecLoadImage(sceGsLoadImage *image, u_long128 *source);
int32_t sceGsSetDefLoadImage(sceGsLoadImage *image, int16_t bp, int16_t bw, int16_t psm, int16_t x, int16_t y, int16_t w, int16_t h);
int32_t sceGsSetDefStoreImage(sceGsStoreImage *image, int16_t bp, int16_t bw, int16_t psm, int16_t x, int16_t y, int16_t w, int16_t h);
int32_t sceGsExecStoreImage(sceGsStoreImage *image, void *destination);
int32_t sceGsSyncV(int32_t mode);
void *sceGsSyncVCallback(int32_t (*callback)(int32_t));
int32_t sceMpegDemuxPssRing(sceMpeg *mpeg, uint8_t *source, int32_t bytes, ReadBuf *buffer, int32_t capacity);
int32_t sceGsSyncPath(int32_t mode, uint16_t timeout);
void sceGsSetDefDispEnv(sceGsDispEnv *disp, int16_t psm, int16_t w, int16_t h, int16_t dx, int16_t dy);
void sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, int16_t psm, int16_t w, int16_t h, int16_t ztest, int16_t zpsm);
void sceGsPutDispEnv(sceGsDispEnv *disp);
int32_t sceGsPutDrawEnv(sceGifTag *giftag);

int32_t AddDmacHandler(int32_t channel, int32_t (*handler)(int32_t), int32_t next);
int32_t RemoveDmacHandler(int32_t channel, int32_t handlerId);
int32_t EnableDmac(int32_t channel);
int32_t DisableDmac(int32_t channel);
}

// Global pointer value, set by the linker.
extern int32_t _gp;

// EE kernel thread descriptor.
struct EeThreadParams {
    int32_t status;
    void (*entry)(void *);
    void *stack;
    int32_t stack_size;
    void *gp;
    int32_t priority;
    int32_t current_priority;
    int32_t attributes;
    uint32_t option;
};

extern "C" {
void sceMpegInit(void);
int32_t CreateThread(EeThreadParams *params);
int32_t _StartThread(int32_t thread, void *argument);
int32_t AddIntcHandler(int32_t cause, int32_t (*handler)(int32_t), int32_t next);
int32_t EnableIntc(int32_t cause);
}

// EE timer 1 count register (eeregs.h).
#define T1_COUNT ((volatile uint32_t *)(0x10000800))

extern "C" {
void snd_UnkFunction_0012eb00(void);
void snd_UnkFunction_0012eaf0(void);
}

extern "C" int32_t snd_InitVAGStreamingEx(int32_t channels, int32_t bufferSize, int32_t reserved, int32_t mode);

extern "C" int32_t snd_StreamSafeCdRead(uint32_t sector, uint32_t sectors, void *destination, sceCdRMode *mode);

extern "C" void snd_PlayVAGStreamByLocEx_CB(int32_t sector, int32_t offset, int32_t sector2, int32_t offset2, int16_t volume, int32_t pan, int32_t group, int32_t priority, int32_t flags, void (*callback)(uint32_t, uint64_t), uint64_t userData);

extern "C" void snd_SetSoundParams_CB(int32_t handle, int32_t type, int32_t volume, int32_t pitch, int32_t unk4, int32_t unk5, void (*callback)(uint32_t, uint64_t), uint64_t userData);

extern "C" void sceDmaReset(int32_t mode);
extern "C" void sceGsResetGraph(int32_t mode, int32_t interlace, int32_t output, int32_t frameMode);

#endif
