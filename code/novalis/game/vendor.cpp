#include "stdint.h"
#include "common.h"
#include "gameglobals.h"
#include "debug.h"
#include "vuchain.h"
#include "lights.h"
#include "viewcontext.h"
#include "camera.h"
#include "sce.h"
#include "fastfunc.h"
#include "mobyutil.h"
#include "sound.h"
#include "pad.h"
#include "mathfunc_inline.h"
#include "moby.h"
#include "libc.h"
#include "framebuf.h"
#include "draw.h"
#include "vendor.h"
#include "gsregs.h"
#include "font.h"
#include "help.h"
#include "helpstrings.h"
#include "hud.h"
#include "npc.h"
#include "hero.h"
#include "music.h"
#include "loaders.h"
#include "initlevel.h"
#include "mobyclasses.h"

// vendor.cpp's small data, in retail order.
Vec4 VendorCameraEyeOffset __attribute__((section(".sdata"))) = {3.8f, 0.0f, 1.5f, 0.0f};
Vec4 VendorCloseHeroOffset __attribute__((section(".sdata"))) = {3.5f, 0.0f, 0.0f, 0.0f};
Vec4 VendorDudeOffset __attribute__((section(".sdata"))) = {-0.5f, -1.8f, 0.2f, 0.0f};
Vec4 VendorSdata161090 __attribute__((section(".sdata"))) = {0.0f, -1.6f, 1.5f, 0.0f};
Vec4 VendorItemDisplayOffset __attribute__((section(".sdata"))) = {-1.0f, 0.05f, 1.3f, 0.0f};
Vec4 VendorRotatingDisplayOffset __attribute__((section(".sdata"))) = {-10.2f, -4.25f, 0.0f, 0.0f};
Vec4 VendorMenuRotatingDisplayOffset __attribute__((section(".sdata"))) = {-9.5f, -5.85f, 0.85f, 0.0f};
Vec4 VendorSdata1610D0 __attribute__((section(".sdata"))) = {-0.42f, -0.7f, -0.577f, 0.0f};
Vec4 VendorSdata1610E0 __attribute__((section(".sdata"))) = {0.9f, 0.9f, 0.6f, -0.25f};
Vec4 VendorSdata1610F0 __attribute__((section(".sdata"))) = {4.0f, 0.0f, 0.0f, 0.0f};
Vec4 VendorSdata161100 __attribute__((section(".sdata"))) = {0.0f, 6.0f, 0.0f, 0.0f};
int32_t VendorSdata161110[6] __attribute__((section(".sdata"))) = {100, 100, 200, 100, 44, 100};

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", ProjectBoxToScreen);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", ProjectBoxToScreenInt);

void Vendor_ParseMobySeqs(void)
{
    void *compressed = (char *)VendorMenu.animationData + 0x80000;
    int32_t sequence = 0;
    FlushCache(0);
    WadDecompress(compressed, VendorMenu.animationData);
    FlushCache(0);
    MobyClass *mobyClass = MobyClasses[(uint8_t)MobyClassLookup[OCLASS_VENDOR_GUY]];
    uint32_t *offset = VendorMenu.animationData;
    do {
        if (*offset) {
            mobyClass->animations[sequence] = (MobySeq *)((char *)VendorMenu.animationData + *offset);
            ParseMobySeq(mobyClass, sequence);
        }
        offset++;
        sequence++;
    } while (sequence < 16);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", LoadVendorItems);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Spawn_Moby11_Vendor);

void Vendor_RestoreHero(int32_t exitCutsceneCompleted)
{
    enum { VENDOR_ACTIVE = 1, CAMERA_RESET_VENDOR = 2, VENDOR_SOUND_GROUP = 0x1D };
    Vec4 position;
    Vec4 rotation;
    VendorMenuState *menu = &VendorMenu;

    if (menu->titleText != -1)
        Hud_SetEntryValueById(menu->titleText, 0);

    if (menu->itemText != -1)
        Hud_SetEntryValueById(menu->itemText, 0);

    menu->titleText = -1;
    menu->itemText = -1;
    HudStub();
    CutscenePlaying = 1;
    gameMode = GAME_MODE_NORMAL;
    Hero_InitBodyState(HERO_STATE_IDLE, 1);
    Hero.invisible = 0;
    Hero_MakeVisible();

    if (!menu->ammoDiscount) {
        FastVecMtx3Mult(&position, &VendorCloseHeroOffset, &menu->vendorMoby->transform);
        FastVec3Add(&position, &position, &menu->vendorMoby->pos);
        MobyInstance *vendorMoby = menu->vendorMoby;
        rotation.x = 0.0f;
        rotation.y = 0.0f;
        rotation.z = FastAddRots(vendorMoby->rotation.z, 3.1415927f);
        if (!exitCutsceneCompleted) {
            Hero_Warp((float *)&position, (float *)&rotation, 0, 0);
            FUN_00317070(CAMERA_RESET_VENDOR);
        }

        else
            Hero_Warp((float *)&position, (float *)&rotation, 0, 1);
    }

    {
        VendorMenuState *state = &VendorMenu;
        state->vendorMoby->state = VENDOR_ACTIVE;
        if ((uint16_t)(musicGlobals.speech.status - MUSIC_STATE_FINISHING) >= 2)
            musicGlobals.speech.status = MUSIC_STATE_STOPPING;
    
        if (state->ammoDiscount)
            DeleteMoby(state->vendorMoby);
    
    }
    snd_ContinueAllSoundsInGroup(VENDOR_SOUND_GROUP);
    music_Unpause();
    snd_FlushSoundCommands();
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_EndWeaponCutscene);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_StartWeaponCutscene);

void Vendor_SetScrollText(void)
{
    Vec4 position;
    Vec4 rotation;

    CutscenePlaying = 1;
    gameMode = GAME_MODE_NORMAL;
    Hero_InitBodyState(0, 1);
    Hero.invisible = 0;
    Hero_MakeVisible();

    FastVecMtx3Mult(&position, &VendorSdata161100, &VendorMenu.exitAnchorMoby->transform);
    FastVec3Add(&position, &position, &VendorMenu.exitAnchorMoby->pos);
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = FastAddRots(VendorMenu.exitAnchorMoby->rotation.z, -1.5707964f);
    Hero_Warp((float *)&position, (float *)&rotation, 0, 1);

    HudStub();

    if ((uint16_t)(musicGlobals.speech.status - 6) >= 2)
        musicGlobals.speech.status = 5;

    snd_ContinueAllSoundsInGroup(0x1D);
    music_Unpause();
    snd_FlushSoundCommands();
}

extern const char VendorScrollFormat[];

void Vendor_CopyScrollString(char *text)
{
    sprintf(VendorRender.scrollText, VendorScrollFormat, text);
    VendorRender.scrollPosition = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_UpdateDude);

