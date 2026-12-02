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
#include "font.h"
#include "help.h"
#include "hud.h"
#include "npc.h"
#include "hero.h"
#include "loaders.h"
#include "initlevel.h"
#include "mobyclasses.h"

// vendor.cpp's small data, in retail order.
Vec4 VendorCameraEyeOffset __attribute__((section(".sdata"))) = {3.8f, 0.0f, 1.5f, 0.0f};
Vec4 VendorSdata161070 __attribute__((section(".sdata"))) = {3.5f, 0.0f, 0.0f, 0.0f};
Vec4 VendorDudeOffset __attribute__((section(".sdata"))) = {-0.5f, -1.8f, 0.2f, 0.0f};
Vec4 VendorSdata161090 __attribute__((section(".sdata"))) = {0.0f, -1.6f, 1.5f, 0.0f};
Vec4 VendorItemDisplayOffset __attribute__((section(".sdata"))) = {-1.0f, 0.05f, 1.3f, 0.0f};
Vec4 VendorRotatingDisplayOffset __attribute__((section(".sdata"))) = {-10.2f, -4.25f, 0.0f, 0.0f};
Vec4 VendorMenuRotatingDisplayOffset __attribute__((section(".sdata"))) = {-9.5f, -5.85f, 0.85f, 0.0f};
Vec4 VendorSdata1610D0 __attribute__((section(".sdata"))) = {-0.42f, -0.7f, -0.577f, 0.0f};
Vec4 VendorSdata1610E0 __attribute__((section(".sdata"))) = {0.9f, 0.9f, 0.6f, -0.25f};
Vec4 VendorSdata1610F0 __attribute__((section(".sdata"))) = {4.0f, 0.0f, 0.0f, 0.0f};
Vec4 VendorSdata161100 __attribute__((section(".sdata"))) = {0.0f, 6.0f, 0.0f, 0.0f};
int VendorSdata161110[6] __attribute__((section(".sdata"))) = {100, 100, 200, 100, 44, 100};

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", ProjectBoxToScreen);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", ProjectBoxToScreenInt);

void Vendor_ParseMobySeqs(void)
{
    void *compressed = (char *)VendorMenu.animationData + 0x80000;
    int sequence = 0;
    FlushCache(0);
    WadDecompress(compressed, VendorMenu.animationData);
    FlushCache(0);
    MobyClass *mobyClass = MobyClasses[(unsigned char)MobyClassLookup[OCLASS_VENDOR_GUY]];
    unsigned int *offset = VendorMenu.animationData;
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_RestoreHero);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_EndWeaponCutscene);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_StartWeaponCutscene);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_SetScrollText);

extern const char VendorScrollFormat[];

void Vendor_CopyScrollString(char *text)
{
    sprintf(VendorRender.scrollText, VendorScrollFormat, text);
    VendorRender.scrollPosition = 0;
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_UpdateDude);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_PlayDudeSpeech);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_SpawnPreviewMoby);

int VendorPurchaseConfirmed __attribute__((section(".sbss"))) = 0;
int VendorAmmoAdjustable __attribute__((section(".sbss"))) = 0;
extern int VendorAmmoDecreaseHeld;
extern int VendorAmmoIncreaseHeld;
extern int VendorPrevButtons;
extern int AmmoBoughtCounts[];
extern unsigned char VendorItem18Purchased[];
void LoadVendorItems(int ammoOnly);
void Vendor_PlayDudeSpeech(int event);
void Vendor_SpawnPreviewMoby(void);
void Draw_AmmoCounter(HudEntry *entry);

