#include "stdint.h"
#include "common.h"
#include "videodec.h"

void setD4_CHCR(uint32_t value);

enum {
    IPU_INPUT_DMA_MADR = 0x1000B010,
    IPU_INPUT_DMA_QWC = 0x1000B020,
    IPU_INPUT_DMA_CHCR = 0x1000B000,
    IPU_OUTPUT_DMA_CHCR = 0x1000B400,
    IPU_CONTROL = 0x10002010,
    IPU_TOP = 0x10002020,
    IPU_CONTROL_FIFO_MASK = 0xF0
};

enum {
    VIBUF_BLOCK_SHIFT = 11,
    VIBUF_BLOCK_SIZE = 1 << VIBUF_BLOCK_SHIFT,
    VIBUF_PHYSICAL_ADDRESS_MASK = 0x0FFFFFFF,
    IPU_OUTPUT_DMA_IDLE_CHCR = 5,
    IPU_OUTPUT_DMA_MADR = 0x1000B410,
    IPU_OUTPUT_DMA_QWC = 0x1000B420,
    IPU_OUTPUT_DMA_TADR = 0x1000B430
};

uint32_t getFIFOindex(ViBuf *f, void *addr)
{
    uint32_t endTag = ((f->n << 4) + (uint32_t)f->tag + 0x10) & VIBUF_PHYSICAL_ADDRESS_MASK;
    if (addr == (void *)endTag)
        return 0;
    return ((uint32_t)addr - (uint32_t)f->data) >> VIBUF_BLOCK_SHIFT;
}

enum {
    DMAC_ENABLE_READ = 0x1000F520,
    DMAC_ENABLE_WRITE = 0x1000F590,
    DMAC_ENABLE_CHANNEL_WRITE = 0x10000
};

void setD3_CHCR(uint32_t value)
{
    DIntr();
    *(volatile uint32_t *)DMAC_ENABLE_WRITE = *(volatile uint32_t *)DMAC_ENABLE_READ | DMAC_ENABLE_CHANNEL_WRITE;
    *(volatile uint32_t *)IPU_INPUT_DMA_CHCR = value;
    *(volatile uint32_t *)DMAC_ENABLE_WRITE = *(volatile uint32_t *)DMAC_ENABLE_READ & ~DMAC_ENABLE_CHANNEL_WRITE;
    EIntr();
}

void setD4_CHCR(uint32_t value)
{
    DIntr();
    *(volatile uint32_t *)DMAC_ENABLE_WRITE = *(volatile uint32_t *)DMAC_ENABLE_READ | DMAC_ENABLE_CHANNEL_WRITE;
    *(volatile uint32_t *)IPU_OUTPUT_DMA_CHCR = value;
    *(volatile uint32_t *)DMAC_ENABLE_WRITE = *(volatile uint32_t *)DMAC_ENABLE_READ & ~DMAC_ENABLE_CHANNEL_WRITE;
    EIntr();
}

void scTag2(uint64_t *tag, uint32_t address, uint32_t id, uint32_t count)
{
    *tag = ((uint64_t)address << 32) | (((uint64_t)id << 32) >> 4) | (uint64_t)count;
}

int32_t viBufCreate(ViBuf *buffer, uint64_t *input, uint64_t *tags, int32_t sectors, TimeStamp *timestamps, int32_t timestampCount)
{
    EeSemaParam parameters;
    buffer->data = (u_long128 *)input;
    buffer->tag = (u_long128 *)(((uint32_t)tags & VIBUF_PHYSICAL_ADDRESS_MASK) | 0x20000000);
    buffer->n = sectors;
    buffer->buffSize = sectors << VIBUF_BLOCK_SHIFT;
    buffer->ts = timestamps;
    buffer->n_ts = timestampCount;

    parameters.initialCount = 1;
    parameters.maxCount = 1;
    buffer->sema = CreateSema(&parameters);
    viBufReset(buffer);
    buffer->totalBytes = 0;
    return 1;
}

int32_t viBufReset(ViBuf *f)
{
    int32_t index;

    f->isActive = 1;
    f->dmaStart = 0;
    f->dmaN = 0;
    f->readBytes = 0;
    f->count_ts = 0;
    f->wt_ts = 0;

    for (index = 0; index < f->n_ts; index++) {
        f->ts[index].pts = -1;
        f->ts[index].dts = -1;
        f->ts[index].pos = 0;
        f->ts[index].len = 0;
    }

    for (index = 0; index < f->n; index++) {
        uint32_t address = ((index << VIBUF_BLOCK_SHIFT) + (uint32_t)f->data) & VIBUF_PHYSICAL_ADDRESS_MASK;
        scTag2((uint64_t *)&f->tag[index], address, 3, VIBUF_BLOCK_SIZE / 16);
    }
    scTag2((uint64_t *)&f->tag[index], (uint32_t)f->tag & VIBUF_PHYSICAL_ADDRESS_MASK, 2, 0);

    *(volatile uint32_t *)IPU_OUTPUT_DMA_QWC = 0;
    *(volatile uint32_t *)IPU_OUTPUT_DMA_MADR = (uint32_t)f->data & VIBUF_PHYSICAL_ADDRESS_MASK;
    *(volatile uint32_t *)IPU_OUTPUT_DMA_TADR = (uint32_t)f->tag & VIBUF_PHYSICAL_ADDRESS_MASK;
    setD4_CHCR(IPU_OUTPUT_DMA_IDLE_CHCR);
    return 1;
}