void Vendor_PlayDudeSpeech(int32_t event)
{
    enum { VENDOR_SELECTION_CHANGED = 0, VENDOR_DUDE_READY = 1, VENDOR_ITEM_PURCHASE = 2, VENDOR_AMMO_PURCHASE = 3 };
    enum { VENDOR_DUDE_IDLE = 0, VENDOR_DUDE_WAIT = 2, VENDOR_READY_REACTION = 10, VENDOR_SELECTION_REACTION = 11 };
    if (!VendorDudeVisible)
        return;

    VendorMenuState *menu = &VendorMenu;
    MobyInstance *dude = menu->auxiliaryMoby;
    switch (event) {
    case VENDOR_SELECTION_CHANGED: {
        int32_t state = dude->state;
        if (state == VENDOR_DUDE_WAIT || state == VENDOR_DUDE_IDLE) {
            if (MB_randInt(4) == 0) {
                if (menu->auxiliaryReactionTime + FastScaleRoundInt(360) < gsFrame) {
                    menu->auxiliaryReactionTime = gsFrame;
                    int32_t variant = MB_randInt(2);
                    menu->auxiliaryReactionVariant = variant;
                    VendorReactionStarted = 1;
                    VendorReactionTimer = 0;
                    musicGlobals.queuedSpeech = (variant * 3 + 2) * 6 + menu->language + MUSIC_VENDOR_SPEECH_BASE;
                    dude->state = VENDOR_SELECTION_REACTION;
                }
            }
        }
        break;
    }
    case VENDOR_DUDE_READY: {
        int32_t variant = MB_randInt(2);
        menu->auxiliaryReactionVariant = variant;
        VendorReactionStarted = event;
        VendorReactionTimer = 0;
        musicGlobals.queuedSpeech = variant * 18 + menu->language + MUSIC_VENDOR_SPEECH_BASE;
        if (dude->animationId != event)
            MB_SetAnimation(dude, 1, 0, 10);

        dude->state = VENDOR_READY_REACTION;
        break;
    }
    case VENDOR_ITEM_PURCHASE:
    case VENDOR_AMMO_PURCHASE: {
        int32_t state = dude->state;
        if (state == VENDOR_DUDE_WAIT || state == VENDOR_DUDE_IDLE) {
            VendorMenuState *state = &VendorMenu;
            state->unk_34 = 0;
        }
        break;
    }
    }
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_SpawnPreviewMoby);

int32_t VendorPurchaseConfirmed __attribute__((section(".sbss"))) = 0;
int32_t VendorAmmoAdjustable __attribute__((section(".sbss"))) = 0;
extern int32_t VendorAmmoDecreaseHeld;
extern int32_t VendorAmmoIncreaseHeld;
extern int32_t VendorPrevButtons;
extern int32_t AmmoBoughtCounts[];
extern uint8_t VendorItem18Purchased[];
void LoadVendorItems(int32_t ammoOnly);
void Vendor_SpawnPreviewMoby(void);
void Draw_AmmoCounter(HudEntry *entry);

void PurchaseHandler(void)
{
    u_long128 spawnOffset;
    int32_t purchaseState;
    int32_t purchaseCost, ammoCount, lastRowIndex;

    purchaseState = VendorMenu.purchaseState;

    if (purchaseState == 0)
        return;

    if (purchaseState == 1) {
        VendorAmmoQuantity = 1;
        VendorPurchaseConfirmed = 0;
        InitMobyInstance(&VendorMenu.menuMobys[4], 0x471);
        VendorMenu.menuMobys[4].drawDistance = 0x40;
        spawnOffset = 0;
        FastVec3Add(&VendorMenu.menuMobys[4].pos, (Vec4 *)&spawnOffset, &VendorMenu.vendorMoby->pos);

        {
            MobyInstance *menuMobys = VendorMenu.menuMobys;
            CopyVec4Inline(&menuMobys[4].rotation, &VendorMenu.vendorMoby->rotation);
            MB_SetAnimationNoBlend(&menuMobys[4], 0, 0);
        }

        if (((uint8_t *)VendorMenu.menuMobys[4].pClass->animations[0])[0x10] < 2) {
            VendorMenu.menuMobys[4].animIScale = 0.0f;
            VendorMenu.menuMobys[4].animationFrame = 0;
            UpdateMobyFrameData(&VendorMenu.menuMobys[4]);
        }

        PostUpdateMoby(&VendorMenu.menuMobys[4]);
        SetMobyLights(&VendorMenu.menuMobys[4], 0x101010, 0xE, 0xE, 0);
        VendorAmmoAdjustable = 0;

        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1 && !(WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] < VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo))
            sound_PlayMobySound(2, 0, VendorMenu.vendorMoby);

        else if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
            int32_t price = VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice;

            if (HeroBolts < price)
                sound_PlayMobySound(2, 0, VendorMenu.vendorMoby);

            else
                VendorAmmoAdjustable = 1;
        }

        else {
            int32_t price = UnlockableItems[GADGET_PERSUADER] ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;

            if (HeroBolts < price)
                sound_PlayMobySound(2, 0, VendorMenu.vendorMoby);
        }

        VendorMenu.purchaseState = 2;
        return;
    }

    if (purchaseState == 2) {
        if (VendorAmmoAdjustable == 1) {
            if (padState.hudBits & PAD_LEFT)
                VendorAmmoDecreaseHeld++;

            else
                VendorAmmoDecreaseHeld = 0;

            if (padState.hudBits & PAD_RIGHT)
                VendorAmmoIncreaseHeld++;

            else
                VendorAmmoIncreaseHeld = 0;

            if ((padState.hudBitsOn & PAD_LEFT) || (VendorAmmoDecreaseHeld >= 0x10 && (VendorAmmoDecreaseHeld & 0x7) == 0) || VendorAmmoDecreaseHeld >= 0x30) {
                if (VendorAmmoQuantity >= 2) {
                    VendorAmmoQuantity = VendorAmmoQuantity - 1;

                    if ((VendorAmmoDecreaseHeld & 0x3) == 0 || VendorAmmoDecreaseHeld < 0x10)
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                }
            }

            if ((padState.hudBitsOn & PAD_RIGHT) || (VendorAmmoIncreaseHeld >= 0x10 && (VendorAmmoIncreaseHeld & 0x7) == 0) || VendorAmmoIncreaseHeld >= 0x30) {
                if ((VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice) > 0) {
                    int32_t maxPurchaseQuantity = HeroBolts / (VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice);
                    int32_t itemIndex = VendorMenu.rows[VendorMenu.cursor].item;
                    int32_t ammoRoom = VendorPrices[itemIndex].maxAmmo - WeaponAmmo[itemIndex];

                    if (ammoRoom < maxPurchaseQuantity)
                        maxPurchaseQuantity = ammoRoom;

                    if (VendorAmmoQuantity < maxPurchaseQuantity) {
                        VendorAmmoQuantity++;

                        if ((VendorAmmoIncreaseHeld & 0x3) == 0 || VendorAmmoIncreaseHeld < 0x10)
                            sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                    }
                }
            }
        }

        if (padState.hudBitsOn & PAD_TRIANGLE) {
            if (!(VendorPrevButtons & PAD_TRIANGLE)) {
                VendorMenu.purchaseState = 3;
                VendorPurchaseConfirmed = 0;
                MB_SetAnimation(&VendorMenu.menuMobys[4], 0, ((uint8_t *)VendorMenu.menuMobys[4].pClass->animations[0])[0x10] - 1, 1);
                PostUpdateMoby(&VendorMenu.menuMobys[4]);
                return;
            }
        }

        if (padState.hudBitsOn & PAD_CROSS) {
            if (!(VendorPrevButtons & PAD_CROSS)) {
                VendorMenu.purchaseState = 3;
                VendorPurchaseConfirmed = 1;
                MB_SetAnimation(&VendorMenu.menuMobys[4], 0, ((uint8_t *)VendorMenu.menuMobys[4].pClass->animations[0])[0x10] - 1, 8);
                PostUpdateMoby(&VendorMenu.menuMobys[4]);
                return;
            }
        }

        UpdateMobyAnimFrame(&VendorMenu.menuMobys[4]);

        if (!VendorMenu.menuMobys[4].animationId && (VendorMenu.menuMobys[4].animationFlags & 2))
            MB_SetAnimation(&VendorMenu.menuMobys[4], 1, 0, 1);

        PostUpdateMoby(&VendorMenu.menuMobys[4]);
        return;
    }

    if (purchaseState == 3) {
        UpdateMobyAnimFrame(&VendorMenu.menuMobys[4]);

        if (!VendorMenu.menuMobys[4].animationId && (VendorMenu.menuMobys[4].animationFlags & 2)) {
            VendorMenu.menuMobys[4].animIScale = -1.0f;
            VendorMenu.purchaseState = 4;
        }

        PostUpdateMoby(&VendorMenu.menuMobys[4]);
        return;
    }

    if (purchaseState != 4)
        return;

    UpdateMobyAnimFrame(&VendorMenu.menuMobys[4]);

    if (VendorMenu.menuMobys[4].animationFlags & 2) {
        if (VendorPurchaseConfirmed == 1) {
            int32_t requiredBolts;

            if (VendorMenu.rows[VendorMenu.cursor].isAmmo == VendorPurchaseConfirmed)
                requiredBolts = VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice * VendorAmmoQuantity : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice * VendorAmmoQuantity;

            else if (UnlockableItems[GADGET_PERSUADER])
                requiredBolts = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts;

            else
                requiredBolts = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;

            if (HeroBolts < requiredBolts && !(WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] < VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo))
                sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);

            else if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
                int32_t itemIndex;
                VendorPrice *selectedPrice;

                if (WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] < (selectedPrice = &VendorPrices[VendorMenu.rows[VendorMenu.cursor].item])->maxAmmo) {
                    purchaseCost = (VendorMenu.ammoDiscount ? selectedPrice->discountedAmmoPrice : selectedPrice->ammoPrice) * VendorAmmoQuantity;

                    if (HeroBolts >= purchaseCost) {
                        itemIndex = VendorMenu.rows[VendorMenu.cursor].item;

                        if (WeaponAmmo[itemIndex] > VendorPrices[itemIndex].maxAmmo)
                            WeaponAmmo[itemIndex] = VendorPrices[itemIndex].maxAmmo;

                        ammoCount = VendorAmmoQuantity;
                        ammoCount -= hero_GiveAmmo(VendorMenu.rows[VendorMenu.cursor].item, ammoCount);
                        purchaseCost = (VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice) * ammoCount;
                        AmmoBoughtCounts[VendorMenu.rows[VendorMenu.cursor].item] += ammoCount;
                        Vendor_PlayDudeSpeech(3);
                        HeroBolts = HeroBolts - purchaseCost;
                        LoadVendorItems(VendorMenu.ammoDiscount != 0);
                        Vendor_CopyScrollString(msg_string(HELP_STR_THANK_YOU));
                        sound_PlayMobySound(7, 0, VendorMenu.vendorMoby);
                    }

                    else {
                        Vendor_CopyScrollString(msg_string(HELP_STR_YOU_CANT_AFFORD_THAT));
                        sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
                    }
                }

                else
                    sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
            }

            else {
                purchaseCost = UnlockableItems[GADGET_PERSUADER] ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;

                if (HeroBolts >= purchaseCost) {
                    Vendor_PlayDudeSpeech(2);
                    MB_UnlockItem(VendorMenu.rows[VendorMenu.cursor].item, 1);
                    VendorMenu.purchasedItem = VendorMenu.rows[VendorMenu.cursor].item;

                    if (VendorMenu.rows[VendorMenu.cursor].item == 0x18)
                        VendorItem18Purchased[0] = 1;

                    HeroBolts = HeroBolts - purchaseCost;
                    LoadVendorItems(VendorMenu.ammoDiscount != 0);

                    if (VendorMenu.itemText != -1)
                        Hud_SetEntryValueById(VendorMenu.itemText, 0);

                    VendorMenu.itemText = -1;

                    if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
                        int32_t itemIndex = VendorMenu.rows[VendorMenu.cursor].item;

                        VendorMenu.itemText = RegisterHUDCallback(0x30, 0xEA60 + itemIndex, HudEntry_RoundFixed, HudEntry_UpdateCounter, Draw_AmmoCounter, &WeaponAmmo[itemIndex], VendorPrices[itemIndex].maxAmmo);
                    }

                    else {
                        lastRowIndex = VendorMenu.rowCount - 1;

                        if (lastRowIndex < VendorMenu.cursor)
                            VendorMenu.cursor = lastRowIndex;

                        Vendor_SpawnPreviewMoby();
                    }

                    Vendor_CopyScrollString(msg_string(HELP_STR_THANK_YOU));
                    sound_PlayMobySound(7, 0, VendorMenu.vendorMoby);
                }

                else {
                    Vendor_CopyScrollString(msg_string(HELP_STR_YOU_CANT_AFFORD_THAT));
                    sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
                }
            }
        }

        else
            sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);

        VendorMenu.purchaseState = 0;
    }

    PostUpdateMoby(&VendorMenu.menuMobys[4]);
}

