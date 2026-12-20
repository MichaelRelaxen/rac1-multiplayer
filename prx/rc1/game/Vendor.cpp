#include <lib/shk.h>
#include <lib/types.h>
#include "rc1/game/Moby.h"
#include "rc1/game/Vendor.h"
#include <rc1/rc1.h>

using namespace vendor_game;

//-----------------------------------------------------------------------------------------

typedef struct CUSTOM_VENDOR_ITEM {
    int idx;
    int icon;
    int oClass;
    int baseprice;
    int discount;
    char string[32];
} CUSTOM_VENDOR_ITEM;

// Only 12 items in the vendor registry table, so we only register 12 custom items.
// If we wanted to allow for registering more items it would cause SO MANY ISSUES. SO WE WILL STAY COMFORTABLY IN THIS RANGE.
// A second case where this would be a problem:
// g_purchasableVendorItems[iVar10] = (byte)item | 0x40; in function mb_unlock_item
// Since we're only doing 35 (original) + 19 (custom for each level) we fall just barely under with 0x36.
// This would likely have to be changed across a bunch of functions to support more items
#define ITEMCNT 12

static CUSTOM_VENDOR_ITEM CustomItems[ITEMCNT];
static int CustomCnt = 0;

// Method for registering custom items.
int add_custom_vendor_item_def(CUSTOM_VENDOR_ITEM* customItem) {
    for (int i = 0; i < CustomCnt; i++) {
        if (CustomItems[i].idx == customItem->idx) {
            CustomItems[i] = *customItem;
            return 1;
        }
    }

    if (CustomCnt >= ITEMCNT)
        return 0;

    CustomItems[CustomCnt++] = *customItem;
    return 1;
}
// TEST ITEMS: Remove this.
// TODO: Implement this for the server.

// Chicken moby is probably the only reliable moby to place in the vendor as it is on every level.
static CUSTOM_VENDOR_ITEM CUSTOM_ITEMS_TEST[] = {
//    item  icon moby  bolts  discount.
    { 0x24, 117, 270,  1000,  800,  "Zoomerator 6700" }, 
    { 0x25, 118, 270,  2500,  2000, "Raritanium" },
    { 0x26, 119, 270,  5000,  4000, "Codebot" },
    { 0x27, 120, 270,  10000, 8000, "Persuader" },
    { 0x28, 10,  270,  2000,  9999, "Gold Bolt 37" },
    { 0x29, 217, 270,  1000,  67,   "Kalebo III Infobot"},
    { 0x2a, 134, 270,  1666,  1337, "Fish" }
};

static void setup_custom_item_list() {
    for (int i = 0; i < (int)(sizeof(CUSTOM_ITEMS_TEST) / sizeof(CUSTOM_ITEMS_TEST[0])); i++)
        add_custom_vendor_item_def(&CUSTOM_ITEMS_TEST[i]);
}

///////////////////////////////////////////////////////////////////////////////

int USE_OLD_VENDOR_BEHAVIOUR = 0;

//-----------------------------------------------------------------------------------------
// new functions written into the replacements.

// If this function returns false, then anything that calls the vendhack hooks should default to original behavior.
static CUSTOM_VENDOR_ITEM* vendhack_get_custom_item(int item) {
    if (item < 0x24) // 0x23 is the last "real" item in the list.
        return 0; 

    for (int i = 0; i < CustomCnt; i++) {
        if (CustomItems[i].idx == item)
            return &CustomItems[i];
    }

    return 0;
}

static int vendhack_get_icon_frame(int item, int frame) {
    CUSTOM_VENDOR_ITEM* customItem = vendhack_get_custom_item(item);

    if (customItem)
        return customItem->icon;

    return get_icon_frame(gadgets[item].iconTex, frame);
}

static char* vendhack_get_item_name(int item) {
    CUSTOM_VENDOR_ITEM* customItem = vendhack_get_custom_item(item);

    if (customItem)
        return customItem->string;

    return msg_string(gadgets[item].nameHelpId);
}

// Replaces the g_vendorPriceTable bolt price reads in PurchaseHandler
static int vendhack_get_item_price(int item) {
    CUSTOM_VENDOR_ITEM* customItem = vendhack_get_custom_item(item);

    if (customItem) {
        if (persuader_unlocked)
            return customItem->discount;
        else
            return customItem->baseprice;
    }

    if (persuader_unlocked)
        return vendor_price_table[item].gadgetDiscount;
    else
        return vendor_price_table[item].gadgetPrice;
}