void PurchaseHandler(void)
{
    u_long128 lv;
    int  purchase_state;
    int  purchase_cost, k, last_row_index;

    purchase_state = VendorMenu.purchaseState;
    if (purchase_state == 0) {
        return;
    }
    if (purchase_state == 1) {
        VendorAmmoQuantity = 1;
        VendorPurchaseConfirmed = 0;
        InitMobyInstance(&VendorMenu.menuMobys[4], 0x471);
        VendorMenu.menuMobys[4].drawDistance = 0x40;
        lv = 0;
        FastVec3Add(&VendorMenu.menuMobys[4].pos, (Vec4 *)&lv, &VendorMenu.vendorMoby->pos);
        {
            MobyInstance *menu_mobys = VendorMenu.menuMobys;
            CopyVec4Inline(&menu_mobys[4].rotation, &VendorMenu.vendorMoby->rotation);
            MB_SetAnimationNoBlend(&menu_mobys[4], 0, 0);
        }
        if (((unsigned char *)VendorMenu.menuMobys[4].pClass->animations[0])[0x10] < 2) {
            VendorMenu.menuMobys[4].animIScale = 0.0f;
            VendorMenu.menuMobys[4].animationFrame = 0;
            UpdateMobyFrameData(&VendorMenu.menuMobys[4]);
        }
        PostUpdateMoby(&VendorMenu.menuMobys[4]);
        SetMobyLights(&VendorMenu.menuMobys[4], 0x101010, 0xE, 0xE, 0);
        VendorAmmoAdjustable = 0;
        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1 && !(WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] < VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo)) {
            sound_PlayMobySound(2, 0, VendorMenu.vendorMoby);
        } else if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
            int nn = VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice;
            if (HeroBolts < nn) {
                sound_PlayMobySound(2, 0, VendorMenu.vendorMoby);
            } else {
                VendorAmmoAdjustable = 1;
            }
        } else {
            int nn = UnlockableItems[ITEM_PERSUADER] ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;
            if (HeroBolts < nn) {
                sound_PlayMobySound(2, 0, VendorMenu.vendorMoby);
            }
        }
        VendorMenu.purchaseState = 2;
        return;
    }
    if (purchase_state == 2) {
        if (VendorAmmoAdjustable == 1) {
            if (padState.hudBits & 0x8000) {
                VendorAmmoDecreaseHeld++;
            } else {
                VendorAmmoDecreaseHeld = 0;
            }
            if (padState.hudBits & 0x2000) {
                VendorAmmoIncreaseHeld++;
            } else {
                VendorAmmoIncreaseHeld = 0;
            }
            if ((padState.hudBitsOn & 0x8000) ||
                (VendorAmmoDecreaseHeld >= 0x10 &&
                 (VendorAmmoDecreaseHeld & 0x7) == 0) ||
                VendorAmmoDecreaseHeld >= 0x30) {
                if (VendorAmmoQuantity >= 2) {
                    VendorAmmoQuantity = VendorAmmoQuantity - 1;
                    if ((VendorAmmoDecreaseHeld & 0x3) == 0 ||
                        VendorAmmoDecreaseHeld < 0x10) {
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                    }
                }
            }
            if ((padState.hudBitsOn & 0x2000) ||
                (VendorAmmoIncreaseHeld >= 0x10 &&
                 (VendorAmmoIncreaseHeld & 0x7) == 0) ||
                VendorAmmoIncreaseHeld >= 0x30) {
                if ((VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice) > 0) {
                    int max_ammo_purchase_quantity =
                        HeroBolts / (VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice);
                    int i = VendorMenu.rows[VendorMenu.cursor].item;
                    int left = VendorPrices[i].maxAmmo - WeaponAmmo[i];
                    if (left < max_ammo_purchase_quantity)
                        max_ammo_purchase_quantity = left;
                    if (VendorAmmoQuantity < max_ammo_purchase_quantity) {
                        VendorAmmoQuantity++;
                        if ((VendorAmmoIncreaseHeld & 0x3) == 0 ||
                            VendorAmmoIncreaseHeld < 0x10) {
                            sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        }
                    }
                }
            }
        }
        if (padState.hudBitsOn & 0x10) {
            if (!(VendorPrevButtons & 0x10)) {
                VendorMenu.purchaseState = 3;
                VendorPurchaseConfirmed = 0;
                MB_SetAnimation(&VendorMenu.menuMobys[4],
                                     0,
                                     ((unsigned char *)VendorMenu.menuMobys[4].pClass->animations[0])[0x10] - 1,
                                     1);
                PostUpdateMoby(&VendorMenu.menuMobys[4]);
                return;
            }
        }
        if (padState.hudBitsOn & 0x40) {
            if (!(VendorPrevButtons & 0x40)) {
                VendorMenu.purchaseState = 3;
                VendorPurchaseConfirmed = 1;
                MB_SetAnimation(&VendorMenu.menuMobys[4],
                                     0,
                                     ((unsigned char *)VendorMenu.menuMobys[4].pClass->animations[0])[0x10] - 1,
                                     8);
                PostUpdateMoby(&VendorMenu.menuMobys[4]);
                return;
            }
        }
        UpdateMobyAnimFrame(&VendorMenu.menuMobys[4]);
        if (!VendorMenu.menuMobys[4].animationId && (VendorMenu.menuMobys[4].animationFlags & 2)) {
            MB_SetAnimation(&VendorMenu.menuMobys[4], 1, 0, 1);
        }
        PostUpdateMoby(&VendorMenu.menuMobys[4]);
        return;
    }
    if (purchase_state == 3) {
        UpdateMobyAnimFrame(&VendorMenu.menuMobys[4]);
        if (!VendorMenu.menuMobys[4].animationId && (VendorMenu.menuMobys[4].animationFlags & 2)) {
            VendorMenu.menuMobys[4].animIScale = -1.0f;
            VendorMenu.purchaseState = 4;
        }
        PostUpdateMoby(&VendorMenu.menuMobys[4]);
        return;
    }
    if (purchase_state != 4) {
        return;
    }
    UpdateMobyAnimFrame(&VendorMenu.menuMobys[4]);
    if (VendorMenu.menuMobys[4].animationFlags & 2) {
        if (VendorPurchaseConfirmed == 1) {
            int need;

            if (VendorMenu.rows[VendorMenu.cursor].isAmmo == VendorPurchaseConfirmed) {
                need = VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice * VendorAmmoQuantity : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice * VendorAmmoQuantity;
            } else if (UnlockableItems[ITEM_PERSUADER]) {
                need = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts;
            } else {
                need = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;
            }
            if (HeroBolts < need && !(WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] < VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo)) {
                sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
            } else if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
                int             i;
                VendorPrice *selected_item_info;

                if (WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] < (selected_item_info = &VendorPrices[VendorMenu.rows[VendorMenu.cursor].item])->maxAmmo) {
                    purchase_cost =
                        (VendorMenu.ammoDiscount ? selected_item_info->discountedAmmoPrice : selected_item_info->ammoPrice) *
                        VendorAmmoQuantity;
                    if (HeroBolts >= purchase_cost) {
                        i = VendorMenu.rows[VendorMenu.cursor].item;
                        if (WeaponAmmo[i] > VendorPrices[i].maxAmmo) {
                            WeaponAmmo[i] = VendorPrices[i].maxAmmo;
                        }
                        k = VendorAmmoQuantity;
                        k -= hero_GiveAmmo(VendorMenu.rows[VendorMenu.cursor].item, k);
                        purchase_cost = (VendorMenu.ammoDiscount ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice) * k;
                        AmmoBoughtCounts[VendorMenu.rows[VendorMenu.cursor].item] += k;
                        Vendor_PlayDudeSpeech(3);
                        HeroBolts = HeroBolts - purchase_cost;
                        LoadVendorItems(VendorMenu.ammoDiscount !=
                                               0);
                        Vendor_CopyScrollString(msg_string(0x4F5F));
                        sound_PlayMobySound(7, 0, VendorMenu.vendorMoby);
                    } else {
                        Vendor_CopyScrollString(msg_string(0x4F60));
                        sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
                    }
                } else {
                    sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
                }
            } else {
                purchase_cost = UnlockableItems[ITEM_PERSUADER] ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;
                if (HeroBolts >= purchase_cost) {
                    Vendor_PlayDudeSpeech(2);
                    MB_UnlockItem(VendorMenu.rows[VendorMenu.cursor].item, 1);
                    VendorMenu.purchasedItem = VendorMenu.rows[VendorMenu.cursor].item;
                    if (VendorMenu.rows[VendorMenu.cursor].item == 0x18) {
                        VendorItem18Purchased[0] = 1;
                    }
                    HeroBolts = HeroBolts - purchase_cost;
                    LoadVendorItems(VendorMenu.ammoDiscount != 0);
                    if (VendorMenu.itemText != -1) {
                        Hud_SetEntryValueById(VendorMenu.itemText, 0);
                    }
                    VendorMenu.itemText = -1;
                    if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
                        int i = VendorMenu.rows[VendorMenu.cursor].item;

                        VendorMenu.itemText =
                            RegisterHUDCallback(0x30,
                                                   0xEA60 + i,
                                                   HudEntry_RoundFixed,
                                                   HudEntry_UpdateCounter,
                                                   Draw_AmmoCounter,
                                                   &WeaponAmmo[i],
                                                   VendorPrices[i].maxAmmo);
                    } else {
                        last_row_index = VendorMenu.rowCount - 1;
                        if (last_row_index < VendorMenu.cursor) {
                            VendorMenu.cursor = last_row_index;
                        }
                        Vendor_SpawnPreviewMoby();
                    }
                    Vendor_CopyScrollString(msg_string(0x4F5F));
                    sound_PlayMobySound(7, 0, VendorMenu.vendorMoby);
                } else {
                    Vendor_CopyScrollString(msg_string(0x4F60));
                    sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
                }
            }
        } else {
            sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
        }
        VendorMenu.purchaseState = 0;
    }
    PostUpdateMoby(&VendorMenu.menuMobys[4]);
}