// Sound and help text of each vendor item.
struct VendorSound {
    int32_t sound;
    float unk4[3];
    int32_t message; // 0x10
};

// Placement of an item's preview parts.
struct VendorItemSlot40 {
    char unk0[0x10];
    float rotX; // 0x10
    float rotY; // 0x14
    char unk18[8];
    Vec4 offset; // 0x20
    char unk30[0x10];
};

// Placement of an item's preview moby.
struct VendorItemSlot30 {
    float offsetX;
    float offsetY;
    float offsetZ;
    char unkC[4];
    float rotX; // 0x10
    float rotY; // 0x14
    char unk18[8];
    Vec4 offset; // 0x20
};

extern int32_t VendorDudeVisible;
extern int32_t VendorSdata16118C;
extern char VendorMobyUpdateLabel[];
extern char VendorHeroUpdateLabel[];
extern char VendorPartUpdateLabel[];
extern int32_t VendorCloseDelay;
extern int32_t VendorClosePending;
extern int32_t VendorOpenCountdown;
extern int32_t VendorOpenCountdownActive;
extern float VendorDisplayAngle;
extern int32_t VendorSelectionChanged;
extern Manipulator VendorManipulators[4];
extern Vec4 VendorExitCameraBasis[3];
extern VendorSound VendorSounds[];
extern VendorItemSlot40 VendorItemParts[];
extern VendorItemSlot30 VendorItemTransforms[];
extern int32_t VendorExitCutsceneIds[];
extern int16_t CdReadActive[];
extern float transStepScale;
void camPolarInit(Mtx4 *matrix);
void camPolarRot0(Mtx4 *out, Mtx4 *in, float angle);
void camPolarRot1(Mtx4 *out, Mtx4 *in, float angle);
void camPolarRot2(Mtx4 *out, Mtx4 *in, float angle);
void FastEulerToMtx(Mtx4 *out, Vec4 *rotation);
void MB_SetZBoundsFromFloorCeil(MobyInstance *moby);
void Hero_UpdateInScene(MobyInstance *moby);
void Vendor_DrawMobyHighlight(MobyInstance *moby);
void Vendor_UpdateDude(MobyInstance *moby);
void ResetGameCounters(void);
void UpdateGameCounters(void);
void UpdateMobyChain(void);
void UpdateParts(void);
void HeroUpdate(void);

void FUN_00316dd0(Vec4 *position);
void FUN_00316e28(Vec4 *rotation);
void Vendor_EndWeaponCutscene(void);
void Vendor_RestoreHero(int32_t cutsceneDone);
void Vendor_SetScrollText(void);
void DeleteMoby(MobyInstance *moby);