static void vendhack_purchase(int item) {
    // mirrors purchase logic from mb_unlock_item
    for (int i = 0; i < 12; i++) {
        if (purchasable_vendor_items[i] == 0xFF)
            break;

        if ((purchasable_vendor_items[i] & 0x3F) == item) {
            purchasable_vendor_items[i] = item | 0x40; // 0x40 is bit for "purchased"
            break;
        }
    }

    // TODO: Implement actual logic with the server, and probably connect it to the existing unlock_item thing
}

//-----------------------------------------------------------------------------------------
// reimplementations.

extern "C" SHK_HOOK(void, vendor_SpawnPreviewMoby_hook);
void vendor_SpawnPreviewMoby() // og function @ 0x16C6B8
{ 
    if(USE_OLD_VENDOR_BEHAVIOUR) {
        SHK_CALL_HOOK(vendor_SpawnPreviewMoby_hook);
        return;
    }

    Moby* menuMoby = vendor.pMenuMoby;

    int item = vendor.rows[vendor.selectedIndex].item;
    int oClass = gadgets[item].oClass;

    // vendor hack entry ---------------------------------------
    CUSTOM_VENDOR_ITEM* customItem = vendhack_get_custom_item(item);
    if(customItem)
        oClass = customItem->oClass;


    // LOL
    // These should not be allowed to go through the load_gadget_moby_model function, or else it crashes.
    if (item == 0x18 || item == 0x23 || item == 0x22 || item == 0x21 || item == 0x1e || item == 0x1d || item == 0x1c || item == 0x07 || item < 0x07) {
        switch (item) {
        case 0x02:  // Heli-pack
            oClass = 0x47a;
            break;
        case 0x03:  // Thruster-pack
            oClass = 0x260;
            break;
        case 0x04:  // Hydro-pack
            oClass = 0x261;
            break;
        case 0x05: // Sonic summoner
            oClass = 0x1b1;
            break;
        case 0x06: // O2 Mask
            oClass = 0x509;
            break;
        case 0x07: // Pilots helmet
            oClass = 0x50a;
            break;
        case 0x1c: // Mangeboots
            oClass = 0xad;
            break;
        case 0x1d: // Grindboots
            oClass = 0xc3;
            break;
        case 0x1e: // Hoverboard
            oClass = 0x10e;
            break;
        case 0x21: // MapOMatic
            oClass = 0x266;
            break;
        case 0x22: // Bolt Grabber
            oClass = 0x26a;
            break;
        case 0x23: // Persuader
            oClass = 0x197;
            break;
        case 0x18:  // Drone-device
            oClass = 0x1df;
            break;
        }
    }
    else if (customItem == 0) // DONT LOAD A NORMAL MOBY VIA THIS FUNCTION.
        load_gadget_moby_model(oClass, -1);
    // ---------------------------------------------------------

        
    // MENU MOBY 1: Preview in top left corner box.
    // What a fucking waste of time could've just put the chicken
    init_moby(&menuMoby[1], oClass);
    menuMoby[1].draw_distance = 0x40;
    menuMoby[1].collision = 0;

    int selected = vendor.selectedIndex;
    Moby* vendorMoby = vendor.pVendorMoby;

    Vec4* rMtx = vendorMoby->transform;
    Vec4* origin = &spinning_vendor_moby_origin;

    // Mtx3 mult
    menuMoby[1].position.x = rMtx[0].x * origin->x 
                           + rMtx[1].x * origin->y
                           + rMtx[2].x * origin->z
                           + vendorMoby->position.x;

    menuMoby[1].position.y = rMtx[0].y * origin->x 
                           + rMtx[1].y * origin->y
                           + rMtx[2].y * origin->z
                           + vendorMoby->position.y;
                        

    menuMoby[1].position.z = rMtx[0].z * origin->x 
                           + rMtx[1].z * origin->y
                           + rMtx[2].z * origin->z
                           + vendorMoby->position.z;

    menuMoby[1].position.w = rMtx[0].w * origin->x 
                           + rMtx[1].w * origin->y
                           + rMtx[2].w * origin->z
                           + origin->w;

    menuMoby[1].rotation.x = 0.0f;
    menuMoby[1].rotation.y = 0.0f;
    menuMoby[1].rotation.z = vendorMoby->rotation.z;

    post_update_moby(&menuMoby[1]);
    moby_snap_anim(&menuMoby[1], 0,0);
    if(1 < (menuMoby[1].p_class)->seq_cnt) {
        moby_snap_anim(&menuMoby[1], 1, 0);
    }

    menuMoby[1].field34_0x58 = 0.0f;
    menuMoby[1].animation_frame = 0;
    moby_frame_data_something(&menuMoby[1]);
    set_moby_lights(&menuMoby[1], 0x202020, 0xe, 0xe, 0);


    int idk_oclass = *(int*)(0x739240 + item * 0x40);

    // vendor hack entry ---------------------------------------
    if(customItem)
        idk_oclass = 0;
    // ---------------------------------------------------------

    // MENU MOBY 2: ?????????????
    if(idk_oclass != 0) {
        init_moby(&menuMoby[2], idk_oclass);
        menuMoby[2].draw_distance = 0x40;
        post_update_moby(&menuMoby[2]);
        set_moby_lights(&menuMoby[2], 0x202020, 0xe,0xe,0);
    }

    // MENU MOBY 3: SPIN?
    init_moby(&menuMoby[3],oClass);
    menuMoby[3].draw_distance = 0x40;
    menuMoby[3].collision = 0;
    
    post_update_moby(&menuMoby[3]);
    moby_snap_anim(&menuMoby[3],0,0);
    
    if(1 < (menuMoby[3].p_class->seq_cnt)) {
        moby_snap_anim(&menuMoby[3],1,0);
    }

    menuMoby[3].field34_0x58 = 0.0f;
    menuMoby[3].animation_frame = 0;
    moby_frame_data_something(&menuMoby[3]);
    menuMoby[3].mode_bits |= 256; // LOCK ROTATION
    set_moby_lights(&menuMoby[3], 0x202020, 0xe, 0xe, 0);


    vendor_selection_changed = 0;
    // SHK_CALL_HOOK(vendor_SpawnPreviewMoby_hook);
}