// Sound and help text of each vendor item.
struct VendorSound {
    int sound;
    float unk4[3];
    int message; // 0x10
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

extern int VendorDudeVisible;
extern int VendorSdata16118C;
extern char VendorMobyUpdateLabel[];
extern char VendorHeroUpdateLabel[];
extern char VendorPartUpdateLabel[];
extern int VendorCloseDelay;
extern int VendorClosePending;
extern int VendorOpenCountdown;
extern int VendorOpenCountdownActive;
extern float VendorDisplayAngle;
extern int VendorSelectionChanged;
extern Manipulator VendorManipulators[4];
extern Vec4 VendorExitCameraBasis[3];
extern VendorSound VendorSounds[];
extern VendorItemSlot40 VendorItemParts[];
extern VendorItemSlot30 VendorItemTransforms[];
extern int VendorExitCutsceneIds[];
extern short CdReadActive[];
extern float transStepScale;
void camPolarInit(Mtx4 *matrix);
void camPolarRot0(Mtx4 *out, Mtx4 *in, float angle);
void camPolarRot1(Mtx4 *out, Mtx4 *in, float angle);
void camPolarRot2(Mtx4 *out, Mtx4 *in, float angle);
void FastEulerToMtx(Mtx4 *out, Vec4 *rotation);
void LoadMobyModel(int oClass, int slot);
void MB_SetZBoundsFromFloorCeil(MobyInstance *moby);
void Hero_UpdateInScene(MobyInstance *moby);
void Vendor_DrawMobyHighlight(MobyInstance *moby);
void Vendor_UpdateDude(MobyInstance *moby);
void ResetGameCounters(void);
void UpdateGameCounters(void);
void UpdateMobyChain(void);
void UpdateParts(void);
void HeroUpdate(void);
void Hud_ResetAllEntries(int mode);
void FUN_00316dd0(Vec4 *position);
void FUN_00316e28(Vec4 *rotation);
void Vendor_EndWeaponCutscene(void);
void Vendor_RestoreHero(int cutsceneDone);
void Vendor_SetScrollText(void);
void DeleteMoby(MobyInstance *moby);

void vendor_PreUpdate(void)
{
    enum {
        VENDOR_ROW_PURCHASE_REQUEST_ENABLED = 0
    };
    Vec4               position_scratch;
    Vec4               position_contribution_scratch;
    float                camera_rotation_matrix[4][4];
    int                vendor_menu_state;
    int                ok;
    int                i;
    int                j;
    int                k;
    int                cutscene_animation_frame;
    float                k1;
    float                k2;
    float                k3;
    float                camera_world_z_rotation;
    float                one;
    Manipulator       *row;
    SceneLoadState    *cs;
    SceneCameraFrame  *current_camera_key;
    float               *rot;
    MobyInstance        *mb;
    MobyInstance        *cutscene_moby_to_remove;
    Vec4              *keys;
    int                cutscene_frame_threshold;
    unsigned char                 flag;

    switch (VendorMenu.state) {
    case 0:
    case 2:
        if (VendorMenu.ammoDiscount == 0 ||
            VendorMenu.state == 2) {
            if ((Debug.update & 2) ||
                ((Debug.update & 0x10) && (padState.bitsOn & 0x200))) {
                ResetGameCounters();
            }
            if ((Debug.update & 2) ||
                ((Debug.update & 0x10) && (padState.bitsOn & 0x200))) {
                UpdateMobyChain();
                sound_UpdateAmbient();
            }
            printf_stub2(VendorMobyUpdateLabel, 3);
            if ((Debug.update & 1) ||
                ((Debug.update & 0x10) && (padState.bitsOn & 0x200))) {
                HeroUpdate();
            }
            printf_stub2(VendorHeroUpdateLabel, 7);
            if ((Debug.update & 4) ||
                ((Debug.update & 0x10) && (padState.bitsOn & 0x200))) {
                UpdateParts();
            }
            printf_stub2(VendorPartUpdateLabel, 5);
        }
        vendor_menu_state = VendorMenu.state;
        if (vendor_menu_state == 0) {
            screenFade -= 0.34f;
            if (screenFade < 0.0f) {
                screenFade = 0.0f;
            }
            VendorMenu.frames++;
            if (VendorMenu.frames >= FastScaleRoundInt(40) ||
                VendorMenu.ammoDiscount != 0) {
                screenFade = 0.0f;
                VendorMenu.captureRequest = 1;
                VendorMenu.state = 1;
                VendorMenu.frames = 0;
                MB_SetAnimation(VendorMenu.vendorMoby, 3, 0, 8);
                VendorMenu.vendorMoby->animIScale = 1.0f;
                VendorOpenCountdownActive = 1;
                VendorOpenCountdown = 8;
                sound_PlayMobySound(4, 0, VendorMenu.vendorMoby);
            }
        } else if (vendor_menu_state == 2) {
            ok = 0;
            if (VendorMenu.ammoDiscount == 0 &&
                VendorMenu.purchasedItem >= 0) {
                if (VendorExitCutsceneIds[VendorMenu.purchasedItem] >= 0) {
                    ok = 1;
                }
            }
            VendorMenu.frames++;
            if (VendorMenu.frames >= FastScaleRoundInt(40) ||
                VendorMenu.ammoDiscount != 0) {
                MB_SetAnimation(VendorMenu.vendorMoby, 1, 0, 8);
                row = VendorManipulators;
                for (k = 0; k < 4; k++) {
                    if (row->state == 1) {
                        DetachManipulator(VendorMenu.vendorMoby, row);
                    }
                    row++;
                }
                if (ok) {
                    Vendor_EndWeaponCutscene();
                } else {
                    Vendor_RestoreHero(0);
                    sound_PlayMobySound(6, 0, VendorMenu.vendorMoby);
                }
            }
            Hud_ResetAllEntries(1);
        }
        if (VendorMenu.frames <= FastScaleRoundInt(36)) {
            RegisterPreDraw(Vendor_DrawMobyHighlight, VendorMenu.vendorMoby);
        }
        if (VendorMenu.ammoDiscount == 0) {
            FUN_00316dd0(&VendorMenu.eye);
            FUN_00316e28(&VendorMenu.look);
        }
        UpdatePointLights();
        if ((Debug.update & 2) ||
                ((Debug.update & 0x10) && (padState.bitsOn & 0x200))) {
            UpdateGameCounters();
        }
        break;
    case 1:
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
            FastVecMtx3Mult(&VendorMenu.auxiliaryMoby->pos,
                                      &VendorDudeOffset,
                                      (Mtx4 *)&VendorMenu.vendorMoby->transform);
            FastVec3Add(&VendorMenu.auxiliaryMoby->pos,
                         &VendorMenu.auxiliaryMoby->pos,
                         &VendorMenu.vendorMoby->pos);
            UpdateMobyAnimFrame(VendorMenu.auxiliaryMoby);
            PostUpdateMoby(VendorMenu.auxiliaryMoby);
            Vendor_UpdateDude(VendorMenu.auxiliaryMoby);
        }
        k1 = -0.05f;
        k2 = -0.36f;
        FastVecMtx3Mult(&VendorMenu.menuMobys[0].pos,
                                  &VendorRotatingDisplayOffset,
                                  (Mtx4 *)&VendorMenu.vendorMoby->transform);
        k3 = 0.05f;
        FastVec3Add(&VendorMenu.menuMobys[0].pos,
                     &VendorMenu.menuMobys[0].pos,
                     &VendorMenu.vendorMoby->pos);
        VendorMenu.menuMobys[0].rotation.x =
            FastAddRots(VendorMenu.menuMobys[0].rotation.x, FastScaleBySpeed(k1));
        VendorMenu.menuMobys[0].rotation.y = k2;
        VendorMenu.menuMobys[0].rotation.z =
            FastAddRots(VendorMenu.menuMobys[0].rotation.z, FastScaleBySpeed(k3));
        PostUpdateMoby(&VendorMenu.menuMobys[0]);
        FastVecMtx3Mult(&VendorMenu.menuMobys[5].pos,
                                  &VendorMenuRotatingDisplayOffset,
                                  (Mtx4 *)&VendorMenu.vendorMoby->transform);
        FastVec3Add(&VendorMenu.menuMobys[5].pos,
                     &VendorMenu.menuMobys[5].pos,
                     &VendorMenu.vendorMoby->pos);
        VendorMenu.menuMobys[5].rotation.x =
            FastAddRots(VendorMenu.menuMobys[5].rotation.x, FastScaleBySpeed(k1));
        VendorMenu.menuMobys[5].rotation.y = k2;
        VendorMenu.menuMobys[5].rotation.z =
            FastAddRots(VendorMenu.menuMobys[5].rotation.z, FastScaleBySpeed(k3));
        PostUpdateMoby(&VendorMenu.menuMobys[5]);
        VendorDisplayAngle = FastAddRots(VendorDisplayAngle, FastScaleBySpeed(k3));
        UpdateMobyAnimFrame(&VendorMenu.menuMobys[1]);
        if (!VendorMenu.menuMobys[1].animationId && (VendorMenu.menuMobys[1].animationFlags & 2)) {
            MB_SetAnimation(&VendorMenu.menuMobys[1], 1, 0, 8);
        }
        PostUpdateMoby(&VendorMenu.menuMobys[1]);
        ClearVec4(&position_contribution_scratch);
        position_contribution_scratch.z = FastAngleCosF(VendorDisplayAngle) / 20.0f;
        CopyVec4(&position_scratch, &position_contribution_scratch);
        FastVec3Add(
            &position_scratch, &VendorItemDisplayOffset, &position_scratch);
        FastVec3Add(&position_scratch, &position_scratch, &VendorItemParts[VendorMenu.rows[VendorMenu.cursor].item].offset);
        FastVecMtx3Mult(
            &VendorMenu.menuMobys[2].pos, &position_scratch, (Mtx4 *)&VendorMenu.vendorMoby->transform);
        FastVec3Add(&VendorMenu.menuMobys[2].pos,
                     &VendorMenu.menuMobys[2].pos,
                     &VendorMenu.vendorMoby->pos);
        VendorMenu.menuMobys[2].rotation.x = VendorItemParts[VendorMenu.rows[VendorMenu.cursor].item].rotX;
        VendorMenu.menuMobys[2].rotation.y = VendorItemParts[VendorMenu.rows[VendorMenu.cursor].item].rotY;
        VendorMenu.menuMobys[2].rotation.z = VendorDisplayAngle;
        PostUpdateMoby(&VendorMenu.menuMobys[2]);
        ClearVec4(&position_contribution_scratch);
        position_contribution_scratch.z = FastAngleCosF(VendorDisplayAngle) / 20.0f;
        CopyVec4(&position_scratch, &position_contribution_scratch);
        FastVec3Add(
            &position_scratch, &VendorItemDisplayOffset, &position_scratch);
        FastVec3Add(&position_scratch,
                     &position_scratch,
                     &VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].offset);
        FastVecMtx3Mult(
            &VendorMenu.menuMobys[3].pos, &position_scratch, (Mtx4 *)&VendorMenu.vendorMoby->transform);
        FastVec3Add(&VendorMenu.menuMobys[3].pos,
                     &VendorMenu.menuMobys[3].pos,
                     &VendorMenu.vendorMoby->pos);
        VendorMenu.menuMobys[3].rotation.x =
            VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].rotX;
        VendorMenu.menuMobys[3].rotation.y =
            VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].rotY;
        VendorMenu.menuMobys[3].rotation.z = VendorDisplayAngle;
        UpdateMobyAnimFrame(&VendorMenu.menuMobys[3]);
        if (!VendorMenu.menuMobys[3].animationId && (VendorMenu.menuMobys[3].animationFlags & 2)) {
            MB_SetAnimation(&VendorMenu.menuMobys[3], 1, 0, 8);
        }
        PostUpdateMoby(&VendorMenu.menuMobys[3]);
        position_contribution_scratch.x =
            VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].offsetX;
        position_contribution_scratch.y =
            VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].offsetY;
        position_contribution_scratch.z =
            VendorItemTransforms[VendorMenu.rows[VendorMenu.cursor].item].offsetZ;
        FastEulerToMtx((Mtx4 *)&VendorMenu.menuMobys[3].transform, &VendorMenu.menuMobys[3].rotation);
        FastVecMtx3Mult(&position_contribution_scratch,
                                  &position_contribution_scratch,
                                  (Mtx4 *)&VendorMenu.menuMobys[3].transform);
        FastVec3Add(&VendorMenu.menuMobys[3].pos,
                     &VendorMenu.menuMobys[3].pos,
                     &position_contribution_scratch);
        VendorMenu.frames++;
        if (VendorMenu.purchaseState == 0 &&
            VendorClosePending == 0) {
            if (VendorMenu.rowCount < 8) {
                if ((padState.hudBitsOn & 0x2000) &&
                    !(VendorPrevButtons & 0x2000)) {
                    if (VendorMenu.cursor < VendorMenu.rowCount - 1) {
                        VendorSelectionChanged = 1;
                        Vendor_PlayDudeSpeech(0);
                        VendorMenu.cursor++;
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        Vendor_CopyScrollString(msg_string(VendorSounds[VendorMenu.rows[VendorMenu.cursor].item].message));
                        if (VendorMenu.itemText != -1) {
                            Hud_SetEntryValueById(VendorMenu.itemText, 0);
                        }
                        VendorMenu.itemText = -1;
                        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
                            VendorMenu.itemText = RegisterHUDCallback(
                                0x30,
                                VendorMenu.rows[VendorMenu.cursor].item + 0xEA60,
                                HudEntry_RoundFixed,
                                HudEntry_UpdateCounter,
                                Draw_AmmoCounter,
                                &WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item],
                                VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo);
                        }
                    }
                }
                if ((padState.hudBitsOn & 0x8000) &&
                    !(VendorPrevButtons & 0x8000)) {
                    if (VendorMenu.cursor > 0) {
                        VendorSelectionChanged = 1;
                        Vendor_PlayDudeSpeech(0);
                        VendorMenu.cursor--;
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        Vendor_CopyScrollString(msg_string(VendorSounds[VendorMenu.rows[VendorMenu.cursor].item].message));
                        if (VendorMenu.itemText != -1) {
                            Hud_SetEntryValueById(VendorMenu.itemText, 0);
                        }
                        VendorMenu.itemText = -1;
                        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
                            VendorMenu.itemText = RegisterHUDCallback(
                                0x30,
                                VendorMenu.rows[VendorMenu.cursor].item + 0xEA60,
                                HudEntry_RoundFixed,
                                HudEntry_UpdateCounter,
                                Draw_AmmoCounter,
                                &WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item],
                                VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo);
                        }
                    }
                }
            } else {
                if ((padState.hudBitsOn & 0x2000) &&
                    !(VendorPrevButtons & 0x2000)) {
                    if (VendorMenu.scroll <= 0x38) {
                        VendorSelectionChanged = 1;
                        VendorMenu.scroll += 0x38;
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        Vendor_PlayDudeSpeech(0);
                        if (VendorMenu.cursor < VendorMenu.rowCount - 1) {
                            VendorMenu.cursor++;
                        } else {
                            VendorMenu.cursor = 0;
                        }
                        Vendor_CopyScrollString(msg_string(VendorSounds[VendorMenu.rows[VendorMenu.cursor].item].message));
                        if (VendorMenu.itemText != -1) {
                            Hud_SetEntryValueById(VendorMenu.itemText, 0);
                        }
                        VendorMenu.itemText = -1;
                        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
                            VendorMenu.itemText = RegisterHUDCallback(
                                0x30,
                                VendorMenu.rows[VendorMenu.cursor].item + 0xEA60,
                                HudEntry_RoundFixed,
                                HudEntry_UpdateCounter,
                                Draw_AmmoCounter,
                                &WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item],
                                VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo);
                        }
                    }
                }
                if ((padState.hudBitsOn & 0x8000) &&
                    !(VendorPrevButtons & 0x8000)) {
                    if (VendorMenu.scroll >= -0x38) {
                        VendorSelectionChanged = 1;
                        VendorMenu.scroll -= 0x38;
                        sound_PlayMobySound(1, 0, VendorMenu.vendorMoby);
                        Vendor_PlayDudeSpeech(0);
                        if (VendorMenu.cursor > 0) {
                            VendorMenu.cursor--;
                        } else {
                            VendorMenu.cursor = VendorMenu.rowCount - 1;
                        }
                        Vendor_CopyScrollString(msg_string(VendorSounds[VendorMenu.rows[VendorMenu.cursor].item].message));
                        if (VendorMenu.itemText != -1) {
                            Hud_SetEntryValueById(VendorMenu.itemText, 0);
                        }
                        VendorMenu.itemText = -1;
                        if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1) {
                            VendorMenu.itemText = RegisterHUDCallback(
                                0x30,
                                VendorMenu.rows[VendorMenu.cursor].item + 0xEA60,
                                HudEntry_RoundFixed,
                                HudEntry_UpdateCounter,
                                Draw_AmmoCounter,
                                &WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item],
                                VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo);
                        }
                    }
                }
            }
            if ((padState.hudBitsOn & 0x40) &&
                !(VendorPrevButtons & 0x40) &&
                VendorMenu.rows[VendorMenu.cursor].state == VENDOR_ROW_PURCHASE_REQUEST_ENABLED) {
                VendorMenu.purchaseState = 1;
                sound_PlayMobySound(0, 0, VendorMenu.vendorMoby);
            }
            if ((padState.hudBitsOn & 0x10) && VendorSdata16118C == 0) {
                VendorCloseDelay = 8;
                VendorClosePending = 1;
                sound_PlayMobySound(5, 0, VendorMenu.vendorMoby);
            }
        }
        PurchaseHandler();
        VendorPrevButtons = padState.hudBitsOn;
        if (VendorOpenCountdownActive == 1) {
            if (VendorOpenCountdown == 0) {
                VendorOpenCountdownActive = 0;
            } else {
                VendorOpenCountdown--;
            }
        }
        if (VendorClosePending == 1) {
            if (--VendorCloseDelay == 0) {
                CutscenePlaying = 1;
                VU1_setBufSizeByLevel();
                MB_SetAnimation(VendorMenu.vendorMoby, 4, 9, 8);
                VendorMenu.vendorMoby->animIScale = transStepScale * -0.5f;
                if (VendorMenu.ammoDiscount != 0) {
                    CopyVec4Inline(&GameCamera.rot, &VendorMenu.look);
                }
                CopyVec4(&((Vec4 *)&GameCamera.orientMtx)[0], &VendorExitCameraBasis[0]);
                CopyVec4(&((Vec4 *)&GameCamera.orientMtx)[1], &VendorExitCameraBasis[1]);
                CopyVec4(&((Vec4 *)&GameCamera.orientMtx)[2], &VendorExitCameraBasis[2]);
                VendorMenu.state = 2;
                VendorMenu.captureState = 0;
                VendorMenu.frames = 0;
                if (Hero.items[0].moby != 0) {
                    LoadMobyModel((short)((MobyInstance *)Hero.items[0].moby)->oClass,
                                                        -1);
                    ((MobyInstance *)Hero.items[0].moby)->pClass =
                        MobyClasses[((MobyInstance *)Hero.items[0].moby)->mClass];
                    UpdateMobyFrameData(Hero.items[0].moby);
                }
            }
        } else if (VendorSelectionChanged != 0) {
            Vendor_SpawnPreviewMoby();
        }
        Hud_ResetAllEntries(1);
        break;
    case 3:
        ResetGameCounters();
        UpdateMobyChain();
        sound_UpdateAmbient();
        HeroUpdate();
        UpdateParts();
        SceneLoad.cameraFrame++;
        SceneLoad.sceneFrame++;
        if (SceneLoad.numFrames - 12 < SceneLoad.sceneFrame) {
            screenFade += 0.1f;
            if (screenFade > 1.0f) {
                screenFade = 1.0f;
            }
        } else {
            screenFade -= 0.125f;
            if (screenFade < 0.0f) {
                screenFade = 0.0f;
            }
        }
        cs = &SceneLoad;
        if (cs->sceneFrame >= cs->numFrames) {
            screenFade = 0.0f;
            VU1_setBufSizeByLevel();
            VC.xratio = 0.63f;
            UpdateViewContext();
            for (j = 0; j < SceneLoad.mobyCount; j++) {
                cutscene_moby_to_remove = SceneLoad.mobys[j];
                if (cutscene_moby_to_remove != 0) {
                    cutscene_moby_to_remove->pClass->sequenceCount--;
                    cutscene_moby_to_remove->pClass->animations[cutscene_moby_to_remove->pClass->sequenceCount] =
                        0;
                    DeleteMoby(cutscene_moby_to_remove);
                }
            }
            if (VendorMenu.exitAnchorMoby != 0) {
                Vendor_SetScrollText();
            } else {
                Vendor_RestoreHero(1);
            }
            break;
        }
        cutscene_frame_threshold = videoModePal ? 0x50 : 0x60;
        if (cs->cameraFrame >= cutscene_frame_threshold) {
            cs->chunk++;
            ParseWeaponSceneChunk(cs->chunk);
        }
        current_camera_key = &cs->cameraFrames[cs->cameraFrame];
        rot = &current_camera_key->rotX;
        flag = *(unsigned char *)&current_camera_key->flags;
        VC.xratio = rot[3];
        UpdateViewContext();
        CopyVec4Inline(&GameCamera.position, &current_camera_key->position);
        FastVecMtx3Mult(&GameCamera.position, &GameCamera.position, (Mtx4 *)VendorMenu.basis);
        FastVec3Add(&GameCamera.position, &GameCamera.position, &VendorMenu.cutsceneOffset);
        camera_world_z_rotation = FastAddRots(rot[2], VendorMenu.basis[3].z);
        camPolarInit((Mtx4 *)camera_rotation_matrix);
        camPolarRot0((Mtx4 *)camera_rotation_matrix, (Mtx4 *)camera_rotation_matrix, rot[0]);
        camPolarRot1((Mtx4 *)camera_rotation_matrix, (Mtx4 *)camera_rotation_matrix, rot[1]);
        camPolarRot2((Mtx4 *)camera_rotation_matrix, (Mtx4 *)camera_rotation_matrix, camera_world_z_rotation);
        GameCamera.orientMtx.forward.x = -camera_rotation_matrix[2][0];
        GameCamera.orientMtx.right.x = -camera_rotation_matrix[0][0];
        GameCamera.orientMtx.up.x = camera_rotation_matrix[1][0];
        GameCamera.orientMtx.forward.y = -camera_rotation_matrix[2][1];
        GameCamera.orientMtx.right.y = -camera_rotation_matrix[0][1];
        GameCamera.orientMtx.up.y = camera_rotation_matrix[1][1];
        GameCamera.orientMtx.forward.z = -camera_rotation_matrix[2][2];
        GameCamera.orientMtx.right.z = -camera_rotation_matrix[0][2];
        GameCamera.orientMtx.up.z = camera_rotation_matrix[1][2];
        for (i = 0; i < SceneLoad.mobyCount; i++) {
            mb = SceneLoad.mobys[i];
            cutscene_animation_frame = SceneLoad.cameraFrame >> 1;
            mb->animationFrame = cutscene_animation_frame + 1;
            mb->previousAnimationFrame = cutscene_animation_frame;
            UpdateMobyFrameData(mb);
            mb->animationBlend = FastIntToFloat(SceneLoad.cameraFrame & 1) * 0.5f;
            if (flag && (SceneLoad.cameraFrame & 1)) {
                mb->animationBlend = 1.0f;
            }
            keys = (Vec4 *)mb->pVar;
            FastVec3Scale(&position_scratch, &keys[mb->previousAnimationFrame], 1.0f - mb->animationBlend);
            FastVec3Scale(&position_contribution_scratch, &keys[mb->animationFrame], mb->animationBlend);
            FastVec3Add(&mb->pos, &position_scratch, &position_contribution_scratch);
            FastVecMtx3Mult(&mb->pos, &mb->pos, (Mtx4 *)VendorMenu.basis);
            FastVec3Add(&mb->pos, &mb->pos, &VendorMenu.cutsceneOffset);
            mb->rotation.z = VendorMenu.basis[3].z;
            mb->unk71 = 0xFF;
            PostUpdateMoby(mb);
            if (mb->shadow) {
                MB_SetZBoundsFromFloorCeil(mb);
            }
            if ((short)mb->oClass == 0) {
                Hero_UpdateInScene(mb);
            }
        }
        UpdatePointLights();
        UpdateGameCounters();
        break;
    }
    sound_Update();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawScrollText);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_UpdateScrollText);