#define DEBUG_UPDATE_HERO 0x1
#define DEBUG_UPDATE_MOBYS 0x2
#define DEBUG_UPDATE_PARTS 0x4
#define DEBUG_UPDATE_SINGLE_STEP 0x10

enum {
    VENDOR_STATE_OPENING = 0,
    VENDOR_STATE_MENU = 1,
    VENDOR_STATE_CLOSING = 2,
    VENDOR_STATE_EXIT_CUTSCENE = 3
};

void vendor_PreUpdate(void)
{
    enum {
        VENDOR_ROW_PURCHASE_REQUEST_ENABLED = 0 };
    Vec4 basePosition;
    Vec4 blendPosition;
    float cameraRotation[4][4];
    int32_t menuState;
    int32_t hasExitCutscene;
    int32_t mobyIndex;
    int32_t removeIndex;
    int32_t manipulatorIndex;
    int32_t sceneAnimFrame;
    float spinSpeedX;
    float tiltY;
    float spinSpeedZ;
    float cameraWorldZRotation;
    Manipulator *manipulator;
    SceneLoadState *scene;
    SceneCameraFrame *cameraKey;
    float *cameraKeyRotation;
    MobyInstance *sceneMoby;
    MobyInstance *removedMoby;
    Vec4 *keyPositions;
    int32_t chunkFrameThreshold;
    uint8_t cameraKeyFlag;

    switch (VendorMenu.state) {
    case VENDOR_STATE_OPENING:
    case VENDOR_STATE_CLOSING:
        if (VendorMenu.ammoDiscount == 0 || VendorMenu.state == VENDOR_STATE_CLOSING) {
            if ((Debug.update & DEBUG_UPDATE_MOBYS) || ((Debug.update & DEBUG_UPDATE_SINGLE_STEP) && (padState.bitsOn & PAD_L3)))
                ResetGameCounters();

            if ((Debug.update & DEBUG_UPDATE_MOBYS) || ((Debug.update & DEBUG_UPDATE_SINGLE_STEP) && (padState.bitsOn & PAD_L3))) {
                UpdateMobyChain();
                sound_UpdateAmbient();
            }

            printf_stub2(VendorMobyUpdateLabel, 3);

            if ((Debug.update & DEBUG_UPDATE_HERO) || ((Debug.update & DEBUG_UPDATE_SINGLE_STEP) && (padState.bitsOn & PAD_L3)))
                HeroUpdate();

            printf_stub2(VendorHeroUpdateLabel, 7);

            if ((Debug.update & DEBUG_UPDATE_PARTS) || ((Debug.update & DEBUG_UPDATE_SINGLE_STEP) && (padState.bitsOn & PAD_L3)))
                UpdateParts();

            printf_stub2(VendorPartUpdateLabel, 5);
        }

        menuState = VendorMenu.state;

        if (menuState == VENDOR_STATE_OPENING) {
            screenFade -= 0.34f;

            if (screenFade < 0.0f)
                screenFade = 0.0f;

            VendorMenu.frames++;

            if (VendorMenu.frames >= FastScaleRoundInt(40) || VendorMenu.ammoDiscount != 0) {
                screenFade = 0.0f;
                VendorMenu.captureRequest = 1;
                VendorMenu.state = VENDOR_STATE_MENU;
                VendorMenu.frames = 0;
                MB_SetAnimation(VendorMenu.vendorMoby, 3, 0, 8);
                VendorMenu.vendorMoby->animIScale = 1.0f;
                VendorOpenCountdownActive = 1;
                VendorOpenCountdown = 8;
                sound_PlayMobySound(4, 0, VendorMenu.vendorMoby);
            }
        }

        else if (menuState == VENDOR_STATE_CLOSING) {
            hasExitCutscene = 0;

            if (VendorMenu.ammoDiscount == 0 && VendorMenu.purchasedItem >= 0) {
                if (VendorExitCutsceneIds[VendorMenu.purchasedItem] >= 0)
                    hasExitCutscene = 1;
            }

            VendorMenu.frames++;

            if (VendorMenu.frames >= FastScaleRoundInt(40) || VendorMenu.ammoDiscount != 0) {
                MB_SetAnimation(VendorMenu.vendorMoby, 1, 0, 8);
                manipulator = VendorManipulators;

                for (manipulatorIndex = 0; manipulatorIndex < 4; manipulatorIndex++) {
                    if (manipulator->state == 1)
                        DetachManipulator(VendorMenu.vendorMoby, manipulator);

                    manipulator++;
                }

                if (hasExitCutscene) {
                    Vendor_EndWeaponCutscene();
                } else {
                    Vendor_RestoreHero(0);
                    sound_PlayMobySound(6, 0, VendorMenu.vendorMoby);
                }
            }

            Hud_ResetAllEntries(1);
        }

        if (VendorMenu.frames <= FastScaleRoundInt(36))
            RegisterPostDraw(Vendor_DrawMobyHighlight, VendorMenu.vendorMoby);

        if (VendorMenu.ammoDiscount == 0) {
            FUN_00316dd0(&VendorMenu.eye);
            FUN_00316e28(&VendorMenu.look);
        }

        UpdatePointLights();

        if ((Debug.update & DEBUG_UPDATE_MOBYS) || ((Debug.update & DEBUG_UPDATE_SINGLE_STEP) && (padState.bitsOn & PAD_L3)))
            UpdateGameCounters();

        break;

    case VENDOR_STATE_MENU:
        if (VendorDudeVisible == 0 && CdReadActive[0] == 0 && VendorSdata16118C != 0) {
            Vendor_ParseMobySeqs();
            VendorMenu.auxiliaryMoby = VendorMenu.mobyBuffer;
            InitMobyInstance(VendorMenu.auxiliaryMoby, 0xC);
            VendorMenu.auxiliaryMoby->drawDistance = 0x40;
            VendorMenu.auxiliaryMoby->rotation.z = VendorMenu.vendorMoby->rotation.z;
            PostUpdateMoby(VendorMenu.auxiliaryMoby);
            SetMobyLights(VendorMenu.auxiliaryMoby, 0x202020, 0xE, 0xE, 0);
            VendorDudeVisible = 1;
            VendorSdata16118C = 0;
            Vendor_PlayDudeSpeech(1);
        }

        UpdateMobyAnimFrame(VendorMenu.vendorMoby);
        PostUpdateMoby(VendorMenu.vendorMoby);

        if (VendorDudeVisible == 1) {
            FastVecMtx3Mult(&VendorMenu.auxiliaryMoby->pos, &VendorDudeOffset, (Mtx4 *)&VendorMenu.vendorMoby->transform);
            FastVec3Add(&VendorMenu.auxiliaryMoby->pos, &VendorMenu.auxiliaryMoby->pos, &VendorMenu.vendorMoby->pos);
            UpdateMobyAnimFrame(VendorMenu.auxiliaryMoby);
            PostUpdateMoby(VendorMenu.auxiliaryMoby);
            Vendor_UpdateDude(VendorMenu.auxiliaryMoby);
        }

        spinSpeedX = -0.05f;
        tiltY = -0.36f;
        FastVecMtx3Mult(&VendorMenu.menuMobys[0].pos, &VendorRotatingDisplayOffset, (Mtx4 *)&VendorMenu.vendorMoby->transform);
        spinSpeedZ = 0.05f;
        FastVec3Add(&VendorMenu.menuMobys[0].pos, &VendorMenu.menuMobys[0].pos, &VendorMenu.vendorMoby->pos);
        VendorMenu.menuMobys[0].rotation.x = FastAddRots(VendorMenu.menuMobys[0].rotation.x, FastScaleBySpeed(spinSpeedX));
        VendorMenu.menuMobys[0].rotation.y = tiltY;
        VendorMenu.menuMobys[0].rotation.z = FastAddRots(VendorMenu.menuMobys[0].rotation.z, FastScaleBySpeed(spinSpeedZ));
        PostUpdateMoby(&VendorMenu.menuMobys[0]);

        FastVecMtx3Mult(&VendorMenu.menuMobys[5].pos, &VendorMenuRotatingDisplayOffset, (Mtx4 *)&VendorMenu.vendorMoby->transform);
        FastVec3Add(&VendorMenu.menuMobys[5].pos, &VendorMenu.menuMobys[5].pos, &VendorMenu.vendorMoby->pos);
        VendorMenu.menuMobys[5].rotation.x = FastAddRots(VendorMenu.menuMobys[5].rotation.x, FastScaleBySpeed(spinSpeedX));
        VendorMenu.menuMobys[5].rotation.y = tiltY;
        VendorMenu.menuMobys[5].rotation.z = FastAddRots(VendorMenu.menuMobys[5].rotation.z, FastScaleBySpeed(spinSpeedZ));
        PostUpdateMoby(&VendorMenu.menuMobys[5]);

        VendorDisplayAngle = FastAddRots(VendorDisplayAngle, FastScaleBySpeed(spinSpeedZ));
        UpdateMobyAnimFrame(&VendorMenu.menuMobys[1]);

        if (!VendorMenu.menuMobys[1].animationId && (VendorMenu.menuMobys[1].animationFlags & 2))
            MB_SetAnimation(&VendorMenu.menuMobys[1], 1, 0, 8);

        PostUpdateMoby(&VendorMenu.menuMobys[1]);

        ClearVec4(&blendPosition);
        blendPosition.z = FastAngleCosF(VendorDisplayAngle) / 20.0f;
        CopyVec4(&basePosition, &blendPosition);
        FastVec3Add(&basePosition, &VendorItemDisplayOffset, &basePosition);
        FastVec3Add(&basePosition, &basePosition, &VendorItemParts[VendorMenu.rows[VendorMenu.cursor].item].offset);
        FastVecMtx3Mult(&VendorMenu.menuMobys[2].pos, &basePosition, (Mtx4 *)&VendorMenu.vendorMoby->transform);
        FastVec3Add(&VendorMenu.menuMobys[2].pos, &VendorMenu.menuMobys[2].pos, &VendorMenu.vendorMoby->pos);
        VendorMenu.menuMobys[2].rotation.x = VendorItemParts[VendorMenu.rows[VendorMenu.cursor].item].rotX;
        VendorMenu.menuMobys[2].rotation.y = VendorItemParts[VendorMenu.rows[VendorMenu.cursor].item].rotY;
        VendorMenu.menuMobys[2].rotation.z = VendorDisplayAngle;
        PostUpdateMoby(&VendorMenu.menuMobys[2]);

        ClearVec4(&blendPosition);
        blendPosition.z = FastAngleCosF(VendorDisplayAngle) / 20.0f;
        CopyVec4(&basePosition, &blendPosition);
        FastVec3Add(&basePosition, &VendorItemDisplayOffset, &basePosition);
        FastVec3Add(&basePosition, &basePosition, &VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].offset);
        FastVecMtx3Mult(&VendorMenu.menuMobys[3].pos, &basePosition, (Mtx4 *)&VendorMenu.vendorMoby->transform);
        FastVec3Add(&VendorMenu.menuMobys[3].pos, &VendorMenu.menuMobys[3].pos, &VendorMenu.vendorMoby->pos);
        VendorMenu.menuMobys[3].rotation.x = VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].rotX;
        VendorMenu.menuMobys[3].rotation.y = VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].rotY;
        VendorMenu.menuMobys[3].rotation.z = VendorDisplayAngle;
        UpdateMobyAnimFrame(&VendorMenu.menuMobys[3]);

        if (!VendorMenu.menuMobys[3].animationId && (VendorMenu.menuMobys[3].animationFlags & 2))
            MB_SetAnimation(&VendorMenu.menuMobys[3], 1, 0, 8);

        PostUpdateMoby(&VendorMenu.menuMobys[3]);
        blendPosition.x = VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].offsetX;
        blendPosition.y = VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].offsetY;
        blendPosition.z = VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].offsetZ;
        FastEulerToMtx((Mtx4 *)&VendorMenu.menuMobys[3].transform, &VendorMenu.menuMobys[3].rotation);
        FastVecMtx3Mult(&blendPosition, &blendPosition, (Mtx4 *)&VendorMenu.menuMobys[3].transform);
        FastVec3Add(&VendorMenu.menuMobys[3].pos, &VendorMenu.menuMobys[3].pos, &blendPosition);
        VendorMenu.frames++;

        if (VendorMenu.purchaseState == 0 && VendorClosePending == 0) {
            if (VendorMenu.rowCount < 8) {
                if ((padState.hudBitsOn & PAD_RIGHT) && !(VendorPrevButtons & PAD_RIGHT)) {
                    if (VendorMenu.cursor < VendorMenu.rowCount - 1) {
                        VendorSelectionChanged = 1;
                        Vendor_PlayDudeSpeech(0);
                        VendorMenu.cursor++;
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        Vendor_CopyScrollString(msg_string(VendorSounds[VendorMenu.rows[VendorMenu.cursor].item].message));

                        if (VendorMenu.itemText != -1)
                            Hud_SetEntryValueById(VendorMenu.itemText, 0);

                        VendorMenu.itemText = -1;

                        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1)
                            VendorMenu.itemText = RegisterHUDCallback(0x30, VendorMenu.rows[VendorMenu.cursor].item + 0xEA60, HudEntry_RoundFixed, HudEntry_UpdateCounter, Draw_AmmoCounter, &WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item], VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo);
                    }
                }

                if ((padState.hudBitsOn & PAD_LEFT) && !(VendorPrevButtons & PAD_LEFT)) {
                    if (VendorMenu.cursor > 0) {
                        VendorSelectionChanged = 1;
                        Vendor_PlayDudeSpeech(0);
                        VendorMenu.cursor--;
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        Vendor_CopyScrollString(msg_string(VendorSounds[VendorMenu.rows[VendorMenu.cursor].item].message));

                        if (VendorMenu.itemText != -1)
                            Hud_SetEntryValueById(VendorMenu.itemText, 0);

                        VendorMenu.itemText = -1;

                        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1)
                            VendorMenu.itemText = RegisterHUDCallback(0x30, VendorMenu.rows[VendorMenu.cursor].item + 0xEA60, HudEntry_RoundFixed, HudEntry_UpdateCounter, Draw_AmmoCounter, &WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item], VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo);
                    }
                }
            }

            else {
                if ((padState.hudBitsOn & PAD_RIGHT) && !(VendorPrevButtons & PAD_RIGHT)) {
                    if (VendorMenu.scroll <= 0x38) {
                        VendorSelectionChanged = 1;
                        VendorMenu.scroll += 0x38;
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        Vendor_PlayDudeSpeech(0);

                        if (VendorMenu.cursor < VendorMenu.rowCount - 1)
                            VendorMenu.cursor++;

                        else
                            VendorMenu.cursor = 0;

                        Vendor_CopyScrollString(msg_string(VendorSounds[VendorMenu.rows[VendorMenu.cursor].item].message));

                        if (VendorMenu.itemText != -1)
                            Hud_SetEntryValueById(VendorMenu.itemText, 0);

                        VendorMenu.itemText = -1;

                        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1)
                            VendorMenu.itemText = RegisterHUDCallback(0x30, VendorMenu.rows[VendorMenu.cursor].item + 0xEA60, HudEntry_RoundFixed, HudEntry_UpdateCounter, Draw_AmmoCounter, &WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item], VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo);
                    }
                }

                if ((padState.hudBitsOn & PAD_LEFT) && !(VendorPrevButtons & PAD_LEFT)) {
                    if (VendorMenu.scroll >= -0x38) {
                        VendorSelectionChanged = 1;
                        VendorMenu.scroll -= 0x38;
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        Vendor_PlayDudeSpeech(0);

                        if (VendorMenu.cursor > 0)
                            VendorMenu.cursor--;

                        else
                            VendorMenu.cursor = VendorMenu.rowCount - 1;

                        Vendor_CopyScrollString(msg_string(VendorSounds[VendorMenu.rows[VendorMenu.cursor].item].message));

                        if (VendorMenu.itemText != -1)
                            Hud_SetEntryValueById(VendorMenu.itemText, 0);

                        VendorMenu.itemText = -1;

                        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1)
                            VendorMenu.itemText = RegisterHUDCallback(0x30, VendorMenu.rows[VendorMenu.cursor].item + 0xEA60, HudEntry_RoundFixed, HudEntry_UpdateCounter, Draw_AmmoCounter, &WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item], VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo);
                    }
                }
            }

            if ((padState.hudBitsOn & PAD_CROSS) && !(VendorPrevButtons & PAD_CROSS) && VendorMenu.rows[VendorMenu.cursor].state == VENDOR_ROW_PURCHASE_REQUEST_ENABLED) {
                VendorMenu.purchaseState = 1;
                sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
            }

            if ((padState.hudBitsOn & PAD_TRIANGLE) && VendorSdata16118C == 0) {
                VendorCloseDelay = 8;
                VendorClosePending = 1;
                sound_PlayMobySound(5, 0, VendorMenu.vendorMoby);
            }
        }

        PurchaseHandler();
        VendorPrevButtons = padState.hudBitsOn;

        if (VendorOpenCountdownActive == 1) {
            if (VendorOpenCountdown == 0)
                VendorOpenCountdownActive = 0;

            else
                VendorOpenCountdown--;
        }

        if (VendorClosePending == 1) {
            if (--VendorCloseDelay == 0) {
                CutscenePlaying = 1;
                VU1_setBufSizeByLevel();
                MB_SetAnimation(VendorMenu.vendorMoby, 4, 9, 8);
                VendorMenu.vendorMoby->animIScale = transStepScale * -0.5f;

                if (VendorMenu.ammoDiscount != 0)
                    CopyVec4Inline(&GameCamera.rot, &VendorMenu.look);

                CopyVec4(&((Vec4 *)&GameCamera.orientMtx)[0], &VendorExitCameraBasis[0]);
                CopyVec4(&((Vec4 *)&GameCamera.orientMtx)[1], &VendorExitCameraBasis[1]);
                CopyVec4(&((Vec4 *)&GameCamera.orientMtx)[2], &VendorExitCameraBasis[2]);
                VendorMenu.state = VENDOR_STATE_CLOSING;
                VendorMenu.captureState = 0;
                VendorMenu.frames = 0;

                if (Hero.items[0].moby != 0) {
                    LoadMobyModel((int16_t)((MobyInstance *)Hero.items[0].moby)->oClass, -1);
                    ((MobyInstance *)Hero.items[0].moby)->pClass = MobyClasses[((MobyInstance *)Hero.items[0].moby)->mClass];
                    UpdateMobyFrameData(Hero.items[0].moby);
                }
            }
        }

        else if (VendorSelectionChanged != 0)
            Vendor_SpawnPreviewMoby();

        Hud_ResetAllEntries(1);
        break;

    case VENDOR_STATE_EXIT_CUTSCENE:
        ResetGameCounters();
        UpdateMobyChain();
        sound_UpdateAmbient();
        HeroUpdate();
        UpdateParts();
        SceneLoad.cameraFrame++;
        SceneLoad.sceneFrame++;

        if (SceneLoad.numFrames - 12 < SceneLoad.sceneFrame) {
            screenFade += 0.1f;

            if (screenFade > 1.0f)
                screenFade = 1.0f;
        }

        else {
            screenFade -= 0.125f;

            if (screenFade < 0.0f)
                screenFade = 0.0f;
        }

        scene = &SceneLoad;

        if (scene->sceneFrame >= scene->numFrames) {
            screenFade = 0.0f;
            VU1_setBufSizeByLevel();
            VC.xratio = 0.63f;
            UpdateViewContext();

            for (removeIndex = 0; removeIndex < SceneLoad.mobyCount; removeIndex++) {
                removedMoby = SceneLoad.mobys[removeIndex];

                if (removedMoby != 0) {
                    removedMoby->pClass->sequenceCount--;
                    removedMoby->pClass->animations[removedMoby->pClass->sequenceCount] = 0;
                    DeleteMoby(removedMoby);
                }
            }

            if (VendorMenu.exitAnchorMoby != 0)
                Vendor_SetScrollText();

            else
                Vendor_RestoreHero(1);

            break;
        }

        chunkFrameThreshold = videoModePal ? 0x50 : 0x60;

        if (scene->cameraFrame >= chunkFrameThreshold) {
            scene->chunk++;
            ParseWeaponSceneChunk(scene->chunk);
        }

        cameraKey = &scene->cameraFrames[scene->cameraFrame];
        cameraKeyRotation = &cameraKey->rotX;
        cameraKeyFlag = *(uint8_t *)&cameraKey->flags;
        VC.xratio = cameraKeyRotation[3];
        UpdateViewContext();
        CopyVec4Inline(&GameCamera.position, &cameraKey->position);
        FastVecMtx3Mult(&GameCamera.position, &GameCamera.position, (Mtx4 *)VendorMenu.basis);
        FastVec3Add(&GameCamera.position, &GameCamera.position, &VendorMenu.cutsceneOffset);
        cameraWorldZRotation = FastAddRots(cameraKeyRotation[2], VendorMenu.basis[3].z);
        camPolarInit((Mtx4 *)cameraRotation);
        camPolarRot0((Mtx4 *)cameraRotation, (Mtx4 *)cameraRotation, cameraKeyRotation[0]);
        camPolarRot1((Mtx4 *)cameraRotation, (Mtx4 *)cameraRotation, cameraKeyRotation[1]);
        camPolarRot2((Mtx4 *)cameraRotation, (Mtx4 *)cameraRotation, cameraWorldZRotation);
        GameCamera.orientMtx.forward.x = -cameraRotation[2][0];
        GameCamera.orientMtx.right.x = -cameraRotation[0][0];
        GameCamera.orientMtx.up.x = cameraRotation[1][0];
        GameCamera.orientMtx.forward.y = -cameraRotation[2][1];
        GameCamera.orientMtx.right.y = -cameraRotation[0][1];
        GameCamera.orientMtx.up.y = cameraRotation[1][1];
        GameCamera.orientMtx.forward.z = -cameraRotation[2][2];
        GameCamera.orientMtx.right.z = -cameraRotation[0][2];
        GameCamera.orientMtx.up.z = cameraRotation[1][2];

        for (mobyIndex = 0; mobyIndex < SceneLoad.mobyCount; mobyIndex++) {
            sceneMoby = SceneLoad.mobys[mobyIndex];
            sceneAnimFrame = SceneLoad.cameraFrame >> 1;
            sceneMoby->animationFrame = sceneAnimFrame + 1;
            sceneMoby->previousAnimationFrame = sceneAnimFrame;
            UpdateMobyFrameData(sceneMoby);
            sceneMoby->animationBlend = FastIntToFloat(SceneLoad.cameraFrame & 1) * 0.5f;

            if (cameraKeyFlag && (SceneLoad.cameraFrame & 1))
                sceneMoby->animationBlend = 1.0f;

            keyPositions = (Vec4 *)sceneMoby->pVar;
            FastVec3Scale(&basePosition, &keyPositions[sceneMoby->previousAnimationFrame], 1.0f - sceneMoby->animationBlend);
            FastVec3Scale(&blendPosition, &keyPositions[sceneMoby->animationFrame], sceneMoby->animationBlend);
            FastVec3Add(&sceneMoby->pos, &basePosition, &blendPosition);
            FastVecMtx3Mult(&sceneMoby->pos, &sceneMoby->pos, (Mtx4 *)VendorMenu.basis);
            FastVec3Add(&sceneMoby->pos, &sceneMoby->pos, &VendorMenu.cutsceneOffset);
            sceneMoby->rotation.z = VendorMenu.basis[3].z;
            sceneMoby->unk71 = 0xFF;
            PostUpdateMoby(sceneMoby);

            if (sceneMoby->shadow)
                MB_SetZBoundsFromFloorCeil(sceneMoby);

            if ((int16_t)sceneMoby->oClass == 0)
                Hero_UpdateInScene(sceneMoby);
        }

        UpdatePointLights();
        UpdateGameCounters();
        break;
    }

    sound_Update();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawScrollText);