///////////////////////////////////////////////////////////////////////////////


extern "C" SHK_HOOK(void, vendor_DrawWeaponIcons_hook);
void vendor_DrawWeaponIcons() // og function @ 0x17007C
{ 
    if(USE_OLD_VENDOR_BEHAVIOUR) {
        SHK_CALL_HOOK(vendor_DrawWeaponIcons_hook);
        return;
    }

    // Non scroll state
    if(vendor.row_count < 8) {
        int selectedX = vendor.selectedIndex * 0x38;

        // movable
        draw_effect_tex(selectedX + 8, 2, 0x38, 0x38, 0, 0, 0x10, 0x10, 0x80ffffff, get_effect_tex(0x16)); // white outline
        draw_effect_tex(selectedX + 10, 4, 0x34, 0x34, 0, 0, 0x10, 0x10, 0x80000000, get_effect_tex(0x16)); // black

        int idx = 0;
        int xpos = 0xc;
        u32 icon;

        if(0 < vendor.row_count) {
            do {

                // vendor hack entry ---------------------------------------
                if (vendor.rows[idx].isAmmo == 0x01)
                    icon = vendhack_get_icon_frame(vendor.rows[idx].item, 2);
                else
                    icon = vendhack_get_icon_frame(vendor.rows[idx].item, 0);
                // -----------------------------------------------------------
                
                draw_sprite(icon, xpos, 6, 0x30, 0x30, 0x80);

                idx += 1;
                xpos += 0x38;
            } while(idx < vendor.row_count);
            }
        }
        // Scroll state
        else {
            if(vendor.scroll < 0) {
                vendor.scroll += 4;
            }
            else if (vendor.scroll < 1) {
                // centered
                draw_effect_tex(0xb0, 2, 0x38, 0x38, 0, 0, 0x10, 0x10, 0x80ffffff, get_effect_tex(0x16)); // white outline
                draw_effect_tex(0xb2, 4, 0x34, 0x34, 0, 0, 0x10, 0x10, 0x80000000, get_effect_tex(0x16)); // black
            }
            else {
                vendor.scroll += -4;
            }

            int idx = -2;
            int xpos = vendor.scroll + -100;
            u32 icon;

            do { 
                int rowIdx = (vendor.row_count * 2 + idx + vendor.selectedIndex - 3) % vendor.row_count;
                
                // vendor hack entry ---------------------------------------
                if(vendor.rows[rowIdx].isAmmo == 1) 
                    icon = vendhack_get_icon_frame(vendor.rows[rowIdx].item, 2);
                else
                    icon = vendhack_get_icon_frame(vendor.rows[rowIdx].item, 0);
                // ----------------------------------------------------------
            
                draw_sprite(icon, xpos, 6, 0x30, 0x30, 0x80808080);
                idx += 1;
                xpos += 0x38;
            } while(idx < 9);
        }
}

