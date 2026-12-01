#include "common.h"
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

INCLUDE_ASM("code/_generated/novalis/nonmatchings/game/vendor", PurchaseHandler);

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
