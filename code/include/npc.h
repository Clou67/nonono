#ifndef NPC_H
#define NPC_H

#include "stdint.h"

#include "moby.h"

// One entry of a moby's hint list: the help text and scene it plays, and the entry
// that follows depending on a condition.
struct InfobotHintEntry {
    int32_t message;
    // -1 for none; INFOBOT_HINT_MOVIE marks an infobot movie instead of a scene.
    int16_t scene;
    int16_t next;
    int16_t condition;
    int16_t conditionValue;
    int16_t entryIfMet;
    int16_t entryOtherwise;
    uint16_t flags;
    char unk12[0xA];
};

#define INFOBOT_HINT_MOVIE 0x4000

// InfobotHintEntry flags.
#define INFOBOT_HINT_ANY_DIRECTION 0x1
#define INFOBOT_HINT_AUTO_PLAY 0x4
#define INFOBOT_HINT_HAS_COST 0x8

// Conditions an entry can test.
enum infobot_hint_condition {
    INFOBOT_HINT_ALWAYS,
    INFOBOT_HINT_ENOUGH_BOLTS,
    INFOBOT_HINT_HAS_ITEM,
    INFOBOT_HINT_ITEM_NOT_OBTAINED,
    INFOBOT_HINT_ITEM_FLAG,
    INFOBOT_HINT_ENOUGH_GOLD_BOLTS,
    INFOBOT_HINT_PRICE
};

// Hint state kept by a moby.
struct InfobotHint {
    char unk0[4];
    int16_t previousEntry;
    char unk6[2];
    // Copy of the entry's INFOBOT_HINT_ANY_DIRECTION flag; INFOBOT_HINT_DISABLED turns the hint off.
    uint8_t anyDirection;
    uint8_t initialized;
    char unkA[2];
    float radius;
    char unk10[0x26];
    int16_t entry;
    int32_t startTime;
    InfobotHintEntry *entries;
};

#define INFOBOT_HINT_DISABLED 0xFF

// The hint that was triggered last.
struct ActiveInfobotHint {
    char unk0[8];
    MobyInstance *moby;
    InfobotHint *hint;
    int32_t nextTime;
    int32_t message;
};

// Price table entry.
struct VendorPrice {
    int32_t bolts;
    int32_t discountedBolts;
    uint16_t ammoPrice;
    uint16_t discountedAmmoPrice;
    uint16_t unk_0C;
    uint16_t maxAmmo;
    uint16_t unk_10;
    uint16_t pickupAmmo; // 0x12: ammo awarded when the item is first unlocked
    uint16_t goldBoltPrice;
    char unk16[2];
};

// Per-object state of the level's mobys (core).
struct LevelObjectState {
    float x;
    float y;
    float z;
    int32_t state;
};

extern ActiveInfobotHint ActiveHint;
extern LevelObjectState LevelObjectStates[];
extern uint8_t ItemFlags[];
extern VendorPrice VendorPrices[];
// Per level, the first index into LevelObjectMobys.
extern int32_t LevelObjectStart[];
extern MobyInstance *LevelObjectMobys[];
extern InfobotHintEntry *InfobotHintLists[];
extern int32_t BoltHudHandle;

int32_t InfobotHint_Update(MobyInstance *moby, InfobotHint *hint);
int32_t InfobotHint_FindEntry(MobyInstance *moby);
void InfobotHint_SetEntryState(MobyInstance *moby, int32_t state);
int32_t InfobotHint_InitInstance(MobyInstance *moby, InfobotHint *hint);
void InfobotHint_SetState(MobyInstance *moby, InfobotHint *hint, int32_t activate);

void PlayInfobotMovie(int32_t movie);
void mode_movieUnInit(int32_t scene);
int32_t MB_GetUnspentGoldBolts(void);

#endif