////////////////////////////////////////////////////////////////////////////////

static void formatBolts(char* buff, int price) 
{
    if (price < 1000) 
        sprintf(buff, "%d", price);

    else 
        sprintf(buff, "%d,%03d", price / 1000, price % 1000);
    
}

#define PRICE_TBL_SELECTED vendor_price_table[vendor.rows[vendor.selectedIndex].item]

extern "C" SHK_HOOK(void, vendor_DrawWeaponStrings_hook);
void vendor_DrawWeaponStrings() // original function @ 0x170490
{ 
    if(USE_OLD_VENDOR_BEHAVIOUR) {
        SHK_CALL_HOOK(vendor_DrawWeaponStrings_hook);
        return;
    }

    char pricebuff[128];

    Moby* menuMoby = vendor.pMenuMoby;
    mb_add_to_drawlist(&menuMoby[1], 1);
    mb_add_to_drawlist(&menuMoby[0], 1);
    
    // vendor hack entry ---------------------------------------
    int gadgetHelpId = gadgets[vendor.rows[vendor.selectedIndex].item].nameHelpId;
    int item = vendor.rows[vendor.selectedIndex].item;
    CUSTOM_VENDOR_ITEM* customItem = vendhack_get_custom_item(item);
    // ---------------------------------------------------------

    // Prints ammo label for gadget.
    if(vendor.rows[vendor.selectedIndex].isAmmo == 0x01) {
        char* gadgetName = msg_string(gadgetHelpId); /* print gadget name */
        font_print_scaled(6.0f, 8.0f, 0x80f0f0f0, gadgetName, -1, 1.0f);
        font_print_small_left(0x18, 0x18, 0x80f0f0f0, "Ammo", -1); 

        // Print ammo price.
        int ammoPrice = PRICE_TBL_SELECTED.ammoPrice;
        formatBolts(pricebuff, ammoPrice);
        font_print_small_right(0x76, 0x65, 0x80f0f0f0, pricebuff, -1);

        // persuader discount on ammo
        if(vendor.lastVendorWasPda != 0)
        {
            int len = font_length(pricebuff, -1);
            draw_flat_rect(0x75 - len,0x6d,0x7b,0x70,0x20959544,0);
            draw_flat_rect(0x76 - len,0x6d,0x7a,0x70,0x30959544,0);
            draw_flat_rect(0x77 - len,0x6d,0x79,0x70,0x40959544,0);
            draw_flat_rect(0x78 - len,0x6d,0x78,0x70,0x50959544,0);
            draw_flat_rect(0x79 - len,0x6d,0x77,0x70,0x60959544,0);
            draw_flat_rect(0x7a - len,0x6d,0x76,0x70,0x70959544,0);
            draw_flat_rect(0x7b - len,0x6d,0x75,0x70,0x80959544,0);

            // there seems to be some weird redunant check in the original code
            // testing this to see if that can be simplified 
            // UPDATE: it works
            ammoPrice = PRICE_TBL_SELECTED.ammoDiscount;
            formatBolts(pricebuff, ammoPrice);
            font_print_small_right(0x76, 0x55, 0x80f0f0f0, pricebuff, -1);
        }
    }
    else {
        // Print gadget price

        // vendor hack entry ---------------------------------------
        //char* gadgetName = msg_string(gadgetHelpId); /* print gadget name */
        char* gadgetName = vendhack_get_item_name(item);
        
        font_print_scaled(6.0f, 8.0f, 0x80f0f0f0, gadgetName, -1, 1.0f);

        int basePrice;
        if (customItem)
            basePrice = customItem->baseprice;
        else
            basePrice = PRICE_TBL_SELECTED.gadgetPrice;

        // ---------------------------------------------------------
        formatBolts(pricebuff, basePrice);
        font_print_small_right(0x76, 0x65, 0x80f0f0f0, pricebuff, -1);

        if(persuader_unlocked) {
            int len = font_length(pricebuff, -1);
            draw_flat_rect(0x75 - len,0x6d,0x7b,0x70,0x20959544,0);
            draw_flat_rect(0x76 - len,0x6d,0x7a,0x70,0x30959544,0);
            draw_flat_rect(0x77 - len,0x6d,0x79,0x70,0x40959544,0);
            draw_flat_rect(0x78 - len,0x6d,0x78,0x70,0x50959544,0);
            draw_flat_rect(0x79 - len,0x6d,0x77,0x70,0x60959544,0);
            draw_flat_rect(0x7a - len,0x6d,0x76,0x70,0x70959544,0);
            draw_flat_rect(0x7b - len,0x6d,0x75,0x70,0x80959544,0);

            // vendor hack entry ---------------------------------------
            if (customItem)
                basePrice = customItem->discount;
            else
                basePrice = PRICE_TBL_SELECTED.gadgetDiscount;
            /////////////////////////////////////////////////////////////

            formatBolts(pricebuff, basePrice);
            font_print_small_right(0x76,0x55,0x80f0f0f0,pricebuff,-1);

        }
    }

}