void Vendor_UpdateScrollText(MobyInstance *vendorMoby)
{
    DrawFilledRectGS(0, 0, 512, 128, 512, 128, 0);

    if ((int32_t)strlen(VendorMenu.scratchBuffer) - VendorMenu.scrollOffset / 20 > 0)
        VendorMenu.scrollOffset += 2;

    else
        Vendor_CopyScrollString(msg_string(VendorScrollMessages[MB_randInt(24)]));

    Vendor_DrawScrollText(VendorMenu.scratchBuffer, -VendorMenu.scrollOffset, 8, 2.0f);

    DrawFilledRectGS(0, 0, 4, 64, 512, 128, 0);
    DrawFilledRectGS(226, 0, 230, 64, 512, 128, 0);
}

void DrawMobyListProc(MobyInstance *moby, int32_t count);
extern int32_t VendorDudeVisible;
enum { VENDOR_PREVIEW_WIDTH = 512, VENDOR_PREVIEW_HEIGHT = 128 };

void Vendor_DrawDudeMoby(MobyInstance *vendorMoby)
{
    DrawFilledRectGS(0, 0, VENDOR_PREVIEW_WIDTH, VENDOR_PREVIEW_HEIGHT, VENDOR_PREVIEW_WIDTH, VENDOR_PREVIEW_HEIGHT, 0);
    if (VendorDudeVisible == 1)
        DrawMobyListProc(VendorRender.dudeMoby, 1);
}