void DrawMobyListProc(MobyInstance *moby, int count);
extern int VendorDudeVisible;
enum { VENDOR_PREVIEW_WIDTH = 512, VENDOR_PREVIEW_HEIGHT = 128 };

void Vendor_DrawDudeMoby(void)
{
    DrawFilledRectGS(0, 0, VENDOR_PREVIEW_WIDTH, VENDOR_PREVIEW_HEIGHT, VENDOR_PREVIEW_WIDTH, VENDOR_PREVIEW_HEIGHT, 0);
    if (VendorDudeVisible == 1)
        DrawMobyListProc(VendorRender.dudeMoby, 1);
}

extern char VendorBoltsThousandsFormat[];
extern char VendorBoltsFormat[];

int Vendor_FormatBolts(char *text, int bolts)
{
    if (bolts < 1000)
        return sprintf(text, VendorBoltsFormat, bolts);
    return sprintf(text, VendorBoltsThousandsFormat, bolts / 1000, bolts % 1000);
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", DrawVendorHintFrame);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", DrawWeaponStrings);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", DrawBuyButton);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", DrawExitButton);

void Vendor_DrawItemInfo(MobyInstance *moby, int x, int y) {
    FontWindow box;
    char          text[256];
    int           cost;
    int           message_id;
    int           text_x;
    unsigned short           ammo_cost;
    char         *format;
    int           total;

    DrawFilledRectGS(0, 0, 0x200, 0x80, 0x200, 0x80, 0);
    {
        int box_byte_count = sizeof(box);
        memset(&box, 0, box_byte_count);
    }
    box.text_x = x / 2;
    box.text_y = y / 2;
    box.max_width = x - 8;
    box.max_height = y - 8;
    box.line_spacing = 0x10;
    box.flags = 3;
    box.win_bot = (short)y;
    box.win_right = (short)x;

    if (VendorMenu.rows[VendorMenu.cursor].isAmmo == 1 &&
        WeaponAmmo[VendorMenu.rows[VendorMenu.cursor].item] >= VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].maxAmmo) {
        message_id = 0x5236;
        goto message;
    }
    if (VendorMenu.rows[VendorMenu.cursor].isAmmo != 1)
        goto purchase;
    if (VendorMenu.ammoDiscount)
        ammo_cost = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedAmmoPrice;
    else
        ammo_cost = VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].ammoPrice;
    if (HeroBolts < ammo_cost)
        goto no_money;
    DrawMobyListProc((MobyInstance *)((char *)VendorMenu.menuMobys + 0x500), 1);
    box.text_y = 6;
    box.flags = 1;
    FontPrintWindowSmall(&box, 0x80F0F0F0L, msg_string(0x5237), -1);
    sprintf(text, VendorBoltsFormat, VendorAmmoQuantity);
    if (VendorAmmoQuantity >= 100)
        text_x = 0x17;
    else {
        if (VendorAmmoQuantity < 10)
            goto quantity_small;
        text_x = 0x1e;
    }
    FontPrintSmallLeft(text_x, 0x32, 0x80F0F0F0L, text, -1);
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
    message_id = 0x5238;
