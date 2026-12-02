#ifndef VENDOR_H
#define VENDOR_H

// Items the vendor sells, ended by VENDOR_ITEM_NONE. The low bits are the item id;
// VENDOR_ITEM_AMMO marks an entry that sells ammo for that weapon.
#define VENDOR_ITEM_COUNT 12
#define VENDOR_ITEM_ID_MASK 0x3F
#define VENDOR_ITEM_AMMO 0x40
#define VENDOR_ITEM_NONE 0xFF

// Temporary: marks a core small-data variable until the core has its own build.
extern unsigned char PurchasableVendorItems[VENDOR_ITEM_COUNT] __attribute__((section(".sdata")));

struct MobyInstance;

struct VendorMenuRow {
    int item;
    int isAmmo;
    int state;
    int unk_0C;
    int sound;
};

struct VendorMenuState {
    char unk_00[0x18];
    unsigned int *animationData; // 0x18
    MobyInstance *vendorMoby;     // 0x1C
    MobyInstance *menuMobys;
    char unk_24[0x1C];
    int ammoDiscount;
    char unk_44[4];
    int purchasedItem;            // 0x48
    char unk_4C[4];
    int itemText;                 // 0x50: HUD entry of the item counter, -1 = none
    char unk_54[4];
    int cursor;
    int purchaseState;            // 0x5C
    char unk_60[0x70];
    VendorMenuRow rows[16];
    int rowCount;                 // 0x210
};

extern VendorMenuState VendorMenu;
void Vendor_DrawItemInfo(MobyInstance *moby, int x, int y);
extern int VendorAmmoQuantity;
extern char VendorBoltsFormat[];
extern char VendorArrowLeft[];
extern char VendorArrowRight[];

struct VendorRenderState {
    char unk_00[0x24];
    MobyInstance *dudeMoby;
    char unk_28[4];
    char *scrollText;
    char unk_30[0x14];
    int scrollPosition;
};

extern VendorRenderState VendorRender;

void Vendor_ResetHUDPass(void);

void Vendor_CopyScrollString(char *text);

void Vendor_DrawDudeMoby(void);

int Vendor_FormatBolts(char *text, int bolts);

void Vendor_ParseMobySeqs(void);

#endif