extern char VendorBoltsThousandsFormat[];
extern char VendorBoltsFormat[];

int32_t Vendor_FormatBolts(char *text, int32_t bolts)
{
    if (bolts < 1000)
        return sprintf(text, VendorBoltsFormat, bolts);
    return sprintf(text, VendorBoltsThousandsFormat, bolts / 1000, bolts % 1000);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", DrawVendorHintFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", DrawWeaponStrings);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", DrawBuyButton);

void DrawExitButton(MobyInstance *vendorMoby)
{
    int32_t messageId;
    int32_t cost;

    DrawFilledRectGS(0, 0, 0x200, 0x80, 0x200, 0x80, 0);

    if (VendorMenu.purchaseState != 0) {
        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
            if (WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] >= VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo)
                return;
        }

        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
            if (VendorMenu.ammoDiscount)
                cost = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice;

            else
                cost = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice;

            if (HeroBolts < cost)
                return;

            messageId = HELP_STR_EXIT;
        } else {
            if (UnlockableItems[GADGET_PERSUADER])
                cost = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts;

            else
                cost = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;

            if (HeroBolts < cost)
                return;

            messageId = HELP_STR_NO;
        }

        FontPrintCenterSmall(0x28, 0x14, 0x80F0F0F0L, msg_string(messageId), -1);
    }

    else
        FontPrintCenterSmall(0x28, 0x14, 0x80F0F0F0L, msg_string(HELP_STR_EXIT), -1);
}