message:
    FontPrintWindowSmall(&box, 0x80F0F0F0L, msg_string(message_id), -1);
    return;
purchase:
    cost = UnlockableItems[35] ? VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].discountedBolts : VendorPrices[VendorMenu.rows[VendorMenu.cursor].item].bolts;
    if (HeroBolts >= cost) {
        FontPrintSmallLeft(6, 6, 0x80F0F0F0L, msg_string(0x5239), -1);
        FontPrintSmallLeft(2, 0x20, 0x80F0F0F0L, msg_string(0x524E), -1);
        FontPrintSmallLeft(2, 0x3e, 0x80F0F0F0L, msg_string(0x524B), -1);
    } else {
        FontPrintWindowSmall(&box, 0x80F0F0F0L, msg_string(0x5238), -1);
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
int VendorSdata161178[3] = { 0, 1, 2 };
float VendorSdata161184 = 0.0f;
int VendorDudeVisible = 0;
int VendorSdata16118C = 0;
int VendorSdata161190 = 0;
int VendorSdata161194 = 0;
int VendorSdata161198 = 0;
int VendorSdata16119C = 0;





INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawFlickerText);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_SetupScreenRender);

void Vendor_ResetHUDPass(void)
{
    PutDrawBufferLarge();
    InitViewContext();
    UpdateViewContext();
}

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_HudUpdate);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", func_002B368C);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawMobyHighlight);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawScreen);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", Vendor_DrawScrollingOverlay);

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", vendor_PostUpdate);