///////////////////////////////////////////////////////////////////////////////

extern "C" SHK_HOOK(void, vendor_PurchaseHandler_hook);
void vendor_PurchaseHandler()  // og function @ 0x16CC50
{
    if(USE_OLD_VENDOR_BEHAVIOUR) {
        SHK_CALL_HOOK(vendor_PurchaseHandler_hook);
        return;
    }

    if (vendor.state == 0)
        return;

    int item = vendor.rows[vendor.selectedIndex].item;

    // Run original code if we're selecting an ammo item
    // Rewriting this whole shit with the ammo path would've been extremely unnecessary.
    if (vendor.rows[vendor.selectedIndex].isAmmo == 1) {
        SHK_CALL_HOOK(vendor_PurchaseHandler_hook);
        return;
    }

    Moby* menu_moby = vendor.pMenuMoby;
    Moby* vendor_moby = vendor.pVendorMoby;

    if (vendor.state == 1) {
        purchase_confirmed = 0;
        ammo_quantity = 1;

        init_moby(&menu_moby[4], 1137);

        menu_moby[4].draw_distance = 0x40;
        menu_moby[4].position.x = vendor_moby->position.x;
        menu_moby[4].position.y = vendor_moby->position.y;
        menu_moby[4].position.z = vendor_moby->position.z;
        menu_moby[4].position.w = 0.0f;

        menu_moby[4].rotation.x = vendor_moby->rotation.x;
        menu_moby[4].rotation.y = vendor_moby->rotation.y;
        menu_moby[4].rotation.z = vendor_moby->rotation.z;
        menu_moby[4].rotation.w = vendor_moby->rotation.w;

        moby_snap_anim(&menu_moby[4], 0, 0);

        if (*(char*)(*(int*)&(menu_moby[4].p_class)->type + 0x10) < 2) {
            menu_moby[4].field34_0x58 = 0.0f;
            menu_moby[4].animation_frame = 0;
            moby_frame_data_something(&menu_moby[4]);
        }
        post_update_moby(&menu_moby[4]);
        set_moby_lights(&menu_moby[4], *(char*)0x101010, 0xe, 0xe, 0);
        ammo_adjust = 0;

        // vendor hack entry ---------------------------------------
        // play the ERRRRRRRRR sound if the item is too expensive
        int gadgetprice = vendhack_get_item_price(item);
        if (player_bolts < gadgetprice)
            play_moby_sound(2, 0, vendor_moby);
        // ---------------------------------------------------------

        vendor.state = 2;
    }
    
    else if (vendor.state == 2) {
        if ((pad_pressed & Triangle) == 0) { 
            if ((pad_pressed & Cross) == 0) {
                update_moby_anim_frame(&menu_moby[4]);

                if ((menu_moby[4].animation_id == 0) && ((menu_moby[4].field43_0x70 & 2) != 0))
                    set_moby_animation(&menu_moby[4], 1, 0, 1);

                post_update_moby(&menu_moby[4]);
            }
            else {
                vendor.state = 3;
                purchase_confirmed = 1;
                set_moby_animation(&menu_moby[4], 0, (u64)*(u8*)(*(int*)&(menu_moby[4].p_class)->type + 0x10) - 1, 8);
                post_update_moby(&menu_moby[4]);
            }
        }
        else {
            vendor.state = 3;
            purchase_confirmed = 0;
            set_moby_animation(&menu_moby[4], 0, (u64)*(u8*)(*(int*)&(menu_moby[4].p_class)->type + 0x10) - 1, 1);
            post_update_moby(&menu_moby[4]);
        }
    }
    else if (vendor.state == 3) {
        update_moby_anim_frame(&menu_moby[4]);
        if ((menu_moby[4].animation_id == 0) && ((menu_moby[4].field43_0x70 & 2) != 0)) {
            menu_moby[4].field34_0x58 = -1.0f;
            vendor.state = 4;
        }
        post_update_moby(&menu_moby[4]);
    }
    else if (vendor.state == 4) {
        update_moby_anim_frame(&menu_moby[4]);

        if ((menu_moby[4].field43_0x70 & 2) != 0) {
            if (purchase_confirmed == 1) {

                // vendor hack entry ----------------------------------------
                // 
                int gadgetprice = vendhack_get_item_price(item);
                // ---------------------------------------------------------

                if (player_bolts < gadgetprice) {
                    vendor_copy_scroll_string("You can't afford that!");
                    play_moby_sound(0, 0, vendor_moby);
                }
                else {
                    vendor_play_dude_speech(2);

                    // vendor hack entry ----------------------------------------
                    // Custom items should only run through the custom function

                    if (vendhack_get_custom_item(item))
                        vendhack_purchase(item);
                    else
                        mb_unlock_item(item, 1);
                    // ---------------------------------------------------------

                    vendor.purchasedItem = item;
                    if (vendor.purchasedItem == 0x18) // DRONE DEVICE 0x18
                        drone_device_purchased = 1;

                    player_bolts -= gadgetprice;
                    reload_gadgetron_vendor_items(vendor.lastVendorWasPda != 0);

                    if (vendor.helpStringId != -1)
                        hud_set_entry(vendor.helpStringId, 0);
                    vendor.helpStringId = -1;

                    if (vendor.row_count - 1 < vendor.selectedIndex)
                        vendor.selectedIndex = vendor.row_count - 1;
                    vendor_SpawnPreviewMoby();

                    vendor_copy_scroll_string("THANK YOU!");
                    play_moby_sound(7, 0, vendor_moby);
                }
            }
            else {
                play_moby_sound(0, 0, vendor_moby);
            }
            vendor.state = 0;
        }
        post_update_moby(&menu_moby[4]);
    }
}

