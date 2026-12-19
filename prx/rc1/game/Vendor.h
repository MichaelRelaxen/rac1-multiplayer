#ifndef VENDOR_H
#define VENDOR_H

#include <lib/types.h>
#include <lib/shk.h>
#include "rc1/game/Moby.h"

namespace vendor_game {

SHK_FUNCTION_DEFINE_STATIC_2(0x0f1934, void, mb_add_to_drawlist, Moby*, moby, int, count);
SHK_FUNCTION_DEFINE_STATIC_1(0x07b740, char*, msg_string, int, id);
SHK_FUNCTION_DEFINE_STATIC_6(0x06fe44, void, font_print_scaled, float, x, float, y, u32, color, char*, text, int, len, float, scale);
SHK_FUNCTION_DEFINE_STATIC_5(0x06fc54, void, font_print_small_left, int, x, int, y, u32, color, char*, text, int, len);
SHK_FUNCTION_DEFINE_STATIC_5(0x07027c, void, font_print_small_right, int, x, int, y, u32, color, char*, text, int, len);
SHK_FUNCTION_DEFINE_STATIC_2(0x06cde8, int, font_length, char*, text, int, len);
SHK_FUNCTION_DEFINE_STATIC_6(0x0ca72c, void, draw_flat_rect, int, x0, int, y0, int, x1, int, y1, u32, color, int, unk);
SHK_FUNCTION_DEFINE_STATIC_1(0x0685c4, u64, get_effect_tex, int, effect);
SHK_FUNCTION_DEFINE_STATIC_10(0x06a5c4, void, draw_effect_tex, int, x, int, y, int, w, int, h, int, u0, int, v0, int, u1, int, v1, u64, color, u64, tex);
SHK_FUNCTION_DEFINE_STATIC_2(0x0ca3e4, int, get_icon_frame, u16, icon, int, mode);
SHK_FUNCTION_DEFINE_STATIC_6(0x0cc0f0, void, draw_sprite, int, frame, int, x, int, y, int, w, int, h, s64, color);
SHK_FUNCTION_DEFINE_STATIC_1(0x0f31a8, void, post_update_moby, Moby*, moby); // defined as idk
SHK_FUNCTION_DEFINE_STATIC_3(0x0fdcf0, void, moby_snap_anim, Moby*, moby, int, seq, int, frame);
SHK_FUNCTION_DEFINE_STATIC_5(0x0f1ea0, void, set_moby_lights, Moby*, moby, u32, color, int, a, int, b, int, c); // idk2
SHK_FUNCTION_DEFINE_STATIC_1(0x0f98d8, void, update_moby_anim_frame, Moby*, moby);
SHK_FUNCTION_DEFINE_STATIC_3(0x15d12c, int, play_moby_sound, int, sound, int, flags, Moby*, moby);
SHK_FUNCTION_DEFINE_STATIC_2(0x112e18, void, mb_unlock_item, int, item, int, equip); // already hooked
SHK_FUNCTION_DEFINE_STATIC_1(0x16bc20, void, vendor_copy_scroll_string, char*, text);
SHK_FUNCTION_DEFINE_STATIC_1(0x16c4e8, void, vendor_play_dude_speech, int, event);
SHK_FUNCTION_DEFINE_STATIC_2(0x0c8b28, void, hud_set_entry, int, id, int, value);
SHK_FUNCTION_DEFINE_STATIC_1(0x0fc620, int, random_int, int, max);
SHK_FUNCTION_DEFINE_STATIC_2(0x0e0854, void, load_gadget_moby_model, int, o_class, int, target); 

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
extern int ammo_cnts[];
extern u8 purchase_confirmed;
extern int ammo_quantity;
extern u8 ammo_adjust;
extern u32 pad_held;
extern int ammo_decrease;
extern int ammo_increase;
extern u32 pad_pressed;

extern u8 drone_device_purchased;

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