int32_t viBufBeginPut(ViBuf *buffer, uint8_t **first, int32_t *firstSize, uint8_t **second, int32_t *secondSize)
{
    WaitSema(buffer->sema);

    int32_t tagIndex = buffer->dmaN + 2;
    int32_t position = ((buffer->dmaStart + buffer->dmaN) << VIBUF_BLOCK_SHIFT) + buffer->readBytes;
    int32_t available = ((buffer->n - tagIndex) << VIBUF_BLOCK_SHIFT) - buffer->readBytes;
    position %= buffer->buffSize;

    if (buffer->buffSize - position >= available) {
        *first = (uint8_t *)buffer->data + position;
        *firstSize = available;
        *second = 0;
        *secondSize = 0;
    } else {
        *first = (uint8_t *)buffer->data + position;
        *firstSize = buffer->buffSize - position;
        *second = (uint8_t *)buffer->data;
        *secondSize = available - (buffer->buffSize - position);
    }

    return SignalSema(buffer->sema);
}

void viBufEndPut(ViBuf *f, int32_t size)
{
    WaitSema(f->sema);
    f->readBytes += size;
    f->totalBytes += size;
    SignalSema(f->sema);
}

void ErrMessage(char *message);

int32_t viBufAddDMA(ViBuf *f)
{
    int32_t added = 0;
    WaitSema(f->sema);
    if (!f->isActive) {
        ErrMessage("DMA ADD not active\n");
        return 0;
    }

    setD4_CHCR(IPU_OUTPUT_DMA_IDLE_CHCR);
    uint32_t channelControl = *(volatile uint32_t *)IPU_OUTPUT_DMA_CHCR;
    int32_t current = getFIFOindex(f, (void *)*(volatile uint32_t *)IPU_OUTPUT_DMA_MADR);
    int32_t consumed = (current + f->n - f->dmaStart) % f->n;
    f->dmaStart = (f->dmaStart + consumed) % f->n;
    f->dmaN -= consumed;
    int32_t next = (f->dmaStart + f->dmaN) % f->n;
    int32_t blocks = f->readBytes / VIBUF_BLOCK_SIZE;
    f->readBytes -= blocks << VIBUF_BLOCK_SHIFT;

    if (blocks > 0) {
        int32_t last = f->n - 1;
        int32_t previous = (f->dmaStart + f->dmaN + last) % f->n;
        scTag2((uint64_t *)&f->tag[previous], (uint32_t)f->data + (previous << VIBUF_BLOCK_SHIFT), 3, VIBUF_BLOCK_SIZE / 16);
        added = 1;
    }

    int32_t index = next;
    for (int32_t block = 0; block < blocks; block++) {
        int32_t dmaChannel = 0;
        if (block != blocks - 1)
            dmaChannel = 3;
        scTag2((uint64_t *)&f->tag[index], (uint32_t)f->data + (index << VIBUF_BLOCK_SHIFT), dmaChannel, VIBUF_BLOCK_SIZE / 16);
        index = (index + 1) % f->n;
    }

    f->dmaN += blocks;
    if (f->dmaN != 0) {
        if (added)
            channelControl = (channelControl & VIBUF_PHYSICAL_ADDRESS_MASK) | 0x30000000;
        setD4_CHCR(channelControl | 0x100);
    }

    SignalSema(f->sema);
    return 1;
}

void setD3_CHCR(uint32_t value);

