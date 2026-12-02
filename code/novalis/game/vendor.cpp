#include "common.h"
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
char VendorMobyUpdateLabel[] = "moby update";
char VendorHeroUpdateLabel[] = "hero update";
char VendorPartUpdateLabel[] = "part update";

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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", vendor_PreUpdate);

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