void Vendor_DrawItemInfo(MobyInstance *moby, int32_t x, int32_t y)
{
    FontWindow box;
    char text[256];
    int32_t cost;
    int32_t messageId;
    int32_t textX;
    uint16_t ammoCost;
    char *format;
    int32_t total;

    DrawFilledRectGS(0, 0, 0x200, 0x80, 0x200, 0x80, 0);
    {
        int32_t boxByteCount = sizeof(box);
        memset(&box, 0, boxByteCount);
    }
    box.text_x = x / 2;
    box.text_y = y / 2;
    box.max_width = x - 8;
    box.max_height = y - 8;
    box.line_spacing = 0x10;
    box.flags = 3;
    box.win_bot = (int16_t)y;
    box.win_right = (int16_t)x;

    if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1 && WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] >= VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo) {
        messageId = HELP_STR_YOURE_MAXED_OUT;
        goto message;
    }
    if (VendorMenu.rows[VendorMenu.cursor].isAmmo != 1)
        goto purchase;
    if (VendorMenu.ammoDiscount)
        ammoCost = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice;
    else
        ammoCost = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice;
    if (HeroBolts < ammoCost)
        goto no_money;
    DrawMobyListProc((MobyInstance *)((char *)VendorMenu.menuMobys + 0x500), 1);
    box.text_y = 6;
    box.flags = 1;
    FontPrintWindowSmall(&box, 0x80F0F0F0L, msg_string(HELP_STR_HOW_MANY), -1);
    sprintf(text, VendorBoltsFormat, VendorAmmoQuantity);
    if (VendorAmmoQuantity >= 100)
        textX = 0x17;
    else {
        if (VendorAmmoQuantity < 10)
            goto quantity_small;
        textX = 0x1e;
    }
    FontPrintSmallLeft(textX, 0x32, 0x80F0F0F0L, text, -1);
    goto quantity_done;
quantity_small:
    FontPrintSmallLeft(0x25, 0x32, 0x80F0F0F0L, text, -1);
quantity_done:
    FontPrintSmallLeft(0xc, 0x32, 0x80F0F0F0L, VendorArrowLeft, -1);
    FontPrintSmallLeft(0x40, 0x32, 0x80F0F0F0L, VendorArrowRight, -1);
    format = VendorBoltsFormat;
    if (VendorMenu.ammoDiscount)
        total = VendorAmmoQuantity * VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice;
    else
        total = VendorAmmoQuantity * VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice;
    sprintf(text, format, total);
    FontPrintSmallRight(0x40, 0x4c, 0x80F0F0F0L, text, -1);
    return;
no_money:
    messageId = HELP_STR_YOU_CANT_AFFORD_IT;
message:
    FontPrintWindowSmall(&box, 0x80F0F0F0L, msg_string(messageId), -1);
    return;
