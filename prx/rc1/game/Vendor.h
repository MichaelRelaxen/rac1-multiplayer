#ifndef VENDOR_H
#define VENDOR_H

#include <lib/types.h>
#include <lib/shk.h>
#include "rc1/game/Moby.h"

namespace vendor_game {

SHK_FUNCTION_DEFINE_STATIC_2(0x0f1934, void, MB_AddToDrawList, Moby*, moby, int, count);
SHK_FUNCTION_DEFINE_STATIC_1(0x07b740, char*, msg_string, int, id);
SHK_FUNCTION_DEFINE_STATIC_6(0x06fe44, void, FontPrintScaled, float, x, float, y, u32, color, char*, text, int, len, float, scale);
SHK_FUNCTION_DEFINE_STATIC_5(0x06fc54, void, FontPrintSmallLeft, int, x, int, y, u32, color, char*, text, int, len);
SHK_FUNCTION_DEFINE_STATIC_5(0x07027c, void, FontPrintSmallRight, int, x, int, y, u32, color, char*, text, int, len);
SHK_FUNCTION_DEFINE_STATIC_2(0x06cde8, int, FontLen, char*, text, int, len);
SHK_FUNCTION_DEFINE_STATIC_6(0x0ca72c, void, DrawFlatOverlay, int, x0, int, y0, int, x1, int, y1, u32, color, int, unk);
SHK_FUNCTION_DEFINE_STATIC_1(0x5c4988, int, FastAbsI, int, value);
SHK_FUNCTION_DEFINE_STATIC_1(0x0685c4, u64, GetEffectTex, int, effect);
SHK_FUNCTION_DEFINE_STATIC_10(0x06a5c4, void, DrawEffectTex, int, x, int, y, int, w, int, h, int, u0, int, v0, int, u1, int, v1, u64, color, u64, tex);
SHK_FUNCTION_DEFINE_STATIC_2(0x0ca3e4, int, GetIconFrame, u16, icon, int, mode);
SHK_FUNCTION_DEFINE_STATIC_6(0x0cc0f0, void, DrawSprite, int, frame, int, x, int, y, int, w, int, h, s64, color);
SHK_FUNCTION_DEFINE_STATIC_2(0x0e0854, void, LoadGadgetMobyModel, int, o_class, int, target); // this already has a function signature, load_gadget_weapon_model
SHK_FUNCTION_DEFINE_STATIC_2(0x0ef810, void, InitMobyInstance, Moby*, moby, int, o_class); // init_moby already defined
SHK_FUNCTION_DEFINE_STATIC_1(0x0f31a8, void, PostUpdateMoby, Moby*, moby); // defined as idk
SHK_FUNCTION_DEFINE_STATIC_3(0x0fdcf0, void, MB_snapAnim, Moby*, moby, int, seq, int, frame);
SHK_FUNCTION_DEFINE_STATIC_1(0x0ef74c, void, UpdateMobyFrameData, Moby*, moby); // moby_frame_data_something
SHK_FUNCTION_DEFINE_STATIC_5(0x0f1ea0, void, SetMobyLights, Moby*, moby, u32, color, int, a, int, b, int, c); // idk2
SHK_FUNCTION_DEFINE_STATIC_4(0x0fddc0, void, MB_transAnim, Moby*, moby, int, seq, int, frame, int, blend); // set_moby_animation
SHK_FUNCTION_DEFINE_STATIC_1(0x0f98d8, void, UpdateMobyAnimFrame, Moby*, moby);
SHK_FUNCTION_DEFINE_STATIC_3(0x15d12c, int, PlayMobySound, int, sound, int, flags, Moby*, moby);
SHK_FUNCTION_DEFINE_STATIC_2(0x112e18, void, MB_UnlockItem, int, item, int, equip); // already hooked
SHK_FUNCTION_DEFINE_STATIC_1(0x16a658, void, LoadVendorItems, int, ammoOnly); // defined as reload_gadgetron_vendor_items
SHK_FUNCTION_DEFINE_STATIC_1(0x16bc20, void, Vendor_CopyScrollString, char*, text);
SHK_FUNCTION_DEFINE_STATIC_1(0x16c4e8, void, Vendor_PlayDudeSpeech, int, event);
SHK_FUNCTION_DEFINE_STATIC_2(0x0aa2e8, int, hero_GiveAmmo, int, weapon, int, amount);
SHK_FUNCTION_DEFINE_STATIC_2(0x0c8b28, void, Hud_SetEntryValueById, int, id, int, value);
SHK_FUNCTION_DEFINE_STATIC_7(0x0c8444, int, RegisterHUDCallback, u32, type, int, id, u32, init, u32, update, u32, draw, int*, value, int, max);
SHK_FUNCTION_DEFINE_STATIC_5(0x07100c, void, FontPrintOpt, void*, window, u32, color, char*, text, int, len, float, scale); // this already has a function signature, and is hooked. draw_text_opt.
SHK_FUNCTION_DEFINE_STATIC_1(0x0fc620, int, MB_randInt, int, max);

struct GADGET {          // 0x721000
    int nameHelpId;
    int off04[3];
    int oClass;
    int off14[9];
    u16 iconTex;
    u16 off3a;
    int UNK_helpstrings[4];
};

struct VENDOR_PRICE {          // 0x737D30
    int gadgetPrice;
    int gadgetDiscount;
    u16 ammoPrice;
    u16 ammoDiscount;
    u16 field_0c;
    u16 maxAmmoCnt;
    int field_10[2];
};

struct VENDOR_ROW {
    int item;
    u8 isAmmo;
    u8 off05[11];
};

struct VENDOR_MENU {           // 0xE5A650
    int off00;
    int frames;
    int off08[5];
    Moby* pVendorMoby;
    Moby* pMenuMoby;
    int off24[7];
    int lastVendorWasPda;
    int off44;
    int purchasedItem;
    int scroll;
    int helpStringId;
    int off54;
    int selectedIndex;
    int state;
    int off60[28];
    VENDOR_ROW rows[16];
    int row_count;
};

}

using namespace vendor_game;

extern int player_bolts;

extern VENDOR_MENU vendor;
extern GADGET gadgets[37];
extern VENDOR_PRICE vendor_price_table[37];
extern u8 purchasable_vendor_items[12];
extern u8 persuader_unlocked;
extern Vec4 spinning_vendor_moby_origin;
extern u8 vendor_selection_changed;
extern char DAT_00739240[];

extern int g_Language;
extern u8* g_viewmatrix;
extern int g_weaponAmmo[];
extern int g_ammoBoughtCounts[];
extern u32 g_padHudHeld;
extern u32 g_padHudPressed;
extern u32 g_padConfirmMask;
extern u8 g_vendorPurchaseConfirmed;
extern u8 g_vendorAmmoAdjustable;
extern int g_vendorAmmoQuantity;
extern int g_vendorAmmoDecreaseHeld;
extern int g_vendorAmmoIncreaseHeld;
extern u8 g_vendorItem18Purchased;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CUSTOM_VENDOR_ITEM CUSTOM_VENDOR_ITEM;

int add_custom_vendor_item_def(CUSTOM_VENDOR_ITEM* def);
void vendor_init();

#ifdef __cplusplus
}
#endif

#endif