///////////////////////////////////////////////////////////////////////////////

static char* CUSTOM_ITEM_SCROLL_MSGS[] = {
    "HAHAHAHAHAHA PLS BUY THIS",
    "UMMMM",
    "TEST MESSAGE! TEST MESSAGE! . . . . YEAH",
    "WOW YOU FOUND THE SECRET MESSAGE HAVE A COOKIE"
};

#define CUSTOM_MSG_CNT 4

extern "C" SHK_HOOK(void, vendor_SetScrollText_hook, char*);
void vendor_SetScrollText(char* text) // @ 0x16BC20
{ 
    if(USE_OLD_VENDOR_BEHAVIOUR) {
        SHK_CALL_HOOK(vendor_SetScrollText_hook, text);
        return;
    }

    int item = vendor.rows[vendor.selectedIndex].item;
    CUSTOM_VENDOR_ITEM* customItem = vendhack_get_custom_item(item);
    if(customItem) {
        // Override scrolling messages with custom ones since it'll otherwise show garbage.
        int random = random_int(CUSTOM_MSG_CNT);
        text = (char*)CUSTOM_ITEM_SCROLL_MSGS[random];
    }

    SHK_CALL_HOOK(vendor_SetScrollText_hook, text);
}


/////////////////////////////////////////////////////////////////////////////
// Fix crash that occurs if there's junk data where the vendor stores moby data
// The crash only occurred if the first item in the vendor was unsupported items/gadgets like helmets and boots
// Junk data can come from playing a pre-rendered movie. They store the movie data in the same location as some vendor data.

extern "C" SHK_HOOK(void, vendor_Spawn_hook, Moby*);
void vendor_Spawn(Moby* pMoby) {
    SHK_CALL_HOOK(vendor_Spawn_hook, pMoby);

    memset(*(void**)0xE5A664, 0, 0x100 * 5);
}

/////////////////////////////////////////////////////////////////////////////

void vendor_init() {
    setup_custom_item_list();

    SHK_BIND_HOOK(vendor_SpawnPreviewMoby_hook, vendor_SpawnPreviewMoby);
    SHK_BIND_HOOK(vendor_DrawWeaponIcons_hook, vendor_DrawWeaponIcons);
    SHK_BIND_HOOK(vendor_DrawWeaponStrings_hook, vendor_DrawWeaponStrings);
    SHK_BIND_HOOK(vendor_PurchaseHandler_hook, vendor_PurchaseHandler);
    SHK_BIND_HOOK(vendor_SetScrollText_hook, vendor_SetScrollText);
    SHK_BIND_HOOK(vendor_Spawn_hook, vendor_Spawn);
}

//////////////////////////////////////////////////////////////////////////////