int32_t viBufStopDMA(ViBuf *f)
{
    WaitSema(f->sema);
    f->isActive = 0;

    setD4_CHCR(IPU_OUTPUT_DMA_IDLE_CHCR);
    f->env.d4madr = *(volatile uint32_t *)IPU_OUTPUT_DMA_MADR;
    f->env.d4tadr = *(volatile uint32_t *)IPU_OUTPUT_DMA_TADR;
    f->env.d4qwc = *(volatile uint32_t *)IPU_OUTPUT_DMA_QWC;
    f->env.d4chcr = *(volatile uint32_t *)IPU_OUTPUT_DMA_CHCR;
    while (*(volatile uint32_t *)IPU_CONTROL & IPU_CONTROL_FIFO_MASK) {
    }

    setD3_CHCR(0);
    f->env.d3madr = *(volatile uint32_t *)IPU_INPUT_DMA_MADR;
    f->env.d3qwc = *(volatile uint32_t *)IPU_INPUT_DMA_QWC;
    f->env.d3chcr = *(volatile uint32_t *)IPU_INPUT_DMA_CHCR;
    f->env.ipubp = *(volatile uint32_t *)IPU_TOP;
    f->env.ipuctrl = *(volatile uint32_t *)IPU_CONTROL;
    SignalSema(f->sema);
    return 1;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/movie/vibuf", viBufRestartDMA__FP5ViBuf);

int32_t viBufDelete(ViBuf *f)
{
    setD4_CHCR(IPU_OUTPUT_DMA_IDLE_CHCR);
    *(volatile uint32_t *)IPU_OUTPUT_DMA_QWC = 0;
    *(volatile uint32_t *)IPU_OUTPUT_DMA_MADR = 0;
    *(volatile uint32_t *)IPU_OUTPUT_DMA_TADR = 0;
    DeleteSema(f->sema);
    return 1;
}

int32_t viBufCount(ViBuf *f)
{
    WaitSema(f->sema);
    int32_t count = (f->dmaN << VIBUF_BLOCK_SHIFT) + f->readBytes;
    SignalSema(f->sema);
    return count;
}

int32_t viBufFlush(ViBuf *f)
{
    WaitSema(f->sema);
    int32_t rounded = f->readBytes + (VIBUF_BLOCK_SIZE - 1);
    int32_t adjusted = f->readBytes + (2 * VIBUF_BLOCK_SIZE - 2);
    int32_t limit = -1;
    if (limit < rounded)
        adjusted = rounded;
    f->readBytes = (adjusted >> VIBUF_BLOCK_SHIFT) << VIBUF_BLOCK_SHIFT;
    return SignalSema(f->sema);
}

static inline int32_t ringPosition(int32_t position, int32_t capacity)
{
    return position % capacity;
}

int32_t viBufModifyPts(ViBuf *f, TimeStamp *newTs)
{
    int32_t index = (f->wt_ts - f->count_ts + f->n_ts) % f->n_ts;
    int32_t capacity = f->n << VIBUF_BLOCK_SHIFT;
    int32_t keepScanning = 1;
    TimeStamp *entry;

    if (f->count_ts > 0) {
        while (keepScanning && (entry = &f->ts[index])->len != 0 && newTs->len != 0) {
            if (ringPosition(entry->pos + capacity - newTs->pos, capacity) < newTs->len) {
                int32_t overlap = newTs->pos + newTs->len - entry->pos;
                if (entry->len < overlap)
                    overlap = entry->len;

                entry->pos = (entry->pos + overlap) % capacity;
                entry->len -= overlap;
                if (entry->len == 0) {
                    if (entry->pts >= 0) {
                        entry->pts = -1;
                        entry->dts = -1;
                        entry->pos = 0;
                        entry->len = 0;
                    }

                    f->count_ts = (f->count_ts - 1 < 0) ? 0 : f->count_ts - 1;
                }
            } else {
                keepScanning = 0;
            }

            index = (index + 1) % f->n_ts;
        }
    }

    return 0;
}

int32_t viBufModifyPts(ViBuf *buffer, TimeStamp *timestamp);

int32_t viBufPutTs(ViBuf *f, TimeStamp *timestamp)
{
    int32_t result = 0;
    WaitSema(f->sema);

    if (f->count_ts < f->n_ts) {
        viBufModifyPts(f, timestamp);
        if (timestamp->pts >= 0 || timestamp->dts >= 0) {
            f->ts[f->wt_ts].pts = timestamp->pts;
            f->ts[f->wt_ts].dts = timestamp->dts;
            f->ts[f->wt_ts].pos = timestamp->pos;
            f->ts[f->wt_ts].len = timestamp->len;
            f->count_ts++;
            f->wt_ts = (f->wt_ts + 1) % f->n_ts;
        }

        result = 1;
    }

    SignalSema(f->sema);
    return result;
}

int32_t viBufGetTs(ViBuf *f, TimeStamp *timestamp)
{
    uint32_t address = *(volatile uint32_t *)IPU_OUTPUT_DMA_MADR;
    uint32_t top = *(volatile uint32_t *)IPU_TOP;
    int32_t bits = f->env.ipubp & 0x7F;
    int32_t capacity = f->n << VIBUF_BLOCK_SHIFT;
    int32_t found = 0;

    address -= (((top >> 16) & 3) + ((top >> 8) & 0xF)) << 4;
    WaitSema(f->sema);
    timestamp->pts = -1;
    timestamp->dts = -1;
    address += bits >> 3;
    address += capacity;

    int32_t position = (address - (uint32_t)f->data) % capacity;
    int32_t count = f->count_ts;
    int32_t next = f->wt_ts;
    for (int32_t index = 0; index < count && !found; index++) {
        int32_t slot = (next - count + f->n_ts + index) % f->n_ts;
        if (ringPosition(position + capacity - f->ts[slot].pos, capacity) < f->ts[slot].len) {
            found = 1;
            timestamp->pts = f->ts[slot].pts;
            timestamp->dts = f->ts[slot].dts;
            f->ts[slot].pts = -1;
            f->ts[slot].dts = -1;
            f->count_ts -= (f->count_ts < 2) ? f->count_ts : 1;
        }
    }

    SignalSema(f->sema);
    return 1;
}