purchase:
    cost = UnlockableItems[GADGET_PERSUADER] ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;
    if (HeroBolts >= cost) {
        FontPrintSmallLeft(6, 6, 0x80F0F0F0L, msg_string(HELP_STR_PURCHASE), -1);
        FontPrintSmallLeft(2, 0x20, 0x80F0F0F0L, msg_string(HELP_STR_YES_2), -1);
        FontPrintSmallLeft(2, 0x3e, 0x80F0F0F0L, msg_string(HELP_STR_NO), -1);
    } else {
        FontPrintWindowSmall(&box, 0x80F0F0F0L, msg_string(HELP_STR_YOU_CANT_AFFORD_IT), -1);
    }
}
// Bolt counts, with and without a thousands separator; also used by the item info and weapon strings.
char VendorMobyUpdateLabel[] = "moby update";
char VendorHeroUpdateLabel[] = "hero update";
char VendorPartUpdateLabel[] = "part update";
char VendorBoltsThousandsFormat[] = "%d,%03d";
char VendorBoltsFormat[] = "%d";
// Arrows around the selected item's name.
char VendorArrowLeft[] = "<";
char VendorArrowRight[] = ">";
int32_t VendorSdata161178[3] = { 0, 1, 2 };
float VendorSdata161184 = 0.0f;
int32_t VendorDudeVisible = 0;
int32_t VendorSdata16118C = 0;
int32_t VendorReactionStarted = 0;
int32_t VendorReactionTimer = 0;
int32_t VendorSdata161198 = 0;
int32_t VendorSdata16119C = 0;





INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawFlickerText);

void Vendor_SetupScreenRender(int32_t widthLog2, int32_t heightLog2, float fov)
{
    int32_t sizeLog2 = widthLog2 + heightLog2;

    if (sizeLog2 > 16)
        sizeLog2 = 16;

    SetMovieDrawSmallVIFChain(widthLog2, heightLog2, ((0x3FF000 - (4 << sizeLog2)) >> 13) << 13);
    SetUserViewContext(1 << widthLog2, 1 << heightLog2, fov, 0.0f, 524288.0f, 255.0f, 0.0f);
    VU1_addGSregister(0x47, 0x30000);
    VU1_addGSregister(0x42, 0x8000000044);
}

void Vendor_ResetHUDPass(void)
{
    PutDrawBufferLarge();
    InitViewContext();
    UpdateViewContext();
}

void Vendor_HudUpdate(MobyInstance *vendorMoby)
{
    Vec4 axisX;
    Vec4 axisY;
    Vec4 origin;
    Vec4 joints[3];
    int32_t jointIds[3];
    Vec4 offset;
    Vec4 corners[4];
    // Unused; it keeps the locals below at retail's stack offsets.
    Vec4 unused[5];
    Vec4 boxMin;
    Vec4 boxMax;
    float outerWidth;
    float outerHeight;
    float outerX;
    float outerY;
    float innerWidth;
    float innerHeight;
    float innerX;
    float innerY;
    float length;
    float scale;
    float shrink;
    int32_t panel;
    int32_t openCountdownActive;
    uint64_t auxTex0;
    int32_t *jointIdList = jointIds;

    for (panel = 0; panel < VENDOR_PANEL_COUNT; panel++) {
        jointIds[0] = panel * 4;
        jointIds[1] = panel * 4 + 1;
        jointIds[2] = panel * 4 + 2;

        // A load and store that reload drops; it moves the vendorMoby argument copy after the joint id stores.
        openCountdownActive = VendorOpenCountdownActive;
        VendorOpenCountdownActive = openCountdownActive;

        GetMobyJointsWorldPos(vendorMoby, 3, jointIdList, joints);
        CopyVec4Inline(&origin, &joints[0]);
        FastSubVec3(&axisX, &joints[1], &joints[0]);
        FastSubVec3(&axisY, &joints[2], &joints[0]);

        length = FastVec3Length2(&axisX);
        FastVec3Normalize(&offset, &axisX, VendorPanelInsets[panel].offsetX);
        FastVec3Add(&origin, &origin, &offset);
        FastVec3Normalize(&axisX, &axisX, length - 2.0f * VendorPanelInsets[panel].marginX);

        length = FastVec3Length2(&axisY);
        FastVec3Normalize(&offset, &axisY, VendorPanelInsets[panel].offsetY);
        FastVec3Add(&origin, &origin, &offset);
        FastVec3Normalize(&axisY, &axisY, length - 2.0f * VendorPanelInsets[panel].marginY);

        FastVec3Add(&offset, &origin, &axisX);
        FastVec3Add(&offset, &offset, &axisY);
        ProjectBoxToScreenInt(&origin, &offset, &outerWidth, &outerHeight, &outerX, &outerY);

        if (VendorClosePending != 0 || VendorOpenCountdownActive != 0) {
            scale = 1.0f;

            if (VendorOpenCountdownActive != 0)
                scale = FastIntToFloat(8 - VendorOpenCountdown) * 0.125f;

            if (VendorClosePending != 0)
                scale = FastIntToFloat(VendorCloseDelay) * 0.125f;

            length = FastVec3Length2(&axisX);
            shrink = 1.0f - scale;
            FastVec3Normalize(&offset, &axisX, length * shrink * 0.5f);
            FastVec3Normalize(&axisX, &axisX, length * scale);
            FastVec3Add(&origin, &origin, &offset);

            length = FastVec3Length2(&axisY);
            FastVec3Normalize(&offset, &axisY, length * shrink * 0.5f);
            FastVec3Normalize(&axisY, &axisY, length * scale);
            FastVec3Add(&origin, &origin, &offset);
        }

        CopyVec4Inline(&corners[0], &origin);
        FastVec3Add(&corners[1], &origin, &axisX);
        FastVec3Add(&corners[2], &origin, &axisY);
        FastVec3Add(&corners[3], &corners[2], &axisX);
        CopyVec4(&boxMin, &corners[0]);
        CopyVec4(&boxMax, &corners[3]);
        ProjectBoxToScreenInt(&boxMin, &boxMax, &innerWidth, &innerHeight, &innerX, &innerY);

        Vendor_SetupScreenRender(9, 7, 1.0f);
        DrawLineList(0x200, 0x200);
        VU1_addGSregister(GS_REG_ALPHA_1, 0x8000000064);

        switch (panel) {
        case 0:
            Vendor_UpdateScrollText(vendorMoby);
            break;

        case 1:
            DrawWeaponStrings(vendorMoby);
            break;

        case 2:
            Vendor_DrawDudeMoby(vendorMoby);
            break;

        case 3:
            DrawBuyButton(vendorMoby, (int32_t)innerWidth, (int32_t)innerHeight);
            break;

        case 4:
            DrawExitButton(vendorMoby);
            break;

        case 5:
            DrawVendorHintFrame(vendorMoby);
            break;
        }

        Vendor_DrawFlickerText(panel, innerWidth, innerHeight);
        Vendor_ResetHUDPass();
        DrawLineList(0x200, 0x200);
        VU1_addGSregister(GS_REG_ALPHA_1, 0x8000000064);
        VU1_addGSregister(GS_REG_CLAMP_1, 5);
        VU1_texFlush();
        auxTex0 = AuxBufferTex0;

        if (videoModePal != 0)
            DrawSpriteF(innerX, innerY, innerWidth, innerHeight, 0, 0, (int32_t)(outerWidth - 1.0f), FastFloatToInt(outerHeight * 0.92857146f - 1.0f), 0x80808080, auxTex0);

        else
            DrawSpriteF(innerX, innerY, innerWidth, innerHeight, 0, 0, (int32_t)(outerWidth - 1.0f), (int32_t)(outerHeight - 1.0f), 0x80808080, auxTex0);

        VU1_addGSregister(GS_REG_CLAMP_1, 0);
    }
}


INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawMobyHighlight);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawScreen);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawScrollingOverlay);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", vendor_PostUpdate);
